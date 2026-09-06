#include "Nexa/Core/NexaLoopEngine.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaCore
{

const TCHAR* LoopStageName(ELoopStage Stage)
{
	switch (Stage)
	{
	case ELoopStage::Idle:               return TEXT("IDLE");
	case ELoopStage::Reasoned:           return TEXT("REASONED");
	case ELoopStage::AwaitingAuthority:  return TEXT("AWAITING_AUTHORITY");
	case ELoopStage::InFlight:           return TEXT("IN_FLIGHT");
	case ELoopStage::Verifying:          return TEXT("VERIFYING");
	case ELoopStage::AwaitingAcceptance: return TEXT("AWAITING_ACCEPTANCE");
	case ELoopStage::AwaitingCorrection: return TEXT("AWAITING_CORRECTION");
	case ELoopStage::Concluded:          return TEXT("CONCLUDED");
	case ELoopStage::Held:               return TEXT("HELD");
	default:                             return TEXT("UNKNOWN");
	}
}

void FLoopEngine::Bind(FAccountableState* InState,
                       const IEvidenceCatalog* InCatalog,
                       const IAssessmentProvider* InAssessor,
                       const IIndependentCheck* InIndependent,
                       const TSharedPtr<IExecutorAdapter>& InAdapter,
                       const FString& InWorkspaceRoot)
{
	State = InState;
	Catalog = InCatalog;
	Assessor = InAssessor;
	Independent = InIndependent;
	Adapter = InAdapter;
	WorkspaceRoot = InWorkspaceRoot;
}

void FLoopEngine::Say(const FString& Text, const FId& Related)
{
	if (State)
	{
		State->AddTranscript(ESpeaker::Nexa, Text, Related);
	}
}

void FLoopEngine::HoldNow(EHoldCondition Condition, const FString& Reason)
{
	// the active decision carries the purpose and the routes that were
	// weighed; the hold names both, so the record shows exactly what stood
	// when the loop stopped
	const FDecisionRecord* Previous = State->FindDecision(ActiveDecision);
	if (Previous)
	{
		FDecisionRecord Hold;
		Hold.PurposeId = Previous->PurposeId;
		Hold.Verdict = EDecisionVerdict::Held;
		Hold.HoldCondition = Condition;
		Hold.Reason = Reason;
		Hold.ConsideredRouteIds = Previous->ConsideredRouteIds;
		FString Error;
		const FId HoldId = State->AddDecision(Hold, Error);
		Say(FString::Printf(TEXT("HOLD [%s]: %s. %s"),
		                    HoldConditionName(Condition), *Reason,
		                    HoldConditionHumanText(Condition)),
		    HoldId.IsEmpty() ? ActiveDecision : HoldId);
	}
	else
	{
		// no decision to anchor to - say it plainly rather than fabricate
		Say(FString::Printf(TEXT("HOLD [%s]: %s"),
		                    HoldConditionName(Condition), *Reason));
	}
	CurrentStage = ELoopStage::Held;
}

FReasoningOutcome FLoopEngine::RunReasoning()
{
	FReasoningOutcome Outcome;
	if (!State || !Catalog || !Assessor)
	{
		Outcome.WhyNot = TEXT("the engine is not bound");
		return Outcome;
	}
	// a loop the human is inside is not silently abandoned by a new purpose
	if (CurrentStage == ELoopStage::AwaitingAuthority
		|| CurrentStage == ELoopStage::InFlight
		|| CurrentStage == ELoopStage::AwaitingAcceptance
		|| CurrentStage == ELoopStage::AwaitingCorrection)
	{
		Outcome.WhyNot = FString::Printf(
			TEXT("a question is still open (stage %s)"),
			LoopStageName(CurrentStage));
		Say(TEXT("There is still an open question from the previous purpose "
		         "- answer it (or decline it) first, and I will reason "
		         "about the new one."));
		return Outcome;
	}

	FReasoner Reasoner;
	Outcome = Reasoner.Reason(*State, *Catalog, *Assessor);
	for (const FString& Line : Outcome.Narration)
	{
		Say(Line, Outcome.DecisionId);
	}
	if (!Outcome.bRan)
	{
		if (Outcome.bNeedsClarification)
		{
			// the purpose is real but unconnected to anything examinable;
			// the reasoner already asked the material question - hold until
			// the human answers, and never widen the reading instead
			HoldNow(EHoldCondition::MissingDecisiveFact, Outcome.WhyNot);
		}
		return Outcome;
	}
	if (Outcome.bHeld)
	{
		CurrentStage = ELoopStage::Held;
		return Outcome;
	}

	ActiveDecision = Outcome.DecisionId;
	CorrectionCount = 0;
	bDirectedActive = Outcome.bDirected;
	if (bDirectedActive)
	{
		DirectedValueM = Outcome.DirectedValueM;
		AdjustableTargetId = Outcome.DirectedTargetId;
		RepairsAssessmentId.Reset();
		DirectedNote = State->CurrentPurpose()
			? State->CurrentPurpose()->DirectedNote : FString();
		if (const FEvidenceHandle* Target =
			    Catalog->Find(Outcome.DirectedTargetId))
		{
			DirectedUnit = Target->Unit;
			DirectedMin = Target->AdjustableMin;
			DirectedMax = Target->AdjustableMax;
		}
	}
	const FDecisionRecord* Decision = State->FindDecision(ActiveDecision);
	const FRouteRecord* Route =
		Decision ? State->FindRoute(Decision->ChosenRouteId) : nullptr;
	if (!Decision || !Route)
	{
		CurrentStage = ELoopStage::Reasoned;
		return Outcome;
	}

	// only routes that act on the world need authority and a task; the
	// others (no change, an information request, an investigation) are
	// complete once they have been said
	if (Route->Kind != ERouteKind::ConfigureExisting
		&& Route->Kind != ERouteKind::BoundedModification)
	{
		CurrentStage = ELoopStage::Concluded;
		return Outcome;
	}

	// find which failing assessment this route repairs and which adjustable
	// it sets, from the domain's CURRENT assessments - the same source the
	// verifier recomputes from later. The route's description quotes the
	// derivation verbatim, so containment identifies the assessment.
	// (A DIRECTED instruction already carries its own target and value.)
	if (!bDirectedActive)
	{
	RepairsAssessmentId.Reset();
	AdjustableTargetId.Reset();
	for (const FAssessment& Assessment : Assessor->Assess())
	{
		if (Assessment.bComputable && !Assessment.bSatisfied
			&& Assessment.bRequiredValueDerived
			&& !Assessment.RequiredValueDerivation.IsEmpty()
			&& Route->Description.Contains(
				   Assessment.RequiredValueDerivation))
		{
			RepairsAssessmentId = Assessment.AssessmentId;
			AdjustableTargetId = Assessment.AdjustableTargetId;
			break;
		}
	}
	}

	// A route with no adjustable target (BOUNDED_MODIFICATION, or a domain
	// that stopped offering one) cannot be verified: the verifier's what-if
	// re-runs the domain model AT the proposed value, and there is nothing
	// to re-run it with. Dispatching work whose result could never be
	// independently verified would be motion, not progress - the contract's
	// exact word for this is RESULT_UNVERIFIABLE.
	if (!bDirectedActive
		&& (RepairsAssessmentId.IsEmpty() || AdjustableTargetId.IsEmpty()))
	{
		HoldNow(EHoldCondition::ResultUnverifiable,
		        FString::Printf(
			        TEXT("the chosen direction (%s) names no adjustable "
			             "the domain can re-run at a proposed value, so no "
			             "executor result for it could be independently "
			             "verified"),
			        *Route->Description));
		return Outcome;
	}

	if (Decision->bAuthorityRequired)
	{
		FString Error;
		ActiveAuthority = State->AddAuthorityRequest(
			FString::Printf(
				TEXT("create a proposal file for decision %s (%s)"),
				*ActiveDecision, *Route->Description),
			FString::Printf(
				TEXT("one task workspace under %s; nothing outside it; the "
				     "baseline stays read-only"), *WorkspaceRoot),
			Error);
		if (ActiveAuthority.IsEmpty())
		{
			HoldNow(EHoldCondition::MissingDecisiveFact,
			        FString::Printf(TEXT("the authority request could not "
			                             "be recorded: %s"), *Error));
			return Outcome;
		}
		CurrentStage = ELoopStage::AwaitingAuthority;
		Say(FString::Printf(
			    TEXT("I need your permission before anything is written: "
			         "%s. Grant it or refuse it - nothing happens until "
			         "you do."), *Route->Description), ActiveAuthority);
	}
	else
	{
		// the reasoner marks every acting route bAuthorityRequired; a chosen
		// acting route without it would mean that rule broke - hold rather
		// than act on an ungoverned path
		HoldNow(EHoldCondition::AuthorityRefused,
		        TEXT("an acting route arrived without an authority "
		             "requirement; acting without one is not allowed"));
	}
	return Outcome;
}

bool FLoopEngine::GrantAuthority(const FString& GrantedBy, FString& OutError)
{
	if (CurrentStage != ELoopStage::AwaitingAuthority
		|| ActiveAuthority.IsEmpty())
	{
		OutError = TEXT("no authority is being requested");
		return false;
	}
	if (State->AnswerAuthority(ActiveAuthority, true, GrantedBy, OutError)
		.IsEmpty())
	{
		return false;
	}
	Say(TEXT("Permission granted. I am composing the bounded task and "
	         "handing it to the executor."), ActiveAuthority);
	FString DispatchError;
	if (!ComposeAndDispatch(DispatchError, FString()))
	{
		// the grant is on the record but nothing was dispatched; the exact
		// reason is held, not hidden
		HoldNow(EHoldCondition::MissingDecisiveFact,
		        FString::Printf(TEXT("after your grant, the task could not "
		                             "be composed: %s"), *DispatchError));
		OutError = DispatchError;
		return false;
	}
	return true;
}

bool FLoopEngine::RefuseAuthority(const FString& RefusedBy,
                                  FString& OutError)
{
	if (CurrentStage != ELoopStage::AwaitingAuthority
		|| ActiveAuthority.IsEmpty())
	{
		OutError = TEXT("no authority is being requested");
		return false;
	}
	if (State->AnswerAuthority(ActiveAuthority, false, RefusedBy, OutError)
		.IsEmpty())
	{
		return false;
	}
	HoldNow(EHoldCondition::AuthorityRefused,
	        FString::Printf(
		        TEXT("authority %s was refused by %s; nothing was written"),
		        *ActiveAuthority, *RefusedBy));
	return true;
}

TArray<FString> FLoopEngine::RenderEvidence(double RequiredValue,
                                            const FString& Unit,
                                            const FString& Derivation) const
{
	// format: id|standing|value|unit|name - the standing travels WITH the
	// number so the executor cannot mistake declared for verified
	TArray<FString> Lines;
	Lines.Add(FString::Printf(
		TEXT("EV-REQUIRED-SETTING|DERIVED|%.9f|%s|required setting (%s)"),
		RequiredValue, *Unit, *Derivation));
	for (const FEvidenceHandle& Handle : Catalog->Handles())
	{
		if (Handle.Standing == EEvidenceStanding::Absent || !Handle.bNumeric)
		{
			continue;
		}
		Lines.Add(FString::Printf(TEXT("%s|%s|%.9f|%s|%s"),
		                          *Handle.EvidenceId,
		                          EvidenceStandingName(Handle.Standing),
		                          Handle.Value, *Handle.Unit,
		                          *Handle.HumanName));
	}
	return Lines;
}

bool FLoopEngine::ComposeAndDispatch(FString& OutError,
                                     const FString& CorrectionNote)
{
	const FDecisionRecord* Decision = State->FindDecision(ActiveDecision);
	const FPurposeRecord* Purpose = State->CurrentPurpose();
	if (!Decision || !Purpose)
	{
		OutError = TEXT("the decision or the purpose is missing");
		return false;
	}
	// the authority must be GRANTED - not merely requested, never refused
	const FAuthorityRecord* Authority = State->FindAuthority(ActiveAuthority);
	if (!Authority || Authority->State != EAuthorityState::Granted)
	{
		OutError = TEXT("no granted authority; nothing will be dispatched");
		return false;
	}

	// the value this task carries: a DIRECTED instruction is the human's
	// own number; a derived repair is taken FRESH from the domain at
	// composition time - if the world moved since the decision, this is
	// where it shows
	double TaskValueM = 0.0;
	FString TaskUnit;
	FString TaskDerivation;
	if (bDirectedActive)
	{
		TaskValueM = DirectedValueM;
		TaskUnit = DirectedUnit;
		TaskDerivation = FString::Printf(
			TEXT("your instruction%s"),
			DirectedNote.IsEmpty()
				? TEXT("")
				: *FString::Printf(TEXT(" (%s)"), *DirectedNote));
	}
	else
	{
		const FAssessment* Repairs = nullptr;
		const TArray<FAssessment> Current = Assessor->Assess();
		for (const FAssessment& Assessment : Current)
		{
			if (Assessment.AssessmentId == RepairsAssessmentId)
			{
				Repairs = &Assessment;
				break;
			}
		}
		if (!Repairs || !Repairs->bComputable || Repairs->bSatisfied
			|| !Repairs->bRequiredValueDerived)
		{
			OutError = FString::Printf(
				TEXT("the assessment '%s' this route repairs no longer "
				     "derives a required value - the decision is stale and "
				     "I will not act on it"), *RepairsAssessmentId);
			return false;
		}
		TaskValueM = Repairs->RequiredValue;
		TaskUnit = Repairs->RequiredValueUnit;
		TaskDerivation = Repairs->RequiredValueDerivation;
	}

	FTaskContractRecord Task;
	Task.DecisionId = ActiveDecision;
	Task.Objective = FString::Printf(
		TEXT("write a proposal document: set %s to the value of "
		     "EV-REQUIRED-SETTING, into proposals/.%s"),
		*AdjustableTargetId,
		CorrectionNote.IsEmpty()
			? TEXT("")
			: *FString::Printf(
				  TEXT(" CORRECTION of an earlier attempt, which failed "
				       "because: %s"), *CorrectionNote));
	Task.AllowedPaths = { TEXT("proposals/") };
	Task.AllowedOperations = { TEXT("create") };
	Task.AcceptanceConditions = {
		TEXT("proposal.json exists in proposals/ and parses strictly"),
		TEXT("proposed_value equals the independently recomputed "
		     "requirement"),
		TEXT("the domain model re-run at the proposed value satisfies the "
		     "failing finding and worsens nothing"),
	};
	Task.TimeoutSeconds = 30.0;
	Task.AuthorityId = ActiveAuthority;
	FString StoreError;
	const FId NewTask = State->AddTaskContract(Task, StoreError);
	if (NewTask.IsEmpty())
	{
		OutError = StoreError;
		return false;
	}

	// the per-task workspace: everything the executor may touch lives here
	const FString Workspace = FPaths::Combine(WorkspaceRoot, NewTask);
	if (!IFileManager::Get().MakeDirectory(
		    *FPaths::Combine(Workspace, TEXT("proposals")), true))
	{
		OutError = FString::Printf(
			TEXT("the task workspace could not be created at %s"),
			*Workspace);
		return false;
	}

	ActiveTask = NewTask;
	ActiveRequest = FExecutorRequest();
	ActiveRequest.TaskId = ActiveTask;
	ActiveRequest.Objective = Task.Objective;
	ActiveRequest.AllowedPaths = Task.AllowedPaths;
	ActiveRequest.AllowedOperations = Task.AllowedOperations;
	ActiveRequest.SuppliedEvidence = RenderEvidence(
		TaskValueM, TaskUnit, TaskDerivation);
	ActiveRequest.AcceptanceConditions = Task.AcceptanceConditions;
	ActiveRequest.PurposeStatement = Purpose->OutcomeStatement;
	ActiveRequest.Constraints = Purpose->Constraints;
	ActiveRequest.TimeoutSeconds = Task.TimeoutSeconds;
	ActiveRequest.WorkspaceAbsolutePath = Workspace;

	FString DispatchError;
	if (!Dispatcher.Dispatch(ActiveRequest, Adapter, DispatchError))
	{
		OutError = DispatchError;
		return false;
	}
	CancelledBy.Reset();
	PendingVerification.Reset();
	CurrentStage = ELoopStage::InFlight;
	Say(FString::Printf(TEXT("Task %s handed to provider '%s'. I will check "
	                         "whatever comes back before you see it."),
	                    *ActiveTask, *Adapter->ProviderId()), ActiveTask);
	return true;
}

void FLoopEngine::Pump()
{
	// PHASE 1 (stage InFlight): drain the completed dispatch, record what
	// came back verbatim, and STOP - the checks run on the next pump. The
	// visible VERIFYING state is therefore committed a frame before any
	// verdict exists (checkpoint C: state changes are paintable before the
	// work of that state begins).
	if (CurrentStage == ELoopStage::InFlight)
	{
		TArray<FCompletedDispatch> Completed = Dispatcher.DrainCompleted();
		if (Completed.Num() > 0)
		{
			PendingVerification = Completed.Last();
			if (!CancelledBy.IsEmpty())
			{
				// cancelled while in flight: record the arrival, then
				// discard UNEVALUATED - never a candidate for acceptance
				FExecutorResultRecord Result;
				Result.TaskId = PendingVerification->TaskId;
				Result.ProviderId =
					PendingVerification->Response.ProviderId;
				Result.RawPayload =
					PendingVerification->Response.RawPayload;
				Result.bRefused = PendingVerification->Response.bRefused;
				Result.RefusalReason =
					PendingVerification->Response.RefusalReason;
				FString StoreError;
				const FId ResultId =
					State->AddExecutorResult(Result, StoreError);
				FVerificationRecord Record;
				Record.ResultId = ResultId;
				Record.ChecksRun = { TEXT("cancellation") };
				Record.Verdict = EVerificationVerdict::Rejected;
				Record.FailureDetail = FString::Printf(
					TEXT("cancelled by %s before evaluation; the result "
					     "was recorded and discarded unevaluated"),
					*CancelledBy);
				State->AddVerification(Record, StoreError);
				Say(FString::Printf(
					    TEXT("The task was cancelled by %s. The executor's "
					         "result arrived afterwards; it is on the "
					         "record and was discarded without "
					         "evaluation."), *CancelledBy), ResultId);
				PendingVerification.Reset();
				CancelledBy.Reset();
				CurrentStage = ELoopStage::Concluded;
				return;
			}
			CurrentStage = ELoopStage::Verifying;
			Say(TEXT("The executor finished. I am checking the result "
			         "now - nothing is shown as done until it passes."),
			    ActiveTask);
		}
		return;
	}

	// PHASE 2 (stage Verifying): evaluate and verify the pending result.
	if (CurrentStage != ELoopStage::Verifying
		|| !PendingVerification.IsSet())
	{
		return;
	}
	{
		const FCompletedDispatch Done = PendingVerification.GetValue();
		PendingVerification.Reset();

		// record what came back, verbatim, before judging any of it
		FExecutorResultRecord Result;
		Result.TaskId = Done.TaskId;
		Result.ProviderId = Done.Response.ProviderId;
		Result.RawPayload = Done.Response.RawPayload;
		Result.ClaimedChanges = Done.Response.ClaimedChanges;
		Result.bRefused = Done.Response.bRefused;
		Result.RefusalReason = Done.Response.RefusalReason;
		FString StoreError;
		const FId ResultId = State->AddExecutorResult(Result, StoreError);

		// stage 1: form and scope - is this even worth verifying?
		const FEvaluationResult Evaluation =
			Evaluator.Evaluate(ActiveRequest, Done.Response);
		if (Evaluation.Verdict != EEvaluationVerdict::WorthVerifying)
		{
			FVerificationRecord Record;
			Record.ResultId = ResultId;
			Record.ChecksRun = Evaluation.ChecksRun;
			Record.Verdict = EVerificationVerdict::Rejected;
			Record.FailureDetail = FString::Join(Evaluation.Failures,
			                                     TEXT("; "));
			State->AddVerification(Record, StoreError);
			// keep the exact failure where OrderCorrection reads it
			LastFinding = FVerifierFinding();
			LastFinding.Verdict = EVerificationVerdict::Rejected;
			LastFinding.ChecksRun = Record.ChecksRun;
			LastFinding.FailureDetail = Record.FailureDetail;
			CurrentStage = ELoopStage::AwaitingCorrection;
			Say(FString::Printf(
				    TEXT("The executor's result was rejected before "
				         "verification: %s."), *Record.FailureDetail),
			    ResultId);
			Say(TEXT("You may order a corrected attempt, or reject the "
			         "task and stop here."), ResultId);
			return;
		}

		// stage 2: only now does anything touch disk - NEXA's own broker
		// writes the validated candidates into the task workspace. The
		// executor itself never wrote a file.
		TArray<FString> Written;
		FString BrokerError;
		if (!Broker.Apply(ActiveRequest, Done.Response.ProposedWrites,
		                  Written, BrokerError))
		{
			FVerificationRecord BrokerRecord;
			BrokerRecord.ResultId = ResultId;
			BrokerRecord.ChecksRun = Evaluation.ChecksRun;
			BrokerRecord.ChecksRun.Add(TEXT("broker-containment"));
			BrokerRecord.Verdict = EVerificationVerdict::Rejected;
			BrokerRecord.FailureDetail = BrokerError;
			State->AddVerification(BrokerRecord, StoreError);
			LastFinding = FVerifierFinding();
			LastFinding.Verdict = EVerificationVerdict::Rejected;
			LastFinding.ChecksRun = BrokerRecord.ChecksRun;
			LastFinding.FailureDetail = BrokerError;
			CurrentStage = ELoopStage::AwaitingCorrection;
			Say(FString::Printf(
				    TEXT("The broker refused the executor's writes: %s"),
				    *BrokerError), ResultId);
			Say(TEXT("You may order a corrected attempt, or reject the "
			         "task and stop here."), ResultId);
			return;
		}

		// stage 3: independent verification. A DIRECTED instruction is
		// verified for fidelity, admissibility and consequences; a derived
		// repair for agreement with the recomputed requirement.
		LastFinding = bDirectedActive
			? Verifier.VerifyDirected(ActiveRequest, Done.Response,
			                          *Assessor, Independent,
			                          AdjustableTargetId, DirectedValueM,
			                          DirectedUnit, DirectedMin,
			                          DirectedMax)
			: Verifier.Verify(ActiveRequest, Done.Response, *Assessor,
			                  Independent, RepairsAssessmentId,
			                  AdjustableTargetId);
		FVerificationRecord Record;
		Record.ResultId = ResultId;
		Record.ChecksRun = LastFinding.ChecksRun;
		Record.IndependentRecomputation = LastFinding.Recomputation;
		// the before/after diff is part of the record: what improves, what
		// worsens and what stays the same are all claims, and claims live
		// in records
		Record.IndependentRecomputation.Append(LastFinding.BeforeAfter);
		Record.Verdict = LastFinding.Verdict;
		Record.FailureDetail = LastFinding.FailureDetail;
		State->AddVerification(Record, StoreError);

		if (LastFinding.Verdict == EVerificationVerdict::Accepted)
		{
			CurrentStage = ELoopStage::AwaitingAcceptance;
			Say(FString::Printf(
				    TEXT("The result passed my independent checks: it "
				         "proposes %.3f, and my own recomputation from the "
				         "domain model agrees. ACCEPT it into proposal "
				         "state or REJECT it - your call, not the "
				         "executor's and not mine."),
				    LastFinding.ProposedValue), ResultId);
		}
		else
		{
			CurrentStage = ELoopStage::AwaitingCorrection;
			Say(FString::Printf(
				    TEXT("I rejected the executor's result [%s]: %s"),
				    VerificationVerdictName(LastFinding.Verdict),
				    *LastFinding.FailureDetail), ResultId);
			Say(TEXT("You may order a corrected attempt, or reject the "
			         "task and stop here."), ResultId);
		}
	}
}

bool FLoopEngine::AcceptResult(const FString& AcceptedBy, FString& OutError)
{
	if (CurrentStage != ELoopStage::AwaitingAcceptance)
	{
		OutError = TEXT("there is no verified result awaiting acceptance");
		return false;
	}
	// acceptance is itself an authority act, recorded with who did it
	const FId AcceptanceId = State->AddAuthorityRequest(
		FString::Printf(TEXT("accept the verified result of task %s into "
		                     "proposal state"), *ActiveTask),
		TEXT("proposal state only; the baseline remains untouched"),
		OutError);
	if (AcceptanceId.IsEmpty())
	{
		return false;
	}
	if (State->AnswerAuthority(AcceptanceId, true, AcceptedBy, OutError)
		.IsEmpty())
	{
		return false;
	}

	// THE VERSIONED PROPOSAL STATE (owner correction 6): acceptance is not
	// a log line - it creates a state file, written by NEXA's own broker
	// inside the task workspace, then read back and checked before the loop
	// may conclude. Correct JSON with no corresponding state is impossible
	// by construction, and a state that fails its read-back is said aloud.
	const int32 Version = AcceptedProposalCount + 1;
	FProposedWrite StateWrite;
	StateWrite.RelativePath = FString::Printf(
		TEXT("proposals/proposal-state-v%d.json"), Version);
	StateWrite.Content = FString::Printf(
		TEXT("{\n \"version\": %d,\n \"task_id\": \"%s\",\n"
		     " \"target\": \"%s\",\n \"accepted_value\": %.9f,\n"
		     " \"unit\": \"%s\",\n \"accepted_by\": \"%s\",\n"
		     " \"acceptance_authority\": \"%s\"\n}\n"),
		Version, *ActiveTask, *AdjustableTargetId,
		LastFinding.ProposedValue, TEXT("m"), *AcceptedBy, *AcceptanceId);
	TArray<FString> Written;
	FString BrokerError;
	if (!Broker.Apply(ActiveRequest, { StateWrite }, Written, BrokerError))
	{
		OutError = FString::Printf(
			TEXT("the proposal state could not be written: %s"),
			*BrokerError);
		Say(FString::Printf(TEXT("I could not record the proposal state: "
		                         "%s. The loop stays open."), *OutError),
		    AcceptanceId);
		return false;
	}
	// read back what was just written; a state that does not verify is not
	// a state
	FString ReadBack;
	const FString StateAbsolute = FPaths::Combine(
		ActiveRequest.WorkspaceAbsolutePath, StateWrite.RelativePath);
	if (!FFileHelper::LoadFileToString(ReadBack, *StateAbsolute)
		|| ReadBack != StateWrite.Content)
	{
		OutError = TEXT("the proposal state failed its read-back check");
		Say(TEXT("The proposal state file did not read back as written - "
		         "the loop stays open and nothing is concluded."),
		    AcceptanceId);
		return false;
	}
	++AcceptedProposalCount;
	AcceptedVersionValues.Add(LastFinding.ProposedValue);

	CurrentStage = ELoopStage::Concluded;
	Say(FString::Printf(
		    TEXT("Accepted. Proposal state v%d records %s = %.3f m, "
		         "accepted by %s. The baseline was not modified; the state "
		         "lives at %s and in this record."),
		    Version, *AdjustableTargetId, LastFinding.ProposedValue,
		    *AcceptedBy, *StateWrite.RelativePath), AcceptanceId);
	return true;
}

bool FLoopEngine::RejectResult(const FString& RejectedBy, FString& OutError)
{
	if (CurrentStage != ELoopStage::AwaitingAcceptance
		&& CurrentStage != ELoopStage::AwaitingCorrection)
	{
		OutError = TEXT("there is no result to reject");
		return false;
	}
	CurrentStage = ELoopStage::Concluded;
	Say(FString::Printf(
		    TEXT("Rejected by %s. Nothing outside the task workspace was "
		         "ever written, so there is nothing to undo; the attempt "
		         "stays on the record."), *RejectedBy), ActiveTask);
	return true;
}

bool FLoopEngine::CancelInFlight(const FString& CancelledByActor,
                                 FString& OutError)
{
	if (CurrentStage != ELoopStage::InFlight)
	{
		OutError = TEXT("no task is in flight to cancel");
		return false;
	}
	CancelledBy = CancelledByActor;
	Say(FString::Printf(
		    TEXT("Cancellation ordered by %s. The running task's result "
		         "will be recorded and discarded unevaluated."),
		    *CancelledByActor), ActiveTask);
	return true;
}

bool FLoopEngine::OrderCorrection(FString& OutError)
{
	if (CurrentStage != ELoopStage::AwaitingCorrection)
	{
		OutError = TEXT("there is no failed result to correct");
		return false;
	}
	if (CorrectionCount >= 2)
	{
		OutError = TEXT("two corrections have already been tried; the "
		                "honest next step is rejection, not a third guess");
		return false;
	}
	++CorrectionCount;
	Say(FString::Printf(TEXT("Ordering correction attempt %d. The failed "
	                         "attempt stays on the record."),
	                    CorrectionCount), ActiveTask);
	FString ComposeError;
	if (!ComposeAndDispatch(ComposeError, LastFinding.FailureDetail))
	{
		HoldNow(EHoldCondition::MissingDecisiveFact,
		        FString::Printf(TEXT("the correction could not be "
		                             "dispatched: %s"), *ComposeError));
		OutError = ComposeError;
		return false;
	}
	return true;
}

} // namespace NexaCore
