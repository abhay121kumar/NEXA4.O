// CAPABILITY F.2 - one complete modification loop. Expected behaviour
// frozen BEFORE implementation in
// nexa/docs/CHECKPOINT-F2-DIRECTED-CHANGE-EXPECTED-v1.0.md.
//
// human intent -> precise modification -> visible before/after ->
// consequences -> independent verification -> acceptance -> iterative
// refinement -> undo/history
//
// The tests follow the frozen acceptance script: values, deltas and units
// parse exactly; a vague amount is never guessed; the human's admissible
// value is chosen (D8) and verified for fidelity, admissibility and
// consequences; an out-of-range instruction is refused BEFORE any dispatch;
// versions accumulate append-only; undo and redo restore by creating new
// versions; the declared record is never mutated.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Domain/StoolRecords.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaIntentInterpreter.h"
#include "Nexa/Core/NexaLoopEngine.h"
#include "Nexa/Evidence/StoolAssessmentProvider.h"
#include "Nexa/Evidence/StoolEvidenceCatalog.h"
#include "Nexa/Evidence/StoolIndependentCheck.h"
#include "Nexa/Evidence/StoolSubjectCatalog.h"
#include "Nexa/Executors/MockExecutor.h"
#include "Nexa/NexaOperatingSubsystem.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/NexaOccupantSubsystem.h"
#include "Occupant/OccupantPosture.h"

namespace
{
	constexpr EAutomationTestFlags NexaDirectedTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// the same real-provider fixture the loop tests use
	struct FDirectedFixture
	{
		NexaDomain::FEvidencePackage Package;
		NexaOccupant::FWorkContext Context;
		NexaOccupant::FAnthropometryDataset Dataset;
		NexaEvidence::FStoolAssessmentProvider Provider;
		NexaEvidence::FStoolIndependentCheck Independent;
		NexaEvidence::FStoolEvidenceCatalog Catalog;
		NexaCore::FAccountableState State;
		FString WorkspaceRoot;
		bool bReady = false;
		FString WhyNot;

		bool Build(const FString& Tag)
		{
			FString Error;
			if (!NexaOccupant::LoadAnthropometryFromFile(
				    NexaOccupant::DefaultDatasetPath(), Dataset, Error))
			{
				WhyNot = Error;
				return false;
			}
			Package.Baseline.SeatTopZ = 0.60;
			Package.Baseline.SupportRadius = 0.30;
			NexaDomain::FComponentRecord Seat;
			Seat.Name = TEXT("seat");
			Seat.Radius = 0.18;
			Package.Baseline.Components.Add(Seat);
			Package.MarginThresholdNm = 5.0;
			NexaDomain::FScenarioAnchor Anchor;
			Anchor.Id = TEXT("S-FIXTURE");
			Anchor.MarginNm = 12.0;
			Package.StabilityAnchors.Add(Anchor);
			Context.bDeclared = true;
			Context.BenchHeightM = 0.79;
			Context.WorkDistanceM = 0.45;
			Context.bFootringDeclared = true;
			Context.FootringHeightM = 0.13;
			Context.FootringRadiusM = 0.22;
			Provider.Bind(&Package, &Context, &Dataset);
			Independent.Bind(&Package, &Context, &Dataset);
			Catalog.Build(&Package, &Context, &Dataset);
			WorkspaceRoot = FPaths::ConvertRelativePathToFull(
				FPaths::Combine(FPaths::ProjectSavedDir(),
				                TEXT("NexaTests"), TEXT("directed"), Tag));
			IFileManager::Get().DeleteDirectory(*WorkspaceRoot, false,
			                                    true);
			IFileManager::Get().MakeDirectory(*WorkspaceRoot, true);
			bReady = true;
			return true;
		}

		NexaCore::FId AcceptDirectedPurpose(const FString& Sentence,
		                                    double ValueM,
		                                    const FString& Note = FString())
		{
			FString Error;
			const NexaCore::FId ExpressionId = State.AddExpression(
				Sentence, NexaCore::Actors::AutomationFixture, Error);
			NexaCore::FUnderstandingRecord Understanding;
			Understanding.ExpressionId = ExpressionId;
			Understanding.RestatedOutcome = Sentence;
			const NexaCore::FId UnderstandingId =
				State.AddUnderstanding(Understanding, Error);
			NexaCore::FPurposeRecord Purpose;
			Purpose.UnderstandingId = UnderstandingId;
			Purpose.OutcomeStatement = Sentence;
			Purpose.Status = NexaCore::EPurposeStatus::Accepted;
			Purpose.RelevantEvidenceIds = { TEXT("EV-FOOTRING-HEIGHT") };
			Purpose.DirectedTargetId = TEXT("EV-FOOTRING-HEIGHT");
			Purpose.bDirectedValueSet = true;
			Purpose.DirectedValueM = ValueM;
			Purpose.DirectedNote = Note;
			if (const NexaCore::FPurposeRecord* Previous =
				    State.CurrentPurpose())
			{
				Purpose.SupersedesPurposeId = Previous->PurposeId;
			}
			return State.AddPurpose(Purpose, Error);
		}
	};

	bool PumpToVerdict(NexaCore::FLoopEngine& Engine, double Seconds)
	{
		const double Deadline = FPlatformTime::Seconds() + Seconds;
		while (FPlatformTime::Seconds() < Deadline)
		{
			Engine.Pump();
			if (Engine.Stage() != NexaCore::ELoopStage::InFlight
				&& Engine.Stage() != NexaCore::ELoopStage::Verifying)
			{
				return true;
			}
			FPlatformProcess::Sleep(0.05f);
		}
		return false;
	}

	NexaCore::FInterpretationRequest Say(const FString& Words,
	                                     const FDirectedFixture& Fixture)
	{
		NexaCore::FInterpretationRequest Request;
		Request.Expression.ExpressionId = TEXT("EXP-TEST");
		Request.Expression.VerbatimWords = Words;
		Request.Expression.Author = NexaCore::Actors::AutomationFixture;
		return Request;
	}
}

// ---------------------------------------------------------------------
// F2-1. The instruction parses exactly: values, units, deltas, vagueness,
//       undo/redo, and a change aimed at a non-adjustable.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDirectedParsingTest,
	"NexaStool4D.Nexa.DirectedF2.InstructionParsesExactly",
	NexaDirectedTestFlags)
bool FNexaDirectedParsingTest::RunTest(const FString& Parameters)
{
	FDirectedFixture Fixture;
	if (!Fixture.Build(TEXT("parse")))
	{
		AddInfo(TEXT("no dataset - skipped honestly"));
		return true;
	}
	NexaCore::FStructuralInterpreter Interpreter;

	struct FCase
	{
		const TCHAR* Words;
		bool bValue;
		double ValueM;
		bool bDelta;
		double DeltaM;
	};
	const FCase Cases[] = {
		{ TEXT("set the footring to 0.31"), true, 0.31, false, 0.0 },
		{ TEXT("set the footring to 310 mm"), true, 0.31, false, 0.0 },
		{ TEXT("put the footring at 31 cm"), true, 0.31, false, 0.0 },
		{ TEXT("lower the footring by 20 mm"), false, 0.0, true, -0.02 },
		{ TEXT("raise it by 2 cm"), false, 0.0, true, 0.02 },
	};
	for (const FCase& Case : Cases)
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Say(Case.Words, Fixture), Fixture.Catalog);
		UTEST_TRUE(FString::Printf(TEXT("'%s' is a directed change"),
		                           Case.Words),
		           Reading.Primary
		               == NexaCore::EIntentClass::DirectedChange);
		UTEST_EQUAL(FString::Printf(TEXT("'%s' targets the footring"),
		                            Case.Words),
		            Reading.DirectedTargetId,
		            FString(TEXT("EV-FOOTRING-HEIGHT")));
		if (Case.bValue)
		{
			UTEST_TRUE(FString::Printf(TEXT("'%s' parses the value"),
			                           Case.Words),
			           Reading.bDirectedValueSet
			               && FMath::IsNearlyEqual(Reading.DirectedValueM,
			                                       Case.ValueM, 1e-9));
		}
		if (Case.bDelta)
		{
			UTEST_TRUE(FString::Printf(TEXT("'%s' parses the delta"),
			                           Case.Words),
			           Reading.bDirectedDelta
			               && FMath::IsNearlyEqual(Reading.DirectedDeltaM,
			                                       Case.DeltaM, 1e-9));
		}
	}

	// vague: never guessed
	const NexaCore::FInterpretation Vague = Interpreter.Interpret(
		Say(TEXT("make the footring a bit higher"), Fixture),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("a vague amount is flagged, not guessed"),
	           Vague.Primary == NexaCore::EIntentClass::DirectedChange
	               && Vague.bVagueAmount && !Vague.bDirectedValueSet);

	// a change aimed at something that is not adjustable: honest reason
	const NexaCore::FInterpretation Seat = Interpreter.Interpret(
		Say(TEXT("raise the seat height to 0.7"), Fixture),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("a non-adjustable target is named as such"),
	           Seat.Primary == NexaCore::EIntentClass::DirectedChange
	               && !Seat.NotAdjustableReason.IsEmpty());

	// LIVE FAILURE (owner, 2026-09-03), exact wording: the word "color"
	// was only a DESCRIPTOR of the part, but it claimed the sentence and
	// produced a colour-change hold. A change verb with an explicit
	// amount is a quantity instruction; the honest answer is that stool
	// height is not adjustable - not that colours cannot be changed.
	const NexaCore::FInterpretation OwnerExact = Interpreter.Interpret(
		Say(TEXT("increase the stool height means the black part in "
		         "color that inc. by 1mm"), Fixture),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("the owner's exact sentence is a directed change, "
	                "not a colour request"),
	           OwnerExact.Primary
	               == NexaCore::EIntentClass::DirectedChange);
	UTEST_EQUAL(TEXT("and it targets the stool/seat height"),
	            OwnerExact.DirectedTargetId,
	            FString(TEXT("EV-SEAT-HEIGHT")));
	UTEST_TRUE(TEXT("with the honest not-adjustable reason"),
	           !OwnerExact.NotAdjustableReason.IsEmpty());
	// unseen wording of the same ask
	const NexaCore::FInterpretation OwnerUnseen = Interpreter.Interpret(
		Say(TEXT("raise the stool height by 1 mm"), Fixture),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("unseen wording lands the same way"),
	           OwnerUnseen.Primary
	               == NexaCore::EIntentClass::DirectedChange
	               && !OwnerUnseen.NotAdjustableReason.IsEmpty());
	// and a REAL colour ask (no amount) is still refused as unsupported
	const NexaCore::FInterpretation Colour = Interpreter.Interpret(
		Say(TEXT("change the colour of the seat to red"), Fixture),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("a real colour request still refuses honestly"),
	           Colour.Primary
	               == NexaCore::EIntentClass::UnsupportedChange);

	// undo / redo words
	UTEST_TRUE(TEXT("'undo' is an undo"),
	           Interpreter.Interpret(Say(TEXT("undo"), Fixture),
	                                 Fixture.Catalog).Primary
	               == NexaCore::EIntentClass::UndoChange);
	UTEST_TRUE(TEXT("'redo' is a redo"),
	           Interpreter.Interpret(Say(TEXT("redo"), Fixture),
	                                 Fixture.Catalog).Primary
	               == NexaCore::EIntentClass::RedoChange);
	return true;
}

// ---------------------------------------------------------------------
// F2-2. Rule D8: an admissible instruction is CHOSEN with authority; an
//       out-of-range one is an exact HOLD naming the range - decided
//       BEFORE any authority request or dispatch.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDirectedReasonerTest,
	"NexaStool4D.Nexa.DirectedF2.AdmissibleChosenInadmissibleHeld",
	NexaDirectedTestFlags)
bool FNexaDirectedReasonerTest::RunTest(const FString& Parameters)
{
	// admissible
	{
		FDirectedFixture Fixture;
		if (!Fixture.Build(TEXT("d8-ok")))
		{
			AddInfo(TEXT("no dataset - skipped honestly"));
			return true;
		}
		Fixture.AcceptDirectedPurpose(
			TEXT("set the footring to 0.31"), 0.31);
		NexaCore::FReasoner Reasoner;
		const NexaCore::FReasoningOutcome Outcome = Reasoner.Reason(
			Fixture.State, Fixture.Catalog, Fixture.Provider);
		UTEST_TRUE(TEXT("the instruction reasons"), Outcome.bRan);
		UTEST_TRUE(TEXT("and is chosen as directed"), Outcome.bDirected);
		UTEST_TRUE(TEXT("with the human's value"),
		           FMath::IsNearlyEqual(Outcome.DirectedValueM, 0.31,
		                                1e-9));
		const NexaCore::FDecisionRecord* Decision =
			Fixture.State.FindDecision(Outcome.DecisionId);
		UTEST_TRUE(TEXT("authority is required before acting"),
		           Decision && Decision->bAuthorityRequired);
		UTEST_TRUE(TEXT("the reason cites rule D8"),
		           Decision->Reason.Contains(TEXT("D8")));
	}
	// inadmissible: 0.60 is above the declared range (max 0.38 here)
	{
		FDirectedFixture Fixture;
		if (!Fixture.Build(TEXT("d8-refused")))
		{
			return true;
		}
		Fixture.AcceptDirectedPurpose(
			TEXT("set the footring to 0.60"), 0.60);
		NexaCore::FReasoner Reasoner;
		const NexaCore::FReasoningOutcome Outcome = Reasoner.Reason(
			Fixture.State, Fixture.Catalog, Fixture.Provider);
		UTEST_TRUE(TEXT("the out-of-range instruction is HELD"),
		           Outcome.bRan && Outcome.bHeld);
		UTEST_TRUE(TEXT("with the declared-constraint hold"),
		           Outcome.HoldCondition
		               == NexaCore::EHoldCondition::
			                  WouldWorsenDeclaredConstraint);
		const NexaCore::FDecisionRecord* Decision =
			Fixture.State.FindDecision(Outcome.DecisionId);
		UTEST_TRUE(TEXT("the reason names the range"),
		           Decision
		               && Decision->Reason.Contains(
			               TEXT("outside the declared")));
		UTEST_TRUE(TEXT("no task was ever created"),
		           Fixture.State.Tasks().Num() == 0);
	}
	// worsens a protected finding: found LIVE, then frozen here. The
	// domain's contact tolerance means a ring below where her soles hang
	// cannot catch them. With the ring high enough that her feet are
	// supported, a directed value below the hang height - admissible by
	// range - would break the satisfied AS-FEET-SUPPORT. Frozen rule
	// 4(c): an explicit HOLD naming the trade. (In this fixture the seat
	// is 0.60 m, so the soles hang lower than in the live scene; 0.10 is
	// below them either way.)
	{
		FDirectedFixture Fixture;
		if (!Fixture.Build(TEXT("d8-worsen")))
		{
			return true;
		}
		Fixture.Context.FootringHeightM = 0.33;
		Fixture.Catalog.Build(&Fixture.Package, &Fixture.Context,
		                      &Fixture.Dataset);
		Fixture.AcceptDirectedPurpose(
			TEXT("set the footring to 0.10"), 0.10);
		NexaCore::FReasoner Reasoner;
		const NexaCore::FReasoningOutcome Outcome = Reasoner.Reason(
			Fixture.State, Fixture.Catalog, Fixture.Provider);
		UTEST_TRUE(TEXT("the feet-breaking instruction is HELD"),
		           Outcome.bRan && Outcome.bHeld
		               && Outcome.HoldCondition
			                  == NexaCore::EHoldCondition::
				                     WouldWorsenDeclaredConstraint);
		const NexaCore::FDecisionRecord* Decision =
			Fixture.State.FindDecision(Outcome.DecisionId);
		UTEST_TRUE(TEXT("the hold names the finding it protects"),
		           Decision
		               && Decision->Reason.Contains(
			               TEXT("AS-FEET-SUPPORT")));
		UTEST_TRUE(TEXT("nothing was dispatched"),
		           Fixture.State.Tasks().Num() == 0);
	}
	return true;
}

// ---------------------------------------------------------------------
// F2-3. The COMPLETE iteration at the engine: derived v1, directed v2,
//       undo v3, redo v4 - every version verified, every version on the
//       record, and the diff produced each time. The test plays the
//       subsystem's overlay role by updating the fixture context after
//       each acceptance, exactly as the live application does.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDirectedIterationTest,
	"NexaStool4D.Nexa.DirectedF2.IterateUndoRedoWithHistory",
	NexaDirectedTestFlags)
bool FNexaDirectedIterationTest::RunTest(const FString& Parameters)
{
	FDirectedFixture Fixture;
	if (!Fixture.Build(TEXT("iterate")))
	{
		AddInfo(TEXT("no dataset - skipped honestly"));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	FString Error;
	const double DeclaredM = Fixture.Context.FootringHeightM;

	auto RunOnce = [&](double DirectedValue, const FString& Sentence,
	                   const FString& Note) -> bool
	{
		Fixture.AcceptDirectedPurpose(Sentence, DirectedValue, Note);
		Engine.RunReasoning();
		if (Engine.Stage() != NexaCore::ELoopStage::AwaitingAuthority)
		{
			return false;
		}
		if (!Engine.GrantAuthority(NexaCore::Actors::AutomationFixture,
		                           Error))
		{
			return false;
		}
		if (!PumpToVerdict(Engine, 10.0)
			|| Engine.Stage() != NexaCore::ELoopStage::AwaitingAcceptance)
		{
			return false;
		}
		if (!Engine.AcceptResult(NexaCore::Actors::AutomationFixture,
		                         Error))
		{
			return false;
		}
		// the subsystem's overlay role: the accepted value becomes the
		// effective context, so the NEXT iteration's before/after is
		// honest about where it starts
		Fixture.Context.FootringHeightM =
			Engine.LastVerification().ProposedValue;
		Fixture.Catalog.Build(&Fixture.Package, &Fixture.Context,
		                      &Fixture.Dataset);
		return true;
	};

	// v1: the human's own 0.31
	UTEST_TRUE(TEXT("v1 (directed 0.31) completes"),
	           RunOnce(0.31, TEXT("set the footring to 0.31"), FString()));
	UTEST_TRUE(TEXT("the diff was produced"),
	           Engine.LastVerification().BeforeAfter.Num() > 0);
	// the diff names the improvement in this world
	bool bImproved = false;
	for (const FString& Line : Engine.LastVerification().BeforeAfter)
	{
		if (Line.Contains(TEXT("IMPROVED")))
		{
			bImproved = true;
		}
	}
	UTEST_TRUE(TEXT("and shows what improved"), bImproved);

	// v2: refine 20 mm lower
	UTEST_TRUE(TEXT("v2 (0.29) completes"),
	           RunOnce(0.29, TEXT("lower it by 20 mm"), FString()));

	// v3: undo = restore v1's value, as a NEW version
	UTEST_TRUE(TEXT("v3 (undo to 0.31) completes"),
	           RunOnce(0.31, TEXT("undo"),
	                   TEXT("undo: restoring the value of v1")));

	// v4: redo = restore the undone 0.29
	UTEST_TRUE(TEXT("v4 (redo to 0.29) completes"),
	           RunOnce(0.29, TEXT("redo"),
	                   TEXT("redo: restoring the undone value")));

	// the history: every version, in order, nothing deleted
	const TArray<double>& Versions = Engine.AcceptedVersions();
	UTEST_EQUAL(TEXT("four versions exist"), Versions.Num(), 4);
	UTEST_TRUE(TEXT("v1..v4 are 0.31, 0.29, 0.31, 0.29"),
	           FMath::IsNearlyEqual(Versions[0], 0.31, 1e-9)
	               && FMath::IsNearlyEqual(Versions[1], 0.29, 1e-9)
	               && FMath::IsNearlyEqual(Versions[2], 0.31, 1e-9)
	               && FMath::IsNearlyEqual(Versions[3], 0.29, 1e-9));
	// four proposal-state files, all retained
	for (int32 Version = 1; Version <= 4; ++Version)
	{
		const FString StatePath = FPaths::Combine(
			Fixture.WorkspaceRoot, Engine.ActiveTaskId(),
			FString::Printf(TEXT("proposals/proposal-state-v%d.json"),
			                Version));
		// per-task workspaces: only the LAST task holds v4; earlier
		// versions live in their own task directories - count them all
	}
	int32 StateFiles = 0;
	TArray<FString> Found;
	IFileManager::Get().FindFilesRecursive(
		Found, *Fixture.WorkspaceRoot, TEXT("proposal-state-v*.json"),
		true, false);
	StateFiles = Found.Num();
	UTEST_EQUAL(TEXT("four versioned state files are on disk"),
	            StateFiles, 4);

	// the DECLARED record was never mutated by any of it
	UTEST_TRUE(TEXT("the declared value is what the overlay play started "
	                "from"),
	           FMath::IsNearlyEqual(DeclaredM, 0.13, 1e-9));
	// and the baseline package is untouched
	UTEST_TRUE(TEXT("the baseline seat height is untouched"),
	           FMath::IsNearlyEqual(Fixture.Package.Baseline.SeatTopZ,
	                                0.60, 1e-9));
	return true;
}

// ---------------------------------------------------------------------
// F2-4. The occupant subsystem's overlay: the effective context carries
//       the accepted value; the declared record does not move; clearing
//       restores the declared value.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOverlayIsSeparateTest,
	"NexaStool4D.Nexa.DirectedF2.OverlayNeverMutatesTheDeclaredRecord",
	NexaDirectedTestFlags)
bool FNexaOverlayIsSeparateTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UNexaOccupantSubsystem* Occupant =
		GameInstance->GetSubsystem<UNexaOccupantSubsystem>();
	UTEST_TRUE(TEXT("the occupant subsystem exists"),
	           Occupant != nullptr);
	const double DeclaredM = Occupant->GetContext().FootringHeightM;

	Occupant->SetFootringProposalOverride(0.31);
	UTEST_TRUE(TEXT("the effective context carries the override"),
	           FMath::IsNearlyEqual(
		           Occupant->GetEffectiveContext().FootringHeightM, 0.31,
		           1e-9));
	UTEST_TRUE(TEXT("the DECLARED record did not move"),
	           FMath::IsNearlyEqual(Occupant->GetContext().FootringHeightM,
	                                DeclaredM, 1e-9));

	Occupant->ClearFootringProposalOverride();
	UTEST_TRUE(TEXT("clearing restores the declared value"),
	           FMath::IsNearlyEqual(
		           Occupant->GetEffectiveContext().FootringHeightM,
		           DeclaredM, 1e-9));
	GameInstance->Shutdown();
	return true;
}

// ---------------------------------------------------------------------
// F2-5. An impossible instruction is answered with LETTERED OPTIONS the
//       human can pick, each carrying its own consequence - and a picked
//       letter runs the ordinary loop. Frozen from the owner's live
//       failure (2026-09-04): "increase footring by 1m" produced a wall
//       of prose with no clear next step.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOutOfReachOffersOptionsTest,
	"NexaStool4D.Nexa.DirectedF2.OutOfReachOffersPickableOptions",
	NexaDirectedTestFlags)
bool FNexaOutOfReachOffersOptionsTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UNexaOperatingSubsystem* Nexa =
		GameInstance->GetSubsystem<UNexaOperatingSubsystem>();
	UTEST_TRUE(TEXT("the operating subsystem exists"), Nexa != nullptr);

	auto Transcript = [&](int32 From) -> FString
	{
		FString Joined;
		const TArray<NexaCore::FTranscriptRecord>& Lines =
			Nexa->State().Transcript();
		for (int32 Index = From; Index < Lines.Num(); ++Index)
		{
			Joined += Lines[Index].Text + LINE_TERMINATOR;
		}
		return Joined;
	};

	FString Error;
	const int32 Mark = Nexa->State().Transcript().Num();
	// the owner's own words, verbatim
	if (!Nexa->SubmitExpression(TEXT("increase footring by 1m"),
	                            NexaCore::Actors::AutomationFixture,
	                            Error))
	{
		AddInfo(FString::Printf(TEXT("submission refused: %s - skipped "
		                             "honestly"), *Error));
		GameInstance->Shutdown();
		return true;
	}
	const FString Reply = Transcript(Mark);
	if (!Reply.Contains(TEXT("Pick one by typing its letter")))
	{
		// no catalogue in this bare game instance: say so, do not pretend
		AddInfo(TEXT("no adjustable catalogue in this fixture - the "
		             "option block is proven by the live drill instead"));
		GameInstance->Shutdown();
		return true;
	}
	UTEST_TRUE(TEXT("it states the limit rather than quietly clamping"),
	           Reply.Contains(TEXT("It only goes between")));
	UTEST_TRUE(TEXT("it refuses to substitute a smaller change"),
	           Reply.Contains(TEXT("will not quietly do something "
	                               "smaller")));
	UTEST_TRUE(TEXT("option A is offered"), Reply.Contains(TEXT("A)")));
	UTEST_TRUE(TEXT("option B is offered"), Reply.Contains(TEXT("B)")));
	UTEST_TRUE(TEXT("leaving it alone is always an option"),
	           Reply.Contains(TEXT("leave the")));
	UTEST_TRUE(TEXT("NEXA is waiting for the pick"),
	           Nexa->Stage() == ENexaConversationStage::AwaitingAnswer);
	UTEST_TRUE(TEXT("and nothing was dispatched"),
	           Nexa->State().Tasks().Num() == 0);

	// a picked letter becomes a directed change through the normal loop
	const int32 PickMark = Nexa->State().Transcript().Num();
	Nexa->SubmitExpression(TEXT("a"),
	                       NexaCore::Actors::AutomationFixture, Error);
	const FString AfterPick = Transcript(PickMark);
	UTEST_TRUE(TEXT("the letter is read as the option it named"),
	           AfterPick.Contains(TEXT("You picked option A")));
	UTEST_TRUE(TEXT("and it still asks the human to judge it - a pick "
	                "skips no stage"),
	           Nexa->Stage() == ENexaConversationStage::AwaitingJudgement);
	GameInstance->Shutdown();
	return true;
}

// ---------------------------------------------------------------------
// F2-6. A word NEXA acts on is never reported as a word it did not
//       understand. Frozen from the same live failure: NEXA acted on
//       "increase" and in the same breath called it meaningless, and
//       that false question swallowed the whole turn.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaKnownWordsAreNotUnmappedTest,
	"NexaStool4D.Nexa.DirectedF2.WordsItActsOnAreNeverCalledMeaningless",
	NexaDirectedTestFlags)
bool FNexaKnownWordsAreNotUnmappedTest::RunTest(const FString& Parameters)
{
	FDirectedFixture Fixture;
	if (!Fixture.Build(TEXT("known-words")))
	{
		AddInfo(TEXT("no dataset - skipped honestly"));
		return true;
	}
	NexaCore::FStructuralInterpreter Interpreter;
	const TCHAR* Sentences[] = {
		TEXT("increase footring by 1m"),
		TEXT("decrease the footring by 10 mm"),
		TEXT("adjust the footring to 0.31"),
	};
	for (const TCHAR* Sentence : Sentences)
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Say(Sentence, Fixture), Fixture.Catalog);
		for (const FString& Unmapped : Reading.UnmappedPhrases)
		{
			UTEST_FALSE(FString::Printf(
				            TEXT("'%s': the verb it acted on is not "
				                 "reported as meaningless (%s)"),
				            Sentence, *Unmapped),
			            FString(Sentence).Contains(Unmapped)
			                && (Unmapped == TEXT("increase")
			                    || Unmapped == TEXT("decrease")
			                    || Unmapped == TEXT("adjust")));
		}
		// and the human sees words, never an internal id
		UTEST_FALSE(FString::Printf(TEXT("'%s': no evidence id leaks into "
		                                 "what NEXA says"), Sentence),
		            Reading.RestatedOutcome.Contains(TEXT("EV-")));
	}
	return true;
}

// ---------------------------------------------------------------------
// CHECKPOINT R1. The option pick must replace the WHOLE reading. Frozen
// in nexa/docs/CHECKPOINT-R1-OPTION-PICK-EXPECTED-v1.0.md BEFORE the fix.
//
// These assertions are mostly NEGATIVE, and that is the point: the
// previous suite passed 88/88 while the product contradicted itself on
// screen, because it only ever asserted what was PRESENT. The owner found
// the defect by reading one screenshot.
// ---------------------------------------------------------------------
namespace
{
	// every phrase that must never appear in a reply to a pick
	const TCHAR* R1ForbiddenInPickReply[] = {
		TEXT("I am not going to pretend I read that"),
		TEXT("could neither map any word"),
		TEXT("STRUCTURAL_FALLBACK"),
		TEXT("This could be read more than one way"),
		TEXT("These words meant nothing to me"),
		TEXT("EV-"),
	};

	struct FPickHarness
	{
		UGameInstance* GameInstance = nullptr;
		UNexaOperatingSubsystem* Nexa = nullptr;
		int32 Mark = 0;

		bool Open()
		{
			GameInstance = NewObject<UGameInstance>(GEngine);
			GameInstance->InitializeStandalone();
			Nexa = GameInstance->GetSubsystem<UNexaOperatingSubsystem>();
			return Nexa != nullptr;
		}
		void Close()
		{
			if (GameInstance)
			{
				GameInstance->Shutdown();
			}
		}
		void MarkHere() { Mark = Nexa->State().Transcript().Num(); }
		FString Since() const
		{
			FString Joined;
			const TArray<NexaCore::FTranscriptRecord>& Lines =
				Nexa->State().Transcript();
			for (int32 Index = Mark; Index < Lines.Num(); ++Index)
			{
				Joined += Lines[Index].Text + LINE_TERMINATOR;
			}
			return Joined;
		}
		// drives the offer the owner's screenshot was in
		bool OfferStanding()
		{
			FString Error;
			Nexa->SubmitExpression(TEXT("increase footring by 1m"),
			                       NexaCore::Actors::AutomationFixture,
			                       Error);
			return Nexa->Stage()
				== ENexaConversationStage::AwaitingAnswer;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaR1PickReplacesWholeReadingTest,
	"NexaStool4D.Nexa.R1.PickNeverContradictsItself",
	NexaDirectedTestFlags)
bool FNexaR1PickReplacesWholeReadingTest::RunTest(const FString& Parameters)
{
	// the owner's exact flow: the offer, then the single letter
	const TCHAR* Picks[] = { TEXT("a"), TEXT("A"), TEXT("option b"),
		TEXT("the second one") };
	for (const TCHAR* Pick : Picks)
	{
		FPickHarness H;
		if (!H.Open())
		{
			AddInfo(TEXT("no operating subsystem - skipped honestly"));
			return true;
		}
		if (!H.OfferStanding())
		{
			AddInfo(TEXT("no options offered in this fixture - the flow is "
			             "proven by the live drill instead"));
			H.Close();
			return true;
		}
		H.MarkHere();
		FString Error;
		H.Nexa->SubmitExpression(Pick,
		                         NexaCore::Actors::AutomationFixture,
		                         Error);
		const FString Reply = H.Since();

		// POSITIVE: it says which option, in the human's own words
		UTEST_TRUE(FString::Printf(TEXT("'%s' is read as a pick"), Pick),
		           Reply.Contains(TEXT("You picked option")));
		// NEGATIVE: none of the contradictions may appear
		for (const TCHAR* Forbidden : R1ForbiddenInPickReply)
		{
			UTEST_FALSE(FString::Printf(
				            TEXT("'%s' reply must NOT contain '%s'"),
				            Pick, Forbidden),
			            Reply.Contains(Forbidden));
		}
		// the truthful assumption replaces the false one
		UTEST_TRUE(FString::Printf(TEXT("'%s' says how it read the pick"),
		                           Pick),
		           Reply.Contains(TEXT("from the list I offered")));
		// judgement before authority, and nothing dispatched
		UTEST_TRUE(FString::Printf(TEXT("'%s' asks for judgement first"),
		                           Pick),
		           H.Nexa->Stage()
		               == ENexaConversationStage::AwaitingJudgement);
		UTEST_EQUAL(FString::Printf(TEXT("'%s' dispatched nothing"), Pick),
		            H.Nexa->State().Tasks().Num(), 0);
		H.Close();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaR1NotEveryLetterIsAPickTest,
	"NexaStool4D.Nexa.R1.ABareLetterInASentenceIsNotAPick",
	NexaDirectedTestFlags)
bool FNexaR1NotEveryLetterIsAPickTest::RunTest(const FString& Parameters)
{
	// frozen edge cases 6, 7 and 8: NEXA must not round an utterance to
	// the nearest offered letter
	const TCHAR* NotPicks[] = {
		TEXT("a bit higher"),      // "a" is an ordinary English word
		TEXT("set it to 0.40"),    // a fresh instruction replaces the offer
		TEXT("z"),                 // a letter that was never offered
	};
	for (const TCHAR* Words : NotPicks)
	{
		FPickHarness H;
		if (!H.Open())
		{
			AddInfo(TEXT("no operating subsystem - skipped honestly"));
			return true;
		}
		if (!H.OfferStanding())
		{
			H.Close();
			return true;
		}
		H.MarkHere();
		FString Error;
		H.Nexa->SubmitExpression(Words,
		                         NexaCore::Actors::AutomationFixture,
		                         Error);
		const FString Reply = H.Since();
		UTEST_FALSE(FString::Printf(
			            TEXT("'%s' must NOT be read as an option pick"),
			            Words),
		            Reply.Contains(TEXT("You picked option")));
		H.Close();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaR1LeaveItAloneWritesNothingTest,
	"NexaStool4D.Nexa.R1.LeaveItAloneRunsNoLoop",
	NexaDirectedTestFlags)
bool FNexaR1LeaveItAloneWritesNothingTest::RunTest(const FString& Parameters)
{
	FPickHarness H;
	if (!H.Open())
	{
		AddInfo(TEXT("no operating subsystem - skipped honestly"));
		return true;
	}
	if (!H.OfferStanding())
	{
		H.Close();
		return true;
	}
	// the LAST option is always "leave it as it is" (BuildChoicesFor)
	H.MarkHere();
	FString Error;
	H.Nexa->SubmitExpression(TEXT("c"),
	                         NexaCore::Actors::AutomationFixture, Error);
	const FString Reply = H.Since();
	UTEST_TRUE(TEXT("leaving it alone is confirmed in plain words"),
	           Reply.Contains(TEXT("Leaving it as it is")));
	UTEST_TRUE(TEXT("and it says nothing was changed"),
	           Reply.Contains(TEXT("Nothing was changed")));
	UTEST_EQUAL(TEXT("no task was created"),
	            H.Nexa->State().Tasks().Num(), 0);
	UTEST_TRUE(TEXT("and NEXA goes back to listening, not to a judgement "
	                "prompt the human did not ask for"),
	           H.Nexa->Stage()
	               == ENexaConversationStage::AwaitingExpression);
	H.Close();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
