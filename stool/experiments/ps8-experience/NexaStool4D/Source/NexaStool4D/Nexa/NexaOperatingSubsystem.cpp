#include "Nexa/NexaOperatingSubsystem.h"

#include "Diagnostics/NexaRunLogSubsystem.h"
#include "Engine/GameInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaAnswerComposer.h"
#include "Nexa/Evidence/StoolCapabilityCatalog.h"
#include "Nexa/Executors/LocalProcessExecutor.h"
#include "Nexa/Executors/MockExecutor.h"
#include "Occupant/NexaOccupantSubsystem.h"
#include "Projection/NexaCustodyGateway.h"

void UNexaOperatingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// CP2 ships the deterministic interpreter. CP3 may replace this line
	// with a model-backed strategy; nothing else in the class changes.
	Interpreter = MakeUnique<NexaCore::FStructuralInterpreter>();

	SessionEpoch = FDateTime::UtcNow().ToUnixTimestamp();
	const FString Path = FPaths::Combine(
		HistoryDirectory(),
		FString::Printf(TEXT("nexa-session-%lld.jsonl"), SessionEpoch));
	FString Error;
	if (!AccountableState.OpenHistory(Path, Error))
	{
		// The loop still runs; it just cannot be replayed afterwards, and
		// that is said out loud rather than discovered later.
		if (UNexaRunLogSubsystem* Log =
			    GetGameInstance()->GetSubsystem<UNexaRunLogSubsystem>())
		{
			Log->Event(TEXT("NEXA"),
			           FString::Printf(
				           TEXT("history file unavailable: %s - this session "
				                "will NOT be replayable"), *Error));
		}
	}

	Say(TEXT("I am NEXA. Tell me, in your own words, what you want to be "
	         "true about this stool and the work it is for."),
	    NexaCore::FId());
	Say(TEXT("I will say back what I think you mean before I do anything "
	         "with it."), NexaCore::FId());

	// A machine-driven session declares itself on the command line and can
	// then never write the owner's name into a record.
	bMachineSession =
		FParse::Param(FCommandLine::Get(), TEXT("NexaQualifySession"));

	ChooseExecutor();
}

bool UNexaOperatingSubsystem::ActorAllowed(const FString& Actor,
                                           FString& OutError) const
{
	const bool bHuman = NexaCore::Actors::IsHuman(Actor);
	if (GIsAutomationTesting)
	{
		// a unit test can never write the owner's OR the drill's name
		if (Actor == NexaCore::Actors::AutomationFixture)
		{
			return true;
		}
		OutError = TEXT("automation records only AUTOMATION_FIXTURE");
		return false;
	}
	if (bMachineSession && bHuman)
	{
		OutError = TEXT("this is a machine-driven session; it cannot record "
		                "the owner as the actor");
		return false;
	}
	if (!bMachineSession && !bHuman)
	{
		OutError = FString::Printf(
			TEXT("'%s' is not a human actor; an interactive session records "
			     "only the owner's own acts"), *Actor);
		return false;
	}
	return true;
}

FString UNexaOperatingSubsystem::WorkspaceRoot() const
{
	// Same four-levels-up rule as the history: proposals live on the
	// project's own drive, never on C:. The SESSION EPOCH is part of the
	// path because task ids are per-session ordinals: a live drill proved
	// that two sessions both minting TSK-0046 landed in the same directory,
	// and the evaluator's no-physical-writes check then honestly refused
	// the previous session's brokered files as an unexplained write. The
	// check stays; the collision goes.
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(),
		FString::Printf(TEXT("../../../../nexa/workspace/proposals/"
		                     "session-%lld"), SessionEpoch)));
}

void UNexaOperatingSubsystem::ChooseExecutor()
{
	const FString ScriptPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(),
		                TEXT("../../../../nexa/executors/local_executor.py")));
	FString Behaviour = TEXT("honest");
	FParse::Value(FCommandLine::Get(), TEXT("NexaExecBehaviour="), Behaviour);
	FString Chosen;
	FParse::Value(FCommandLine::Get(), TEXT("NexaExecutor="), Chosen);

	if (!Chosen.Equals(TEXT("mock"), ESearchCase::IgnoreCase))
	{
		TSharedPtr<NexaExecutors::FLocalProcessExecutor> Process =
			MakeShared<NexaExecutors::FLocalProcessExecutor>(ScriptPath,
			                                                 Behaviour);
		FString WhyNot;
		if (Process->IsAvailable(WhyNot))
		{
			ExecutorAdapter = Process;
		}
		else if (Chosen.Equals(TEXT("process"), ESearchCase::IgnoreCase))
		{
			// explicitly requested and unavailable: say so and stop; a
			// silent substitute would fake provider independence
			Say(FString::Printf(
				    TEXT("The external executor you asked for is "
				         "unavailable: %s. I will not substitute another "
				         "without you asking."), *WhyNot), NexaCore::FId());
			return;
		}
	}
	if (!ExecutorAdapter.IsValid())
	{
		NexaExecutors::EMockBehaviour MockBehaviour =
			NexaExecutors::EMockBehaviour::Honest;
		if (!NexaExecutors::MockBehaviourFromString(Behaviour,
		                                            MockBehaviour))
		{
			// an unrecognised flag runs honest, and says so - never
			// silently something the human did not select
			Say(FString::Printf(
				    TEXT("The executor behaviour flag '%s' is not one I "
				         "know; the executor will run honest."),
				    *Behaviour), NexaCore::FId());
			MockBehaviour = NexaExecutors::EMockBehaviour::Honest;
		}
		ExecutorAdapter =
			MakeShared<NexaExecutors::FMockExecutor>(MockBehaviour);
	}
}

void UNexaOperatingSubsystem::Tick(float DeltaTime)
{
	// The catalogue is built the moment the custody gateway verifies - not
	// lazily on the first submitted expression. The owner audit caught the
	// lazy version showing "0 verified quantities" beside a panel already
	// full of loaded evidence: two surfaces disagreeing about the same
	// world. If verification has not happened yet, IsBuilt stays false and
	// the panel honestly shows nothing.
	if (!EvidenceCatalog.IsBuilt())
	{
		if (const UGameInstance* Instance = GetGameInstance())
		{
			if (UNexaCustodyGateway* Gateway =
				    Instance->GetSubsystem<UNexaCustodyGateway>())
			{
				if (Gateway->GetCustodyState()
					== ENexaCustodyState::Verified)
				{
					RebuildCatalog();
				}
			}
		}
	}

	// CHECKPOINT C: the two-phase submission. RECEIVED was committed when
	// the text arrived; UNDERSTANDING is committed on this tick and painted;
	// the interpretation itself runs one tick later still.
	if (PendingSubmission.IsSet())
	{
		if (CurrentOperation == ENexaOperationState::Received)
		{
			SetOperationState(ENexaOperationState::Understanding);
			Touch();
		}
		else if (CurrentOperation == ENexaOperationState::Understanding
			&& !bSubmissionAnnounced)
		{
			bSubmissionAnnounced = true;   // this frame paints the state
		}
		else if (bSubmissionAnnounced)
		{
			ProcessPendingSubmission();
			Touch();
		}
	}
	// deferred reasoning: the purpose was accepted last tick; REASONING was
	// committed and painted; the reasoner runs now
	if (bPendingReasoning)
	{
		if (!bReasoningAnnounced)
		{
			bReasoningAnnounced = true;
		}
		else
		{
			bPendingReasoning = false;
			BindEngine();
			Engine.RunReasoning();
			SyncOperationToEngine();
			Touch();
		}
	}

	Engine.Pump();
	SyncOperationToEngine();
	// the engine narrates through the shared state; a grown record count is
	// the cheap signal that the surface needs to re-render
	if (AccountableState.TotalRecords() != LastPumpRecords)
	{
		LastPumpRecords = AccountableState.TotalRecords();
		Touch();
	}
}

void UNexaOperatingSubsystem::SetOperationState(ENexaOperationState NewState)
{
	if (NewState == CurrentOperation)
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const double Elapsed = OperationEnteredSeconds > 0.0
		? Now - OperationEnteredSeconds : 0.0;
	CurrentOperation = NewState;
	OperationEnteredSeconds = Now;
	// every transition lands in the run log, so a session's lifecycle is
	// reconstructible without the UI (checkpoint C pass condition 5)
	if (const UGameInstance* Instance = GetGameInstance())
	{
		if (UNexaRunLogSubsystem* Log =
			    Instance->GetSubsystem<UNexaRunLogSubsystem>())
		{
			Log->Event(TEXT("nexa-state"),
			           FString::Printf(
				           TEXT("-> %s (previous state held %.2f s)"),
				           *UEnum::GetValueAsString(NewState), Elapsed));
		}
	}
}

void UNexaOperatingSubsystem::SyncOperationToEngine()
{
	switch (Engine.Stage())
	{
	case NexaCore::ELoopStage::AwaitingAuthority:
		SetOperationState(ENexaOperationState::WaitingForAuthority);
		break;
	case NexaCore::ELoopStage::InFlight:
		SetOperationState(ENexaOperationState::Executing);
		break;
	case NexaCore::ELoopStage::Verifying:
		SetOperationState(ENexaOperationState::Verifying);
		break;
	case NexaCore::ELoopStage::AwaitingAcceptance:
		SetOperationState(ENexaOperationState::WaitingForAcceptance);
		break;
	case NexaCore::ELoopStage::AwaitingCorrection:
		SetOperationState(ENexaOperationState::Failed);
		break;
	case NexaCore::ELoopStage::Concluded:
		SetOperationState(ENexaOperationState::Completed);
		break;
	case NexaCore::ELoopStage::Held:
		SetOperationState(ENexaOperationState::Held);
		break;
	default:
		break;   // Idle/Reasoned: the conversation states own the surface
	}
}

void UNexaOperatingSubsystem::DescribeOperationState(FString& OutState,
                                                     FString& OutDetail,
                                                     bool& bOutWorking) const
{
	const double Elapsed = OperationEnteredSeconds > 0.0
		? FPlatformTime::Seconds() - OperationEnteredSeconds : 0.0;
	const TCHAR* State = TEXT("");
	const TCHAR* Waiting = TEXT("");
	bOutWorking = false;
	switch (CurrentOperation)
	{
	case ENexaOperationState::Ready:
		State = TEXT("Ready");
		Waiting = TEXT("Waiting for you - tell NEXA what you want.");
		break;
	case ENexaOperationState::Received:
		State = TEXT("Received your message");
		Waiting = TEXT("NEXA is working.");
		bOutWorking = true;
		break;
	case ENexaOperationState::ResolvingReference:
		State = TEXT("Working out what you pointed at");
		Waiting = TEXT("NEXA is working.");
		bOutWorking = true;
		break;
	case ENexaOperationState::Understanding:
		State = TEXT("Understanding your request");
		Waiting = TEXT("NEXA is working.");
		bOutWorking = true;
		break;
	case ENexaOperationState::WaitingForClarification:
		State = TEXT("NEXA needs your judgement");
		Waiting = TEXT("Waiting for you - answer or judge below.");
		break;
	case ENexaOperationState::Reasoning:
		State = TEXT("Reasoning about your purpose");
		Waiting = TEXT("NEXA is working.");
		bOutWorking = true;
		break;
	case ENexaOperationState::WaitingForAuthority:
		State = TEXT("Permission needed");
		Waiting = TEXT("Waiting for you - grant or refuse below.");
		break;
	case ENexaOperationState::Executing:
		State = TEXT("Executor working on the bounded task");
		Waiting = TEXT("Waiting for the executor. You can cancel below.");
		bOutWorking = true;
		break;
	case ENexaOperationState::Verifying:
		State = TEXT("Verifying the executor's result");
		Waiting = TEXT("NEXA is checking it independently.");
		bOutWorking = true;
		break;
	case ENexaOperationState::WaitingForAcceptance:
		State = TEXT("Verified proposal ready");
		Waiting = TEXT("Waiting for you - accept or reject below.");
		break;
	case ENexaOperationState::Completed:
		State = TEXT("Completed");
		Waiting = TEXT("The outcome is recorded. Tell NEXA what is next.");
		break;
	case ENexaOperationState::Held:
		State = TEXT("HELD - an exact hold stands");
		Waiting = TEXT("See the reason in the conversation. Waiting for "
		               "you.");
		break;
	case ENexaOperationState::Failed:
		State = TEXT("FAILED - the result did not pass");
		Waiting = TEXT("See the exact reason below. Waiting for you.");
		break;
	}
	OutState = Elapsed >= 1.0
		? FString::Printf(TEXT("%s  (%.0f s)"), State, Elapsed)
		: FString(State);
	OutDetail = Waiting;
}

TStatId UNexaOperatingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNexaOperatingSubsystem,
	                                STATGROUP_Tickables);
}

FString UNexaOperatingSubsystem::ExecutorProviderId() const
{
	return ExecutorAdapter.IsValid() ? ExecutorAdapter->ProviderId()
	                                 : TEXT("(no executor available)");
}

bool UNexaOperatingSubsystem::SubmitFromUi(const FString& Text,
                                           const FString& Actor,
                                           FString& OutError)
{
	// CHECKPOINT C: submission ENQUEUES and returns. RECEIVED is committed
	// now and gets a frame to paint; UNDERSTANDING is committed on the next
	// tick and gets its own frame; only then does interpretation run.
	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		OutError = TEXT("nothing typed");
		return false;
	}
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (PendingSubmission.IsSet())
	{
		OutError = TEXT("the previous message is still being processed");
		return false;
	}
	PendingSubmission = FPendingText{ Trimmed, Actor };
	bSubmissionAnnounced = false;
	SetOperationState(ENexaOperationState::Received);
	Touch();
	return true;
}

void UNexaOperatingSubsystem::ProcessPendingSubmission()
{
	if (!PendingSubmission.IsSet())
	{
		return;
	}
	const FPendingText Pending = PendingSubmission.GetValue();
	PendingSubmission.Reset();
	FString Error;
	bool bOk = false;
	switch (CurrentStage)
	{
	case ENexaConversationStage::AwaitingAnswer:
		bOk = AnswerQuestion(Pending.Text, Pending.Actor, Error);
		break;
	case ENexaConversationStage::AwaitingJudgement:
		// typing instead of pressing ACCEPT is a correction: the human is
		// telling NEXA something it did not have
		bOk = CorrectUnderstanding(Pending.Text, Pending.Actor, Error);
		break;
	default:
		bOk = SubmitExpression(Pending.Text, Pending.Actor, Error);
		break;
	}
	if (!bOk)
	{
		Say(FString::Printf(TEXT("I could not take that: %s"), *Error),
		    NexaCore::FId());
		SetOperationState(ENexaOperationState::Ready);
		return;
	}
	// the conversation stage decides who is being waited on now
	SetOperationState(
		CurrentStage == ENexaConversationStage::AwaitingJudgement
				|| CurrentStage == ENexaConversationStage::AwaitingAnswer
			? ENexaOperationState::WaitingForClarification
			: ENexaOperationState::Ready);
}

bool UNexaOperatingSubsystem::Proceed(const FString& Actor,
                                      FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	bool bHandled = false;
	switch (Engine.Stage())
	{
	case NexaCore::ELoopStage::AwaitingAuthority:
		bHandled = Engine.GrantAuthority(Actor, OutError);
		break;
	case NexaCore::ELoopStage::AwaitingAcceptance:
	{
		// snapshot what the acceptance will replace, for redo bookkeeping
		const TArray<double>& Prior = Engine.AcceptedVersions();
		double ReplacedM = 0.0;
		bool bHadPrior = false;
		if (Prior.Num() > 0)
		{
			ReplacedM = Prior.Last();
			bHadPrior = true;
		}
		bHandled = Engine.AcceptResult(Actor, OutError);
		if (bHandled
			&& Engine.LastVerification().AdjustableTargetId
			       == TEXT("EV-FOOTRING-HEIGHT"))
		{
			// THE RESULT ACTUALLY CHANGES (capability F.2): the accepted
			// value becomes the EFFECTIVE context - the scene ring moves,
			// the occupant re-solves, every assessment recomputes. The
			// declared record and the frozen baseline stay untouched.
			if (const UGameInstance* Instance = GetGameInstance())
			{
				if (UNexaOccupantSubsystem* Occupant =
					    Instance
						    ->GetSubsystem<UNexaOccupantSubsystem>())
				{
					Occupant->SetFootringProposalOverride(
						Engine.LastVerification().ProposedValue);
				}
			}
			RebuildCatalog();
			BindEngine();
			// redo is available exactly when an UNDO replaced something;
			// any new change discards it (there is nothing to redo then)
			if (bUndoRunActive && bHadPrior)
			{
				bRedoAvailable = true;
				RedoValueM = ReplacedM;
			}
			else if (!bRedoRunActive)
			{
				bRedoAvailable = false;
			}
			bUndoRunActive = false;
			bRedoRunActive = false;
		}
		break;
	}
	case NexaCore::ELoopStage::AwaitingCorrection:
		bHandled = Engine.OrderCorrection(OutError);
		break;
	default:
		OutError = TEXT("nothing is awaiting your go-ahead");
		break;
	}
	Touch();
	return bHandled;
}

bool UNexaOperatingSubsystem::Decline(const FString& Actor,
                                      FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	bool bHandled = false;
	switch (Engine.Stage())
	{
	case NexaCore::ELoopStage::AwaitingAuthority:
		bHandled = Engine.RefuseAuthority(Actor, OutError);
		break;
	case NexaCore::ELoopStage::AwaitingAcceptance:
	case NexaCore::ELoopStage::AwaitingCorrection:
		bHandled = Engine.RejectResult(Actor, OutError);
		break;
	case NexaCore::ELoopStage::InFlight:
		// checkpoint C: a running task is cancellable, and the record says
		// who cancelled; the discarded result never reaches evaluation
		bHandled = Engine.CancelInFlight(Actor, OutError);
		break;
	default:
		OutError = TEXT("nothing is awaiting your refusal");
		break;
	}
	Touch();
	return bHandled;
}

void UNexaOperatingSubsystem::BindEngine()
{
	const NexaDomain::FEvidencePackage* Package = nullptr;
	const NexaOccupant::FWorkContext* Context = nullptr;
	const NexaOccupant::FAnthropometryDataset* Anthropometry = nullptr;
	if (const UGameInstance* Instance = GetGameInstance())
	{
		if (UNexaCustodyGateway* Gateway =
			    Instance->GetSubsystem<UNexaCustodyGateway>())
		{
			if (Gateway->GetCustodyState() == ENexaCustodyState::Verified)
			{
				Package = &Gateway->GetPackage();
			}
		}
		if (UNexaOccupantSubsystem* Occupant =
			    Instance->GetSubsystem<UNexaOccupantSubsystem>())
		{
			// the EFFECTIVE context: declared record + accepted proposal
			// overrides - what the computations must see (capability F.2)
			Context = &Occupant->GetEffectiveContext();
			if (Occupant->IsDatasetLoaded())
			{
				Anthropometry = &Occupant->GetDataset();
			}
		}
	}
	AssessmentProvider.Bind(Package, Context, Anthropometry);
	IndependentCheck.Bind(Package, Context, Anthropometry);
	Engine.Bind(&AccountableState, &EvidenceCatalog, &AssessmentProvider,
	            &IndependentCheck, ExecutorAdapter, WorkspaceRoot());
}

void UNexaOperatingSubsystem::Deinitialize()
{
	AccountableState.CloseHistory();
	Super::Deinitialize();
}

FString UNexaOperatingSubsystem::HistoryDirectory() const
{
	// ProjectDir = .../stool/experiments/ps8-experience/NexaStool4D/
	// four levels up is the repository root, so the history lands on the
	// project's own drive and never on C:
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(), TEXT("../../../../nexa/workspace/history")));
}

void UNexaOperatingSubsystem::RebuildCatalog()
{
	const NexaDomain::FEvidencePackage* Package = nullptr;
	const NexaOccupant::FWorkContext* Context = nullptr;
	const NexaOccupant::FAnthropometryDataset* Anthropometry = nullptr;

	if (const UGameInstance* Instance = GetGameInstance())
	{
		if (UNexaCustodyGateway* Gateway =
			    Instance->GetSubsystem<UNexaCustodyGateway>())
		{
			// GetPackage is valid only in the Verified state; asking
			// otherwise would hand the catalogue unverified bytes, which is
			// exactly the class of error the custody layer exists to stop.
			if (Gateway->GetCustodyState() == ENexaCustodyState::Verified)
			{
				Package = &Gateway->GetPackage();
			}
		}
		if (UNexaOccupantSubsystem* Occupant =
			    Instance->GetSubsystem<UNexaOccupantSubsystem>())
		{
			// the EFFECTIVE context: declared record + accepted proposal
			// overrides - what the computations must see (capability F.2)
			Context = &Occupant->GetEffectiveContext();
			if (Occupant->IsDatasetLoaded())
			{
				Anthropometry = &Occupant->GetDataset();
			}
		}
	}
	EvidenceCatalog.Build(Package, Context, Anthropometry);
	// the visible things, from the same inputs, so the two catalogues can
	// never describe different worlds
	SubjectsCatalog.Build(Package, Context, Anthropometry);
	Touch();
}

// ====================================================================
// CHECKPOINT R2 - a reference the human DREW
// ====================================================================
void UNexaOperatingSubsystem::ReceiveSpatialReference(
	const NexaCore::FStrokeRecord& Stroke,
	const NexaCore::FSpatialResolution& Resolution)
{
	if (!SubjectsCatalog.IsBuilt())
	{
		RebuildCatalog();
	}
	// THE RECORD COMES FIRST. If the stroke cannot be recorded, NEXA
	// does not act on it - an unrecorded reference is exactly the kind
	// of "it just knew what I meant" that cannot be replayed or
	// challenged afterwards.
	FString Error;
	NexaCore::FStrokeRecord ToRecord = Stroke;
	if (ToRecord.Actor.IsEmpty())
	{
		ToRecord.Actor = bMachineSession
			? NexaCore::Actors::MachineTest
			: NexaCore::Actors::Owner;
	}
	if (GIsAutomationTesting)
	{
		ToRecord.Actor = NexaCore::Actors::AutomationFixture;
	}
	const NexaCore::FId StrokeId =
		AccountableState.AddStroke(ToRecord, Error);
	if (StrokeId.IsEmpty())
	{
		Say(FString::Printf(
			    TEXT("I could not record that stroke, so I will not use "
			         "it: %s"), *Error), NexaCore::FId());
		SetOperationState(ENexaOperationState::Failed);
		Touch();
		return;
	}

	auto SubjectName = [this](const FString& SubjectId) -> FString
	{
		if (const NexaCore::FSubjectHandle* Handle =
			    SubjectsCatalog.FindSubject(SubjectId))
		{
			return Handle->HumanName;
		}
		return SubjectId;
	};

	// ---- nothing there -------------------------------------------------
	if (Resolution.bNothingThere)
	{
		Say(FString::Printf(
			    TEXT("You drew around empty space: %s. I have not changed "
			         "what \"this\" means, and I will not guess at the "
			         "nearest thing."), *Resolution.Note),
		    StrokeId);
		ClearPointedSubject();
		SetOperationState(ENexaOperationState::Ready);
		Touch();
		return;
	}

	// ---- one clear thing -----------------------------------------------
	if (Resolution.bResolved && Resolution.Candidates.Num() > 0)
	{
		const NexaCore::FSpatialCandidate& Leader = Resolution.Candidates[0];
		SetPointedSubject(Leader.SubjectId,
		                  TEXT("a stroke you drew around it in the view"));
		Say(FString::Printf(
			    TEXT("You drew around %s - %s. \"This\" now means that, "
			         "and nothing has been changed: ask me what it is, or "
			         "tell me what you want done with it."),
			    *SubjectName(Leader.SubjectId), *Resolution.Note),
		    StrokeId);
		SetOperationState(ENexaOperationState::Ready);
		Touch();
		return;
	}

	// ---- more than one thing: ASK --------------------------------------
	// The same lettered options the owner asked for, answering "which
	// thing?" instead of "which value?". Picking one sets the reference;
	// it still changes nothing.
	TArray<FOfferedChoice> Choices;
	const TCHAR* Letters[] = { TEXT("A"), TEXT("B"), TEXT("C"),
		TEXT("D") };
	// OWNER LIVE FAILURE 2026-09-05, third defect: all three options read
	// "100% of what you drew" - true, and useless. A number that is the
	// same for every option cannot help anyone choose. So the number is
	// only shown when it actually separates the options, and what each
	// thing IS is always shown, from the catalogue's own plain sentence.
	bool bNumbersSeparate = false;
	for (int32 Index = 1; Index < Resolution.Candidates.Num(); ++Index)
	{
		if (FMath::Abs(Resolution.Candidates[Index].Coverage
			           - Resolution.Candidates[0].Coverage) > 0.02)
		{
			bNumbersSeparate = true;
			break;
		}
	}
	for (const NexaCore::FSpatialCandidate& Candidate
	     : Resolution.Candidates)
	{
		if (Choices.Num() >= UE_ARRAY_COUNT(Letters))
		{
			break;
		}
		FOfferedChoice Choice;
		Choice.Letter = Letters[Choices.Num()];
		Choice.SubjectId = Candidate.SubjectId;
		FString WhatItIs;
		if (const NexaCore::FSubjectHandle* Handle =
			    SubjectsCatalog.FindSubject(Candidate.SubjectId))
		{
			WhatItIs = Handle->WhatItIs;
		}
		Choice.Label = SubjectName(Candidate.SubjectId);
		if (bNumbersSeparate)
		{
			Choice.Label += FString::Printf(
				TEXT(" - %.0f%% of what you drew"),
				Candidate.Coverage * 100.0);
		}
		if (!WhatItIs.IsEmpty())
		{
			Choice.Label += FString::Printf(TEXT(" - %s"), *WhatItIs);
		}
		Choices.Add(Choice);
	}
	Say(FString::Printf(
		    TEXT("I am not sure which one you mean: %s."),
		    *Resolution.Note), StrokeId);
	OfferChoices(NexaCore::FId(), Choices, StrokeId);
	Touch();
}

void UNexaOperatingSubsystem::SetPointedSubject(const FString& SubjectId,
                                                const FString& HowResolved)
{
	if (SubjectId == PointedSubject)
	{
		return;
	}
	PointedSubject = SubjectId;
	if (!EvidenceCatalog.IsBuilt())
	{
		RebuildCatalog();
	}
	// Said out loud, because "this" has to be unambiguous BEFORE the human
	// asks about it - and recorded in the transcript, so a replay shows
	// what was being pointed at when the question came.
	if (const NexaCore::FSubjectHandle* Subject =
		    SubjectsCatalog.FindSubject(SubjectId))
	{
		Say(FString::Printf(
			    TEXT("You are pointing at %s (%s, resolved by %s). Ask me "
			         "what it is, or anything about it."),
			    *Subject->HumanName,
			    NexaCore::SubjectCategoryName(Subject->Category),
			    *HowResolved), NexaCore::FId());
	}
	else if (!SubjectId.IsEmpty())
	{
		// honest: the scene knows a name the catalogue does not
		Say(FString::Printf(
			    TEXT("You are pointing at something the scene calls '%s', "
			         "and I hold no description of it. That is a gap in my "
			         "catalogue, not in your click."), *SubjectId),
		    NexaCore::FId());
	}
	Touch();
}

void UNexaOperatingSubsystem::ClearPointedSubject()
{
	PointedSubject.Reset();
	Touch();
}

FString UNexaOperatingSubsystem::PointedSubjectName() const
{
	if (const NexaCore::FSubjectHandle* Subject =
		    SubjectsCatalog.FindSubject(PointedSubject))
	{
		return Subject->HumanName;
	}
	return PointedSubject;
}

void UNexaOperatingSubsystem::Say(const FString& Text,
                                  const NexaCore::FId& Related)
{
	AccountableState.AddTranscript(NexaCore::ESpeaker::Nexa, Text, Related);
	Touch();
}

bool UNexaOperatingSubsystem::SubmitExpression(const FString& Words,
                                               const FString& Actor,
                                               FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (!EvidenceCatalog.IsBuilt())
	{
		RebuildCatalog();
	}
	FString Error;
	const NexaCore::FId ExpressionId =
		AccountableState.AddExpression(Words, Actor, Error);
	if (ExpressionId.IsEmpty())
	{
		OutError = Error;
		return false;
	}
	AccountableState.AddTranscript(NexaCore::ESpeaker::Human, Words,
	                               ExpressionId);

	const NexaCore::FExpressionRecord* Record = nullptr;
	for (const NexaCore::FExpressionRecord& Candidate
	     : AccountableState.Expressions())
	{
		if (Candidate.ExpressionId == ExpressionId)
		{
			Record = &Candidate;
		}
	}
	if (Record)
	{
		InterpretAndState(*Record);
	}
	Touch();
	return true;
}

TArray<UNexaOperatingSubsystem::FOfferedChoice>
UNexaOperatingSubsystem::BuildChoicesFor(const NexaCore::FId& TargetId)
{
	// Nothing here is invented: the derived requirement comes from an
	// assessment that says how it was derived, the reachable ends come
	// from the declared adjustable range, and "leave it" is the value the
	// quantity already has. A choice NEXA cannot justify is not offered.
	TArray<FOfferedChoice> Choices;
	const NexaCore::FEvidenceHandle* Handle =
		EvidenceCatalog.Find(TargetId);
	if (!Handle || !Handle->bAdjustable)
	{
		return Choices;
	}
	const TCHAR* Letters[] = { TEXT("A"), TEXT("B"), TEXT("C"),
		TEXT("D") };
	auto AddChoice = [&](const FString& Label, double ValueM,
	                     bool bNoChange)
	{
		if (Choices.Num() >= UE_ARRAY_COUNT(Letters))
		{
			return;
		}
		for (const FOfferedChoice& Existing : Choices)
		{
			if (!bNoChange && !Existing.bNoChange
				&& FMath::IsNearlyEqual(Existing.ValueM, ValueM, 1e-6))
			{
				return;   // the same number twice is not a choice
			}
		}
		FOfferedChoice Choice;
		Choice.Letter = Letters[Choices.Num()];
		Choice.Label = Label;
		Choice.ValueM = ValueM;
		Choice.bNoChange = bNoChange;
		// WHAT IT WOULD COST, from the domain's own what-if. An option
		// that would break something currently satisfied says so BEFORE
		// the human picks it - offering a choice without its consequence
		// is how a system leads someone into a hold it could foresee.
		if (!bNoChange)
		{
			TArray<NexaCore::FAssessment> WhatIf;
			FString WhyNot;
			if (AssessmentProvider.AssessWith(TargetId, ValueM, WhatIf,
			                                  WhyNot))
			{
				TArray<NexaCore::FAssessment> Now =
					AssessmentProvider.Assess();
				for (const NexaCore::FAssessment& After : WhatIf)
				{
					for (const NexaCore::FAssessment& Before : Now)
					{
						if (Before.AssessmentId != After.AssessmentId
							|| !Before.bComputable || !After.bComputable)
						{
							continue;
						}
						if (Before.bSatisfied && !After.bSatisfied)
						{
							Choice.Label += FString::Printf(
								TEXT("  [but then: %s]"), *After.Finding);
						}
						else if (!Before.bSatisfied && After.bSatisfied)
						{
							Choice.Label += FString::Printf(
								TEXT("  [and this fixes: %s]"),
								*After.Question);
						}
					}
				}
			}
		}
		Choices.Add(Choice);
	};

	// the value the domain itself derives, with its derivation named
	for (const NexaCore::FAssessment& Assessment
	     : AssessmentProvider.Assess())
	{
		if (Assessment.bRequiredValueDerived
			&& Assessment.AdjustableTargetId == TargetId
			&& Assessment.RequiredValue >= Handle->AdjustableMin
			&& Assessment.RequiredValue <= Handle->AdjustableMax)
		{
			AddChoice(FString::Printf(
				          TEXT("set the %s to %.3f %s - %s"),
				          *Handle->HumanName, Assessment.RequiredValue,
				          *Assessment.RequiredValueUnit,
				          *Assessment.RequiredValueDerivation),
			          Assessment.RequiredValue, false);
		}
	}
	// the ends of what it can actually reach
	AddChoice(FString::Printf(
		          TEXT("set the %s to %.3f %s - the highest it goes"),
		          *Handle->HumanName, Handle->AdjustableMax,
		          *Handle->Unit), Handle->AdjustableMax, false);
	AddChoice(FString::Printf(
		          TEXT("set the %s to %.3f %s - the lowest it goes"),
		          *Handle->HumanName, Handle->AdjustableMin,
		          *Handle->Unit), Handle->AdjustableMin, false);
	// and always the option to do nothing
	AddChoice(FString::Printf(TEXT("leave the %s at %.3f %s"),
	                          *Handle->HumanName, Handle->Value,
	                          *Handle->Unit), Handle->Value, true);
	return Choices;
}

void UNexaOperatingSubsystem::OfferChoices(
	const NexaCore::FId& TargetId,
	const TArray<FOfferedChoice>& Choices, const FString& ExpressionId)
{
	PendingChoices = Choices;
	PendingChoiceTarget = TargetId;
	if (PendingChoices.Num() == 0)
	{
		return;
	}
	Say(TEXT("Here is what I can actually do. Pick one by typing its "
	         "letter:"), ExpressionId);
	for (const FOfferedChoice& Choice : PendingChoices)
	{
		Say(FString::Printf(TEXT("   %s)  %s"), *Choice.Letter,
		                    *Choice.Label), ExpressionId);
	}
	Say(TEXT("Type the letter, or give me a different number instead."),
	    ExpressionId);
	CurrentStage = ENexaConversationStage::AwaitingAnswer;
	PendingUnderstandingId.Reset();
	SetOperationState(ENexaOperationState::WaitingForClarification);
}

bool UNexaOperatingSubsystem::ResolveChoicePick(
	const FString& Words, FOfferedChoice& OutChoice) const
{
	if (PendingChoices.Num() == 0)
	{
		return false;
	}
	// CHECKPOINT R1, edge case 6: a BARE LETTER counts as a pick only
	// when it is the WHOLE utterance. "a" is an ordinary English word -
	// reading "a bit higher" as "option A" would be exactly the kind of
	// convenient guess this system exists to refuse. Longer forms
	// ("option b", "the second one") are unambiguous and may appear
	// inside a sentence.
	const FString Trimmed =
		NexaCore::NormaliseForWordMatch(Words.ToLower()).TrimStartAndEnd();
	const FString Padded = FString(TEXT(" ")) + Trimmed + TEXT(" ");
	const TCHAR* Ordinals[] = { TEXT("first"), TEXT("second"),
		TEXT("third"), TEXT("fourth") };
	for (int32 Index = 0; Index < PendingChoices.Num(); ++Index)
	{
		const FOfferedChoice& Choice = PendingChoices[Index];
		const FString Letter = Choice.Letter.ToLower();
		const bool bWholeUtteranceIsTheLetter = Trimmed == Letter;
		const bool bNamedTheOption = NexaCore::ContainsWholeTerm(
			Padded, FString::Printf(TEXT("option %s"), *Letter));
		const bool bNamedTheOrdinal =
			Index < UE_ARRAY_COUNT(Ordinals)
			&& NexaCore::ContainsWholeTerm(Padded, Ordinals[Index]);
		if (bWholeUtteranceIsTheLetter || bNamedTheOption
			|| bNamedTheOrdinal)
		{
			OutChoice = Choice;
			return true;
		}
	}
	return false;
}

void UNexaOperatingSubsystem::InterpretAndState(
	const NexaCore::FExpressionRecord& Expression)
{
	// A PICK of an offered option is answered before anything else: NEXA
	// asked a closed question, so the letter means exactly one thing and
	// guessing at it through the general matcher would be worse than
	// reading it here. The pick is still a recorded expression, and what
	// it starts is the ordinary loop - no stage is skipped.
	FOfferedChoice Picked;
	bool bPickedAnOption = false;
	if (PendingChoices.Num() > 0)
	{
		bPickedAnOption =
			ResolveChoicePick(Expression.VerbatimWords, Picked);
		const NexaCore::FId Target = PendingChoiceTarget;

		// OWNER LIVE FAILURE 2026-09-05: NEXA asked which of three
		// things the human meant; they replied "i have circle with blue
		// what is this specific name ?" - plainly still about the
		// circled thing - and because it was not a letter the offer was
		// silently dropped, leaving "this" with no referent at all.
		//
		// An offer NEXA made does not vanish because the human answered
		// it in words instead of letters. If the reply asks about
		// "this / that / it" while the offer stands, the offer STANDS:
		// NEXA says it still cannot answer "this" yet, and re-states the
		// list. Nothing is dispatched, and the human has lost nothing.
		if (!bPickedAnOption)
		{
			const FString Padded =
				FString(TEXT(" "))
				+ NexaCore::NormaliseForWordMatch(
					Expression.VerbatimWords.ToLower())
				+ TEXT(" ");
			const TCHAR* Demonstratives[] = {
				TEXT("this"), TEXT("that"), TEXT("it"), TEXT("these"),
				TEXT("those"), TEXT("the one"), TEXT("circled"),
				TEXT("circle"), TEXT("drew"), TEXT("drawn") };
			bool bStillAboutTheStroke = false;
			for (const TCHAR* Word : Demonstratives)
			{
				if (NexaCore::ContainsWholeTerm(Padded, Word))
				{
					bStillAboutTheStroke = true;
					break;
				}
			}
			if (bStillAboutTheStroke)
			{
				const TArray<FOfferedChoice> Standing = PendingChoices;
				Say(TEXT("I still cannot tell you what \"this\" is: your "
				         "stroke covered more than one thing and I have "
				         "not been told which. Nothing is lost - the "
				         "same choices are still open."),
				    Expression.ExpressionId);
				OfferChoices(Target, Standing, Expression.ExpressionId);
				Touch();
				return;
			}
		}
		// otherwise the offer is consumed: a pick answers it, and a
		// fresh instruction replaces it
		PendingChoices.Reset();
		PendingChoiceTarget.Reset();
		// CHECKPOINT R2: picking a SUBJECT answers "which thing did you
		// mean?". It sets the reference and stops there - no purpose, no
		// authority, no task. A circle is a reference, and so is the
		// answer to a question about a circle.
		if (bPickedAnOption && !Picked.SubjectId.IsEmpty())
		{
			SetPointedSubject(Picked.SubjectId,
			                  TEXT("you picked it from the things my "
			                       "stroke covered"));
			Say(FString::Printf(
				    TEXT("Option %s: %s. \"This\" now means that, and "
				         "nothing has been changed."),
				    *Picked.Letter, *Picked.Label),
			    Expression.ExpressionId);
			CurrentStage = ENexaConversationStage::AwaitingExpression;
			PendingUnderstandingId.Reset();
			SetOperationState(ENexaOperationState::Ready);
			Touch();
			return;
		}
		if (bPickedAnOption && Picked.bNoChange)
		{
			// "leave it alone" needs no loop, no authority and no task
			Say(FString::Printf(
				    TEXT("Leaving it as it is: %s. Nothing was changed."),
				    *Picked.Label), Expression.ExpressionId);
			CurrentStage = ENexaConversationStage::AwaitingExpression;
			PendingUnderstandingId.Reset();
			SetOperationState(ENexaOperationState::Ready);
			Touch();
			return;
		}
		if (bPickedAnOption)
		{
			PickedChoiceTarget = Target;
		}
	}

	// everything the human said before this, in order
	TArray<FString> EarlierWords;
	for (const NexaCore::FExpressionRecord& Prior
	     : AccountableState.Expressions())
	{
		if (Prior.ExpressionId == Expression.ExpressionId)
		{
			break;
		}
		EarlierWords.Add(Prior.VerbatimWords);
	}
	NexaCore::FInterpretationRequest Request;
	Request.Expression = Expression;
	Request.EarlierWords = EarlierWords;
	if (const NexaCore::FPurposeRecord* Purpose =
		    AccountableState.CurrentPurpose())
	{
		Request.CurrentPurpose = Purpose->OutcomeStatement;
		Request.StandingConstraints = Purpose->Constraints;
	}
	// what can be seen, and what is being pointed at right now
	Request.Subjects = &SubjectsCatalog;
	Request.PointedSubjectId = PointedSubject;
	NexaCore::FInterpretation Interpretation =
		Interpreter->Interpret(Request, EvidenceCatalog);
	if (bPickedAnOption)
	{
		// A pick is a CLOSED answer: NEXA offered exactly these values, so
		// the reading is the offer itself, not a fresh guess at the word
		// "b". Everything downstream then runs unchanged - understanding,
		// the human's judgement, authority, verification - because this is
		// the same shape as a value the human typed out in full.
		const NexaCore::FEvidenceHandle* Handle =
			EvidenceCatalog.Find(PickedChoiceTarget);
		Interpretation.Primary = NexaCore::EIntentClass::DirectedChange;
		Interpretation.DirectedTargetId = PickedChoiceTarget;
		Interpretation.DirectedTargetName =
			Handle ? Handle->HumanName : PickedChoiceTarget;
		Interpretation.bDirectedValueSet = true;
		Interpretation.DirectedValueM = Picked.ValueM;
		Interpretation.bDirectedDelta = false;
		Interpretation.bVagueAmount = false;
		Interpretation.NotAdjustableReason.Reset();
		Interpretation.UnmappedPhrases.Reset();
		Interpretation.OpenQuestions.Reset();
		// CHECKPOINT R1. The pick must replace the WHOLE reading, not
		// part of it. The bare letter "a" maps to nothing and classifies
		// as nothing, so the interpreter had already marked the reading
		// REFUSED with "could neither map any word to the domain" - and
		// the earlier override left that in place, so NEXA announced the
		// option and called it unreadable in the same breath. The owner
		// found that in one screenshot; the 88-test suite did not,
		// because it asserted only what was present, never what must be
		// absent.
		//
		// A pick is the most certain reading NEXA can have: it is an
		// answer to a closed question NEXA itself asked, so there is no
		// word-matching involved and no ambiguity left to report.
		Interpretation.Standing =
			NexaCore::EInterpretationStanding::Confident;
		Interpretation.RefusalReason.Reset();
		Interpretation.Ambiguities.Reset();
		// The assumptions are rebuilt, not cleared: claiming the letter
		// was word-matched is false, but a protect clause the human
		// stated earlier IS still in force and must still be said aloud.
		// Dropping it while tidying the reading would be the worse bug.
		TArray<FString> Kept;
		Kept.Add(FString::Printf(
			TEXT("you picked option %s from the list I offered, so I did "
			     "not interpret your words - I read the letter of an "
			     "option I had already stated"), *Picked.Letter));
		for (const FString& Assumption : Interpretation.Assumptions)
		{
			if (Assumption.StartsWith(TEXT("still in force from earlier")))
			{
				Kept.AddUnique(Assumption);
			}
		}
		Interpretation.Assumptions = Kept;
		Interpretation.RestatedOutcome = FString::Printf(
			TEXT("You picked option %s: %s. So you want the %s set to "
			     "%.3f m."),
			*Picked.Letter, *Picked.Label,
			*Interpretation.DirectedTargetName, Picked.ValueM);
		PickedChoiceNote = FString::Printf(
			TEXT("you picked option %s: %s"), *Picked.Letter,
			*Picked.Label);
	}
	NexaCore::FUnderstandingRecord Record =
		NexaCore::MakeUnderstandingRecord(Expression, Interpretation);

	FString Error;
	const NexaCore::FId UnderstandingId =
		AccountableState.AddUnderstanding(Record, Error);
	if (UnderstandingId.IsEmpty())
	{
		Say(FString::Printf(
			    TEXT("I could not form an understanding of that: %s"),
			    *Error), NexaCore::FId());
		return;
	}
	PendingUnderstandingId = UnderstandingId;

	Say(FString::Printf(TEXT("What I think you want: %s"),
	                    *Record.RestatedOutcome), UnderstandingId);
	if (Interpretation.Standing
		== NexaCore::EInterpretationStanding::Refused)
	{
		Say(FString::Printf(TEXT("I am not going to pretend I read that: "
		                         "%s."), *Interpretation.RefusalReason),
		    UnderstandingId);
	}
	for (const FString& Ambiguity : Interpretation.Ambiguities)
	{
		Say(FString::Printf(TEXT("This could be read more than one way: "
		                         "%s."), *Ambiguity), UnderstandingId);
	}

	for (const FString& Assumption : Record.Assumptions)
	{
		Say(FString::Printf(TEXT("I am assuming: %s"), *Assumption),
		    UnderstandingId);
	}

	// R3: language and the spatial reference disagree. Both are evidence
	// about what the human may mean; neither may silently erase the other.
	// Offer the two subjects and stop. A pick updates only the reference.
	if (Interpretation.Primary == NexaCore::EIntentClass::ExplainSubject
		&& Interpretation.bSubjectReferenceConflict)
	{
		TArray<FOfferedChoice> Choices;
		FOfferedChoice Spatial;
		Spatial.Letter = TEXT("A");
		Spatial.SubjectId = Interpretation.SpatialSubjectId;
		Spatial.Label = Interpretation.SpatialSubjectName
			+ TEXT(" - indicated by what you circled");
		Choices.Add(Spatial);

		FOfferedChoice Named;
		Named.Letter = TEXT("B");
		Named.SubjectId = Interpretation.ReferencedSubjects.Num() > 0
			? Interpretation.ReferencedSubjects[0]->SubjectId
			: NexaCore::FId();
		Named.Label = Interpretation.SubjectName
			+ TEXT(" - tentatively suggested by your words");
		Choices.Add(Named);

		Say(TEXT("I need you to resolve that conflict; no explanation or "
		         "change has been made."), UnderstandingId);
		OfferChoices(NexaCore::FId(), Choices, Expression.ExpressionId);
		Touch();
		return;
	}

	// CHECKPOINT E: read-only questions are ANSWERED here and now. No
	// purpose is formed, no authority asked, no executor dispatched - and
	// the conversation returns to listening, so a question never leaves
	// the human staring at a judgement prompt they did not ask for.
	if (Interpretation.Primary == NexaCore::EIntentClass::Question
		|| Interpretation.Primary == NexaCore::EIntentClass::Inventory)
	{
		AnswerFromEvidence(Expression, Interpretation);
		return;
	}
	if (Interpretation.Primary
		== NexaCore::EIntentClass::ExplainSubject)
	{
		ExplainSubject(Expression, Interpretation);
		return;
	}
	if (Interpretation.Primary
		== NexaCore::EIntentClass::UnsupportedChange)
	{
		HoldUnsupported(Expression, Interpretation);
		return;
	}

	// ---- CAPABILITY F.2: a directed change, undo or redo --------------
	bPendingDirected = false;
	bUndoRunActive = false;
	bRedoRunActive = false;
	if (Interpretation.Primary == NexaCore::EIntentClass::DirectedChange)
	{
		if (!Interpretation.NotAdjustableReason.IsEmpty())
		{
			// Honest refusal: the thing cannot be adjusted, and here is
			// why. A refusal that stops there leaves the human stuck, so
			// it also names what IS adjustable - read from the catalogue,
			// never hardcoded (owner live failure 2026-09-03: the refusal
			// said only what NEXA could not do).
			// R5, and the owner's live failure of 2026-09-05: asking to
			// "increase the width of seat by 1.0mm" was answered as
			// "seat height is not an adjustable quantity" and then
			// offered the FOOTRING instead. Two things wrong with that.
			//
			// The dimension the human named is not optional detail: a
			// refusal about seat height is not a refusal about seat
			// width. And offering the footring - the one quantity that
			// happens to have an executor - is the "nearest convenient
			// target" substitution this whole roadmap exists to stop.
			// Naming what is missing is help; steering the request onto
			// the only thing NEXA can act on is not.
			if (!Interpretation.RequestedDimensionWord.IsEmpty())
			{
				const NexaCore::FCapabilityRegistry Capabilities =
					NexaEvidence::BuildStoolCapabilityRegistry();
				const TArray<NexaCore::FCapabilityDescription> Geometry =
					Capabilities.Find(TEXT("set-size"), TEXT("seat"));
				const FString Reason = Geometry.Num() == 1
					   && !Geometry[0].bAvailable
					? Geometry[0].AvailabilityReason
					: FString(TEXT("HOLD [CAPABILITY_UNAVAILABLE]"));
				Say(FString::Printf(
					    TEXT("You asked about the %s. I hold no %s I can "
					         "change, and I have no verified way to change "
					         "this article's geometry at all."),
					    *Interpretation.RequestedDimensionWord,
					    *Interpretation.RequestedDimensionWord),
				    Expression.ExpressionId);
				Say(FString::Printf(
					    TEXT("%s. I have NOT turned this into a footring "
					         "request or any other action I happen to be "
					         "able to do. Ask me what I can change if you "
					         "want that list."), *Reason),
				    Expression.ExpressionId);
				NexaCore::FAnswerRecord Held;
				Held.ExpressionId = Expression.ExpressionId;
				Held.Statement = FString::Printf(
					TEXT("%s: changing the %s of %s"), *Reason,
					*Interpretation.RequestedDimensionWord,
					*Interpretation.DirectedTargetName);
				Held.NotAnswered = { FString::Printf(
					TEXT("no verified capability to change the %s"),
					*Interpretation.RequestedDimensionWord) };
				Held.WeakestStanding = TEXT("ABSENT");
				FString HeldError;
				AccountableState.AddAnswer(Held, HeldError);
				CurrentStage =
					ENexaConversationStage::AwaitingExpression;
				PendingUnderstandingId.Reset();
				SetOperationState(ENexaOperationState::Held);
				Touch();
				return;
			}
			FString Alternatives;
			for (const NexaCore::FEvidenceHandle& Handle
			     : EvidenceCatalog.Handles())
			{
				if (Handle.bAdjustable
					&& Handle.EvidenceId
					       != Interpretation.DirectedTargetId)
				{
					Alternatives += Alternatives.IsEmpty()
						? FString::Printf(TEXT(" What I CAN change here: "
						                       "%s (now %.3f %s, between "
						                       "%.3f and %.3f)"),
						                  *Handle.HumanName, Handle.Value,
						                  *Handle.Unit,
						                  Handle.AdjustableMin,
						                  Handle.AdjustableMax)
						: FString::Printf(TEXT("; %s"), *Handle.HumanName);
				}
			}
			if (!Alternatives.IsEmpty())
			{
				Alternatives += TEXT(".");
			}
			Say(FString::Printf(
				    TEXT("I cannot do that: %s. I will not pretend "
				         "otherwise.%s"),
				    *Interpretation.NotAdjustableReason, *Alternatives),
			    Expression.ExpressionId);
			CurrentStage = ENexaConversationStage::AwaitingExpression;
			PendingUnderstandingId.Reset();
			SetOperationState(ENexaOperationState::Held);
			Touch();
			return;
		}
		if (Interpretation.bVagueAmount)
		{
			// never guess an amount: offer the derived value instead
			FString Offer;
			for (const NexaCore::FAssessment& Assessment
			     : AssessmentProvider.Assess())
			{
				if (Assessment.bRequiredValueDerived
					&& Assessment.AdjustableTargetId
					       == Interpretation.DirectedTargetId)
				{
					Offer = FString::Printf(
						TEXT(" If it helps: the derived requirement is "
						     "%.3f %s (%s)."),
						Assessment.RequiredValue,
						*Assessment.RequiredValueUnit,
						*Assessment.RequiredValueDerivation);
				}
			}
			Say(FString::Printf(
				    TEXT("By how much, exactly? I will not guess an "
				         "amount.%s"), *Offer), Expression.ExpressionId);
			OfferChoices(Interpretation.DirectedTargetId,
			             BuildChoicesFor(Interpretation.DirectedTargetId),
			             Expression.ExpressionId);
			Touch();
			return;
		}
		// a DELTA resolves against the current EFFECTIVE value, which the
		// catalogue holds (it is built from the effective context)
		double AbsoluteM = Interpretation.DirectedValueM;
		if (Interpretation.bDirectedDelta)
		{
			const NexaCore::FEvidenceHandle* Handle =
				EvidenceCatalog.Find(Interpretation.DirectedTargetId);
			if (!Handle)
			{
				Say(TEXT("I cannot resolve that step: the quantity is not "
				         "in my catalogue right now."),
				    Expression.ExpressionId);
				Touch();
				return;
			}
			AbsoluteM = Handle->Value + Interpretation.DirectedDeltaM;
			const bool bReachable = !Handle->bAdjustable
				|| (AbsoluteM >= Handle->AdjustableMin
					&& AbsoluteM <= Handle->AdjustableMax);
			if (bReachable)
			{
				// only worth saying when it CAN be done; the refusal
				// below states the arithmetic itself otherwise
				Say(FString::Printf(
					    TEXT("That step lands at %.3f %s (currently "
					         "%.3f %s)."),
					    AbsoluteM, *Handle->Unit, Handle->Value,
					    *Handle->Unit), Expression.ExpressionId);
			}
		}
		// OUT OF REACH, said before anything else happens. The reasoner
		// would refuse this too (rule D8), but making the human sit
		// through a whole loop to be told the number was never possible
		// is not respect for their time - and the old reply buried it in
		// prose (owner live failure 2026-09-04: "increase footring by 1m"
		// landed at 1.200 m against a 0.450 m limit and NEXA asked a
		// vague question instead). Say the arithmetic, name the limit,
		// offer what IS reachable.
		if (const NexaCore::FEvidenceHandle* Limits =
			    EvidenceCatalog.Find(Interpretation.DirectedTargetId))
		{
			if (Limits->bAdjustable
				&& (AbsoluteM < Limits->AdjustableMin
					|| AbsoluteM > Limits->AdjustableMax))
			{
				Say(FString::Printf(
					    TEXT("That would put the %s at %.3f %s. It only "
					         "goes between %.3f and %.3f %s, so I cannot "
					         "do that - and I will not quietly do "
					         "something smaller instead."),
					    *Limits->HumanName, AbsoluteM, *Limits->Unit,
					    Limits->AdjustableMin, Limits->AdjustableMax,
					    *Limits->Unit), Expression.ExpressionId);
				OfferChoices(
					Interpretation.DirectedTargetId,
					BuildChoicesFor(Interpretation.DirectedTargetId),
					Expression.ExpressionId);
				Touch();
				return;
			}
		}
		bPendingDirected = true;
		PendingDirectedTarget = Interpretation.DirectedTargetId;
		PendingDirectedValueM = AbsoluteM;
		PendingDirectedNote = PickedChoiceNote;
		PickedChoiceNote.Reset();
		// falls through: the understanding is stated below and the human
		// judges it - a directed change bypasses no stage
	}
	else if (Interpretation.Primary == NexaCore::EIntentClass::UndoChange
		|| Interpretation.Primary == NexaCore::EIntentClass::RedoChange)
	{
		const bool bRedo =
			Interpretation.Primary == NexaCore::EIntentClass::RedoChange;
		const TArray<double>& Versions = Engine.AcceptedVersions();
		double RestoreM = 0.0;
		FString Detail;
		bool bPossible = false;
		if (bRedo)
		{
			if (bRedoAvailable)
			{
				RestoreM = RedoValueM;
				Detail = FString::Printf(
					TEXT("redo: restoring the undone value %.3f m"),
					RestoreM);
				bPossible = true;
			}
		}
		else if (Versions.Num() >= 2)
		{
			RestoreM = Versions[Versions.Num() - 2];
			Detail = FString::Printf(
				TEXT("undo: restoring the value of v%d, %.3f m"),
				Versions.Num() - 1, RestoreM);
			bPossible = true;
		}
		else if (Versions.Num() == 1)
		{
			// undoing the first accepted proposal returns to the DECLARED
			// record's value
			if (const UGameInstance* Instance = GetGameInstance())
			{
				if (UNexaOccupantSubsystem* Occupant =
					    Instance->GetSubsystem<UNexaOccupantSubsystem>())
				{
					RestoreM = Occupant->GetContext().FootringHeightM;
					Detail = FString::Printf(
						TEXT("undo: restoring the declared value %.3f m"),
						RestoreM);
					bPossible = true;
				}
			}
		}
		if (!bPossible)
		{
			Say(bRedo
				    ? TEXT("There is nothing to redo - either nothing was "
				           "undone, or your last change replaced the "
				           "undone one.")
				    : TEXT("There is nothing to undo - no change has been "
				           "accepted this session."),
			    Expression.ExpressionId);
			CurrentStage = ENexaConversationStage::AwaitingExpression;
			PendingUnderstandingId.Reset();
			SetOperationState(ENexaOperationState::Completed);
			Touch();
			return;
		}
		bPendingDirected = true;
		PendingDirectedTarget = TEXT("EV-FOOTRING-HEIGHT");
		PendingDirectedValueM = RestoreM;
		PendingDirectedNote = Detail;
		bUndoRunActive = !bRedo;
		bRedoRunActive = bRedo;
		Say(FString::Printf(TEXT("To be precise: %s. Nothing is deleted - "
		                         "every version stays on the record."),
		                    *Detail), Expression.ExpressionId);
		// falls through to the stated understanding and your judgement
	}

	if (Record.OpenQuestions.Num() > 0)
	{
		// Only questions whose answer would change the outcome reach here;
		// the interpreter does not manufacture questions to look thorough.
		for (const FString& Question : Record.OpenQuestions)
		{
			Say(FString::Printf(TEXT("I need to ask: %s"), *Question),
			    UnderstandingId);
		}
		CurrentStage = ENexaConversationStage::AwaitingAnswer;
		Say(TEXT("Answer any of those, or tell me my understanding is wrong "
		         "and how."), UnderstandingId);
	}
	else
	{
		CurrentStage = ENexaConversationStage::AwaitingJudgement;
		Say(TEXT("Is that right? ACCEPT if it is, CORRECT it if not, or say "
		         "you cannot tell yet."), UnderstandingId);
	}
}

bool UNexaOperatingSubsystem::AcceptUnderstanding(const FString& Actor,
                                                  FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (PendingUnderstandingId.IsEmpty())
	{
		OutError = TEXT("there is no stated understanding to accept");
		return false;
	}
	FString Error;
	const NexaCore::FId JudgedId = AccountableState.JudgeUnderstanding(
		PendingUnderstandingId, NexaCore::EUnderstandingJudgement::Accepted,
		FString(), Error);
	if (JudgedId.IsEmpty())
	{
		OutError = Error;
		return false;
	}
	AccountableState.AddTranscript(NexaCore::ESpeaker::Human,
	                               FString::Printf(TEXT("ACCEPT [%s]"),
	                                               *Actor), JudgedId);
	const NexaCore::FUnderstandingRecord* Accepted =
		AccountableState.FindUnderstanding(JudgedId);
	if (Accepted)
	{
		FormPurposeFromAccepted(*Accepted);
	}
	PendingUnderstandingId.Reset();
	Touch();
	return true;
}

bool UNexaOperatingSubsystem::CorrectUnderstanding(const FString& Correction,
                                                    const FString& Actor,
                                                    FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (PendingUnderstandingId.IsEmpty())
	{
		OutError = TEXT("there is no stated understanding to correct");
		return false;
	}
	FString Error;
	const NexaCore::FId JudgedId = AccountableState.JudgeUnderstanding(
		PendingUnderstandingId, NexaCore::EUnderstandingJudgement::Corrected,
		Correction, Error);
	if (JudgedId.IsEmpty())
	{
		OutError = Error;
		return false;
	}
	AccountableState.AddTranscript(NexaCore::ESpeaker::Human, Correction,
	                               JudgedId);
	PendingUnderstandingId.Reset();

	Say(TEXT("Understood - I had it wrong. I am keeping what you originally "
	         "said and what I wrongly thought, and reading it again with your "
	         "correction."), JudgedId);

	// The correction is itself an expression: it is preserved verbatim and
	// re-interpreted, which is how the purpose actually moves.
	FString SubmitError;
	if (!SubmitExpression(Correction, Actor, SubmitError))
	{
		OutError = SubmitError;
		return false;
	}
	Touch();
	return true;
}

bool UNexaOperatingSubsystem::MarkUnresolved(const FString& Actor,
                                             FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (PendingUnderstandingId.IsEmpty())
	{
		OutError = TEXT("there is no stated understanding to mark");
		return false;
	}
	FString Error;
	const NexaCore::FId JudgedId = AccountableState.JudgeUnderstanding(
		PendingUnderstandingId,
		NexaCore::EUnderstandingJudgement::Unresolved, FString(), Error);
	if (JudgedId.IsEmpty())
	{
		OutError = Error;
		return false;
	}
	AccountableState.AddTranscript(NexaCore::ESpeaker::Human,
	                               FString::Printf(TEXT("UNRESOLVED [%s]"),
	                                               *Actor), JudgedId);
	PendingUnderstandingId.Reset();
	CurrentStage = ENexaConversationStage::PurposeUnresolved;
	// UNRESOLVED is a real outcome, not a failure to be worked around. It
	// maps to a HOLD condition in the frozen contract, and nothing may be
	// proposed while it stands.
	Say(FString::Printf(
		    TEXT("Recorded as unresolved. I will not propose anything while "
		         "what you want is unsettled - that is the HOLD condition "
		         "'%s'."),
		    NexaCore::HoldConditionName(
			    NexaCore::EHoldCondition::PurposeUnresolved)),
	    JudgedId);
	Touch();
	return true;
}

bool UNexaOperatingSubsystem::AnswerQuestion(const FString& Answer,
                                              const FString& Actor,
                                              FString& OutError)
{
	if (!ActorAllowed(Actor, OutError))
	{
		return false;
	}
	if (CurrentStage != ENexaConversationStage::AwaitingAnswer
		&& CurrentStage != ENexaConversationStage::AwaitingJudgement)
	{
		OutError = TEXT("I have not asked you anything");
		return false;
	}
	// An answer is a new expression: preserved verbatim, re-interpreted, and
	// the earlier understanding is left on the record exactly as stated.
	if (!PendingUnderstandingId.IsEmpty())
	{
		FString Error;
		AccountableState.JudgeUnderstanding(
			PendingUnderstandingId,
			NexaCore::EUnderstandingJudgement::Corrected, Answer, Error);
		PendingUnderstandingId.Reset();
	}
	return SubmitExpression(Answer, Actor, OutError);
}

void UNexaOperatingSubsystem::AnswerFromEvidence(
	const NexaCore::FExpressionRecord& Expression,
	const NexaCore::FInterpretation& Interpretation)
{
	if (!EvidenceCatalog.IsBuilt())
	{
		RebuildCatalog();
	}
	NexaCore::FComposedAnswer Answer =
		Interpretation.Primary == NexaCore::EIntentClass::Inventory
			? NexaCore::ComposeInventory(EvidenceCatalog)
			: NexaCore::ComposeAnswer(EvidenceCatalog,
			                          Interpretation.ReferencedEvidence,
			                          Interpretation.bAsksDimension);
	if (Interpretation.Primary == NexaCore::EIntentClass::Inventory)
	{
		// "what do you know" is about the THINGS as well as the numbers
		const NexaCore::FComposedAnswer Visible =
			NexaCore::ComposeSubjectInventory(SubjectsCatalog);
		Answer.Lines.Add(TEXT("And these are the things you can see and ask "
		                      "me about:"));
		Answer.Lines.Append(Visible.Lines);
	}

	// the answer is a RECORD first: a claim without a record is forbidden
	NexaCore::FAnswerRecord Record;
	Record.ExpressionId = Expression.ExpressionId;
	Record.Statement = FString::Join(Answer.Lines, TEXT("\n"));
	Record.FromEvidenceIds = Answer.FromEvidenceIds;
	Record.NotAnswered = Answer.NotAnswered;
	Record.WeakestStanding = Answer.WeakestStanding;
	FString Error;
	const NexaCore::FId AnswerId =
		AccountableState.AddAnswer(Record, Error);
	if (AnswerId.IsEmpty())
	{
		Say(FString::Printf(TEXT("I could not record an answer, so I will "
		                         "not give one: %s"), *Error),
		    Expression.ExpressionId);
		SetOperationState(ENexaOperationState::Failed);
		Touch();
		return;
	}
	for (const FString& Line : Answer.Lines)
	{
		Say(Line, AnswerId);
	}
	if (!Answer.WeakestStanding.IsEmpty())
	{
		Say(FString::Printf(
			    TEXT("That answer is only as solid as its weakest source: "
			         "%s. I did not calculate or invent any of it."),
			    *Answer.WeakestStanding), AnswerId);
	}
	// a question does not put a purpose in force; the conversation goes
	// back to listening (or waits, if the answer asked something back)
	CurrentStage = ENexaConversationStage::AwaitingExpression;
	PendingUnderstandingId.Reset();
	SetOperationState(Answer.bAsksBack
		? ENexaOperationState::WaitingForClarification
		: ENexaOperationState::Completed);
	Touch();
}

void UNexaOperatingSubsystem::ExplainSubject(
	const NexaCore::FExpressionRecord& Expression,
	const NexaCore::FInterpretation& Interpretation)
{
	if (!EvidenceCatalog.IsBuilt())
	{
		RebuildCatalog();
	}
	const NexaCore::FSubjectHandle* Subject =
		SubjectsCatalog.FindSubject(Interpretation.SubjectId);
	const NexaCore::FComposedAnswer Answer =
		NexaCore::ComposeSubjectExplanation(SubjectsCatalog,
		                                    EvidenceCatalog, Subject);

	NexaCore::FAnswerRecord Record;
	Record.ExpressionId = Expression.ExpressionId;
	Record.Statement = FString::Join(Answer.Lines, TEXT("\n"));
	Record.FromEvidenceIds = Answer.FromEvidenceIds;
	Record.NotAnswered = Answer.NotAnswered;
	Record.WeakestStanding = Answer.WeakestStanding.IsEmpty()
		? FString(TEXT("IDENTITY_ONLY")) : Answer.WeakestStanding;
	if (Subject)
	{
		// the thing explained is part of the record, so a replay shows
		// exactly what "this" meant at the time
		Record.NotAnswered.Insert(
			FString::Printf(TEXT("(explained subject: %s)"),
			                *Subject->SubjectId), 0);
	}
	FString Error;
	const NexaCore::FId AnswerId =
		AccountableState.AddAnswer(Record, Error);
	if (AnswerId.IsEmpty())
	{
		Say(FString::Printf(TEXT("I could not record an explanation, so I "
		                         "will not give one: %s"), *Error),
		    Expression.ExpressionId);
		SetOperationState(ENexaOperationState::Failed);
		Touch();
		return;
	}
	for (const FString& Line : Answer.Lines)
	{
		Say(Line, AnswerId);
	}
	CurrentStage = ENexaConversationStage::AwaitingExpression;
	PendingUnderstandingId.Reset();
	SetOperationState(Answer.bAsksBack
		? ENexaOperationState::WaitingForClarification
		: ENexaOperationState::Completed);
	Touch();
}

void UNexaOperatingSubsystem::HoldUnsupported(
	const NexaCore::FExpressionRecord& Expression,
	const NexaCore::FInterpretation& Interpretation)
{
	const NexaCore::FCapabilityRegistry Capabilities =
		NexaEvidence::BuildStoolCapabilityRegistry();
	FString CapabilityReason = TEXT("HOLD [CAPABILITY_UNAVAILABLE]");
	const FString Requested = Interpretation.UnsupportedCapability.ToLower();
	TArray<NexaCore::FCapabilityDescription> Matching;
	if (Requested.Contains(TEXT("colour"))
		|| Requested.Contains(TEXT("color")))
	{
		Matching = Capabilities.Find(TEXT("change-colour"), TEXT("subject"));
	}
	else if (Requested.Contains(TEXT("size")))
	{
		Matching = Capabilities.Find(TEXT("set-size"), TEXT("seat"));
	}
	if (Matching.Num() == 1 && !Matching[0].bAvailable)
	{
		CapabilityReason = Matching[0].AvailabilityReason;
	}

	// The contract's exact sentence. NEXA understood the outcome and the
	// target; what it lacks is a VERIFIED way to do it, and saying that is
	// the honest answer - not a pretend success, not a shrug.
	Say(TEXT("I understood the requested outcome and target, but this "
	         "application has no verified action capability for it yet. I "
	         "am holding rather than pretending it was done."),
	    Expression.ExpressionId);
	Say(FString::Printf(
		    TEXT("%s. Requested capability: %s. I have not converted this "
		         "into a footring request or any other available action."),
		    *CapabilityReason, *Interpretation.UnsupportedCapability),
	    Expression.ExpressionId);
	// recorded as an answer whose NotAnswered names the missing capability,
	// so the gap is on the record rather than only in the conversation
	NexaCore::FAnswerRecord Record;
	Record.ExpressionId = Expression.ExpressionId;
	Record.Statement = FString::Printf(
		TEXT("%s: %s"), *CapabilityReason,
		*Interpretation.UnsupportedCapability);
	Record.NotAnswered = { FString::Printf(
		TEXT("no verified capability for %s"),
		*Interpretation.UnsupportedCapability) };
	Record.WeakestStanding = TEXT("ABSENT");
	FString Error;
	AccountableState.AddAnswer(Record, Error);

	CurrentStage = ENexaConversationStage::AwaitingExpression;
	PendingUnderstandingId.Reset();
	SetOperationState(ENexaOperationState::Held);
	Touch();
}

void UNexaOperatingSubsystem::FormPurposeFromAccepted(
	const NexaCore::FUnderstandingRecord& Accepted)
{
	NexaCore::FPurposeRecord Purpose;
	Purpose.UnderstandingId = Accepted.UnderstandingId;
	Purpose.OutcomeStatement = Accepted.RestatedOutcome;
	Purpose.Status = NexaCore::EPurposeStatus::Accepted;

	// A protect clause in the human's words becomes a CONSTRAINT, never part
	// of the goal. Losing that distinction is how a system "succeeds" by
	// breaking something it was told to keep.
	for (const FString& Assumption : Accepted.Assumptions)
	{
		// AddUnique, and never re-adopt an ECHO of a constraint already in
		// force: the interpreter restates standing constraints back as
		// "still in force from earlier: ...", and adopting those as new
		// constraints made the same protection appear four times in one
		// reply (owner live failure 2026-09-03). One statement, one line.
		if (Assumption.Contains(TEXT("protect"))
			&& !Assumption.StartsWith(TEXT("still in force from earlier")))
		{
			Purpose.Constraints.AddUnique(Assumption);
		}
	}
	// EVERY expression in the conversation is re-scanned, not only the one
	// just accepted.
	//
	// A live qualification run exposed why: the opening sentence said
	// "without making stability worse", the human then answered a follow-up
	// question, and the purpose formed from that answer alone - dropping the
	// constraint entirely. A constraint stated once stands until the human
	// withdraws it, and losing one is how a system "succeeds" by breaking
	// something it was told to protect.
	for (const NexaCore::FExpressionRecord& Expression
	     : AccountableState.Expressions())
	{
		FString Clause;
		if (NexaCore::ExtractProtectClause(Expression.VerbatimWords, Clause))
		{
			Purpose.Constraints.AddUnique(FString::Printf(
				TEXT("from your own words [%s]: \"%s\""),
				*Expression.ExpressionId, *Clause));
		}
	}

	// RELEVANCE: connect the purpose to evidence through the human's OWN
	// words - every expression in the conversation plus every constraint -
	// using the same matcher the interpreter uses. What the words did not
	// refer to, the reasoner may not examine; if nothing matches, the
	// reasoner asks instead of guessing.
	for (const NexaCore::FExpressionRecord& Expression
	     : AccountableState.Expressions())
	{
		for (const NexaCore::FEvidenceHandle* Match
		     : EvidenceCatalog.MatchByText(
			       Expression.VerbatimWords.ToLower()))
		{
			Purpose.RelevantEvidenceIds.AddUnique(Match->EvidenceId);
		}
	}
	for (const FString& Constraint : Purpose.Constraints)
	{
		for (const NexaCore::FEvidenceHandle* Match
		     : EvidenceCatalog.MatchByText(Constraint.ToLower()))
		{
			Purpose.RelevantEvidenceIds.AddUnique(Match->EvidenceId);
		}
	}

	// CAPABILITY F.2: a directed purpose carries the human's own value,
	// and its target is by definition relevant evidence
	if (bPendingDirected)
	{
		Purpose.DirectedTargetId = PendingDirectedTarget;
		Purpose.bDirectedValueSet = true;
		Purpose.DirectedValueM = PendingDirectedValueM;
		Purpose.DirectedNote = PendingDirectedNote;
		Purpose.RelevantEvidenceIds.AddUnique(PendingDirectedTarget);
		bPendingDirected = false;
	}

	// Standing goals persist across later instructions - the contract
	// requires that a later request cannot silently drop an earlier one.
	if (const NexaCore::FPurposeRecord* Previous =
		    AccountableState.CurrentPurpose())
	{
		Purpose.StandingGoals = Previous->StandingGoals;
		// AddUnique, not Append: the same clause is re-extracted from the
		// human's words every turn AND carried forward from the previous
		// purpose, so Append doubled the list each turn and NEXA recited
		// one protection four times (owner live failure 2026-09-03).
		// Carrying the constraint forward is required; repeating it is not.
		for (const FString& Constraint : Previous->Constraints)
		{
			Purpose.Constraints.AddUnique(Constraint);
		}
		Purpose.SupersedesPurposeId = Previous->PurposeId;
		// what an earlier purpose was connected to stays connected: a later
		// request must not silently narrow the watched evidence either
		for (const NexaCore::FId& Id : Previous->RelevantEvidenceIds)
		{
			Purpose.RelevantEvidenceIds.AddUnique(Id);
		}
	}
	Purpose.StandingGoals.AddUnique(Purpose.OutcomeStatement);

	FString Error;
	const NexaCore::FId PurposeId =
		AccountableState.AddPurpose(Purpose, Error);
	if (PurposeId.IsEmpty())
	{
		Say(FString::Printf(TEXT("I could not record that as a purpose: %s"),
		                    *Error), NexaCore::FId());
		return;
	}
	ActivePurposeId = PurposeId;
	CurrentStage = ENexaConversationStage::PurposeAccepted;

	Say(FString::Printf(TEXT("Purpose recorded: %s"),
	                    *Purpose.OutcomeStatement), PurposeId);
	for (const FString& Constraint : Purpose.Constraints)
	{
		Say(FString::Printf(TEXT("I am holding you to this constraint: %s"),
		                    *Constraint), PurposeId);
	}
	if (Purpose.RelevantEvidenceIds.Num() > 0)
	{
		FString Connected;
		for (const NexaCore::FId& Id : Purpose.RelevantEvidenceIds)
		{
			if (const NexaCore::FEvidenceHandle* Handle =
				    EvidenceCatalog.Find(Id))
			{
				if (!Connected.IsEmpty())
				{
					Connected += TEXT(", ");
				}
				Connected += Handle->HumanName;
			}
		}
		Say(FString::Printf(TEXT("Your words connect to what I can look "
		                         "up here: %s."), *Connected), PurposeId);
	}
	else
	{
		Say(TEXT("Your words did not connect to anything I can look up - I "
		         "will ask rather than guess."), PurposeId);
	}
	// CP4-CP6: with a purpose in force, reason about it. CHECKPOINT C: the
	// REASONING state is committed now and painted next frame; the reasoner
	// itself runs on the tick after that (see Tick).
	bPendingReasoning = true;
	bReasoningAnnounced = false;
	SetOperationState(ENexaOperationState::Reasoning);
}

void UNexaOperatingSubsystem::SetTypingActive(bool bActive)
{
	bTypingActive = bActive;
	if (!bActive)
	{
		TypingBuffer.Reset();
	}
	Touch();
}

void UNexaOperatingSubsystem::AppendCharacter(TCHAR Character)
{
	if (!bTypingActive || Character < 0x20 || TypingBuffer.Len() >= 600)
	{
		return;
	}
	TypingBuffer.AppendChar(Character);
	Touch();
}

void UNexaOperatingSubsystem::Backspace()
{
	if (bTypingActive && TypingBuffer.Len() > 0)
	{
		TypingBuffer.LeftChopInline(1);
		Touch();
	}
}

void UNexaOperatingSubsystem::ClearBuffer()
{
	TypingBuffer.Reset();
	Touch();
}

bool UNexaOperatingSubsystem::CommitBuffer(const FString& Actor,
                                           FString& OutError)
{
	const FString Text = TypingBuffer.TrimStartAndEnd();
	if (Text.IsEmpty())
	{
		OutError = TEXT("nothing typed");
		return false;
	}
	TypingBuffer.Reset();
	switch (CurrentStage)
	{
	case ENexaConversationStage::AwaitingAnswer:
		return AnswerQuestion(Text, Actor, OutError);
	case ENexaConversationStage::AwaitingJudgement:
		// Typing instead of pressing ACCEPT is a correction: the human is
		// telling NEXA something it did not have.
		return CorrectUnderstanding(Text, Actor, OutError);
	default:
		return SubmitExpression(Text, Actor, OutError);
	}
}
