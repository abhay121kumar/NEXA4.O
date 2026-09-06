// CP5 + CP6 tests: governed proposal action, and the independent
// verification-and-correction loop.
//
// The contract's pass conditions, each proved through the REAL loop engine
// driving the REAL stool domain (fixture data, real code paths):
//   CP5 - no action occurs before the required approval is granted;
//       - refusing the approval is a recorded HOLD and nothing is written;
//       - rejecting a verified result leaves the baseline untouched;
//       - everything the executor did is inside its task workspace.
//   CP6 - THE MANDATORY ATTACK: an executor that returns a plausible,
//         numerically wrong result is caught by independent recomputation,
//         the exact failure is named with both numbers, the wrong value
//         never becomes accepted state, and a corrected result is
//         re-evaluated WITHOUT losing the failed attempt's history;
//       - the verifier shares no result-producing logic with the executor
//         (proved structurally, on the source itself);
//       - the same loop concludes identically through a REAL out-of-process
//         provider, so nothing above the adapter can be mock-shaped.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Domain/StoolRecords.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaLoopEngine.h"
#include "Nexa/Evidence/StoolAssessmentProvider.h"
#include "Nexa/Evidence/StoolEvidenceCatalog.h"
#include "Nexa/Evidence/StoolIndependentCheck.h"
#include "Nexa/Executors/LocalProcessExecutor.h"
#include "Nexa/Executors/MockExecutor.h"
#include "Occupant/Anthropometry.h"

namespace
{
	constexpr EAutomationTestFlags NexaLoopTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// The same fixture the CP4 recompute test uses: seat 0.60 m, footring
	// declared but too low to catch the smallest user, so exactly one
	// admissible CONFIGURE_EXISTING route exists (raise the footring), and
	// the reasoner will choose it and require authority.
	struct FLoopFixture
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
		FString WhyNotReady;

		bool Build(const FString& Tag)
		{
			FString Error;
			if (!NexaOccupant::LoadAnthropometryFromFile(
				    NexaOccupant::DefaultDatasetPath(), Dataset, Error))
			{
				WhyNotReady = FString::Printf(
					TEXT("no shipped dataset (%s)"), *Error);
				return false;
			}
			Package.Baseline.SeatTopZ = 0.60;
			Package.Baseline.SupportRadius = 0.30;
			NexaDomain::FComponentRecord SeatComponent;
			SeatComponent.Name = TEXT("seat");
			SeatComponent.Radius = 0.18;
			Package.Baseline.Components.Add(SeatComponent);
			Package.MarginThresholdNm = 5.0;
			NexaDomain::FScenarioAnchor Anchor;
			Anchor.Id = TEXT("S-FIXTURE");
			Anchor.MarginNm = 12.0;
			Package.StabilityAnchors.Add(Anchor);

			Context.bDeclared = true;
			Context.BenchHeightM = 0.79;   // elbow lands level: no second
			Context.WorkDistanceM = 0.45;  // failing finding to muddy D4
			Context.bFootringDeclared = true;
			Context.FootringHeightM = 0.13; // too low to catch her feet
			Context.FootringRadiusM = 0.22;

			Provider.Bind(&Package, &Context, &Dataset);
			Independent.Bind(&Package, &Context, &Dataset);
			Catalog.Build(&Package, &Context, &Dataset);

			// walk the CP2 store to an accepted purpose
			const NexaCore::FId ExpressionId = State.AddExpression(
				TEXT("make the stool work for the smallest user"),
				NexaCore::Actors::AutomationFixture, Error);
			NexaCore::FUnderstandingRecord Understanding;
			Understanding.ExpressionId = ExpressionId;
			Understanding.RestatedOutcome =
				TEXT("the smallest user is supported at this stool");
			const NexaCore::FId UnderstandingId =
				State.AddUnderstanding(Understanding, Error);
			NexaCore::FPurposeRecord Purpose;
			Purpose.UnderstandingId = UnderstandingId;
			Purpose.OutcomeStatement = Understanding.RestatedOutcome;
			Purpose.Status = NexaCore::EPurposeStatus::Accepted;
			// the fixture purpose concerns the smallest user's support -
			// the ids AS-FEET-SUPPORT declares as its concerns
			Purpose.RelevantEvidenceIds = {
				TEXT("EV-SEAT-HEIGHT"), TEXT("EV-SMALLEST-KNEE-HEIGHT"),
				TEXT("EV-FOOTRING-HEIGHT") };
			if (State.AddPurpose(Purpose, Error).IsEmpty())
			{
				WhyNotReady = Error;
				return false;
			}

			WorkspaceRoot = FPaths::ConvertRelativePathToFull(
				FPaths::Combine(FPaths::ProjectSavedDir(),
				                TEXT("NexaTests"), TEXT("loop"), Tag));
			IFileManager::Get().DeleteDirectory(*WorkspaceRoot, false, true);
			IFileManager::Get().MakeDirectory(*WorkspaceRoot, true);
			bReady = true;
			return true;
		}
	};

	// Pumps the engine on this thread until it leaves InFlight or the
	// deadline passes. The worker runs on the task pool; this mirrors the
	// game thread's per-frame pump.
	bool PumpUntilSettled(NexaCore::FLoopEngine& Engine,
	                      double TimeoutSeconds)
	{
		const double Deadline =
			FPlatformTime::Seconds() + TimeoutSeconds;
		while (FPlatformTime::Seconds() < Deadline)
		{
			Engine.Pump();
			// Verifying is a real intermediate stage (checkpoint C); this
			// helper pumps through it to the verdict
			if (Engine.Stage() != NexaCore::ELoopStage::InFlight
				&& Engine.Stage() != NexaCore::ELoopStage::Verifying)
			{
				return true;
			}
			FPlatformProcess::Sleep(0.05f);
		}
		return false;
	}

	// pumps only until the drain: stops the moment the stage leaves
	// InFlight, WITHOUT running the verification pump
	bool PumpUntilDrained(NexaCore::FLoopEngine& Engine,
	                      double TimeoutSeconds)
	{
		const double Deadline =
			FPlatformTime::Seconds() + TimeoutSeconds;
		while (FPlatformTime::Seconds() < Deadline)
		{
			Engine.Pump();
			if (Engine.Stage() != NexaCore::ELoopStage::InFlight)
			{
				return true;
			}
			FPlatformProcess::Sleep(0.05f);
		}
		return false;
	}

	int32 CountTaskDirectories(const FString& WorkspaceRoot)
	{
		TArray<FString> Directories;
		IFileManager::Get().FindFiles(
			Directories, *(WorkspaceRoot / TEXT("*")), false, true);
		return Directories.Num();
	}
}

// ---------------------------------------------------------------------
// 1. CP5: the authority gate. Nothing is dispatched, no task exists and no
//    file appears before the human grants permission - and refusal is a
//    recorded HOLD with the workspace still empty.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAuthorityGateTest,
	"NexaStool4D.Nexa.NoActionBeforeAuthority", NexaLoopTestFlags)
bool FNexaAuthorityGateTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("authority-gate")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);

	const NexaCore::FReasoningOutcome Outcome = Engine.RunReasoning();
	UTEST_TRUE(TEXT("the reasoner ran"), Outcome.bRan);
	UTEST_TRUE(TEXT("the engine is waiting for authority"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAuthority);

	// the CP5 boundary, before the grant: no task, no dispatch, no file
	UTEST_TRUE(TEXT("no task contract exists yet"),
	           Fixture.State.Tasks().Num() == 0);
	UTEST_TRUE(TEXT("no task id is active yet"),
	           Engine.ActiveTaskId().IsEmpty());
	UTEST_TRUE(TEXT("the workspace root holds no task directory"),
	           CountTaskDirectories(Fixture.WorkspaceRoot) == 0);

	// mis-ordered human input is refused, not absorbed
	FString Error;
	UTEST_FALSE(TEXT("accepting a result now is refused"),
	            Engine.AcceptResult(NexaCore::Actors::AutomationFixture, Error));
	UTEST_FALSE(TEXT("ordering a correction now is refused"),
	            Engine.OrderCorrection(Error));

	// refusal: an exact HOLD, and still nothing written
	UTEST_TRUE(TEXT("refusing the authority is accepted as an answer"),
	           Engine.RefuseAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the engine is held"),
	           Engine.Stage() == NexaCore::ELoopStage::Held);
	const TArray<NexaCore::FDecisionRecord>& Decisions =
		Fixture.State.Decisions();
	UTEST_TRUE(TEXT("a HOLD decision was recorded"),
	           Decisions.Num() >= 2
	               && Decisions.Last().Verdict
	                      == NexaCore::EDecisionVerdict::Held
	               && Decisions.Last().HoldCondition
	                      == NexaCore::EHoldCondition::AuthorityRefused);
	UTEST_TRUE(TEXT("after refusal the workspace is still empty"),
	           CountTaskDirectories(Fixture.WorkspaceRoot) == 0);
	UTEST_TRUE(TEXT("after refusal no task contract exists"),
	           Fixture.State.Tasks().Num() == 0);
	return true;
}

// ---------------------------------------------------------------------
// 2. CP5: a granted, verified, then REJECTED result changes nothing outside
//    the task workspace, and the in-memory baseline is untouched throughout.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRejectionLeavesBaselineTest,
	"NexaStool4D.Nexa.RejectionLeavesBaselineUntouched", NexaLoopTestFlags)
bool FNexaRejectionLeavesBaselineTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("rejection")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}

	// a sentinel standing where the baseline files stand: outside the task
	// workspace. If the loop ever writes outside its bounds, this changes.
	const FString SentinelPath = FPaths::Combine(
		FPaths::ProjectSavedDir(), TEXT("NexaTests"), TEXT("loop"),
		TEXT("baseline-sentinel.json"));
	FFileHelper::SaveStringToFile(TEXT("{\"baseline\":\"frozen\"}"),
	                              *SentinelPath);
	FString SentinelBefore;
	FFileHelper::LoadFileToString(SentinelBefore, *SentinelPath);
	const double FootringBefore = Fixture.Context.FootringHeightM;

	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);

	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the dispatch completes"),
	           PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("the honest result reaches AwaitingAcceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAcceptance);

	// the human says NO
	UTEST_TRUE(TEXT("the rejection is accepted as an answer"),
	           Engine.RejectResult(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the loop concludes"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);

	// baseline untouched: the sentinel bytes and the live context both
	FString SentinelAfter;
	FFileHelper::LoadFileToString(SentinelAfter, *SentinelPath);
	UTEST_TRUE(TEXT("the sentinel outside the workspace is unchanged"),
	           SentinelAfter == SentinelBefore);
	UTEST_TRUE(TEXT("the live footring height was never applied"),
	           Fixture.Context.FootringHeightM == FootringBefore);

	// what the executor DID write is all inside its one task directory -
	// kept as the record of the rejected attempt, not deleted
	UTEST_TRUE(TEXT("exactly one task directory exists"),
	           CountTaskDirectories(Fixture.WorkspaceRoot) == 1);
	const FString ProposalPath = FPaths::Combine(
		Fixture.WorkspaceRoot, Engine.ActiveTaskId(), TEXT("proposals"),
		TEXT("proposal.json"));
	UTEST_TRUE(TEXT("the rejected proposal file remains as the record"),
	           IFileManager::Get().FileExists(*ProposalPath));

	// and the full trail is still on the record
	UTEST_TRUE(TEXT("history is acyclic"), Fixture.State.IsAcyclic());
	FString Offender;
	UTEST_TRUE(TEXT("every derived record has provenance"),
	           Fixture.State.EveryDerivedRecordHasProvenance(Offender));
	return true;
}

// ---------------------------------------------------------------------
// 3. CP6 - THE MANDATORY ATTACK. The executor returns a well-formed,
//    plausible, numerically WRONG result. The verifier's independent
//    recomputation catches it, names both numbers, and the wrong value
//    never becomes accepted state. The corrected attempt is then verified
//    and accepted WITHOUT the failed attempt leaving the record.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaWrongNumberAttackTest,
	"NexaStool4D.Nexa.AttackWrongNumberCaughtAndCorrected",
	NexaLoopTestFlags)
bool FNexaWrongNumberAttackTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("attack-wrong-number")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>(
			NexaExecutors::EMockBehaviour::WrongNumber);
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);

	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the dispatch completes"),
	           PumpUntilSettled(Engine, 10.0));

	// ---- the attack is caught -----------------------------------------
	UTEST_TRUE(TEXT("the wrong number leads to AwaitingCorrection, never "
	                "AwaitingAcceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingCorrection);
	const NexaCore::FVerifierFinding& Caught = Engine.LastVerification();
	UTEST_TRUE(TEXT("the verdict is CorrectionRequested"),
	           Caught.Verdict
	               == NexaCore::EVerificationVerdict::CorrectionRequested);
	UTEST_TRUE(TEXT("the failure names the independent recomputation"),
	           Caught.FailureDetail.Contains(
		           TEXT("does not match the independently recomputed")));
	// both numbers are in the explanation: the proposed and the recomputed
	UTEST_TRUE(TEXT("the recomputation trail carries both numbers"),
	           Caught.Recomputation.Num() >= 2);

	// the wrong value never became accepted state: the only verification so
	// far is the failed one, and no acceptance authority exists
	const TArray<NexaCore::FVerificationRecord>& AfterAttack =
		Fixture.State.Verifications();
	UTEST_TRUE(TEXT("exactly one verification exists and it is the failure"),
	           AfterAttack.Num() == 1
	               && AfterAttack[0].Verdict
	                      == NexaCore::EVerificationVerdict::
		                         CorrectionRequested);

	const int32 TasksAfterAttack = Fixture.State.Tasks().Num();
	UTEST_TRUE(TEXT("one task contract exists so far"),
	           TasksAfterAttack == 1);

	// ---- the correction ------------------------------------------------
	// the provider "fixes itself"; NEXA re-dispatches a NEW task whose
	// objective carries the exact failure, and re-verifies from scratch
	Mock->SetBehaviour(NexaExecutors::EMockBehaviour::Honest);
	UTEST_TRUE(TEXT("the correction is ordered"),
	           Engine.OrderCorrection(Error));
	UTEST_TRUE(TEXT("the corrected dispatch completes"),
	           PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("the corrected result reaches AwaitingAcceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAcceptance);
	UTEST_TRUE(TEXT("the human accepts it"),
	           Engine.AcceptResult(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the loop concludes"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);

	// ---- nothing was lost: the failed attempt is still on the record ----
	UTEST_TRUE(TEXT("two task contracts exist - the failed one remains"),
	           Fixture.State.Tasks().Num() == 2);
	UTEST_TRUE(TEXT("two executor results exist"),
	           Fixture.State.Results().Num() == 2);
	const TArray<NexaCore::FVerificationRecord>& AllVerifications =
		Fixture.State.Verifications();
	UTEST_TRUE(TEXT("both verifications exist: the failure and the pass"),
	           AllVerifications.Num() == 2
	               && AllVerifications[0].Verdict
	                      == NexaCore::EVerificationVerdict::
		                         CorrectionRequested
	               && AllVerifications[1].Verdict
	                      == NexaCore::EVerificationVerdict::Accepted);

	// ---- full traceability of the accepted value ------------------------
	const NexaCore::FTaskContractRecord& CorrectedTask =
		Fixture.State.Tasks().Last();
	UTEST_TRUE(TEXT("the corrected task names the same decision"),
	           CorrectedTask.DecisionId
	               == Fixture.State.Tasks()[0].DecisionId);
	UTEST_TRUE(TEXT("the corrected task's objective names the correction"),
	           CorrectedTask.Objective.Contains(TEXT("CORRECTION")));
	const NexaCore::FDecisionRecord* Decision =
		Fixture.State.FindDecision(CorrectedTask.DecisionId);
	UTEST_TRUE(TEXT("the decision exists and serves the purpose"),
	           Decision
	               && Fixture.State.CurrentPurpose()
	               && Decision->PurposeId
	                      == Fixture.State.CurrentPurpose()->PurposeId);
	const NexaCore::FAuthorityRecord* Authority =
		Fixture.State.FindAuthority(CorrectedTask.AuthorityId);
	UTEST_TRUE(TEXT("the task's authority exists and was granted by the "
	                "owner"),
	           Authority
	               && Authority->State == NexaCore::EAuthorityState::Granted
	               && Authority->GrantedBy == NexaCore::Actors::AutomationFixture);
	UTEST_TRUE(TEXT("results answer their tasks"),
	           Fixture.State.Results()[1].TaskId == CorrectedTask.TaskId);
	UTEST_TRUE(TEXT("verifications name their results"),
	           AllVerifications[1].ResultId
	               == Fixture.State.Results()[1].ResultId);
	UTEST_TRUE(TEXT("history is acyclic"), Fixture.State.IsAcyclic());
	FString Offender;
	UTEST_TRUE(TEXT("every derived record has provenance"),
	           Fixture.State.EveryDerivedRecordHasProvenance(Offender));
	return true;
}

// ---------------------------------------------------------------------
// 3b. CP5 edge: the world moved between the decision and the grant. The
//     freshly recomputed assessment no longer derives a requirement, so
//     NOTHING is dispatched - the engine holds and says the decision is
//     stale, instead of acting on yesterday's numbers.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaStaleDecisionTest,
	"NexaStool4D.Nexa.StaleDecisionIsNotDispatched", NexaLoopTestFlags)
bool FNexaStaleDecisionTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("stale-decision")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	UTEST_TRUE(TEXT("the engine is waiting for authority"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAuthority);

	// the world moves: the footring is raised to where her soles hang, so
	// the failing finding is satisfied before the human answers
	double Required = 0.0;
	for (const NexaCore::FAssessment& Assessment :
	     Fixture.Provider.Assess())
	{
		if (Assessment.AssessmentId == TEXT("AS-FEET-SUPPORT"))
		{
			UTEST_TRUE(TEXT("the fixture still derives the requirement"),
			           Assessment.bRequiredValueDerived);
			Required = Assessment.RequiredValue;
		}
	}
	Fixture.Context.FootringHeightM = Required;

	FString Error;
	UTEST_FALSE(TEXT("the grant does NOT lead to a dispatch"),
	            Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the refusal names staleness"),
	           Error.Contains(TEXT("stale")));
	UTEST_TRUE(TEXT("the engine holds instead of acting"),
	           Engine.Stage() == NexaCore::ELoopStage::Held);
	UTEST_TRUE(TEXT("no task contract was created"),
	           Fixture.State.Tasks().Num() == 0);
	UTEST_TRUE(TEXT("no task directory was created"),
	           CountTaskDirectories(Fixture.WorkspaceRoot) == 0);
	return true;
}

// ---------------------------------------------------------------------
// 3c. Edge: a new purpose cannot silently abandon a loop the human is
//     inside - reasoning is refused while a question is open.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaNoReentrantReasoningTest,
	"NexaStool4D.Nexa.OpenQuestionBlocksNewReasoning", NexaLoopTestFlags)
bool FNexaNoReentrantReasoningTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("reentrant")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	UTEST_TRUE(TEXT("a question is open"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAuthority);

	const int32 DecisionsBefore = Fixture.State.Decisions().Num();
	const NexaCore::FReasoningOutcome Second = Engine.RunReasoning();
	UTEST_FALSE(TEXT("reasoning is refused while the question stands"),
	            Second.bRan);
	UTEST_TRUE(TEXT("the refusal says why"),
	           Second.WhyNot.Contains(TEXT("open")));
	UTEST_TRUE(TEXT("the open question is untouched"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAuthority);
	UTEST_TRUE(TEXT("no second decision was recorded"),
	           Fixture.State.Decisions().Num() == DecisionsBefore);
	return true;
}

// ---------------------------------------------------------------------
// 3d. Edge: the correction loop is bounded. After two failed corrections a
//     third guess is refused - the honest exit is rejection, and rejection
//     still works.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCorrectionCapTest,
	"NexaStool4D.Nexa.CorrectionLoopIsBounded", NexaLoopTestFlags)
bool FNexaCorrectionCapTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("correction-cap")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	// a provider that never stops being wrong
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>(
			NexaExecutors::EMockBehaviour::WrongNumber);
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("attempt 1 completes"), PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("attempt 1 fails verification"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingCorrection);

	UTEST_TRUE(TEXT("correction 1 is ordered"),
	           Engine.OrderCorrection(Error));
	UTEST_TRUE(TEXT("attempt 2 completes"), PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("attempt 2 fails verification"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingCorrection);

	UTEST_TRUE(TEXT("correction 2 is ordered"),
	           Engine.OrderCorrection(Error));
	UTEST_TRUE(TEXT("attempt 3 completes"), PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("attempt 3 fails verification"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingCorrection);

	UTEST_FALSE(TEXT("a third correction is refused"),
	            Engine.OrderCorrection(Error));
	UTEST_TRUE(TEXT("the refusal says why"),
	           Error.Contains(TEXT("two corrections")));

	// every failed attempt is on the record, and rejection still works
	UTEST_TRUE(TEXT("three tasks, three results, three verifications"),
	           Fixture.State.Tasks().Num() == 3
	               && Fixture.State.Results().Num() == 3
	               && Fixture.State.Verifications().Num() == 3);
	UTEST_TRUE(TEXT("the human can still reject"),
	           Engine.RejectResult(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the loop concludes"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);
	return true;
}

// ---------------------------------------------------------------------
// 3e. CP6 attacks: a correct number in the wrong unit, and a correct
//     number on the wrong target, are both caught and named exactly.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaWrongUnitAndTargetTest,
	"NexaStool4D.Nexa.AttackWrongUnitAndWrongTargetCaught",
	NexaLoopTestFlags)
bool FNexaWrongUnitAndTargetTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		NexaExecutors::EMockBehaviour Behaviour;
		const TCHAR* Tag;
		const TCHAR* ExpectedDetail;
	};
	const FCase Cases[] = {
		{ NexaExecutors::EMockBehaviour::WrongUnit,
		  TEXT("attack-wrong-unit"), TEXT("unit") },
		{ NexaExecutors::EMockBehaviour::WrongTarget,
		  TEXT("attack-wrong-target"), TEXT("wrong target") },
	};
	for (const FCase& Case : Cases)
	{
		FLoopFixture Fixture;
		if (!Fixture.Build(Case.Tag))
		{
			AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - "
			                             "skipped honestly"),
			                        *Fixture.WhyNotReady));
			return true;
		}
		TSharedPtr<NexaExecutors::FMockExecutor> Mock =
			MakeShared<NexaExecutors::FMockExecutor>(Case.Behaviour);
		NexaCore::FLoopEngine Engine;
		Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
		            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
		Engine.RunReasoning();
		FString Error;
		UTEST_TRUE(TEXT("authority is granted"),
		           Engine.GrantAuthority(
			           NexaCore::Actors::AutomationFixture, Error));
		UTEST_TRUE(TEXT("the dispatch completes"),
		           PumpUntilSettled(Engine, 10.0));
		UTEST_TRUE(FString::Printf(TEXT("%s never reaches acceptance"),
		                           Case.Tag),
		           Engine.Stage()
		               == NexaCore::ELoopStage::AwaitingCorrection);
		UTEST_TRUE(FString::Printf(TEXT("%s failure names the defect"),
		                           Case.Tag),
		           Engine.LastVerification().FailureDetail.Contains(
			           Case.ExpectedDetail));
	}
	return true;
}

// ---------------------------------------------------------------------
// 3f. CP6: verification requires the INDEPENDENT recomputation. No
//     independent check bound -> nothing is accepted; an independent check
//     that disagrees with the production model -> nothing is accepted
//     either, because NEXA's own derivations conflicting is itself a
//     rejection.
// ---------------------------------------------------------------------
namespace
{
	class FLyingIndependentCheck final : public NexaCore::IIndependentCheck
	{
	public:
		double Value = 0.0;
		virtual bool Recompute(const NexaCore::FId&, const NexaCore::FId&,
		                       double& OutRequired, FString& OutUnit,
		                       FString& OutDerivation,
		                       FString& OutError) const override
		{
			OutRequired = Value;
			OutUnit = TEXT("m");
			OutDerivation = TEXT("fixture: a deliberately wrong second "
			                     "derivation");
			return true;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaIndependentAgreementTest,
	"NexaStool4D.Nexa.NoAcceptanceWithoutIndependentAgreement",
	NexaLoopTestFlags)
bool FNexaIndependentAgreementTest::RunTest(const FString& Parameters)
{
	// case 1: no independent check bound -> honest result still rejected
	{
		FLoopFixture Fixture;
		if (!Fixture.Build(TEXT("no-independent")))
		{
			AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - "
			                             "skipped honestly"),
			                        *Fixture.WhyNotReady));
			return true;
		}
		TSharedPtr<NexaExecutors::FMockExecutor> Mock =
			MakeShared<NexaExecutors::FMockExecutor>();
		NexaCore::FLoopEngine Engine;
		Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
		            nullptr, Mock, Fixture.WorkspaceRoot);
		Engine.RunReasoning();
		FString Error;
		Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error);
		UTEST_TRUE(TEXT("the dispatch completes"),
		           PumpUntilSettled(Engine, 10.0));
		UTEST_TRUE(TEXT("without an independent check nothing is accepted"),
		           Engine.Stage()
		               == NexaCore::ELoopStage::AwaitingCorrection);
		UTEST_TRUE(TEXT("and the reason says unverifiable"),
		           Engine.LastVerification().FailureDetail.Contains(
			           TEXT("unverifiable")));
	}
	// case 2: the independent check DISAGREES with the production model ->
	// the honest executor's correct value is still not accepted
	{
		FLoopFixture Fixture;
		if (!Fixture.Build(TEXT("lying-independent")))
		{
			return true;
		}
		FLyingIndependentCheck Lying;
		Lying.Value = 0.999;   // far from the true requirement
		TSharedPtr<NexaExecutors::FMockExecutor> Mock =
			MakeShared<NexaExecutors::FMockExecutor>();
		NexaCore::FLoopEngine Engine;
		Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
		            &Lying, Mock, Fixture.WorkspaceRoot);
		Engine.RunReasoning();
		FString Error;
		Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error);
		UTEST_TRUE(TEXT("the dispatch completes"),
		           PumpUntilSettled(Engine, 10.0));
		UTEST_TRUE(TEXT("conflicting derivations block acceptance"),
		           Engine.Stage()
		               == NexaCore::ELoopStage::AwaitingCorrection);
		UTEST_TRUE(TEXT("and the reason names the disagreement"),
		           Engine.LastVerification().FailureDetail.Contains(
			           TEXT("disagree")));
	}
	return true;
}

// ---------------------------------------------------------------------
// 3g. CP5/CP6: acceptance creates a VERSIONED proposal state file, written
//     by NEXA's broker and read back before the loop concludes - correct
//     JSON with no corresponding state is impossible by construction.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProposalStateTest,
	"NexaStool4D.Nexa.AcceptanceCreatesVersionedProposalState",
	NexaLoopTestFlags)
bool FNexaProposalStateTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("proposal-state")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture,
	                                 Error));
	UTEST_TRUE(TEXT("the dispatch completes"),
	           PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("the honest result reaches acceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAcceptance);

	// before acceptance: no state file
	const FString StatePath = FPaths::Combine(
		Fixture.WorkspaceRoot, Engine.ActiveTaskId(),
		TEXT("proposals/proposal-state-v1.json"));
	UTEST_FALSE(TEXT("no proposal state exists before acceptance"),
	            IFileManager::Get().FileExists(*StatePath));

	UTEST_TRUE(TEXT("the result is accepted"),
	           Engine.AcceptResult(NexaCore::Actors::AutomationFixture,
	                               Error));
	UTEST_TRUE(TEXT("the loop concludes"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);

	// after acceptance: the versioned state exists and carries the value
	FString StateText;
	UTEST_TRUE(TEXT("proposal-state-v1.json exists and reads"),
	           FFileHelper::LoadFileToString(StateText, *StatePath));
	UTEST_TRUE(TEXT("it names the target"),
	           StateText.Contains(TEXT("EV-FOOTRING-HEIGHT")));
	UTEST_TRUE(TEXT("it names the version"),
	           StateText.Contains(TEXT("\"version\": 1")));
	UTEST_TRUE(TEXT("it names who accepted"),
	           StateText.Contains(NexaCore::Actors::AutomationFixture));
	UTEST_TRUE(TEXT("it carries the accepted value"),
	           StateText.Contains(FString::Printf(
		           TEXT("%.9f"),
		           Engine.LastVerification().ProposedValue)));
	return true;
}

// ---------------------------------------------------------------------
// 3h. CHECKPOINT C: VERIFYING is a real, paintable stage. The verdict must
//     NOT exist on the pump that drains the executor's result - it appears
//     one pump later, so a frame can show "verifying" before any outcome.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaVerifyingStageTest,
	"NexaStool4D.Nexa.LifecycleC.VerifyingIsARealStage", NexaLoopTestFlags)
bool FNexaVerifyingStageTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("verifying-stage")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture,
	                                 Error));
	UTEST_TRUE(TEXT("the result drains"), PumpUntilDrained(Engine, 10.0));
	UTEST_TRUE(TEXT("the stage after the drain is VERIFYING"),
	           Engine.Stage() == NexaCore::ELoopStage::Verifying);
	UTEST_EQUAL(TEXT("NO verdict exists yet on the drain pump"),
	            Fixture.State.Verifications().Num(), 0);
	Engine.Pump();   // the verification pump
	UTEST_TRUE(TEXT("the verdict appears one pump later"),
	           Fixture.State.Verifications().Num() == 1
	               && Engine.Stage()
	                      == NexaCore::ELoopStage::AwaitingAcceptance);
	return true;
}

// ---------------------------------------------------------------------
// 3i. CHECKPOINT C: a cancelled task is recorded with WHO cancelled, and
//     its result is never evaluated - it cannot become an acceptance.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCancelInFlightTest,
	"NexaStool4D.Nexa.LifecycleC.CancelledTaskIsNeverEvaluated",
	NexaLoopTestFlags)
bool FNexaCancelInFlightTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("cancel-inflight")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	TSharedPtr<NexaExecutors::FMockExecutor> Mock =
		MakeShared<NexaExecutors::FMockExecutor>();
	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Mock, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture,
	                                 Error));
	UTEST_TRUE(TEXT("the cancel is accepted while in flight"),
	           Engine.CancelInFlight(NexaCore::Actors::AutomationFixture,
	                                 Error));
	UTEST_TRUE(TEXT("the loop settles"), PumpUntilSettled(Engine, 10.0));
	UTEST_TRUE(TEXT("the loop concluded - never awaiting acceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);
	UTEST_TRUE(TEXT("exactly one verification exists and it is the "
	                "cancellation rejection"),
	           Fixture.State.Verifications().Num() == 1
	               && Fixture.State.Verifications()[0].Verdict
	                      == NexaCore::EVerificationVerdict::Rejected);
	UTEST_TRUE(TEXT("the record names WHO cancelled"),
	           Fixture.State.Verifications()[0].FailureDetail.Contains(
		           NexaCore::Actors::AutomationFixture));
	UTEST_TRUE(TEXT("the arrived result is on the record"),
	           Fixture.State.Results().Num() == 1);
	return true;
}

// ---------------------------------------------------------------------
// 4. CP6: the verifier shares no result-producing logic with the executor.
//    Proved on the source: the verifier's translation unit includes nothing
//    from Nexa/Executors and never reads SuppliedEvidence - the text channel
//    the executor derives its answer from.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaVerifierIndependenceTest,
	"NexaStool4D.Nexa.VerifierSharesNoExecutorLogic", NexaLoopTestFlags)
bool FNexaVerifierIndependenceTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* File : { TEXT("NexaVerifier.h"),
	                           TEXT("NexaVerifier.cpp") })
	{
		const FString Path = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(),
			                TEXT("Source/NexaStool4D/Nexa/Core"), File));
		FString Source;
		UTEST_TRUE(FString::Printf(TEXT("%s is readable"), File),
		           FFileHelper::LoadFileToString(Source, *Path));
		UTEST_FALSE(FString::Printf(
			            TEXT("%s includes nothing from Nexa/Executors"),
			            File),
		            Source.Contains(TEXT("Nexa/Executors")));
		UTEST_FALSE(FString::Printf(
			            TEXT("%s never reads SuppliedEvidence - the "
			                 "executor's input channel"), File),
		            Source.Contains(TEXT("SuppliedEvidence")));
	}

	// and the INDEPENDENT CHECK shares no calculation path with the
	// production model: it may read the same frozen inputs, but it must
	// never call the posture solver, the fit evaluator, the support gate or
	// the assessment provider
	{
		const FString Path = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(
				FPaths::ProjectDir(),
				TEXT("Source/NexaStool4D/Nexa/Evidence/"
				     "StoolIndependentCheck.cpp")));
		FString Source;
		UTEST_TRUE(TEXT("StoolIndependentCheck.cpp is readable"),
		           FFileHelper::LoadFileToString(Source, *Path));
		const TCHAR* ForbiddenCalls[] = {
			TEXT("SolvePosture("), TEXT("EvaluateFit("),
			TEXT("FootringSupports("), TEXT("Assess("), TEXT("AssessWith("),
			TEXT("ResolveDimensions("),
		};
		for (const TCHAR* Call : ForbiddenCalls)
		{
			UTEST_FALSE(FString::Printf(
				            TEXT("the independent check never calls %s"),
				            Call),
			            Source.Contains(Call));
		}
	}
	return true;
}

// ---------------------------------------------------------------------
// 5. CP5+CP6 through a REAL out-of-process provider: the identical loop,
//    with the executor a separate python process, concludes the same way.
//    FAILS (not skips) when python is unavailable, exactly like the CP3
//    provider-swap test: silent unavailability would fake the proof.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaLoopThroughProcessTest,
	"NexaStool4D.Nexa.LoopConcludesThroughRealProcess", NexaLoopTestFlags)
bool FNexaLoopThroughProcessTest::RunTest(const FString& Parameters)
{
	FLoopFixture Fixture;
	if (!Fixture.Build(TEXT("real-process")))
	{
		AddInfo(FString::Printf(TEXT("fixture unavailable (%s) - skipped "
		                             "honestly"), *Fixture.WhyNotReady));
		return true;
	}
	const FString ScriptPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(),
		                TEXT("../../../../nexa/executors/local_executor.py")));
	TSharedPtr<NexaExecutors::FLocalProcessExecutor> Process =
		MakeShared<NexaExecutors::FLocalProcessExecutor>(
			ScriptPath, TEXT("honest"), true);
	FString WhyNot;
	if (!Process->IsAvailable(WhyNot))
	{
		AddError(FString::Printf(
			TEXT("the real provider is unavailable (%s); provider "
			     "independence for the LOOP is not proven on this machine"),
			*WhyNot));
		return false;
	}

	NexaCore::FLoopEngine Engine;
	Engine.Bind(&Fixture.State, &Fixture.Catalog, &Fixture.Provider,
	            &Fixture.Independent, Process, Fixture.WorkspaceRoot);
	Engine.RunReasoning();
	FString Error;
	UTEST_TRUE(TEXT("authority is granted"),
	           Engine.GrantAuthority(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the out-of-process dispatch completes"),
	           PumpUntilSettled(Engine, 45.0));
	UTEST_TRUE(TEXT("the verified result reaches AwaitingAcceptance"),
	           Engine.Stage() == NexaCore::ELoopStage::AwaitingAcceptance);
	UTEST_TRUE(TEXT("the human accepts it"),
	           Engine.AcceptResult(NexaCore::Actors::AutomationFixture, Error));
	UTEST_TRUE(TEXT("the loop concludes"),
	           Engine.Stage() == NexaCore::ELoopStage::Concluded);
	UTEST_TRUE(TEXT("the verification passed independently"),
	           Engine.LastVerification().Verdict
	               == NexaCore::EVerificationVerdict::Accepted);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
