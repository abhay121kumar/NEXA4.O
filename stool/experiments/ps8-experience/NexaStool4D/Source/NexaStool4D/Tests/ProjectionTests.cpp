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
	// seventh review: the force is applied AT the declared person offset
	// along the lean direction, at the declared height
	UTEST_TRUE(TEXT("force applied at the declared height"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.ForceEndM.Z, Edge->ForceHeight));
	UTEST_TRUE(TEXT("force applied at the declared person offset"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.ForceEndM.X, Edge->PersonOffset * Edge->DirX));
	// seventh review: TWO labelled COMs — article-only and article+person
	UTEST_TRUE(TEXT("article-only COM height plausible"),
	           Half.ArticleComM.Z > 0.0 && Half.ArticleComM.Z < 0.68);
	UTEST_TRUE(TEXT("combined COM sits between article COM and the person "
	                "(higher and offset toward the lean)"),
	           Half.CombinedComM.Z > Half.ArticleComM.Z
	           && Half.CombinedComM.X > Half.ArticleComM.X);
	// combined COM x recomputes exactly: (m_p * offset) / (M + m_p)
	const double ArticleMass =
		NexaDomain::ComputeArticleMassKg(Package.Baseline);
	UTEST_TRUE(TEXT("combined COM x recomputes"),
	           NexaDomain::AgreesWithinTolerance(
	               Half.CombinedComM.X,
	               Package.Baseline.PersonMass * Edge->PersonOffset
	               / (ArticleMass + Package.Baseline.PersonMass)));
	// eighth review: arrow length STRICTLY proportional, nothing drawn at
	// zero load
	const NexaProjection::FOverlayModel Zero =
		NexaProjection::BuildOverlayModel(Package.Baseline, *Edge, 0.0);
	UTEST_EQUAL(TEXT("zero load -> zero applied force"),
	            Zero.AppliedForceN, 0.0);
	UTEST_EQUAL(TEXT("zero load -> zero arrow length"),
	            Zero.ArrowLengthM, 0.0);
	UTEST_FALSE(TEXT("zero load -> arrow not drawn"),
	            Zero.bDrawForceArrow);
	UTEST_TRUE(TEXT("arrow start equals its tip at zero load"),
	           Zero.ForceStartM.Equals(Zero.ForceEndM, 1e-9));
	UTEST_TRUE(TEXT("t>0 -> arrow drawn with proportional length"),
	           Half.bDrawForceArrow
	           && NexaDomain::AgreesWithinTolerance(
	               Half.ArrowLengthM,
	               NexaProjection::ArrowMetresPerNewton
	               * Half.AppliedForceN));
	const NexaProjection::FOverlayModel Full =
		NexaProjection::BuildOverlayModel(Package.Baseline, *Edge, 1.0);
	UTEST_TRUE(TEXT("arrow length scales with the load"),
	           NexaDomain::AgreesWithinTolerance(Full.ArrowLengthM,
	                                             2.0 * Half.ArrowLengthM));

	// non-finite t clamps to a safe zero-load model, never propagates
	const NexaProjection::FOverlayModel Bad =
		NexaProjection::BuildOverlayModel(
			Package.Baseline, *Edge,
			std::numeric_limits<double>::quiet_NaN());
	UTEST_EQUAL(TEXT("NaN scrub clamps to t=0"), Bad.T, 0.0);
	UTEST_FALSE(TEXT("NaN scrub draws no arrow"), Bad.bDrawForceArrow);

	// camera framing inputs derive from the verified bounds
	const NexaProjection::FArticleBounds Bounds =
		NexaProjection::ComputeArticleBounds(Package.Baseline);
	UTEST_TRUE(TEXT("bounds top = seat top"),
	           NexaDomain::AgreesWithinTolerance(Bounds.TopZM,
	                                             Package.Baseline.SeatTopZ));
	UTEST_TRUE(TEXT("bounds radius = base radius"),
	           NexaDomain::AgreesWithinTolerance(
	               Bounds.MaxRadiusM, 0.20));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInteractionPanelsTest,
	"NexaStool4D.Interaction.SubjectAndExplanationPanels",
	ProjectionTestFlags)
bool FNexaInteractionPanelsTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildVerifiedPackage(Package, Error));

	// subject panel: identity -> geometry -> derived -> formula -> source
	const TArray<FString> Seat = NexaInteraction::BuildSubjectPanel(
		Package, false, TEXT("seat"));
	UTEST_TRUE(TEXT("panel names the stable identity"),
	           AnyLineContains(Seat, TEXT("component 'seat'")));
	UTEST_TRUE(TEXT("panel carries the volume formula"),
	           AnyLineContains(Seat, TEXT("F-VOL-CYL")));
	UTEST_TRUE(TEXT("panel carries the mass formula"),
	           AnyLineContains(Seat, TEXT("F-MASS")));
	UTEST_TRUE(TEXT("panel cites the source artifact hash"),
	           AnyLineContains(Seat, TEXT("sha")));
	const TArray<FString> Unknown = NexaInteraction::BuildSubjectPanel(
		Package, false, TEXT("floating_widget"));
	UTEST_TRUE(TEXT("unknown selection is refused, not invented"),
	           AnyLineContains(Unknown, TEXT("selection refused")));
	const TArray<FString> Presentation = NexaInteraction::BuildSubjectPanel(
		Package, false, TEXT("presentation_only.upholstered_backrest"));
	UTEST_TRUE(TEXT("reference shell is explicitly presentation-only"),
	           AnyLineContains(Presentation,
	                           TEXT("PRESENTATION ONLY")));
	UTEST_TRUE(TEXT("reference shell cannot acquire physics standing"),
	           AnyLineContains(Presentation,
	                           TEXT("excluded from every stability calculation")));
	UTEST_FALSE(TEXT("reference shell cannot inherit a formula claim"),
	            AnyLineContains(Presentation, TEXT("F-MASS")));

	// explanation panel: the COMPLETE chain, live-recomputed
	const TArray<FString> Explanation =
		NexaInteraction::BuildExplanationPanel(
			Package, false, TEXT("S2-EDGE-LEAN-STRONG-PUSH"));
	for (const TCHAR* Needle :
	     { TEXT("V=pi*r^2*h"), TEXT("m=rho*V"), TEXT("m*g*(R-s)"),
	       TEXT("person proxy"), TEXT("restoring = sum of terms"),
	       TEXT("overturning = F*h"),
	       TEXT("margin = restoring - overturning"),
	       TEXT("F-STABILITY-VERDICT"), TEXT("no-sliding") })
	{
		UTEST_TRUE(FString::Printf(TEXT("explanation contains %s"), Needle),
		           AnyLineContains(Explanation, Needle));
	}
	// the recomputed margin in the explanation equals the frozen anchor
	UTEST_TRUE(TEXT("explanation margin matches the frozen S2 value"),
	           AnyLineContains(Explanation, TEXT("-9.851400")));
	UTEST_TRUE(TEXT("explanation verdict is canonical"),
	           AnyLineContains(Explanation,
	                           TEXT("BOUNDED_SCENARIO_NOT_SATISFIED")));

	// HUD gains the legend and the synchronized comparison
	const NexaInteraction::FHudModel Hud =
		NexaInteraction::BuildHudModel(Package, false, 0.5);
	UTEST_TRUE(TEXT("legend labels the article-only COM"),
	           AnyLineContains(Hud.Lines, TEXT("ARTICLE-ONLY COM")));
	UTEST_TRUE(TEXT("legend labels the combined COM"),
	           AnyLineContains(Hud.Lines, TEXT("ARTICLE+PERSON COM")));
	UTEST_TRUE(TEXT("legend says encodings are not evidence"),
	           AnyLineContains(Hud.Lines, TEXT("not physical evidence")));
	UTEST_TRUE(TEXT("legend names the arrow's scenario and offset"),
	           AnyLineContains(Hud.Lines, TEXT("DECLARED person offset")));
	UTEST_TRUE(TEXT("synchronized NUMERICAL comparison, precisely named"),
	           AnyLineContains(Hud.Lines,
	                           TEXT("SYNCHRONIZED NUMERICAL COMPARISON")));
	UTEST_TRUE(TEXT("comparison disclaims being side-by-side visual"),
	           AnyLineContains(Hud.Lines,
	                           TEXT("not a side-by-side visual view")));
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
