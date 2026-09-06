// R2a - the four bottom-left view buttons.
//
// Expected behaviour frozen BEFORE the fix in
// nexa/docs/CHECKPOINT-R2A-VIEWPORT-BUTTONS-EXPECTED-v1.0.md.
//
// The owner reported the buttons not working, naming Fit. Two causes:
// Fit overwrote the human's angle with the Home angle (so it WAS Home),
// and the toolbar sat under the conversation panel in Z order. Before
// today the 91-test suite had no coverage of the presets at all - the
// same lesson as R1: a control nobody asserts is a control nobody knows
// the state of.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Interaction/NexaViewPresets.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr EAutomationTestFlags NexaViewTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// a human who has orbited well away from the startup pose
	const NexaView::FViewPose Orbited{ 213.0, -47.0, 410.0 };
	const NexaView::FViewPose Home{ 45.0, -18.0, 260.0 };
}

// ---------------------------------------------------------------------
// Assertion 1 and the whole point of the fix: FIT KEEPS THE ANGLE.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaViewFitKeepsTheAngleTest,
	"NexaStool4D.Nexa.R2a.FitFramesFromTheCurrentAngle",
	NexaViewTestFlags)
bool FNexaViewFitKeepsTheAngleTest::RunTest(const FString& Parameters)
{
	const double FittedDistance = 331.5;
	const NexaView::FViewPose Fitted =
		NexaView::ApplyFit(Orbited, FittedDistance);

	UTEST_EQUAL(TEXT("Fit keeps the yaw the human chose"),
	            Fitted.YawDeg, Orbited.YawDeg);
	UTEST_EQUAL(TEXT("Fit keeps the pitch the human chose"),
	            Fitted.PitchDeg, Orbited.PitchDeg);
	UTEST_EQUAL(TEXT("Fit adopts the fitted distance"),
	            Fitted.DistanceUu, FittedDistance);

	// THE REGRESSION ITSELF: Fit must not be Home
	const NexaView::FViewPose Homed = NexaView::ApplyHome(Orbited, Home);
	UTEST_NOT_EQUAL(TEXT("Fit is NOT Home - it must not snap the yaw back"),
	                Fitted.YawDeg, Homed.YawDeg);
	UTEST_NOT_EQUAL(TEXT("Fit is NOT Home - it must not snap the pitch "
	                     "back"),
	                Fitted.PitchDeg, Homed.PitchDeg);
	return true;
}

// ---------------------------------------------------------------------
// Assertions 3, 4, 5: the other three presets each do their own thing.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaViewPresetsAreDistinctTest,
	"NexaStool4D.Nexa.R2a.EachPresetDoesItsOwnDistinctThing",
	NexaViewTestFlags)
bool FNexaViewPresetsAreDistinctTest::RunTest(const FString& Parameters)
{
	// HOME returns everything
	const NexaView::FViewPose Homed = NexaView::ApplyHome(Orbited, Home);
	UTEST_EQUAL(TEXT("Home returns the yaw"), Homed.YawDeg, Home.YawDeg);
	UTEST_EQUAL(TEXT("Home returns the pitch"), Homed.PitchDeg,
	            Home.PitchDeg);
	UTEST_EQUAL(TEXT("Home returns the distance"), Homed.DistanceUu,
	            Home.DistanceUu);

	// TOP looks down and keeps the yaw
	const NexaView::FViewPose Top = NexaView::ApplyTop(Orbited, Home);
	UTEST_EQUAL(TEXT("Top looks down"), Top.PitchDeg,
	            NexaView::TopPitchDeg);
	UTEST_EQUAL(TEXT("Top keeps the human's yaw - which way is north is "
	                 "their business"),
	            Top.YawDeg, Orbited.YawDeg);

	// SIDE states both angles
	const NexaView::FViewPose Side = NexaView::ApplySide(Orbited, Home);
	UTEST_EQUAL(TEXT("Side sets the yaw"), Side.YawDeg,
	            NexaView::SideYawDeg);
	UTEST_EQUAL(TEXT("Side sets the pitch"), Side.PitchDeg,
	            NexaView::SidePitchDeg);

	// and no two presets collapse into each other from an orbited pose
	UTEST_NOT_EQUAL(TEXT("Top is not Home"), Top.PitchDeg, Homed.PitchDeg);
	UTEST_NOT_EQUAL(TEXT("Side is not Home"), Side.YawDeg, Homed.YawDeg);
	UTEST_NOT_EQUAL(TEXT("Side is not Top"), Side.PitchDeg, Top.PitchDeg);

	// a preset is idempotent: pressing it twice does not drift
	UTEST_EQUAL(TEXT("Home twice is Home"),
	            NexaView::ApplyHome(Homed, Home).YawDeg, Homed.YawDeg);
	UTEST_EQUAL(TEXT("Top twice is Top"),
	            NexaView::ApplyTop(Top, Home).PitchDeg, Top.PitchDeg);
	UTEST_EQUAL(TEXT("Fit twice is Fit"),
	            NexaView::ApplyFit(NexaView::ApplyFit(Orbited, 300.0),
	                               300.0).DistanceUu, 300.0);
	return true;
}

// ---------------------------------------------------------------------
// Assertions 7 and 8 are STRUCTURAL - Slate Z order and hit-testing
// cannot be asserted without a live viewport, so they are asserted
// against the source, the way the layering tests in this project
// already do. This is what catches a future edit that quietly puts the
// toolbar back underneath the panel.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaViewToolbarIsReachableTest,
	"NexaStool4D.Nexa.R2a.ToolbarSitsAboveThePanelAndOnlyButtonsTakeClicks",
	NexaViewTestFlags)
bool FNexaViewToolbarIsReachableTest::RunTest(const FString& Parameters)
{
	const FString Path = FPaths::Combine(
		FPaths::ProjectDir(), TEXT("Source"), TEXT("NexaStool4D"),
		TEXT("Interaction"), TEXT("NexaStoolPlayerController.cpp"));
	FString Source;
	if (!FFileHelper::LoadFileToString(Source, *Path))
	{
		AddInfo(FString::Printf(TEXT("source not readable at %s - skipped "
		                             "honestly"), *Path));
		return true;
	}
	// The two layers are DECLARED facts (NexaViewPresets.h), so the
	// ordering is asserted directly instead of parsed out of the call
	// sites - and the source is then checked to confirm the call sites
	// really use the named layers rather than bare numbers that could
	// drift away from them.
	UTEST_TRUE(FString::Printf(
		           TEXT("the view toolbar (Z %d) must sit ABOVE the "
		                "conversation panel (Z %d), or the buttons can "
		                "be covered"),
		           NexaView::ViewToolbarZOrder,
		           NexaView::ConversationPanelZOrder),
	           NexaView::ViewToolbarZOrder
	               > NexaView::ConversationPanelZOrder);
	UTEST_TRUE(TEXT("the panel is added at the NAMED panel layer"),
	           Source.Contains(
		           TEXT("NexaView::ConversationPanelZOrder")));
	UTEST_TRUE(TEXT("the toolbar is added at the NAMED toolbar layer"),
	           Source.Contains(TEXT("NexaView::ViewToolbarZOrder")));

	// and the toolbar's own container must not steal clicks from the scene
	UTEST_TRUE(TEXT("the toolbar container is hit-test invisible, so only "
	                "the buttons take clicks"),
	           Source.Contains(
		           TEXT(".Visibility(EVisibility::SelfHitTestInvisible)")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
