// L1 domain detection-power tests: records build fail-closed from the
// verified package with cross-bindings; margin(t) agrees with the SPLIT
// anchors (baseline vs STABILITY-STATE, proposal vs PROPOSAL-STATE) at t=1
// under the full abs+rel tolerance; clearance is derived; verdict words are
// canonical; a perturbed projection surfaces DISAGREEMENT, never a blend.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Custody/InputManifest.h"
#include "Domain/DomainTypes.h"
#include "Domain/MarginProjector.h"
#include "Domain/StoolRecords.h"
#include "Misc/Paths.h"

namespace
{
	FString DomainDeclaredRootDir()
	{
		return FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT("../../")));
	}

	constexpr EAutomationTestFlags DomainTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	bool BuildPackage(NexaDomain::FEvidencePackage& OutPackage,
	                  FString& OutError)
	{
		const TSharedPtr<NexaCustody::FInputManifest> Manifest =
			NexaCustody::FInputManifest::LoadPinned(DomainDeclaredRootDir(),
			                                        OutError);
		if (!Manifest.IsValid())
		{
			return false;
		}
		return NexaDomain::BuildEvidencePackage(*Manifest, OutPackage,
		                                        OutError);
	}

	const NexaDomain::FScenarioRecord* FindScenario(
		const NexaDomain::FArticleRecord& Article, const FString& Id)
	{
		for (const NexaDomain::FScenarioRecord& Scenario : Article.Scenarios)
		{
			if (Scenario.Id == Id)
			{
				return &Scenario;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainRecordsBuildTest,
	"NexaStool4D.Domain.RecordsBuildFromVerifiedPackage", DomainTestFlags)
bool FNexaDomainRecordsBuildTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));

	UTEST_EQUAL(TEXT("three components"),
	            Package.Baseline.Components.Num(), 3);
	UTEST_EQUAL(TEXT("two scenarios"),
	            Package.Baseline.Scenarios.Num(), 2);
	UTEST_EQUAL(TEXT("two stability anchors"),
	            Package.StabilityAnchors.Num(), 2);
	UTEST_EQUAL(TEXT("one proposal"), Package.Proposals.Num(), 1);
	UTEST_EQUAL(TEXT("proposal variable"),
	            Package.Proposals[0].Variable,
	            FString(TEXT("base_radius_m")));
	UTEST_EQUAL(TEXT("one non-promotable direction"),
	            Package.NonPromotableDirections.Num(), 1);
	UTEST_EQUAL(TEXT("column direction held"),
	            Package.NonPromotableDirections[0].Reason,
	            FString(TEXT("PHYSICAL_MEANS_UNSPECIFIED")));
	UTEST_TRUE(TEXT("friction is MISSING"),
	           Package.Baseline.bFrictionMissing);
	UTEST_EQUAL(TEXT("one information request"),
	            Package.InformationRequests.Num(), 1);
	UTEST_EQUAL(TEXT("mu is the missing value"),
	            Package.InformationRequests[0],
	            FString(TEXT("user_load_proxy.friction_coefficient_mu")));
	UTEST_EQUAL(TEXT("contract threshold is 5 N*m"),
	            Package.MarginThresholdNm, 5.0);
	// PS4 anchor agrees with the projector's own mass computation
	UTEST_TRUE(TEXT("article mass agrees with the PS4 anchor"),
	           NexaDomain::AgreesWithinTolerance(
	               NexaDomain::ComputeArticleMassKg(Package.Baseline),
	               Package.BaselineTotalMassKg));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainBaselineAgreementTest,
	"NexaStool4D.Domain.BaselineAgreementAtFullLoad", DomainTestFlags)
bool FNexaDomainBaselineAgreementTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));

	for (const NexaDomain::FScenarioAnchor& Anchor :
	     Package.StabilityAnchors)
	{
		const NexaDomain::FScenarioRecord* Scenario =
			FindScenario(Package.Baseline, Anchor.Id);
		UTEST_NOT_NULL(TEXT("anchor scenario exists in the definition"),
		               Scenario);
		const NexaDomain::FProjectionCheck Check =
			NexaDomain::CheckBaselineAtFullLoad(Package.Baseline, *Scenario,
			                                    Anchor);
		UTEST_TRUE(FString::Printf(
			TEXT("%s: projected %.9f agrees with anchor %.9f"),
			*Anchor.Id, Check.ProjectedMarginNm, Check.AnchorMarginNm),
		           Check.bAgrees);
		UTEST_EQUAL(TEXT("display verdict is the anchor verdict"),
		            uint8(Check.DisplayVerdict), uint8(Anchor.Verdict));
		// the frozen verdict itself re-derives from margin + threshold
		UTEST_EQUAL(TEXT("anchor verdict re-derives from F-STABILITY-VERDICT"),
		            uint8(NexaDomain::VerdictFromMargin(
		                Anchor.MarginNm, Package.MarginThresholdNm)),
		            uint8(Anchor.Verdict));
		// margin(0) equals the restoring moment; margin decreases with t
		const double MarginAtZero =
			NexaDomain::ComputeMarginAtT(Package.Baseline, *Scenario, 0.0);
		UTEST_TRUE(TEXT("margin(0) equals the restoring anchor"),
		           NexaDomain::AgreesWithinTolerance(MarginAtZero,
		                                             Anchor.RestoringNm));
		const double MarginAtHalf =
			NexaDomain::ComputeMarginAtT(Package.Baseline, *Scenario, 0.5);
		UTEST_TRUE(TEXT("margin decreases with load"),
		           MarginAtZero > MarginAtHalf
		           && MarginAtHalf > Check.ProjectedMarginNm);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainProposalAgreementTest,
	"NexaStool4D.Domain.ProposalAgreementAtFullLoad", DomainTestFlags)
bool FNexaDomainProposalAgreementTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	UTEST_EQUAL(TEXT("one proposal"), Package.Proposals.Num(), 1);
	const NexaDomain::FProposalRecord& Proposal = Package.Proposals[0];
	UTEST_EQUAL(TEXT("proposal has two margin anchors"),
	            Proposal.MarginAnchors.Num(), 2);

	for (const NexaDomain::FProposalMarginAnchor& Anchor :
	     Proposal.MarginAnchors)
	{
		const NexaDomain::FScenarioRecord* Scenario =
			FindScenario(Proposal.Article, Anchor.ScenarioId);
		UTEST_NOT_NULL(TEXT("scenario exists in the proposal definition"),
		               Scenario);
		const NexaDomain::FProjectionCheck Check =
			NexaDomain::CheckProposalAtFullLoad(Proposal, *Scenario, Anchor);
		UTEST_TRUE(FString::Printf(
			TEXT("%s: proposal projection %.9f agrees with before_after "
			     "anchor %.9f"),
			*Anchor.ScenarioId, Check.ProjectedMarginNm,
			Check.AnchorMarginNm),
		           Check.bAgrees);
		UTEST_EQUAL(TEXT("display verdict is verdict_after"),
		            uint8(Check.DisplayVerdict), uint8(Anchor.VerdictAfter));
	}

	// the S2 anchor flips NOT_SATISFIED -> SATISFIED (the derived fix)
	const NexaDomain::FProposalMarginAnchor* EdgeAnchor = nullptr;
	for (const NexaDomain::FProposalMarginAnchor& Anchor :
	     Proposal.MarginAnchors)
	{
		if (Anchor.ScenarioId == TEXT("S2-EDGE-LEAN-STRONG-PUSH"))
		{
			EdgeAnchor = &Anchor;
		}
	}
	UTEST_NOT_NULL(TEXT("S2 anchor present"), EdgeAnchor);
	UTEST_EQUAL(TEXT("S2 before is NOT_SATISFIED"),
	            uint8(EdgeAnchor->VerdictBefore),
	            uint8(NexaDomain::EVerdict::BoundedScenarioNotSatisfied));
	UTEST_EQUAL(TEXT("S2 after is SATISFIED"),
	            uint8(EdgeAnchor->VerdictAfter),
	            uint8(NexaDomain::EVerdict::BoundedScenarioSatisfied));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainDerivedClearanceTest,
	"NexaStool4D.Domain.DerivedClearance", DomainTestFlags)
bool FNexaDomainDerivedClearanceTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	const NexaDomain::FProposalRecord& Proposal = Package.Proposals[0];
	for (const NexaDomain::FProposalMarginAnchor& Anchor :
	     Proposal.MarginAnchors)
	{
		if (Anchor.ScenarioId != TEXT("S2-EDGE-LEAN-STRONG-PUSH"))
		{
			continue;
		}
		// clearance is DERIVED: anchor margin minus contract threshold —
		// the bisection guard target was threshold + 1e-6 N*m
		const double Clearance = NexaDomain::DeriveThresholdClearanceNm(
			Anchor.AfterNm, Package.MarginThresholdNm);
		UTEST_TRUE(TEXT("clearance is positive"), Clearance > 0.0);
		UTEST_TRUE(TEXT("clearance is the tiny numerical guard, not a "
		                "robust physical margin"),
		           Clearance < 1e-3);
		UTEST_TRUE(TEXT("clearance ~ 1e-6 N*m"),
		           NexaDomain::AgreesWithinTolerance(Clearance + 5.0,
		                                             Anchor.AfterNm));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainDisagreementTest,
	"NexaStool4D.Domain.DisagreementSurfaces", DomainTestFlags)
bool FNexaDomainDisagreementTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));

	// perturb the projection input (a wrong projector, simulated): the
	// check must show DISAGREEMENT and keep the anchor value intact
	NexaDomain::FArticleRecord Perturbed = Package.Baseline;
	Perturbed.PersonMass += 1.0;
	const NexaDomain::FScenarioAnchor& Anchor = Package.StabilityAnchors[0];
	const NexaDomain::FScenarioRecord* Scenario =
		FindScenario(Perturbed, Anchor.Id);
	UTEST_NOT_NULL(TEXT("scenario present"), Scenario);
	const NexaDomain::FProjectionCheck Check =
		NexaDomain::CheckBaselineAtFullLoad(Perturbed, *Scenario, Anchor);
	UTEST_FALSE(TEXT("perturbed projection does not agree"), Check.bAgrees);
	UTEST_EQUAL(TEXT("display verdict is DISAGREEMENT"),
	            uint8(Check.DisplayVerdict),
	            uint8(NexaDomain::EVerdict::Disagreement));
	UTEST_EQUAL(TEXT("the frozen anchor value is preserved, not blended"),
	            Check.AnchorMarginNm, Anchor.MarginNm);
	UTEST_EQUAL(TEXT("DISAGREEMENT renders canonically"),
	            FString(NexaDomain::VerdictText(Check.DisplayVerdict)),
	            FString(TEXT("DISAGREEMENT")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainToleranceAndVerdictMapTest,
	"NexaStool4D.Domain.ToleranceAndCanonicalVerdicts", DomainTestFlags)
bool FNexaDomainToleranceAndVerdictMapTest::RunTest(const FString& Parameters)
{
	// full tolerance: the absolute term must carry near zero
	UTEST_TRUE(TEXT("near-zero agreement via the absolute term"),
	           NexaDomain::AgreesWithinTolerance(0.0, 5e-13));
	UTEST_FALSE(TEXT("near-zero disagreement beyond the absolute term"),
	            NexaDomain::AgreesWithinTolerance(0.0, 1e-9));
	UTEST_TRUE(TEXT("large-value agreement via the relative term"),
	           NexaDomain::AgreesWithinTolerance(1.0e6, 1.0e6 + 5.0e-4));
	UTEST_FALSE(TEXT("large-value disagreement beyond the relative term"),
	            NexaDomain::AgreesWithinTolerance(1.0e6, 1.0e6 + 5.0e-3));

	// canonical verdict map: exact round-trip, unknown spelling refused
	using NexaDomain::EVerdict;
	const EVerdict All[] = {
		EVerdict::BoundedScenarioSatisfied,
		EVerdict::BoundedScenarioNotSatisfied,
		EVerdict::Underdetermined, EVerdict::Hold,
		EVerdict::InformationRequest };
	for (const EVerdict Verdict : All)
	{
		EVerdict Parsed;
		UTEST_TRUE(TEXT("canonical text round-trips"),
		           NexaDomain::ParseVerdict(
		               NexaDomain::VerdictText(Verdict), Parsed));
		UTEST_EQUAL(TEXT("round-trip identity"),
		            uint8(Parsed), uint8(Verdict));
	}
	EVerdict Unused;
	UTEST_FALSE(TEXT("friendly rephrasing is refused"),
	            NexaDomain::ParseVerdict(TEXT("Looks stable!"), Unused));
	UTEST_FALSE(TEXT("lowercase spelling is refused"),
	            NexaDomain::ParseVerdict(
	                TEXT("bounded_scenario_satisfied"), Unused));

	// F-STABILITY-VERDICT bands, including the UNDERDETERMINED band
	UTEST_EQUAL(TEXT("margin above threshold"),
	            uint8(NexaDomain::VerdictFromMargin(5.0, 5.0)),
	            uint8(EVerdict::BoundedScenarioSatisfied));
	UTEST_EQUAL(TEXT("negative margin"),
	            uint8(NexaDomain::VerdictFromMargin(-0.001, 5.0)),
	            uint8(EVerdict::BoundedScenarioNotSatisfied));
	UTEST_EQUAL(TEXT("the [0, threshold) band is UNDERDETERMINED"),
	            uint8(NexaDomain::VerdictFromMargin(2.5, 5.0)),
	            uint8(EVerdict::Underdetermined));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
