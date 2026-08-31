// L2/L3 model tests (headless): gateway verified/refused states with
// fail-closed clearing; scene descriptors only from verified records
// (baseline vs proposal geometry); overlay model correctness; HUD model
// duties (banner, µ, HOLD, clearance, canonical verdicts, DISAGREEMENT
// path, boundary line); purity / loop-rule guarantees.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Custody/InputManifest.h"
#include "Domain/MarginProjector.h"
#include "Domain/StoolRecords.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Interaction/HudModel.h"
#include "Misc/Paths.h"
#include "Projection/NexaCustodyGateway.h"
#include "Projection/SceneDescriptors.h"

#include <limits>

namespace
{
	FString ProjectionDeclaredRootDir()
	{
		return FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT("../../")));
	}

	constexpr EAutomationTestFlags ProjectionTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	bool BuildVerifiedPackage(NexaDomain::FEvidencePackage& OutPackage,
	                          FString& OutError)
	{
		const TSharedPtr<NexaCustody::FInputManifest> Manifest =
			NexaCustody::FInputManifest::LoadPinned(
				ProjectionDeclaredRootDir(), OutError);
		if (!Manifest.IsValid())
		{
			return false;
		}
		return NexaDomain::BuildEvidencePackage(*Manifest, OutPackage,
		                                        OutError);
	}

	bool AnyLineContains(const TArray<FString>& Lines, const TCHAR* Needle)
	{
		for (const FString& Line : Lines)
		{
			if (Line.Contains(Needle))
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProjectionGatewayTest,
	"NexaStool4D.Projection.GatewayStates", ProjectionTestFlags)
bool FNexaProjectionGatewayTest::RunTest(const FString& Parameters)
{
	// subsystems declare ClassWithin=UGameInstance; honor it in the test
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	UNexaCustodyGateway* Gateway =
		NewObject<UNexaCustodyGateway>(GameInstance);
	UTEST_EQUAL(TEXT("initial state"),
	            uint8(Gateway->GetCustodyState()),
	            uint8(ENexaCustodyState::NotStarted));

	// refusal path: bad root -> Refused, named reason, NO records retained
	UTEST_FALSE(TEXT("bad root refuses"),
	            Gateway->Bootstrap(FPaths::Combine(
	                FPaths::ProjectSavedDir(), TEXT("EmptyNowhere"))));
	UTEST_EQUAL(TEXT("state Refused"),
	            uint8(Gateway->GetCustodyState()),
	            uint8(ENexaCustodyState::Refused));
	UTEST_FALSE(TEXT("refusal reason named"),
	            Gateway->GetRefusalReason().IsEmpty());
	UTEST_EQUAL(TEXT("no records retained on refusal"),
	            Gateway->GetPackage().Proposals.Num(), 0);

	// verified path against the real tree
	UTEST_TRUE(TEXT("real root verifies"),
	           Gateway->Bootstrap(ProjectionDeclaredRootDir()));
	UTEST_EQUAL(TEXT("state Verified"),
	            uint8(Gateway->GetCustodyState()),
	            uint8(ENexaCustodyState::Verified));
	UTEST_EQUAL(TEXT("package held"),
	            Gateway->GetPackage().Proposals.Num(), 1);

	// verified -> refused must CLEAR the package (fail-closed output)
	UTEST_FALSE(TEXT("re-bootstrap on bad root refuses"),
	            Gateway->Bootstrap(FPaths::Combine(
	                FPaths::ProjectSavedDir(), TEXT("EmptyNowhere"))));
	UTEST_EQUAL(TEXT("previously verified package cleared"),
	            Gateway->GetPackage().Proposals.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProjectionDescriptorsTest,
	"NexaStool4D.Projection.SceneDescriptorsFromRecords",
	ProjectionTestFlags)
bool FNexaProjectionDescriptorsTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildVerifiedPackage(Package, Error));

	const TArray<NexaProjection::FComponentDescriptor> Baseline =
		NexaProjection::BuildComponentDescriptors(Package.Baseline);
	UTEST_EQUAL(TEXT("three baseline descriptors"), Baseline.Num(), 3);
	for (const NexaProjection::FComponentDescriptor& Descriptor : Baseline)
	{
		if (Descriptor.Name == TEXT("base"))
		{
			UTEST_TRUE(TEXT("baseline base radius 0.20 m"),
			           NexaDomain::AgreesWithinTolerance(
			               Descriptor.RadiusM, 0.20));
			UTEST_TRUE(TEXT("base centre z = base_z + h/2"),
			           NexaDomain::AgreesWithinTolerance(
			               Descriptor.CenterZM, 0.01));
		}
		if (Descriptor.Name == TEXT("seat"))
		{
			UTEST_TRUE(TEXT("seat centre z 0.665 m"),
			           NexaDomain::AgreesWithinTolerance(
			               Descriptor.CenterZM, 0.665));
		}
	}

	const TArray<NexaProjection::FComponentDescriptor> Proposal =
		NexaProjection::BuildComponentDescriptors(
			Package.Proposals[0].Article);
	for (const NexaProjection::FComponentDescriptor& Descriptor : Proposal)
	{
		if (Descriptor.Name == TEXT("base"))
		{
			UTEST_TRUE(TEXT("proposal base radius = derived value"),
			           NexaDomain::AgreesWithinTolerance(
			               Descriptor.RadiusM,
			               Package.Proposals[0].DerivedValue));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProjectionOverlayModelTest,
	"NexaStool4D.Projection.OverlayModel", ProjectionTestFlags)
bool FNexaProjectionOverlayModelTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildVerifiedPackage(Package, Error));
	const NexaDomain::FScenarioRecord* Edge = nullptr;
	for (const NexaDomain::FScenarioRecord& Scenario :
	     Package.Baseline.Scenarios)
	{
		if (Scenario.Id == TEXT("S2-EDGE-LEAN-STRONG-PUSH"))
		{
			Edge = &Scenario;
		}
	}
	UTEST_NOT_NULL(TEXT("edge scenario present"), Edge);

	const NexaProjection::FOverlayModel Half =
		NexaProjection::BuildOverlayModel(Package.Baseline, *Edge, 0.5);
	UTEST_TRUE(TEXT("applied force is t*F"),
	           NexaDomain::AgreesWithinTolerance(Half.AppliedForceN, 75.0));
	UTEST_TRUE(TEXT("margin equals the projector at t"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.MarginNm,
	               NexaDomain::ComputeMarginAtT(Package.Baseline, *Edge,
	                                            0.5)));
	UTEST_TRUE(TEXT("boundary ring radius = support radius"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.SupportRadiusM, Package.Baseline.SupportRadius));
	UTEST_TRUE(TEXT("force applied at the declared height"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.ForceEndM.Z, Edge->ForceHeight));
	UTEST_TRUE(TEXT("COM height matches the PS4 assembly geometry"),
	           Half.ComM.Z > 0.0 && Half.ComM.Z < 0.68);
	// non-finite t clamps to a safe zero-load model, never propagates
	const NexaProjection::FOverlayModel Bad =
		NexaProjection::BuildOverlayModel(
			Package.Baseline, *Edge,
			std::numeric_limits<double>::quiet_NaN());
	UTEST_EQUAL(TEXT("NaN scrub clamps to t=0"), Bad.T, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInteractionHudModelTest,
	"NexaStool4D.Interaction.HudModelDuties", ProjectionTestFlags)
bool FNexaInteractionHudModelTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildVerifiedPackage(Package, Error));

	// refusal banner
	const NexaInteraction::FHudModel Banner =
		NexaInteraction::BuildRefusalHud(TEXT("test reason"));
	UTEST_TRUE(TEXT("red banner set"), Banner.bRedBanner);
	UTEST_TRUE(TEXT("banner names the refusal"),
	           Banner.BannerText.Contains(TEXT("CUSTODY REFUSAL")));

	// baseline at full load
	const NexaInteraction::FHudModel Baseline =
		NexaInteraction::BuildHudModel(Package, false, 1.0);
	UTEST_FALSE(TEXT("no banner on verified view"), Baseline.bRedBanner);
	UTEST_TRUE(TEXT("mu INFORMATION_REQUEST always visible"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("INFORMATION_REQUEST")));
	UTEST_TRUE(TEXT("column HOLD always visible"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("HOLD(PHYSICAL_MEANS_UNSPECIFIED)")));
	UTEST_TRUE(TEXT("canonical NOT_SATISFIED verdict shown"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("BOUNDED_SCENARIO_NOT_SATISFIED")));
	UTEST_TRUE(TEXT("sensitivity labelled masses-held-constant"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("masses held constant")));
	UTEST_TRUE(TEXT("authored-model boundary line present"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("not real-world ground truth")));
	UTEST_TRUE(TEXT("verdict source names the frozen artifacts"),
	           AnyLineContains(Baseline.Lines,
	                           TEXT("never this visual layer")));

	// proposal at full load: derived clearance with the honesty sentence
	const NexaInteraction::FHudModel Proposal =
		NexaInteraction::BuildHudModel(Package, true, 1.0);
	UTEST_TRUE(TEXT("derived clearance line present"),
	           AnyLineContains(Proposal.Lines,
	                           TEXT("threshold clearance (derived)")));
	UTEST_TRUE(TEXT("clearance honesty sentence present"),
	           AnyLineContains(Proposal.Lines,
	                           TEXT("Not robustness. Not safety. Not "
	                                "certification.")));
	UTEST_TRUE(TEXT("adverse consequences shown"),
	           AnyLineContains(Proposal.Lines, TEXT("ADVERSE:")));
	UTEST_TRUE(TEXT("not-accepted note present"),
	           AnyLineContains(Proposal.Lines, TEXT("not accepted")));

	// DISAGREEMENT path: a perturbed package must surface the banner word
	// with the frozen value shown and the projected value flagged
	NexaDomain::FEvidencePackage Perturbed = Package;
	Perturbed.Baseline.PersonMass += 1.0;
	const NexaInteraction::FHudModel Disagree =
		NexaInteraction::BuildHudModel(Perturbed, false, 1.0);
	UTEST_TRUE(TEXT("DISAGREEMENT surfaces"),
	           AnyLineContains(Disagree.Lines, TEXT("DISAGREEMENT")));
	UTEST_TRUE(TEXT("frozen anchor shown"),
	           AnyLineContains(Disagree.Lines, TEXT("frozen anchor")));
	UTEST_TRUE(TEXT("projected value flagged"),
	           AnyLineContains(Disagree.Lines, TEXT("(flagged)")));

	// purity / loop rule: same inputs -> identical lines, twice
	const NexaInteraction::FHudModel Again =
		NexaInteraction::BuildHudModel(Package, false, 1.0);
	UTEST_EQUAL(TEXT("pure function: identical line count"),
	            Again.Lines.Num(), Baseline.Lines.Num());
	for (int32 Index = 0; Index < Again.Lines.Num(); ++Index)
	{
		UTEST_EQUAL(TEXT("pure function: identical line"),
		            Again.Lines[Index], Baseline.Lines[Index]);
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
