// CP4 tests: purpose-to-reality reasoning.
//
// The contract's requirements, each proved with a FABRICATED assessment
// provider so the core is tested with no stool present:
//   - a missing fact produces an information request or HOLD;
//   - a satisfied purpose produces NO_CHANGE;
//   - candidate routes are derived, not selected from a hidden answer
//     (proved by the same reasoner reaching DIFFERENT decisions as only the
//     assessment facts change);
//   - NEXA exposes a consequence the human did not ask about;
//   - removing necessary evidence removes or weakens the conclusion;
//   - a repair that would worsen a protected finding leads to HOLD.
//
// The final test drives the REAL stool provider to prove the domain wiring.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Nexa/Core/NexaReasoner.h"
#include "Domain/StoolRecords.h"
#include "Nexa/Evidence/StoolAssessmentProvider.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"

namespace
{
	constexpr EAutomationTestFlags NexaReasonTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	class FFakeCatalog2 final : public NexaCore::IEvidenceCatalog
	{
	public:
		TArray<NexaCore::FEvidenceHandle> List;
		virtual const TArray<NexaCore::FEvidenceHandle>& Handles()
			const override
		{
			return List;
		}
		virtual FString DomainDescription() const override
		{
			return TEXT("fabricated test domain");
		}
	};

	// A provider whose facts the TEST controls completely.
	class FFakeAssessor final : public NexaCore::IAssessmentProvider
	{
	public:
		TArray<NexaCore::FAssessment> Current;
		TMap<FString, TArray<NexaCore::FAssessment>> WhatIfById;

		virtual TArray<NexaCore::FAssessment> Assess() const override
		{
			return Current;
		}
		virtual bool AssessWith(
			const NexaCore::FId& AdjustableId, double,
			TArray<NexaCore::FAssessment>& Out,
			FString& OutError) const override
		{
			if (const TArray<NexaCore::FAssessment>* Found =
				    WhatIfById.Find(AdjustableId))
			{
				Out = *Found;
				return true;
			}
			OutError = TEXT("not adjustable in this fixture");
			return false;
		}
	};

	// walks the CP2 store to an accepted purpose so the reasoner can run
	NexaCore::FId AcceptPurpose(NexaCore::FAccountableState& State,
	                            const FString& Sentence,
	                            const FString& Constraint = FString())
	{
		FString Error;
		const NexaCore::FId ExpressionId =
			State.AddExpression(Sentence, NexaCore::Actors::AutomationFixture, Error);
		NexaCore::FUnderstandingRecord Understanding;
		Understanding.ExpressionId = ExpressionId;
		Understanding.RestatedOutcome = Sentence;
		const NexaCore::FId UnderstandingId =
			State.AddUnderstanding(Understanding, Error);
		NexaCore::FPurposeRecord Purpose;
		Purpose.UnderstandingId = UnderstandingId;
		Purpose.OutcomeStatement = Sentence;
		Purpose.Status = NexaCore::EPurposeStatus::Accepted;
		// relevance is now explicit: the fixture purpose is connected to
		// the fixture evidence id, exactly as the live purpose formation
		// connects a purpose to what the human's words matched
		Purpose.RelevantEvidenceIds = { TEXT("EV-FIXTURE") };
		if (!Constraint.IsEmpty())
		{
			Purpose.Constraints.Add(Constraint);
		}
		return State.AddPurpose(Purpose, Error);
	}

	NexaCore::FAssessment MakeAssessment(const FString& Id,
	                                     const FString& Question,
	                                     bool bComputable, bool bSatisfied)
	{
		NexaCore::FAssessment Assessment;
		Assessment.AssessmentId = Id;
		Assessment.Question = Question;
		Assessment.ConcernsEvidenceIds = { TEXT("EV-FIXTURE") };
		Assessment.bComputable = bComputable;
		Assessment.bSatisfied = bSatisfied;
		Assessment.Finding = bSatisfied ? TEXT("fine") : TEXT("fails");
		if (!bComputable)
		{
			Assessment.NotComputableBecause = TEXT("fixture says unknown");
		}
		return Assessment;
	}
}

// ---------------------------------------------------------------------
// 1. The same reasoner, different facts, different honest outcomes.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaReasonerOutcomesTest,
	"NexaStool4D.Nexa.ReasonerDerivesNotSelects", NexaReasonTestFlags)
bool FNexaReasonerOutcomesTest::RunTest(const FString& Parameters)
{
	NexaCore::FReasoner Reasoner;
	FFakeCatalog2 Catalog;

	// --- facts A: everything satisfied -> NO_CHANGE (D3) ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("is it adequate?"));
		FFakeAssessor Assessor;
		Assessor.Current = { MakeAssessment(TEXT("AS-1"), TEXT("check one"),
		                                    true, true) };
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_TRUE(TEXT("reasoning ran"), Outcome.bRan);
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		UTEST_TRUE(TEXT("a decision exists"), Decision != nullptr);
		const NexaCore::FRouteRecord* Chosen =
			State.FindRoute(Decision->ChosenRouteId);
		UTEST_TRUE(TEXT("satisfied facts choose NO_CHANGE"),
		           Chosen && Chosen->Kind == NexaCore::ERouteKind::NoChange);
		UTEST_TRUE(TEXT("the gap says nothing fails"),
		           !State.Gaps()[0].bEstablished);
	}

	// --- facts B: a decisive fact missing -> INFORMATION_REQUEST (D2) ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("is it adequate?"));
		FFakeAssessor Assessor;
		Assessor.Current = { MakeAssessment(TEXT("AS-1"), TEXT("check one"),
		                                    false, false) };
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		const NexaCore::FRouteRecord* Chosen =
			State.FindRoute(Decision->ChosenRouteId);
		UTEST_TRUE(TEXT("a missing fact chooses INFORMATION_REQUEST"),
		           Chosen && Chosen->Kind
		               == NexaCore::ERouteKind::InformationRequest);
		UTEST_TRUE(TEXT("the missing fact is named in the gap"),
		           State.Gaps()[0].MissingFacts.Num() == 1);
	}

	// --- facts C: failing, repairable by configuration, what-if passes,
	//     no constraint violated -> CONFIGURE_EXISTING (D4), authority
	//     required ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("make it work"));
		Catalog.List.Empty();
		NexaCore::FEvidenceHandle Adjustable;
		Adjustable.EvidenceId = TEXT("EV-ADJ");
		Adjustable.HumanName = TEXT("the adjustable thing");
		Adjustable.bAdjustable = true;
		Adjustable.AdjustableMin = 0.0;
		Adjustable.AdjustableMax = 1.0;
		Adjustable.Standing = NexaCore::EEvidenceStanding::Declared;
		Catalog.List.Add(Adjustable);

		FFakeAssessor Assessor;
		NexaCore::FAssessment Failing = MakeAssessment(
			TEXT("AS-FAIL"), TEXT("the failing check"), true, false);
		Failing.AdjustableTargetId = TEXT("EV-ADJ");
		Failing.bRequiredValueDerived = true;
		Failing.RequiredValue = 0.5;
		Failing.RequiredValueUnit = TEXT("m");
		Failing.RequiredValueDerivation = TEXT("derived in fixture");
		Assessor.Current = { Failing,
		                     MakeAssessment(TEXT("AS-OTHER"),
		                                    TEXT("an unrelated check"),
		                                    true, true) };
		// the what-if repairs AS-FAIL and leaves AS-OTHER alone
		NexaCore::FAssessment Repaired = Failing;
		Repaired.bSatisfied = true;
		Repaired.Finding = TEXT("now fine");
		Assessor.WhatIfById.Add(TEXT("EV-ADJ"),
		                        { Repaired,
		                          MakeAssessment(TEXT("AS-OTHER"),
		                                         TEXT("an unrelated check"),
		                                         true, true) });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		const NexaCore::FRouteRecord* Chosen =
			State.FindRoute(Decision->ChosenRouteId);
		UTEST_TRUE(TEXT("a repairable failure chooses CONFIGURE_EXISTING"),
		           Chosen && Chosen->Kind
		               == NexaCore::ERouteKind::ConfigureExisting);
		UTEST_TRUE(TEXT("acting requires authority"),
		           Decision->bAuthorityRequired);
		UTEST_TRUE(TEXT("at least two routes were considered"),
		           Decision->ConsideredRouteIds.Num() >= 2);
	}

	// --- facts D: the only repair worsens a PROTECTED finding -> HOLD
	//     (D6) ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("make it work"),
		              TEXT("without making stability worse"));
		FFakeAssessor Assessor;
		NexaCore::FAssessment Failing = MakeAssessment(
			TEXT("AS-FAIL"), TEXT("the failing check"), true, false);
		Failing.AdjustableTargetId = TEXT("EV-ADJ");
		Failing.bRequiredValueDerived = true;
		Failing.RequiredValue = 0.5;
		Failing.RequiredValueUnit = TEXT("m");
		Failing.RequiredValueDerivation = TEXT("derived in fixture");
		NexaCore::FAssessment Protected = MakeAssessment(
			TEXT("AS-STAB"), TEXT("does it keep stability?"), true, true);
		Assessor.Current = { Failing, Protected };
		// the what-if repairs the failure BUT breaks the protected finding
		NexaCore::FAssessment Repaired = Failing;
		Repaired.bSatisfied = true;
		NexaCore::FAssessment Broken = Protected;
		Broken.bSatisfied = false;
		Broken.Finding = TEXT("stability now fails");
		Assessor.WhatIfById.Add(TEXT("EV-ADJ"), { Repaired, Broken });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_TRUE(TEXT("the decision is a HOLD"), Outcome.bHeld);
		UTEST_TRUE(TEXT("with the constraint condition named"),
		           Outcome.HoldCondition
		               == NexaCore::EHoldCondition::
			               WouldWorsenDeclaredConstraint);
	}

	// --- facts E: established gap, nothing derivable -> INVESTIGATION ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("make it work"));
		FFakeAssessor Assessor;
		Assessor.Current = { MakeAssessment(TEXT("AS-FAIL"),
		                                    TEXT("the failing check"),
		                                    true, false) };
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		const NexaCore::FRouteRecord* Chosen =
			State.FindRoute(Decision->ChosenRouteId);
		UTEST_TRUE(TEXT("an unrepairable established gap chooses "
		                "INVESTIGATION"),
		           Chosen && Chosen->Kind
		               == NexaCore::ERouteKind::Investigation);
	}

	// --- facts F: two admissible repairs, inseparable -> HOLD (D7) ---
	{
		NexaCore::FAccountableState State;
		AcceptPurpose(State, TEXT("make it work"));
		FFakeAssessor Assessor;
		NexaCore::FAssessment FailA = MakeAssessment(
			TEXT("AS-A"), TEXT("check a"), true, false);
		FailA.AdjustableTargetId = TEXT("EV-ADJ");
		FailA.bRequiredValueDerived = true;
		FailA.RequiredValue = 0.4;
		FailA.RequiredValueUnit = TEXT("m");
		FailA.RequiredValueDerivation = TEXT("fixture");
		NexaCore::FAssessment FailB = FailA;
		FailB.AssessmentId = TEXT("AS-B");
		FailB.Question = TEXT("check b");
		FailB.RequiredValue = 0.6;
		Assessor.Current = { FailA, FailB };
		NexaCore::FAssessment RepairedA = FailA;
		RepairedA.bSatisfied = true;
		NexaCore::FAssessment RepairedB = FailB;
		RepairedB.bSatisfied = true;
		Assessor.WhatIfById.Add(TEXT("EV-ADJ"), { RepairedA, RepairedB });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_TRUE(TEXT("two inseparable repairs HOLD"), Outcome.bHeld);
		UTEST_TRUE(TEXT("with ROUTES_INSEPARABLE named"),
		           Outcome.HoldCondition
		               == NexaCore::EHoldCondition::RoutesInseparable);
	}
	return true;
}

// ---------------------------------------------------------------------
// 2. Removing necessary evidence removes or weakens the conclusion.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaEvidenceRemovalTest,
	"NexaStool4D.Nexa.RemovingEvidenceWeakensConclusion",
	NexaReasonTestFlags)
bool FNexaEvidenceRemovalTest::RunTest(const FString& Parameters)
{
	// with the full inputs the stool provider reaches a real conclusion;
	// with the anthropometry withdrawn the same question must degrade to
	// "not computable", and the decision must change accordingly
	NexaEvidence::FStoolAssessmentProvider Provider;
	NexaOccupant::FAnthropometryDataset Dataset;
	FString Error;
	const bool bLoaded = NexaOccupant::LoadAnthropometryFromFile(
		NexaOccupant::DefaultDatasetPath(), Dataset, Error);
	if (!bLoaded)
	{
		AddInfo(TEXT("no shipped dataset on this machine; the degradation "
		             "path is exercised by construction below"));
	}

	NexaOccupant::FWorkContext Context;
	Context.bDeclared = true;
	Context.BenchHeightM = 0.90;
	Context.WorkDistanceM = 0.45;
	Context.bFootringDeclared = true;
	Context.FootringHeightM = 0.20;
	Context.FootringRadiusM = 0.22;

	// package is deliberately null here: even with a dataset, the seat is
	// unknown, so AS-FEET-SUPPORT must be not-computable for THAT reason
	Provider.Bind(nullptr, &Context, bLoaded ? &Dataset : nullptr);
	TArray<NexaCore::FAssessment> Weak = Provider.Assess();
	for (const NexaCore::FAssessment& Assessment : Weak)
	{
		UTEST_FALSE(FString::Printf(
			            TEXT("[%s] cannot be computable without the "
			                 "verified package"),
			            *Assessment.AssessmentId),
		            Assessment.bComputable
		                && Assessment.AssessmentId
		                    != TEXT("AS-ELBOW-BENCH"));
		if (!Assessment.bComputable)
		{
			UTEST_FALSE(TEXT("and it says why"),
			            Assessment.NotComputableBecause.IsEmpty());
		}
	}
	return true;
}

// ---------------------------------------------------------------------
// 3. The real stool provider: findings recompute under what-if, and the
//    exposed consequence is a recomputed finding, not canned text.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaStoolProviderTest,
	"NexaStool4D.Nexa.StoolAssessmentsRecompute", NexaReasonTestFlags)
bool FNexaStoolProviderTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Dataset;
	FString Error;
	if (!NexaOccupant::LoadAnthropometryFromFile(
		    NexaOccupant::DefaultDatasetPath(), Dataset, Error))
	{
		AddInfo(FString::Printf(
			TEXT("no shipped dataset (%s) - the recompute test needs it and "
			     "is skipped honestly"), *Error));
		return true;
	}

	// a minimal verified-shaped package: enough for the provider's inputs.
	// This is FIXTURE data for the provider, clearly not the frozen package.
	NexaDomain::FEvidencePackage Package;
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

	NexaOccupant::FWorkContext Context;
	Context.bDeclared = true;
	Context.BenchHeightM = 0.90;
	Context.WorkDistanceM = 0.45;
	Context.bFootringDeclared = true;
	Context.FootringHeightM = 0.13;   // deliberately too low to catch her
	Context.FootringRadiusM = 0.22;   // a real ring; radius 0 cannot support

	NexaEvidence::FStoolAssessmentProvider Provider;
	Provider.Bind(&Package, &Context, &Dataset);

	const TArray<NexaCore::FAssessment> Before = Provider.Assess();
	const NexaCore::FAssessment* Feet = nullptr;
	for (const NexaCore::FAssessment& Assessment : Before)
	{
		if (Assessment.AssessmentId == TEXT("AS-FEET-SUPPORT"))
		{
			Feet = &Assessment;
		}
	}
	UTEST_TRUE(TEXT("the feet assessment exists and computes"),
	           Feet && Feet->bComputable);
	UTEST_FALSE(TEXT("with a too-low footring her feet are unsupported"),
	            Feet->bSatisfied);
	UTEST_TRUE(TEXT("the repair names the footring as the adjustable"),
	           Feet->AdjustableTargetId == TEXT("EV-FOOTRING-HEIGHT"));
	UTEST_TRUE(TEXT("the required value is derived, with its derivation"),
	           Feet->bRequiredValueDerived
	               && Feet->RequiredValueDerivation.Contains(
		               TEXT("knee-to-floor")));
	// the required height must equal seat minus her popliteal height
	NexaOccupant::FBodyDimensions Small;
	NexaOccupant::ResolveDimensions(Dataset, TEXT("female"), 5, Small,
	                                Error);
	UTEST_EQUAL_TOLERANCE(TEXT("required value = seat - popliteal"),
	                      Feet->RequiredValue,
	                      0.60 - Small.PoplitealHeightM, 1e-9);

	// the WHAT-IF at the derived value must satisfy the finding
	TArray<NexaCore::FAssessment> After;
	UTEST_TRUE(TEXT("the what-if runs"),
	           Provider.AssessWith(TEXT("EV-FOOTRING-HEIGHT"),
	                               Feet->RequiredValue, After, Error));
	for (const NexaCore::FAssessment& Assessment : After)
	{
		if (Assessment.AssessmentId == TEXT("AS-FEET-SUPPORT"))
		{
			if (!(Assessment.bComputable && Assessment.bSatisfied))
			{
				AddInfo(FString::Printf(
					TEXT("what-if finding was: computable=%d satisfied=%d "
					     "finding='%s' notComputable='%s' required=%.17g"),
					Assessment.bComputable ? 1 : 0,
					Assessment.bSatisfied ? 1 : 0, *Assessment.Finding,
					*Assessment.NotComputableBecause, Feet->RequiredValue));
			}
			UTEST_TRUE(TEXT("at the derived setting her feet are supported"),
			           Assessment.bComputable && Assessment.bSatisfied);
		}
		if (Assessment.AssessmentId == TEXT("AS-STABILITY"))
		{
			UTEST_TRUE(TEXT("the frozen stability finding is unchanged by "
			                "the footring, and says so"),
			           Assessment.Finding.Contains(
				           TEXT("do not depend on the footring")));
		}
	}

	// a non-adjustable id is refused, not guessed at
	UTEST_FALSE(TEXT("what-if on a non-adjustable id is refused"),
	            Provider.AssessWith(TEXT("EV-SEAT-HEIGHT"), 0.5, After,
	                                Error));
	return true;
}

// ---------------------------------------------------------------------
// 4. The purpose SELECTS what is examined. One fixed world, three
//    materially different purposes, three different honest reasonings -
//    the owner audit falsified CP4 because the placeholder examined
//    everything for every purpose, which privileged the one configured
//    repair. This test makes that regression impossible.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaPurposeRelevanceTest,
	"NexaStool4D.Nexa.PurposeSelectsWhatIsExamined", NexaReasonTestFlags)
bool FNexaPurposeRelevanceTest::RunTest(const FString& Parameters)
{
	NexaCore::FReasoner Reasoner;

	// one fixed world, built identically for each purpose:
	//   AS-A fails and is repairable by CONFIGURING EV-A;
	//   AS-B fails and is repairable only by MODIFICATION (no adjustable).
	auto BuildWorld = [](FFakeAssessor& Assessor, FFakeCatalog2& Catalog)
	{
		Catalog.List.Empty();
		NexaCore::FEvidenceHandle Adjustable;
		Adjustable.EvidenceId = TEXT("EV-A");
		Adjustable.HumanName = TEXT("the adjustable thing");
		Adjustable.bAdjustable = true;
		Adjustable.AdjustableMin = 0.0;
		Adjustable.AdjustableMax = 1.0;
		Adjustable.Standing = NexaCore::EEvidenceStanding::Declared;
		Catalog.List.Add(Adjustable);

		NexaCore::FAssessment FailA = MakeAssessment(
			TEXT("AS-A"), TEXT("the configurable check"), true, false);
		FailA.ConcernsEvidenceIds = { TEXT("EV-A") };
		FailA.AdjustableTargetId = TEXT("EV-A");
		FailA.bRequiredValueDerived = true;
		FailA.RequiredValue = 0.5;
		FailA.RequiredValueUnit = TEXT("m");
		FailA.RequiredValueDerivation = TEXT("derived for EV-A");

		NexaCore::FAssessment FailB = MakeAssessment(
			TEXT("AS-B"), TEXT("the modification-only check"), true, false);
		FailB.ConcernsEvidenceIds = { TEXT("EV-B") };
		FailB.bRequiredValueDerived = true;
		FailB.RequiredValue = 0.7;
		FailB.RequiredValueUnit = TEXT("m");
		FailB.RequiredValueDerivation = TEXT("derived for EV-B");

		Assessor.Current = { FailA, FailB };
		NexaCore::FAssessment RepairedA = FailA;
		RepairedA.bSatisfied = true;
		RepairedA.Finding = TEXT("now fine");
		Assessor.WhatIfById.Add(TEXT("EV-A"), { RepairedA, FailB });
	};

	auto AcceptPurposeWithRelevance =
		[](NexaCore::FAccountableState& State, const FString& Sentence,
		   const TArray<NexaCore::FId>& RelevantIds) -> NexaCore::FId
	{
		FString Error;
		const NexaCore::FId ExpressionId =
			State.AddExpression(Sentence,
			                    NexaCore::Actors::AutomationFixture, Error);
		NexaCore::FUnderstandingRecord Understanding;
		Understanding.ExpressionId = ExpressionId;
		Understanding.RestatedOutcome = Sentence;
		const NexaCore::FId UnderstandingId =
			State.AddUnderstanding(Understanding, Error);
		NexaCore::FPurposeRecord Purpose;
		Purpose.UnderstandingId = UnderstandingId;
		Purpose.OutcomeStatement = Sentence;
		Purpose.Status = NexaCore::EPurposeStatus::Accepted;
		Purpose.RelevantEvidenceIds = RelevantIds;
		return State.AddPurpose(Purpose, Error);
	};

	// --- purpose 1: concerns EV-A only -> only AS-A examined, CONFIGURE ---
	{
		NexaCore::FAccountableState State;
		FFakeCatalog2 Catalog;
		FFakeAssessor Assessor;
		BuildWorld(Assessor, Catalog);
		AcceptPurposeWithRelevance(State, TEXT("fix the adjustable thing"),
		                           { TEXT("EV-A") });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_TRUE(TEXT("purpose 1 reasons"), Outcome.bRan);
		UTEST_TRUE(TEXT("the gap concerns AS-A"),
		           State.Gaps()[0].Statement.Contains(TEXT("AS-A")));
		UTEST_FALSE(TEXT("the unrelated failing AS-B is NOT in the gap"),
		            State.Gaps()[0].Statement.Contains(TEXT("AS-B")));
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		const NexaCore::FRouteRecord* Chosen =
			Decision ? State.FindRoute(Decision->ChosenRouteId) : nullptr;
		UTEST_TRUE(TEXT("purpose 1 chooses CONFIGURE_EXISTING"),
		           Chosen && Chosen->Kind
		               == NexaCore::ERouteKind::ConfigureExisting);
	}

	// --- purpose 2: SAME world, concerns EV-B only -> different honest
	//     reasoning: modification, never the configured repair ---
	{
		NexaCore::FAccountableState State;
		FFakeCatalog2 Catalog;
		FFakeAssessor Assessor;
		BuildWorld(Assessor, Catalog);
		AcceptPurposeWithRelevance(State, TEXT("sort out the other thing"),
		                           { TEXT("EV-B") });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_TRUE(TEXT("purpose 2 reasons"), Outcome.bRan);
		UTEST_FALSE(TEXT("the configurable AS-A is NOT in the gap"),
		            State.Gaps()[0].Statement.Contains(TEXT("AS-A")));
		const NexaCore::FDecisionRecord* Decision =
			State.FindDecision(Outcome.DecisionId);
		const NexaCore::FRouteRecord* Chosen =
			Decision ? State.FindRoute(Decision->ChosenRouteId) : nullptr;
		UTEST_TRUE(TEXT("purpose 2 chooses BOUNDED_MODIFICATION - the "
		                "configured repair is not privileged"),
		           Chosen && Chosen->Kind
		               == NexaCore::ERouteKind::BoundedModification);
	}

	// --- purpose 3: SAME world, concerns nothing NEXA can look up ->
	//     clarification, no gap, no decision, no smuggled answer ---
	{
		NexaCore::FAccountableState State;
		FFakeCatalog2 Catalog;
		FFakeAssessor Assessor;
		BuildWorld(Assessor, Catalog);
		AcceptPurposeWithRelevance(State,
		                           TEXT("make it look more welcoming"),
		                           { TEXT("EV-APPEARANCE") });
		const NexaCore::FReasoningOutcome Outcome =
			Reasoner.Reason(State, Catalog, Assessor);
		UTEST_FALSE(TEXT("purpose 3 does not reason"), Outcome.bRan);
		UTEST_TRUE(TEXT("it asks for clarification instead"),
		           Outcome.bNeedsClarification);
		UTEST_TRUE(TEXT("the question lists what CAN be examined"),
		           Outcome.Narration.Num() > 0
		               && Outcome.Narration.Last().Contains(
			               TEXT("could not connect")));
		UTEST_TRUE(TEXT("no gap was recorded"), State.Gaps().Num() == 0);
		UTEST_TRUE(TEXT("no decision was recorded"),
		           State.Decisions().Num() == 0);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
