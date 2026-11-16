#include "NexaStudioGameMode.h"
#include "NexaLog.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Widgets/SWindow.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "EngineUtils.h"
#include "ImageUtils.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NexaCameraPawn.h"
#include "NexaEntityActor.h"
#include "NexaPlayerController.h"
#include "NexaProjectionSubsystem.h"
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/planning/opening_copies.hpp"
#include "UnrealClient.h"
#include "NexaRenderModel.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"

#include <algorithm>
#include <filesystem>

// The evidence renderer uses a deterministic, non-physical exposure. AutoExposureBias is exposure compensation,
// not an EV100 command-line value; treating it as EV100 produced clipped white evidence frames.
// Calibration knobs. Command-line values did not survive FParse in this configuration (a float parse returned 0 with
// a successful match), so the two numbers that need measuring are read from the environment, with the calibrated
// values as defaults. Presentation only; neither touches world state.
static float NexaEnvFloat(const TCHAR* Name, float Default)
{
	const FString Text = FPlatformMisc::GetEnvironmentVariable(Name);
	return Text.IsEmpty() ? Default : FCString::Atof(*Text);
}

static void NexaExposure(FPostProcessSettings& PP)
{
	PP.bOverride_AutoExposureMethod = true; PP.AutoExposureMethod = AEM_Manual;
	// -2 EV was calibrated by measurement at 3,000 lux: no clipped highlights, mean luminance ~0.08 with the subject
	// on an empty background, and strong spatial variation. Measured alternatives: 0 clips 7.7 % of pixels, -8 is black.
	// -4.5 EV with a fill-heavy rig was measured on a wooden stool whose seat had been painted black: the black seat
	// reads black (64 % of the thing genuinely dark), 4 % of it washed out, and the wood still reads as wood. At -2 EV,
	// the value calibrated before the surface material existed, the same black seat photographed mid-grey.
	PP.bOverride_AutoExposureBias = true; PP.AutoExposureBias = NexaEnvFloat(TEXT("NEXA_EXPOSURE_BIAS"), -4.5f);
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true; PP.AutoExposureApplyPhysicalCameraExposure = 0;
	// Only the three lights of the rig may shade the thing. The engine's default reflection and ambient light put a
	// flat grey over every upward face, which made a seat painted black photograph as grey plastic.
	PP.bOverride_ReflectionMethod = true; PP.ReflectionMethod = EReflectionMethod::None;
	PP.bOverride_DynamicGlobalIlluminationMethod = true; PP.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	PP.bOverride_AmbientOcclusionIntensity = true; PP.AmbientOcclusionIntensity = 0.f;
	// A gentle darkening at the corners. It costs nothing, needs no asset, and is most of the difference between a
	// flat rectangle of pixels and a photograph of something sitting in a room.
	PP.bOverride_VignetteIntensity = true; PP.VignetteIntensity = NexaEnvFloat(TEXT("NEXA_VIGNETTE"), 0.0f);
}

ANexaStudioGameMode::ANexaStudioGameMode()
{
	DefaultPawnClass = ANexaCameraPawn::StaticClass();
	PlayerControllerClass = ANexaPlayerController::StaticClass();
	HUDClass = nullptr;
	PrimaryActorTick.bCanEverTick = true;
}

// The camera acceptance test, driven through the real input path.
//
// Synthetic pointer events are handed to Slate exactly as the operating system hands it real ones, so they travel
// the whole route a person's drag travels: Slate hit-testing, the viewport, mouse capture, the tool the rail has
// active, and finally the camera. A test that called the camera directly would have passed all along while the
// product stayed unusable, because the camera was never the broken part.
void ANexaStudioGameMode::StepCameraTest(float DeltaSeconds)
{
	CameraTestSeconds += DeltaSeconds;
	if (CameraTestSeconds < 3.0f) return;                 // let the world load and the panel appear

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	ANexaCameraPawn* Cam = PC ? Cast<ANexaCameraPawn>(PC->GetPawn()) : nullptr;
	if (!Cam) return;

	FSlateApplication& Slate = FSlateApplication::Get();
	TSharedPtr<SWindow> Window = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetWindow() : nullptr;
	if (!Window.IsValid()) return;
	// The drawing area, not the window: the frame and title bar sit outside it, and aiming from the window's
	// corner puts every click about thirty pixels low.
	const FSlateRect Client = Window->GetClientRectInScreen();
	const FVector2D ClientTopLeft(Client.Left, Client.Top);
	const FVector2D ClientSize(Client.GetSize());
	auto Spot = [&](float U, float V) { return ClientTopLeft + ClientSize * FVector2D(U, V); };
	const FVector2D Middle = Spot(0.42f, 0.45f);

	auto Press = [&](FKey Button, FVector2D At)
	{
		Slate.SetCursorPos(At);
		// Slate decides which widget a press belongs to from where the pointer already is, so the pointer has to
		// arrive before the button goes down. Without this move a click lands on nothing and a button never fires.
		FPointerEvent Hover(0, At, At, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		Slate.ProcessMouseMoveEvent(Hover);
		FPointerEvent E(0, At, At, TSet<FKey>(), Button, 0.f, FModifierKeysState());
		Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), E);
	};
	auto MoveTo = [&](FKey Held, FVector2D From, FVector2D To)
	{
		TSet<FKey> Down; Down.Add(Held);
		Slate.SetCursorPos(To);
		FPointerEvent E(0, To, From, Down, EKeys::Invalid, 0.f, FModifierKeysState());
		Slate.ProcessMouseMoveEvent(E);
	};
	auto Release = [&](FKey Button, FVector2D At)
	{
		FPointerEvent E(0, At, At, TSet<FKey>(), Button, 0.f, FModifierKeysState());
		Slate.ProcessMouseButtonUpEvent(E);
	};
	auto Drag = [&](FKey Button, FVector2D Delta, int32 Steps)
	{
		FVector2D At = Middle;
		Press(Button, At);
		for (int32 i = 0; i < Steps; ++i)
		{
			const FVector2D Next = At + Delta / Steps;
			MoveTo(Button, At, Next);
			At = Next;
		}
		Release(Button, At);
	};
	auto Note = [&](const TCHAR* Name, bool bPass, const FString& Detail)
	{
		CameraTestLines.Add(FString::Printf(TEXT("{\"test\":\"%s\",\"pass\":%s,\"detail\":\"%s\"}"),
			Name, bPass ? TEXT("true") : TEXT("false"), *Detail));
		NEXA_UE_LOG(Display, TEXT("NexaCameraTest %s: %s - %s"), Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
	};

	// The window must be the active one or Slate discards the input, and then every test below would report a
	// motionless camera whether the camera worked or not.
	Window->BringToFront(true);
	Slate.SetAllUserFocus(Window, EFocusCause::SetDirectly);

	Cam->SetSmoothing(false);      // measure where the camera was told to go, not where the ease has reached

	// The control. Before believing any result about the camera, prove that a synthetic press reaches the interface
	// at all: click the Inside button where the interface says it stands and read the view back out of the subsystem
	// (the second pass of 2026-10-28; until then it clicked Explode, which the interface no longer has). Without this,
	// a test suite that delivered nothing at all would report the camera as broken and look convincing doing it.
	UNexaProjectionSubsystem* Sub = GetWorld()->GetSubsystem<UNexaProjectionSubsystem>();
	const bool InsideBefore = Sub ? Sub->SeeInside() : false;
	{
		FVector2D OnInside = Spot(0.875f, 0.902f);   // the middle of the three mode buttons, when the panel cannot say
		if (const TSharedPtr<SNexaStudioPanel> Panel = UiPanel()) Panel->ModeButtonCentre(ENexaMode::Inside, OnInside);
		Press(EKeys::LeftMouseButton, OnInside);
		Release(EKeys::LeftMouseButton, OnInside);
	}
	const bool InsideAfter = Sub ? Sub->SeeInside() : false;
	Note(TEXT("control_a_synthetic_click_reaches_the_interface"), InsideAfter && !InsideBefore,
		FString::Printf(TEXT("see inside %s -> %s after clicking Inside"), InsideBefore ? TEXT("on") : TEXT("off"), InsideAfter ? TEXT("on") : TEXT("off")));
	if (Sub) { Sub->SetSeeInside(false); }

	const float Yaw0 = Cam->TotalYawDeg;

	// 1 - the gesture a person actually makes: press in the middle of the world with nothing chosen and drag.
	// This is the test that was missing. The suite used to drag with the right button only, so it passed while a
	// plain left-drag - the whole interaction - moved nothing, because the default tool was Select and Select
	// ignored drags. A green suite and an unusable product at the same time.
	Drag(EKeys::LeftMouseButton, FVector2D(240.f, 0.f), 24);
	const float PlainDrag = FMath::Abs(Cam->TotalYawDeg - Yaw0);
	Note(TEXT("plain_drag_orbits_with_no_tool_chosen"), PlainDrag > 5.f,
		FString::Printf(TEXT("turned %.1f deg"), PlainDrag));

	// 2 - and the right button does it too, for anyone who expects that
	const float YawRight = Cam->TotalYawDeg;
	Drag(EKeys::RightMouseButton, FVector2D(240.f, 0.f), 24);
	Note(TEXT("orbit_horizontal"), FMath::Abs(Cam->TotalYawDeg - YawRight) > 5.f,
		FString::Printf(TEXT("turned %.1f deg"), FMath::Abs(Cam->TotalYawDeg - YawRight)));

	// 3 - all the way round, and past it: turning must never stop or snap
	const float YawBefore = Cam->TotalYawDeg;
	for (int32 i = 0; i < 6; ++i) Drag(EKeys::RightMouseButton, FVector2D(300.f, 0.f), 20);
	const float FullSweep = FMath::Abs(Cam->TotalYawDeg - YawBefore);
	Note(TEXT("orbit_360_continuous"), FullSweep > 360.f, FString::Printf(TEXT("swept %.0f deg without stopping"), FullSweep));

	// 4 - tilting works
	const float PitchBefore = Cam->TotalPitchDeg;
	Drag(EKeys::RightMouseButton, FVector2D(0.f, -200.f), 20);
	Note(TEXT("orbit_vertical"), FMath::Abs(Cam->TotalPitchDeg - PitchBefore) > 5.f,
		FString::Printf(TEXT("tilted %.1f deg"), FMath::Abs(Cam->TotalPitchDeg - PitchBefore)));

	// 5 - over the top and round the back. There is no clamp any more, so a long upward drag must keep going past
	// the pole and out the other side rather than stopping at some number somebody once chose.
	const float TiltBefore = Cam->TotalPitchDeg;
	for (int32 i = 0; i < 6; ++i) Drag(EKeys::RightMouseButton, FVector2D(0.f, -300.f), 20);
	const float TiltSweep = FMath::Abs(Cam->TotalPitchDeg - TiltBefore);
	Note(TEXT("tilt_passes_over_the_top_with_no_limit"), TiltSweep > 360.f,
		FString::Printf(TEXT("tilted %.0f deg without stopping"), TiltSweep));

	// 6 - the wheel zooms
	const float DistBefore = Cam->WantedDistanceCm;
	{
		Slate.SetCursorPos(Middle);
		FPointerEvent E(0, Middle, Middle, TSet<FKey>(), EKeys::Invalid, 1.f, FModifierKeysState());
		for (int32 i = 0; i < 5; ++i) Slate.ProcessMouseWheelOrGestureEvent(E, nullptr);
	}
	Note(TEXT("zoom_wheel"), !FMath::IsNearlyEqual(Cam->WantedDistanceCm, DistBefore, 0.5f),
		FString::Printf(TEXT("distance %.1f -> %.1f cm"), DistBefore, Cam->WantedDistanceCm));

	// 7 - the interface still takes its own input: a drag across the command bar must not reach the camera
	const FVector2D OnTheBar = Spot(0.5f, 0.79f);
	const float YawAtBar = Cam->TotalYawDeg;
	{
		FVector2D At = OnTheBar;
		Press(EKeys::LeftMouseButton, At);
		for (int32 i = 0; i < 12; ++i) { const FVector2D N = At + FVector2D(20.f, 0.f); MoveTo(EKeys::LeftMouseButton, At, N); At = N; }
		Release(EKeys::LeftMouseButton, At);
	}
	Note(TEXT("interface_keeps_its_own_input"), FMath::IsNearlyEqual(Cam->TotalYawDeg, YawAtBar, 0.01f),
		FString::Printf(TEXT("dragging across the command bar turned the camera by %.3f deg"), FMath::Abs(Cam->TotalYawDeg - YawAtBar)));

	// 8 - shift and drag pans, and panning must move the pivot rather than turn the camera
	const FVector Pivot = Cam->WantedTarget;
	const float YawAtPan = Cam->TotalYawDeg;
	{
		FVector2D Where = Middle;
		Slate.SetCursorPos(Where);
		FPointerEvent Hover(0, Where, Where, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		Slate.ProcessMouseMoveEvent(Hover);
		FModifierKeysState Shift(true, false, false, false, false, false, false, false, false);
		FPointerEvent Down(0, Where, Where, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, Shift);
		Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Down);
		TSet<FKey> Held; Held.Add(EKeys::LeftMouseButton);
		for (int32 i = 0; i < 16; ++i)
		{
			const FVector2D Next = Where + FVector2D(9.f, 4.f);
			Slate.SetCursorPos(Next);
			FPointerEvent Move(0, Next, Where, Held, EKeys::Invalid, 0.f, Shift);
			Slate.ProcessMouseMoveEvent(Move);
			Where = Next;
		}
		FPointerEvent Up(0, Where, Where, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, Shift);
		Slate.ProcessMouseButtonUpEvent(Up);
	}
	Note(TEXT("pan_is_independent_of_orbit"),
		!Cam->WantedTarget.Equals(Pivot, 0.5f) && FMath::IsNearlyEqual(Cam->TotalYawDeg, YawAtPan, 0.01f),
		FString::Printf(TEXT("pivot moved %.1f cm, turn moved %.3f deg"),
			(Cam->WantedTarget - Pivot).Size(), FMath::Abs(Cam->TotalYawDeg - YawAtPan)));

	// 9 - a part can still be picked, and the world still turns afterwards
	const TArray<uint64> Entities = Sub ? Sub->ProjectedEntities() : TArray<uint64>();
	if (Sub && Entities.Num()) Sub->Select(Entities.Last());
	const float YawAfterPick = Cam->TotalYawDeg;
	Drag(EKeys::RightMouseButton, FVector2D(180.f, 0.f), 18);
	Note(TEXT("orbit_after_selecting"), FMath::Abs(Cam->TotalYawDeg - YawAfterPick) > 5.f,
		FString::Printf(TEXT("selected %d, then turned %.1f deg"), Entities.Num() ? 1 : 0, FMath::Abs(Cam->TotalYawDeg - YawAfterPick)));

	Cam->SetSmoothing(true);
	WriteCameraTest();
	CameraTestDone = true;
	FPlatformMisc::RequestExit(false);
}

void ANexaStudioGameMode::WriteCameraTest()
{
	int32 Passed = 0;
	for (const FString& L : CameraTestLines) if (L.Contains(TEXT("\"pass\":true"))) ++Passed;
	FString Json = FString::Printf(TEXT("{\n  \"schema\": \"nexa.camera-acceptance.v1\",\n  \"passed\": %d,\n  \"total\": %d,\n  \"verdict\": \"%s\",\n  \"tests\": [\n"),
		Passed, CameraTestLines.Num(), (Passed == CameraTestLines.Num() && CameraTestLines.Num() > 0) ? TEXT("PASS") : TEXT("FAIL"));
	for (int32 i = 0; i < CameraTestLines.Num(); ++i) Json += TEXT("    ") + CameraTestLines[i] + (i + 1 < CameraTestLines.Num() ? TEXT(",\n") : TEXT("\n"));
	Json += TEXT("  ]\n}\n");
	FFileHelper::SaveStringToFile(Json, *CameraTestPath);
	NEXA_UE_LOG(Display, TEXT("NexaCameraTest: %d/%d -> %s"), Passed, CameraTestLines.Num(), *CameraTestPath);
}

// The typing check, driven through the real input path as the camera test is (owner's run of 2026-10-23 11:28: typing
// "don't" into the sentence box opened the engine's debug overlay - the apostrophe is its key). Keys typed into the box
// must reach the box only: not the 3D view's own keys (1 to 4 turn the camera, Space plays the timeline) and no debug
// overlay. The control: the same "2" pressed with the 3D view focused does turn the camera, so a pass is never keys that
// went nowhere. Writes nexa.typing-acceptance.v1 to the given file and quits.
void ANexaStudioGameMode::StepTypingTest(float DeltaSeconds)
{
	TypingTestSeconds += DeltaSeconds;
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	ANexaCameraPawn* Cam = PC ? Cast<ANexaCameraPawn>(PC->GetPawn()) : nullptr;
	UNexaProjectionSubsystem* Sub = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	const TSharedPtr<SNexaStudioPanel> Panel = UiPanel();
	TSharedPtr<SWindow> Window = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetWindow() : nullptr;
	if (!Cam || !Sub || !Panel.IsValid() || !Window.IsValid()) return;
	FSlateApplication& Slate = FSlateApplication::Get();
	// one key as the keyboard sends it: down, the character, up
	auto Type = [&Slate](TCHAR C)
	{
		static const FKey Digits[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
		const FKey K = C == TEXT(' ') ? EKeys::SpaceBar : C == TEXT('\'') ? EKeys::Apostrophe : FChar::IsDigit(C) ? Digits[C - TEXT('0')] : FKey(FName(*FString::Chr(FChar::ToUpper(C))));
		const uint32 KeyCode = C == TEXT(' ') ? 0x20u : C == TEXT('\'') ? 0xDEu : (uint32)FChar::ToUpper(C);
		Slate.ProcessKeyDownEvent(FKeyEvent(K, FModifierKeysState(), 0, false, (uint32)C, KeyCode));
		Slate.ProcessKeyCharEvent(FCharacterEvent(C, FModifierKeysState(), 0, false));
		Slate.ProcessKeyUpEvent(FKeyEvent(K, FModifierKeysState(), 0, false, (uint32)C, KeyCode));
	};
	auto Note = [this](const TCHAR* Name, bool bPass, const FString& Detail)
	{
		TypingTestLines.Add(FString::Printf(TEXT("{\"test\":\"%s\",\"pass\":%s,\"detail\":\"%s\"}"), Name, bPass ? TEXT("true") : TEXT("false"), *Detail.Replace(TEXT("\""), TEXT("'"))));
		NEXA_UE_LOG(Display, TEXT("NexaTypingTest %s: %s - %s"), Name, bPass ? TEXT("PASS") : TEXT("FAIL"), *Detail);
	};
	auto DebuggerActors = [this]() { int32 N = 0; for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->GetClass()->GetName().Contains(TEXT("GameplayDebugger"))) ++N; return N; };
	const FString Words = TEXT("add 2 windows don't 1");
	if (TypingTestStage == 0)
	{
		if (TypingTestSeconds < 4.f) return;   // the world loaded and the panel shown
		Window->BringToFront(true);
		Slate.SetAllUserFocus(Window, EFocusCause::SetDirectly);
		Cam->SetSmoothing(false);
		Cam->PresetHome();
		Panel->FocusInstructionBox();
		TypingRot0 = Cam->WantedRot; TypingDistance0 = Cam->WantedDistanceCm; bTypingPlaying0 = Sub->IsPlaying();
		Note(TEXT("control_the_sentence_box_has_the_keyboard"), Panel->IsTyping(), FString::Printf(TEXT("typing=%d"), Panel->IsTyping() ? 1 : 0));
		for (TCHAR C : Words) Type(C);
		TypingTestStage = 1; TypingTestSeconds = 0.f;
		return;
	}
	if (TypingTestStage == 1)
	{
		if (TypingTestSeconds < 1.f) return;   // the player's input is read on the ticks after the keys
		const FString Typed = Panel->InstructionText();
		Note(TEXT("the_words_reach_the_sentence_box"), Typed == Words, TEXT("typed '") + Typed + TEXT("'"));
		Note(TEXT("typing_digits_does_not_turn_the_camera"), Cam->WantedRot.Equals(TypingRot0, 1e-3f) && FMath::IsNearlyEqual(Cam->WantedDistanceCm, TypingDistance0, 0.5f),
			FString::Printf(TEXT("rotation moved %.3f rad, distance %.1f -> %.1f cm"), Cam->WantedRot.AngularDistance(TypingRot0), TypingDistance0, Cam->WantedDistanceCm));
		Note(TEXT("typing_a_space_does_not_play_the_timeline"), Sub->IsPlaying() == bTypingPlaying0, FString::Printf(TEXT("playing %d -> %d"), bTypingPlaying0 ? 1 : 0, Sub->IsPlaying() ? 1 : 0));
		Note(TEXT("no_debug_overlay_is_in_the_application"), DebuggerActors() == 0, FString::Printf(TEXT("%d debugger actors"), DebuggerActors()));
		// the control: the 3D view has the keyboard, and "2" turns the camera to the view from above
		Slate.SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
		Type(TEXT('2'));
		TypingTestStage = 2; TypingTestSeconds = 0.f;
		return;
	}
	if (TypingTestSeconds < 1.f) return;
	Note(TEXT("control_with_the_3d_view_focused_2_does_turn_the_camera"), !Cam->WantedRot.Equals(TypingRot0, 1e-3f), FString::Printf(TEXT("rotation moved %.3f rad"), Cam->WantedRot.AngularDistance(TypingRot0)));
	int32 Passed = 0; for (const FString& L : TypingTestLines) if (L.Contains(TEXT("\"pass\":true"))) ++Passed;
	FString Json = FString::Printf(TEXT("{\n  \"schema\": \"nexa.typing-acceptance.v1\",\n  \"passed\": %d,\n  \"total\": %d,\n  \"verdict\": \"%s\",\n  \"tests\": [\n"),
		Passed, TypingTestLines.Num(), Passed == TypingTestLines.Num() ? TEXT("PASS") : TEXT("FAIL"));
	for (int32 i = 0; i < TypingTestLines.Num(); ++i) Json += TEXT("    ") + TypingTestLines[i] + (i + 1 < TypingTestLines.Num() ? TEXT(",\n") : TEXT("\n"));
	Json += TEXT("  ]\n}\n");
	FFileHelper::SaveStringToFile(Json, *TypingTestPath);
	NEXA_UE_LOG(Display, TEXT("NexaTypingTest: %d/%d -> %s"), Passed, TypingTestLines.Num(), *TypingTestPath);
	Cam->SetSmoothing(true);
	TypingTestDone = true;
	FPlatformMisc::RequestExit(false);
}

// The milestone, run by the packaged application on itself.
//
// Nothing here is a benchmark and nothing is a Python harness. The application types the unseen engine sentence into
// its own Say(), the way a person would, and then waits for the local model the way a person would - while the
// interface stays responsive and the creation card shows what is happening. When the understanding lands it is
// photographed, saved, and written into a report the gate can read. The second half of the milestone is a second run
// with -NexaUnderstanding=<that file>, which must show the same hierarchy without a model at all.
void ANexaStudioGameMode::StepUnderstandTest(float DeltaSeconds)
{
	UnderstandSeconds += DeltaSeconds;
	UNexaProjectionSubsystem* P = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	if (!P) return;
	// No screenshots in this run. A screenshot reads the frame back through D3D12, and with a five-gigabyte model
	// resident beside Unreal on this machine that readback crashed the render thread (CommitReservedResource,
	// access violation) - the first attempt at this milestone died at its 8-second photograph. The picture of the
	// concept card is taken in the restart half, -NexaUnderstanding= with -NexaUiShot=, where no model is loaded.

	switch (UnderstandStage)
	{
	case 0:   // the panel is up; say the sentence
		if (UnderstandSeconds > 3.0f)
		{
			const FString Sentence = TEXT("Create a single-cylinder four-stroke engine and show one operating cycle.");
			FString Reply;
			const bool bAccepted = P->Say(Sentence, Reply);
			NEXA_UE_LOG(Display, TEXT("NexaUnderstandTest: said -> %s%s"), bAccepted ? TEXT("") : TEXT("(refused) "), *Reply);
			UnderstandReply = Reply; bUnderstandAccepted = bAccepted;
			UnderstandStage = bAccepted && P->IsUnderstanding() ? 1 : 9;
		}
		break;
	case 1:   // the model is working; the interface stays alive and the log says so
		if (UnderstandSeconds > 8.0f) { NEXA_UE_LOG(Display, TEXT("NexaUnderstandTest: interface alive while the model works: %s"), *P->UnderstandingProgress()); UnderstandStage = 2; }
		break;
	case 2:
		if (P->HasUnderstanding() || (!P->IsUnderstanding() && P->UnderstandingJustFinished())) { UnderstandStage = 3; UnderstandLandedAt = UnderstandSeconds; }
		else if (UnderstandSeconds > 1500.f) { NEXA_UE_LOG(Error, TEXT("NexaUnderstandTest: gave up after 25 minutes")); UnderstandStage = 9; }
		break;
	case 3:   // let the card lay out, then save
		if (UnderstandSeconds > UnderstandLandedAt + 1.5f)
		{
			P->SaveUnderstanding(FPaths::Combine(UnderstandTestDir, TEXT("engine-understanding.json")));
			UnderstandStage = 4;
		}
		break;
	case 4:
		if (UnderstandSeconds > UnderstandLandedAt + 4.0f) { UnderstandStage = 9; }
		break;
	case 9:
	{
		const auto* U = P->GetUnderstanding();
		FString Json = TEXT("{\n");
		Json += FString::Printf(TEXT("  \"schema\": \"nexa.understand-test.v1\",\n  \"accepted\": %s,\n  \"reply\": \"%s\",\n"),
			bUnderstandAccepted ? TEXT("true") : TEXT("false"), *UnderstandReply.ReplaceCharWithEscapedChar());
		if (U)
		{
			const auto& G = U->validated.graph;
			Json += FString::Printf(TEXT("  \"ok\": %s,\n  \"subject\": \"%s\",\n  \"requested_subject\": \"%s\",\n  \"parts\": %d,\n  \"systems\": %d,\n  \"relationships\": %d,\n  \"behaviours\": %d,\n  \"cycle_stages\": %d,\n  \"dimensions\": %d,\n  \"assessment\": %s,\n  \"degraded\": %s,\n  \"all_pass\": %s,\n  \"repair_attempts\": %d,\n  \"seconds_to_outline\": %.1f,\n  \"seconds_total\": %.1f,\n  \"tokens\": %d,\n  \"error\": \"%s\",\n"),
				U->ok ? TEXT("true") : TEXT("false"), UTF8_TO_TCHAR(G.subject.c_str()), UTF8_TO_TCHAR(G.requested_subject.c_str()), (int32)G.parts.size(), (int32)G.systems.size(), (int32)G.relationships.size(),
				(int32)G.behaviours.size(), G.cycle ? (int32)G.cycle->stages.size() : 0, (int32)G.dimensions.size(), UTF8_TO_TCHAR(U->validated.assessment.toJson().dump().c_str()), U->validated.assessment.degraded ? TEXT("true") : TEXT("false"), U->validated.assessment.allPass() ? TEXT("true") : TEXT("false"),
				U->repair_attempts, U->seconds_to_outline, U->seconds_total, U->tokens_total, UTF8_TO_TCHAR(U->detail.c_str()));
			Json += TEXT("  \"part_names\": [");
			for (int32 i = 0; i < (int32)G.parts.size(); ++i) Json += FString::Printf(TEXT("%s\"%s\""), i ? TEXT(", ") : TEXT(""), UTF8_TO_TCHAR(G.parts[i].name.c_str()));
			Json += TEXT("],\n");
		}
		else Json += TEXT("  \"ok\": false,\n");
		Json += FString::Printf(TEXT("  \"wall_seconds\": %.1f,\n  \"template_used\": false\n}\n"), UnderstandSeconds);
		FFileHelper::SaveStringToFile(Json, *FPaths::Combine(UnderstandTestDir, TEXT("understand-report.json")));
		NEXA_UE_LOG(Display, TEXT("NexaUnderstandTest: report written to %s"), *UnderstandTestDir);
		UnderstandStage = 10;
		FPlatformMisc::RequestExit(false);
		break;
	}
	default: break;
	}
}

// The room the thing is presented in.
//
// A white room, because a person asked to be able to see what they made and a dark one was hard to read. It is six
// inward-facing planes rather than a floor: a floor works from above and fails the moment you go under it, because
// a single-sided plane between the eye and the object either hides it or vanishes and leaves black. Hiding the
// floor when the camera dropped below it left the background dark from underneath, which then made a light
// interface unreadable there. A closed box has no such angle. Wherever the camera goes it is inside, and every
// direction it can look is the same quiet white.
//
// Every piece is an engine primitive, so nothing new is loaded by path at run time and nothing can be quietly left
// out of a cook.
static void NexaWhiteRoomAir(UExponentialHeightFogComponent* F)
{
	// Thick enough that everything past a couple of metres is pure air. The walls are then never seen as
	// walls - no corner, no seam, no horizon - only an even white that the thing stands in.
	F->SetFogDensity(NexaEnvFloat(TEXT("NEXA_FOG_DENSITY"), 2.0f));
	// Exponential height fog thins as it rises, which left the ceiling of the room unfogged and its corner
	// visible as a hard seam across the top of the picture. A near-zero falloff makes the air the same
	// everywhere, which is what a white room needs.
	F->SetFogHeightFalloff(0.f);
	// The exposure is fixed at -4.5 EV, which divides everything by about 22. A fog colour of 3 lands at 0.14
	// - mid grey - which is what a white room looked like the first two times. Twenty gets it to white.
	F->SetFogInscatteringColor(FLinearColor(20.0f, 20.3f, 20.8f));
	F->SetFogMaxOpacity(1.0f);
}

void ANexaStudioGameMode::EnsureEnvironment()
{
	UWorld* W = GetWorld();
	if (!W || Walls.Num() > 0) return;

	if (AExponentialHeightFog* Fog = W->SpawnActor<AExponentialHeightFog>())
	{
		Air = Fog;
		if (UExponentialHeightFogComponent* F = Fog->GetComponent())
		{
			NexaWhiteRoomAir(F);
			F->SetStartDistance(90.f);
			F->MarkRenderStateDirty();
		}
	}

	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!Plane) return;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaSurface.M_NexaSurface"));
	if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// Six normals, each pointing back at the middle of the room.
	const FVector Inward[6] = { FVector::UpVector, -FVector::UpVector, FVector::ForwardVector, -FVector::ForwardVector,
	                            FVector::RightVector, -FVector::RightVector };
	for (const FVector& Normal : Inward)
	{
		AStaticMeshActor* Wall = W->SpawnActor<AStaticMeshActor>();
		if (!Wall) continue;
		Wall->SetMobility(EComponentMobility::Movable);
		UStaticMeshComponent* C = Wall->GetStaticMeshComponent();
		C->SetStaticMesh(Plane);
		C->SetCastShadow(false);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // never selectable, never blocks a click
		if (Base)
		{
			if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Base))
			{
				M->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.930f, 0.935f, 0.945f));
				M->SetScalarParameterValue(TEXT("Roughness"), 1.0f);
				M->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
				M->SetScalarParameterValue(TEXT("Specular"), 0.0f);
			}
		}
		Wall->SetActorRotation(FRotationMatrix::MakeFromZ(Normal).Rotator());
		Walls.Add(Wall);
		WallNormals.Add(Normal);
	}
	GroundPlaced = false;
}

// The room is sized around the thing in it: big enough that the walls are never close enough to read as walls, and
// always far enough out that the camera stays inside however far it is pulled back.
void ANexaStudioGameMode::PlaceGround(const FBox& BoundsCm)
{
	if (Walls.Num() == 0 || !BoundsCm.IsValid) return;
	LastGroundBounds = BoundsCm;
	const FVector Centre = BoundsCm.GetCenter();
	const float Reach = FMath::Max(BoundsCm.GetExtent().Size(), 25.f);
	float Half = FMath::Max(Reach * 60.f, 3000.f);
	// outdoors (2026-11-04) the room is the sky: it stands beyond the whole of the haze, which covers it in the sky's tint,
	// as NEXA-3's background is its sky colour behind its haze
	if (bOutdoors) Half = FMath::Max(Half, Look.HazeFullM * 300.f);   // three times the haze's reach: at 1.5 times its corners still showed
	// The air begins just beyond the thing and is opaque almost at once. That is what makes the room white: the
	// walls are never seen at all, only the light they put into the air, so there is no corner, no seam and no
	// horizon anywhere - just an even white the thing stands in. Six lit planes always shade differently from one
	// another, and any two of them meeting is a visible edge; the fix is not to light them better but not to see
	// them. Outdoors the air is the haze of the time of day, from SetOutdoors.
	if (Air && !bOutdoors)
	{
		if (UExponentialHeightFogComponent* F = Air->GetComponent())
		{
			F->SetStartDistance(FMath::Max(Reach * 3.2f, 60.f));
			F->MarkRenderStateDirty();
		}
	}
	for (int32 i = 0; i < Walls.Num(); ++i)
	{
		if (!Walls[i]) continue;
		// All six the same distance out, the floor included. Putting the floor at the foot of the thing read better
		// from above and then failed completely: dropping the camera below it put the eye outside the room, and the
		// white went grey. A thing in a white void has no floor to stand on, which is the trade: it can be looked at
		// from underneath, and from underneath the room is still white.
		const FVector Normal = WallNormals[i];
		Walls[i]->SetActorLocation(Centre - Normal * Half);
		Walls[i]->SetActorScale3D(FVector(Half * 0.03f));      // the engine plane is 100 cm across at scale 1
	}
	GroundPlaced = true;
}

// ---------------- the look of a building (2026-11-04, the owner's request: the look of the owner's NEXA-3 viewer)
//
// Everything is read from look-v1.json, where each number names the NEXA-3 file and line it came from. View only.

static FLinearColor NexaLookColour(const nexa::foundation::Json& J, const char* Key, const FLinearColor& Fallback)
{
	if (!J.is_object() || !J.contains(Key) || !J.at(Key).is_string()) return Fallback;
	return FLinearColor(FColor::FromHex(UTF8_TO_TCHAR(J.at(Key).get<std::string>().c_str())));   // written as sRGB, drawn linear
}

static float NexaLookNumber(const nexa::foundation::Json& J, const char* Key, float Fallback)
{
	return J.is_object() && J.contains(Key) && J.at(Key).is_number() ? J.at(Key).get<float>() : Fallback;
}

// NEXA-3's own hash (web/gl/architecture.js _tree): the same tree every time, never a random one
static float NexaLookHash(float A, float B)
{
	const double N = FMath::Sin(static_cast<double>(A) * 127.1 + static_cast<double>(B) * 311.7) * 43758.5453;
	return static_cast<float>(N - FMath::FloorToDouble(N));
}

void ANexaStudioGameMode::LoadLook(UNexaProjectionSubsystem* P)
{
	if (!P) return;
	const std::string Folder = P->GetComposition().VocabularyPath();
	const FString File = Folder.empty() ? FString() : FString(UTF8_TO_TCHAR((std::filesystem::path(Folder) / nexa::knowledge::kLookFile).string().c_str()));
	FString Text;
	if (File.IsEmpty() || !FFileHelper::LoadFileToString(Text, *File))
	{
		NEXA_UE_LOG(Warning, TEXT("NexaLook: no look file (%s); everything stands in the white room"), File.IsEmpty() ? TEXT("no vocabulary folder was found") : *File);
		return;
	}
	using nexa::foundation::Json;
	try
	{
		const Json J = Json::parse(std::string(TCHAR_TO_UTF8(*Text)));
		for (const Json& T : J.value("times_of_day", Json::array()))
		{
			FTimeOfDay D;
			D.Id = UTF8_TO_TCHAR(T.value("id", std::string()).c_str());
			D.Word = UTF8_TO_TCHAR(T.value("word", std::string()).c_str());
			D.CompassDeg = NexaLookNumber(T, "sun_compass_deg", 0.f);
			D.ElevationDeg = NexaLookNumber(T, "sun_elevation_deg", 30.f);
			D.SunStrength = NexaLookNumber(T, "sun_strength", 1.f);
			D.Fill = NexaLookNumber(T, "fill", 0.5f);
			D.Exposure = NexaLookNumber(T, "exposure", 1.f);
			D.SunColour = NexaLookColour(T, "sun_colour", FLinearColor::White);
			D.SkyTint = NexaLookColour(T, "sky_tint", FLinearColor::White);
			D.FillTint = NexaLookColour(T, "fill_tint", FLinearColor::White);   // the night's moonlit blue (2026-11-05); none by day
			D.bLamps = T.value("lamps", false);
			if (!D.Id.IsEmpty()) Look.Times.Add(D);
		}
		Look.DefaultTime = UTF8_TO_TCHAR(J.value("default_time", std::string()).c_str());
		Look.ChangeSeconds = NexaLookNumber(J, "change_seconds", 2.f);
		const Json Pass = J.value("day_passing", Json::object());
		Look.PassChangeSeconds = NexaLookNumber(Pass, "change_seconds", 7.f);
		Look.PassHoldSeconds = NexaLookNumber(Pass, "hold_seconds", 2.5f);
		for (const Json& O : Pass.value("order", Json::array())) if (O.is_string()) Look.PassOrder.Add(UTF8_TO_TCHAR(O.get<std::string>().c_str()));
		const Json L = J.value("light", Json::object());
		Look.FillSky = NexaLookColour(L, "fill_sky_colour", Look.FillSky);
		Look.FillGround = NexaLookColour(L, "fill_ground_colour", Look.FillGround);
		Look.LuxPerStrength = NexaLookNumber(L, "lux_per_strength", Look.LuxPerStrength);
		Look.FillTopScale = NexaLookNumber(L, "fill_top_scale", Look.FillTopScale);
		Look.FillSideScale = NexaLookNumber(L, "fill_side_scale", Look.FillSideScale);
		Look.FillSideGroundShare = FMath::Clamp(NexaLookNumber(L, "fill_side_ground_share", Look.FillSideGroundShare), 0.f, 1.f);
		Look.ExposureBias = NexaLookNumber(L, "exposure_bias_ev", Look.ExposureBias);
		Look.ShadowDistanceFactor = NexaLookNumber(L, "shadow_distance_factor", Look.ShadowDistanceFactor);
		Look.ShadowMinM = NexaLookNumber(L, "shadow_min_m", Look.ShadowMinM);
		const Json H = J.value("haze", Json::object());
		Look.HazeStartM = NexaLookNumber(H, "start_m", Look.HazeStartM);
		Look.HazeFullM = NexaLookNumber(H, "full_m", Look.HazeFullM);
		Look.HazeDensity = NexaLookNumber(H, "density", Look.HazeDensity);
		Look.HazeBrightness = NexaLookNumber(H, "brightness", Look.HazeBrightness);
		const Json G = J.value("ground", Json::object());
		Look.Ground = NexaLookColour(G, "colour", Look.Ground);
		Look.GroundBelowM = NexaLookNumber(G, "below_m", Look.GroundBelowM);
		Look.GroundReachM = NexaLookNumber(G, "reach_m", Look.GroundReachM);
		Look.GroundOf = UTF8_TO_TCHAR(G.value("covered_with", std::string()).c_str());
		const Json Pl = J.value("plot", Json::object());
		Look.Plot = NexaLookColour(Pl, "colour", Look.Plot);
		Look.PlotBelowM = NexaLookNumber(Pl, "below_m", Look.PlotBelowM);
		Look.PlotThicknessM = NexaLookNumber(Pl, "thickness_m", Look.PlotThicknessM);
		Look.NoPlotMarginM = NexaLookNumber(Pl, "no_plot_margin_m", Look.NoPlotMarginM);
		Look.PlotOf = UTF8_TO_TCHAR(Pl.value("covered_with", std::string()).c_str());
		const Json R = J.value("road", Json::object());
		Look.Road = NexaLookColour(R, "colour", Look.Road);
		Look.Curb = NexaLookColour(R, "curb_colour", Look.Curb);
		Look.RoadOf = UTF8_TO_TCHAR(R.value("covered_with", std::string()).c_str());
		Look.RoadWidthM = NexaLookNumber(R, "width_m", Look.RoadWidthM);
		Look.RoadGapM = NexaLookNumber(R, "gap_m", Look.RoadGapM);
		Look.RoadTopBelowM = NexaLookNumber(R, "top_below_m", Look.RoadTopBelowM);
		Look.RoadThicknessM = NexaLookNumber(R, "thickness_m", Look.RoadThicknessM);
		Look.CurbGapM = NexaLookNumber(R, "curb_gap_m", Look.CurbGapM);
		Look.CurbWidthM = NexaLookNumber(R, "curb_width_m", Look.CurbWidthM);
		Look.CurbTopM = NexaLookNumber(R, "curb_top_m", Look.CurbTopM);
		Look.CurbBottomBelowM = NexaLookNumber(R, "curb_bottom_below_m", Look.CurbBottomBelowM);
		Look.RoadReachM = NexaLookNumber(R, "reach_m", Look.RoadReachM);
		const Json Tr = J.value("trees", Json::object());
		Look.Trunk = NexaLookColour(Tr, "trunk_colour", Look.Trunk);
		for (const Json& Hex : Tr.value("greens", Json::array())) if (Hex.is_string()) Look.Greens.Add(FLinearColor(FColor::FromHex(UTF8_TO_TCHAR(Hex.get<std::string>().c_str()))));
		Look.TrunkHeightM = NexaLookNumber(Tr, "trunk_height_m", Look.TrunkHeightM);
		Look.TrunkRadiusM = NexaLookNumber(Tr, "trunk_radius_m", Look.TrunkRadiusM);
		Look.Clusters = Tr.value("clusters", Look.Clusters);
		Look.SpreadM = NexaLookNumber(Tr, "cluster_spread_m", Look.SpreadM);
		Look.DepthM = NexaLookNumber(Tr, "cluster_depth_m", Look.DepthM);
		Look.BaseM = NexaLookNumber(Tr, "cluster_base_m", Look.BaseM);
		Look.RiseM = NexaLookNumber(Tr, "cluster_rise_m", Look.RiseM);
		Look.RadiusM = NexaLookNumber(Tr, "cluster_radius_m", Look.RadiusM);
		Look.RadiusExtraM = NexaLookNumber(Tr, "cluster_radius_extra_m", Look.RadiusExtraM);
		for (const Json& N : Tr.value("near", Json::array()))
		{
			FLook::FNearTree T; T.OffSideM = NexaLookNumber(N, "off_side_m", 0.f); T.Along = NexaLookNumber(N, "along", 0.5f); T.Scale = NexaLookNumber(N, "scale", 1.f);
			Look.Near.Add(T);
		}
		Look.DistantCount = Tr.value("distant_count", Look.DistantCount);
		Look.DistantRadiusM = NexaLookNumber(Tr, "distant_radius_m", Look.DistantRadiusM);
		Look.DistantScale = NexaLookNumber(Tr, "distant_scale", Look.DistantScale);
		const Json Lp = J.value("lamps", Json::object());
		Look.LampLumens = NexaLookNumber(Lp, "lumens", Look.LampLumens);
		Look.LampReachM = NexaLookNumber(Lp, "reach_m", Look.LampReachM);
		Look.LampBelowM = NexaLookNumber(Lp, "below_m", Look.LampBelowM);
		Look.LampColour = NexaLookColour(Lp, "colour", Look.LampColour);
	}
	catch (const std::exception& E)
	{
		NEXA_UE_LOG(Warning, TEXT("NexaLook: %s could not be read (%s); everything stands in the white room"), *File, UTF8_TO_TCHAR(E.what()));
		Look = FLook();
		return;
	}
	if (Look.Greens.IsEmpty()) Look.Greens.Add(Look.Ground);
	Look.bLoaded = Look.Times.Num() > 0;
	TArray<FString> Ids, Words;
	for (const FTimeOfDay& T : Look.Times) { Ids.Add(T.Id); Words.Add(T.Word); }
	P->SetTimesOfDay(Ids, Words, Look.DefaultTime);
	NEXA_UE_LOG(Display, TEXT("NexaLook: read %s - %d times of day (%s first), the day passing in %d steps"), *File, Look.Times.Num(), *P->TimeOfDay(), Look.PassOrder.Num());
}

ANexaStudioGameMode::FLightState ANexaStudioGameMode::LightOf(const FString& TimeId) const
{
	FLightState S;
	for (const FTimeOfDay& T : Look.Times)
		if (T.Id == TimeId)
		{
			S.CompassDeg = T.CompassDeg; S.ElevationDeg = T.ElevationDeg; S.Sun = T.SunStrength; S.Fill = T.Fill; S.Exposure = T.Exposure;
			S.Lamps = T.bLamps ? 1.f : 0.f; S.SunColour = T.SunColour; S.Sky = T.SkyTint; S.FillTint = T.FillTint;
			break;
		}
	return S;
}

void ANexaStudioGameMode::SetExposureBias(float Bias)
{
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		if (AActor* VT = PC->GetViewTarget())
			if (UCameraComponent* Cam = VT->FindComponentByClass<UCameraComponent>()) Cam->PostProcessSettings.AutoExposureBias = Bias;
}

// One moment of the light: the sun where the time of day puts it (towards the sun: east +X, north +Y, up +Z - the planner's
// frame, where the front is the south side), NEXA-3's hemisphere through the five fills, the haze in the sky's tint, the
// exposure of the time of day, and the lamps lit at night.
void ANexaStudioGameMode::ApplyLight(const FLightState& S, UNexaProjectionSubsystem* P)
{
	LightNow = S;
	if (!bOutdoors || !Sun) return;
	const float C = FMath::DegreesToRadians(S.CompassDeg), E = FMath::DegreesToRadians(S.ElevationDeg);
	const FVector ToSun(FMath::Sin(C) * FMath::Cos(E), FMath::Cos(C) * FMath::Cos(E), FMath::Sin(E));
	Sun->SetActorRotation(FRotationMatrix::MakeFromX(-ToSun).Rotator());   // a directional light shines along its forward
	if (ULightComponent* L = Sun->GetLightComponent()) { L->SetIntensity(S.Sun * Look.LuxPerStrength); L->SetLightColor(S.SunColour); }
	// from above and below NEXA-3's hemisphere as it is; from the sides stronger and mostly the sky's colour (the look file says why)
	const float Fill = S.Fill * Look.LuxPerStrength;
	const FLinearColor Side = FMath::Lerp(Look.FillSky, Look.FillGround, Look.FillSideGroundShare);
	for (int32 i = 0; i < FillLights.Num(); ++i)
		if (ULightComponent* L = FillLights[i] ? FillLights[i]->GetLightComponent() : nullptr)
		{
			// a wall lit by the three side lights at 120 degrees gets 0.87 to 1.0 of one of them: 1.07 brings the mean to one
			L->SetIntensity(i < 2 ? Fill * Look.FillTopScale : Fill * Look.FillSideScale * 1.07f);
			// in the time of day's tint: the night's moonlit blue (the look file's night_note), white by day
			L->SetLightColor((i == 0 ? Look.FillSky : i == 1 ? Look.FillGround : Side) * S.FillTint);
		}
	if (UExponentialHeightFogComponent* F = Air ? Air->GetComponent() : nullptr) F->SetFogInscatteringColor(S.Sky * Look.HazeBrightness);
	SetExposureBias(Look.ExposureBias + FMath::Log2(FMath::Max(S.Exposure, 0.01f)));
	if (P) P->SetNight(S.Lamps >= 0.5f);
}

void ANexaStudioGameMode::SetOutdoors(bool bOn)
{
	bOutdoors = bOn;
	for (ADirectionalLight* L : StudioLights) if (L && L->GetLightComponent()) L->GetLightComponent()->SetVisibility(!bOn);
	for (ADirectionalLight* L : FillLights) if (L && L->GetLightComponent()) L->GetLightComponent()->SetVisibility(bOn);
	if (Sun && Sun->GetLightComponent()) Sun->GetLightComponent()->SetVisibility(bOn);
	for (AStaticMeshActor* A : OutdoorPieces) if (A) A->SetActorHiddenInGame(!bOn);
	if (UExponentialHeightFogComponent* F = Air ? Air->GetComponent() : nullptr)
	{
		if (bOn)
		{
			// NEXA-3's haze: from 55 m, whole by 260 m, the same at every height, in the sky's tint (ApplyLight)
			F->SetFogDensity(Look.HazeDensity);
			F->SetFogHeightFalloff(0.f);
			F->SetStartDistance(Look.HazeStartM * 100.f);
			F->SetFogMaxOpacity(1.f);
		}
		else NexaWhiteRoomAir(F);
		F->MarkRenderStateDirty();
	}
	if (LastGroundBounds.IsValid) PlaceGround(LastGroundBounds);   // the room's reach, and the white room's air
	UNexaProjectionSubsystem* P = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	if (bOn) ApplyLight(LightNow, P);
	else
	{
		SetExposureBias(NexaEnvFloat(TEXT("NEXA_EXPOSURE_BIAS"), -4.5f));
		if (P) { P->SetNight(false); P->SetSunShadows(false); }
		// the white room: no room lights, and the camera goes anywhere again
		for (APointLight* L : LampLights) if (L && L->GetLightComponent()) L->GetLightComponent()->SetVisibility(false);
		SetCameraGround(false, 0.f);
	}
	OutdoorQuick = 0; OutdoorSignature = 0;   // placed again
	NEXA_UE_LOG(Display, TEXT("NexaLook: %s"), bOn ? TEXT("outdoors - the ground, the sky's haze and the sun of the time of day") : TEXT("the white room and the studio lights - what is drawn is not a building"));
}

AStaticMeshActor* ANexaStudioGameMode::OutdoorPiece(UStaticMesh* Mesh, const FLinearColor& Colour, bool bCastShadow)
{
	AStaticMeshActor* A = Mesh && GetWorld() ? GetWorld()->SpawnActor<AStaticMeshActor>() : nullptr;
	if (!A) return nullptr;
	A->SetMobility(EComponentMobility::Movable);
	UStaticMeshComponent* C = A->GetStaticMeshComponent();
	C->SetStaticMesh(Mesh);
	C->SetCastShadow(bCastShadow);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // never chosen by a click, never hides a room's name
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaSurface.M_NexaSurface"));
	if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (Base)
		if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Base))
		{
			M->SetVectorParameterValue(TEXT("Color"), Colour);
			M->SetScalarParameterValue(TEXT("Roughness"), 1.0f);
			M->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
			M->SetScalarParameterValue(TEXT("Specular"), 0.0f);
		}
	A->SetActorHiddenInGame(!bOutdoors);
	OutdoorPieces.Add(A);
	return A;
}

// An outdoor piece's surface picture (2026-11-15, the owner: "nexa need to use for real photo frame generation and used in
// 4d"): the one the texture list gives for its kind ("ground", "plot", "road": the list's "drawn_from" names each kind's
// picture folder) and what the look file says it is covered with, drawn by the same function as a wall's or a floor's
// (ANexaEntityActor::SurfaceFor) once the piece is placed. The piece keeps the look's own colour and takes the photo's
// light and dark; with no such picture it stays in its flat colour.
void ANexaStudioGameMode::ShowOutdoorSurface(AStaticMeshActor* Piece, const TCHAR* KindWord, const FString& CoveredWith, const FLinearColor& Colour)
{
	if (!Piece || CoveredWith.IsEmpty()) return;
	if (UMaterialInstanceDynamic* Surface = ANexaEntityActor::SurfaceFor(Piece, KindWord, CoveredWith, Piece->GetActorTransform(), &Colour))
		Piece->GetStaticMeshComponent()->SetMaterial(0, Surface);
}

// Where the outdoor pieces stand, from what is drawn: the ground under everything, the plot the brief gave (else the lawn the
// building stands on), the road the brief said, NEXA-3's three trees beside the plot and its distant ring of trees.
void ANexaStudioGameMode::PlaceOutdoors(UNexaProjectionSubsystem* P)
{
	uint32 Quick = HashCombine(GetTypeHash(P->ShownStamp()), GetTypeHash(P->ActorCount()));
	Quick = HashCombine(Quick, HashCombine(GetTypeHash(P->ProposalGhostCount()), GetTypeHash(P->SketchGhostCount())));
	Quick = HashCombine(Quick, GetTypeHash(P->PendingRefinements()));
	if (Quick == OutdoorQuick && OutdoorPieces.Num() > 0) return;   // nothing drawn changed
	// while a build is landing, piece by piece, what stands outdoors stays as it is and is placed again once the build has
	// landed (the first pictures of 2026-11-04: placed on every frame of the approval, the ground went from the old draft's to
	// none and back, and every tree was made again each time)
	if (OutdoorPieces.Num() > 0 && (P->IsCreating() || P->HasPendingProjectionWork())) return;
	OutdoorQuick = Quick;
	const FBox Foot = P->BuildingFootprintCm();
	// a design stands or is drafted but its pieces are not read yet (the frame after an approval): what stands outdoors stays
	if (!Foot.IsValid && OutdoorPieces.Num() > 0 && (P->DesignVersion() > 0 || P->HasOpenProposal() || P->SketchGhostCount() > 0)) { OutdoorQuick = 0; return; }
	const float GroundZ = Foot.IsValid ? P->GroundLevelCm() : 0.f;
	// a building stands on this ground: the eye stays above it, so its underside is never the view (2026-11-05, the owner's
	// review); with nothing standing, the camera goes anywhere, as it always has
	SetCameraGround(Foot.IsValid != 0, GroundZ);
	FVector2D PlotCm; const bool bPlot = Foot.IsValid && P->BriefPlotCm(PlotCm);
	FString RoadWord; const bool bRoad = Foot.IsValid && P->BriefRoadSide(RoadWord);
	uint32 Sig = HashCombine(GetTypeHash(Foot.IsValid ? Foot.Min : FVector::ZeroVector), GetTypeHash(Foot.IsValid ? Foot.Max : FVector::ZeroVector));
	Sig = HashCombine(Sig, HashCombine(GetTypeHash(GroundZ), GetTypeHash(bPlot ? PlotCm : FVector2D::ZeroVector)));
	Sig = HashCombine(Sig, HashCombine(GetTypeHash(bRoad), GetTypeHash(RoadWord)));
	if (Sig == OutdoorSignature && OutdoorPieces.Num() > 0) return;
	OutdoorSignature = Sig;
	for (AStaticMeshActor* A : OutdoorPieces) if (A) A->Destroy();
	OutdoorPieces.Reset();
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// the engine's basic shapes are 100 cm across about their middle (the plane 100 cm square at its own height): a scale of
	// one is a metre
	auto Box = [this, Cube](const FVector& MinCm, const FVector& MaxCm, const FLinearColor& Colour, bool bShadow, const TCHAR* KindWord = nullptr, const FString& CoveredWith = FString())
	{
		if (AStaticMeshActor* A = OutdoorPiece(Cube, Colour, bShadow))
		{
			A->SetActorLocation((MinCm + MaxCm) * 0.5f); A->SetActorScale3D((MaxCm - MinCm) / 100.f);
			if (KindWord) ShowOutdoorSurface(A, KindWord, CoveredWith, Colour);
		}
	};
	const FVector Centre = Foot.IsValid ? Foot.GetCenter() : FVector::ZeroVector;
	const float Cm = 100.f;
	// the ground, to beyond the whole haze, NEXA-3's 0.2 m below the lawn the building stands on
	const float GroundTop = GroundZ - Look.GroundBelowM * Cm;
	if (AStaticMeshActor* A = OutdoorPiece(Plane, Look.Ground, false))
	{
		A->SetActorLocation(FVector(Centre.X, Centre.Y, GroundTop));
		A->SetActorScale3D(FVector(Look.GroundReachM * 2.f, Look.GroundReachM * 2.f, 1.f));
		ShowOutdoorSurface(A, TEXT("ground"), Look.GroundOf, Look.Ground);
	}
	if (!Foot.IsValid) { NEXA_UE_LOG(Display, TEXT("NexaLook: the ground alone - nothing stands yet")); return; }
	// the plot: the brief's, long side along the building's long side, centred on it; else the building's footprint and the
	// services planner's margin, in the ground's own green, so no plot is drawn that nobody gave
	const FVector Size = Foot.GetSize();
	FVector2D Half(Size.X * 0.5f + Look.NoPlotMarginM * Cm, Size.Y * 0.5f + Look.NoPlotMarginM * Cm);
	if (bPlot)
	{
		const bool bXLong = Size.X >= Size.Y;
		const float Long = static_cast<float>(FMath::Max(PlotCm.X, PlotCm.Y)), Short = static_cast<float>(FMath::Min(PlotCm.X, PlotCm.Y));
		Half = FVector2D((bXLong ? Long : Short) * 0.5f, (bXLong ? Short : Long) * 0.5f);
	}
	const float LawnTop = GroundZ - Look.PlotBelowM * Cm;
	Box(FVector(Centre.X - Half.X, Centre.Y - Half.Y, LawnTop - FMath::Max(Look.PlotThicknessM * Cm, LawnTop - GroundTop)),
	    FVector(Centre.X + Half.X, Centre.Y + Half.Y, LawnTop), bPlot ? Look.Plot : Look.Ground, false, bPlot ? TEXT("plot") : TEXT("ground"), bPlot ? Look.PlotOf : Look.GroundOf);
	// the road on the side the brief says (front, back, left, right, or a compass point), else along the front, where the door
	// is (the planner's rule: the front is the south side)
	FString RoadSide = bRoad ? FString(UTF8_TO_TCHAR(nexa::planning::sideOfWord(std::string(TCHAR_TO_UTF8(*RoadWord.ToLower()))).c_str())) : FString();
	if (bRoad && RoadSide.IsEmpty()) RoadSide = UTF8_TO_TCHAR(nexa::planning::sideOfWord("front").c_str());
	if (bRoad)
	{
		const FVector2D Out = RoadSide == TEXT("north") ? FVector2D(0.f, 1.f) : RoadSide == TEXT("east") ? FVector2D(1.f, 0.f) : RoadSide == TEXT("west") ? FVector2D(-1.f, 0.f) : FVector2D(0.f, -1.f);
		const FVector2D Along(FMath::Abs(Out.Y), FMath::Abs(Out.X));
		const float Edge = static_cast<float>(FMath::Abs(Out.X) > 0.5f ? Half.X : Half.Y);
		auto Strip = [&](float From, float To, float Bottom, float Top, const FLinearColor& Colour, const TCHAR* KindWord = nullptr, const FString& CoveredWith = FString())
		{
			const FVector2D A = FVector2D(Centre.X, Centre.Y) + Out * (Edge + From) - Along * Look.RoadReachM * Cm;
			const FVector2D B = FVector2D(Centre.X, Centre.Y) + Out * (Edge + To) + Along * Look.RoadReachM * Cm;
			Box(FVector(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), Bottom), FVector(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y), Top), Colour, false, KindWord, CoveredWith);
		};
		const float RoadTop = GroundZ - Look.RoadTopBelowM * Cm;
		Strip(Look.RoadGapM * Cm, (Look.RoadGapM + Look.RoadWidthM) * Cm, FMath::Min(RoadTop - Look.RoadThicknessM * Cm, GroundTop), RoadTop, Look.Road, TEXT("road"), Look.RoadOf);
		Strip(Look.CurbGapM * Cm, (Look.CurbGapM + Look.CurbWidthM) * Cm, FMath::Min(GroundZ - Look.CurbBottomBelowM * Cm, GroundTop), GroundZ + Look.CurbTopM * Cm, Look.Curb);
	}
	// NEXA-3's tree: a trunk and leaf clusters in four greens, placed by its own hash so it is the same tree every time
	auto Tree = [&](const FVector& At, float S, int32 Seed, int32 Clusters, bool bShadow)
	{
		if (AStaticMeshActor* T = OutdoorPiece(Cylinder, Look.Trunk, bShadow))
		{
			T->SetActorLocation(At + FVector(0.f, 0.f, Look.TrunkHeightM * S * Cm * 0.5f));
			T->SetActorScale3D(FVector(Look.TrunkRadiusM * 2.f * S, Look.TrunkRadiusM * 2.f * S, Look.TrunkHeightM * S));
		}
		for (int32 i = 0; i < Clusters; ++i)
		{
			const float Fi = static_cast<float>(i), Fs = static_cast<float>(Seed);
			const float Ox = (NexaLookHash(Fs + Fi, 1.f) - 0.5f) * Look.SpreadM * S;
			const float Oz = Look.BaseM * S + NexaLookHash(Fi, Fs) * Look.RiseM * S;
			const float Oy = (NexaLookHash(Fi * 7.f, Fs) - 0.5f) * Look.DepthM * S;
			const float R = (Look.RadiusM + NexaLookHash(Fi, 13.f) * Look.RadiusExtraM) * S;
			if (AStaticMeshActor* L = OutdoorPiece(Sphere, Look.Greens[i % Look.Greens.Num()], bShadow))
			{
				L->SetActorLocation(At + FVector(Ox, Oy, Oz) * Cm);
				L->SetActorScale3D(FVector(R * 2.f));
			}
		}
	};
	// the three beside the plot, seen from the road: beyond its left or right side, part way from its front to its back
	const FVector2D Front = RoadSide == TEXT("north") ? FVector2D(0.f, 1.f) : RoadSide == TEXT("east") ? FVector2D(1.f, 0.f) : RoadSide == TEXT("west") ? FVector2D(-1.f, 0.f) : FVector2D(0.f, -1.f);
	const FVector2D Right(-Front.Y, Front.X);   // seen from the road, looking at the front, to the right
	const float SideHalf = static_cast<float>(FMath::Abs(Right.X) > 0.5f ? Half.X : Half.Y), DepthHalf = static_cast<float>(FMath::Abs(Front.X) > 0.5f ? Half.X : Half.Y);
	for (int32 i = 0; i < Look.Near.Num(); ++i)
	{
		const FLook::FNearTree& N = Look.Near[i];
		const float Across = (N.OffSideM < 0.f ? -SideHalf : SideHalf) + N.OffSideM * Cm;
		const float Back = DepthHalf - 2.f * DepthHalf * N.Along;   // along 0: the front edge; 1: the back edge
		const FVector2D P2 = FVector2D(Centre.X, Centre.Y) + Right * Across + Front * Back;
		Tree(FVector(P2.X, P2.Y, GroundTop), N.Scale, 1000 * (i + 1), Look.Clusters, true);
	}
	// the distant ring, inside the haze (NEXA-3's colony tree line at the horizon)
	for (int32 i = 0; i < Look.DistantCount; ++i)
	{
		const float Fi = static_cast<float>(i);
		const float Angle = (Fi + NexaLookHash(Fi, 17.f)) * 2.f * UE_PI / static_cast<float>(FMath::Max(1, Look.DistantCount));
		const float Radius = Look.DistantRadiusM * Cm * (0.85f + 0.3f * NexaLookHash(Fi, 23.f));
		Tree(FVector(Centre.X + Radius * FMath::Cos(Angle), Centre.Y + Radius * FMath::Sin(Angle), GroundTop), Look.DistantScale * (0.8f + 0.4f * NexaLookHash(Fi, 31.f)), 5000 + 37 * i, 4, false);
	}
	// the sun's shadow reaches the house, its plot and the trees beside it from wherever the person looks
	if (UDirectionalLightComponent* D = Sun ? Cast<UDirectionalLightComponent>(Sun->GetLightComponent()) : nullptr)
		D->SetDynamicShadowDistanceMovableLight(FMath::Max(Look.ShadowMinM * Cm, Look.ShadowDistanceFactor * static_cast<float>(FMath::Max(Size.X, Size.Y))));
	P->SetSunShadows(true);
	NEXA_UE_LOG(Display, TEXT("NexaLook: the ground at %.0f cm; %s %.1f m by %.1f m; %s; %d trees; %d outdoor pieces"), GroundTop,
		bPlot ? TEXT("the brief's plot") : TEXT("a lawn round the building (no plot given)"), Half.X * 2.f / Cm, Half.Y * 2.f / Cm,
		bRoad ? *FString::Printf(TEXT("the road on the %s side%s"), *RoadSide, RoadWord.IsEmpty() ? TEXT(" (no side said: the front)") : TEXT("")) : TEXT("no road said"),
		Look.Near.Num() + Look.DistantCount, OutdoorPieces.Num());
}

// Each frame: which look; the outdoor pieces where what is drawn says; the light easing to the time of day the person chose
// (NEXA-3's 2 s), or the day passing (7 s a change, 2.5 s held, in NEXA-3's order).
void ANexaStudioGameMode::StepLook(float DeltaSeconds, UNexaProjectionSubsystem* P)
{
	if (!P || !Look.bLoaded) return;
	const bool bNothingDrawn = P->ActorCount() == 0 && P->ProposalGhostCount() == 0 && P->SketchGhostCount() == 0;
	// a look holds while something is still being understood, built or drawn: a house's storeys are read once its build has
	// landed, and the ground must not turn into the white room and back in between
	const bool bBusy = P->IsUnderstanding() || P->IsCreating() || P->HasPendingProjectionWork();
	const bool bBuilding = P->IsABuilding() || P->SketchIsAHouse() || bNothingDrawn || (bOutdoors && bBusy);
	// and outdoors gives way to the white room only once what is drawn has stayed not a building for half a second: the
	// storeys of a house just built are read on the frame after its pieces land (the pictures of 2026-11-05 00:07: one frame
	// of the white room in the middle of the approval)
	NotABuildingFor = bBuilding ? 0.f : NotABuildingFor + DeltaSeconds;
	const bool bWant = bBuilding || (bOutdoors && bLookDecided && NotABuildingFor < 0.5f);
	if (!bLookDecided || bWant != bOutdoors) { bLookDecided = true; SetOutdoors(bWant); }
	P->SetLookOutdoors(bOutdoors);
	if (!bOutdoors)
	{
		if (P->DayPassing()) P->SetDayPassing(false);
		P->SetSunShadows(false);
		return;
	}
	PlaceOutdoors(P);
	const FString Want = P->TimeOfDay();
	if (!bLightSet)
	{
		LightTarget = Want; bLightSet = true; LightSeconds = 0.f; LightHold = 0.f;
		ApplyLight(LightOf(Want), P);
	}
	else if (Want != LightTarget)
	{
		LightFrom = LightNow; LightTo = LightOf(Want); LightTarget = Want;
		LightSeconds = FMath::Max(P->DayPassing() ? Look.PassChangeSeconds : Look.ChangeSeconds, 0.01f); LightClock = 0.f; LightHold = 0.f;
		// the sun swings the short way round, never jumps (NEXA-3: the shortest arc)
		LightFrom.CompassDeg = FMath::Fmod(LightFrom.CompassDeg + 3600.f, 360.f);
		LightTo.CompassDeg = LightFrom.CompassDeg + FMath::Fmod(LightTo.CompassDeg - LightFrom.CompassDeg + 540.f, 360.f) - 180.f;
		NEXA_UE_LOG(Display, TEXT("NexaLight: easing to %s over %.1f s"), *Want, LightSeconds);
	}
	const bool bPassing = P->DayPassing();
	if (bPassing && !bDayWasPassing) LightHold = Look.PassHoldSeconds;   // the day starts passing at once, as NEXA-3's button does
	bDayWasPassing = bPassing;
	if (LightSeconds > 0.f)
	{
		LightClock += DeltaSeconds;
		const float K = FMath::Clamp(LightClock / LightSeconds, 0.f, 1.f);
		const float Ease = K < 0.5f ? 2.f * K * K : 1.f - FMath::Square(-2.f * K + 2.f) / 2.f;   // NEXA-3's easing
		FLightState S;
		S.CompassDeg = FMath::Lerp(LightFrom.CompassDeg, LightTo.CompassDeg, Ease);
		S.ElevationDeg = FMath::Lerp(LightFrom.ElevationDeg, LightTo.ElevationDeg, Ease);
		S.Sun = FMath::Lerp(LightFrom.Sun, LightTo.Sun, Ease);
		S.Fill = FMath::Lerp(LightFrom.Fill, LightTo.Fill, Ease);
		S.Exposure = FMath::Lerp(LightFrom.Exposure, LightTo.Exposure, Ease);
		S.Lamps = FMath::Lerp(LightFrom.Lamps, LightTo.Lamps, Ease);
		S.SunColour = FMath::Lerp(LightFrom.SunColour, LightTo.SunColour, Ease);
		S.Sky = FMath::Lerp(LightFrom.Sky, LightTo.Sky, Ease);
		S.FillTint = FMath::Lerp(LightFrom.FillTint, LightTo.FillTint, Ease);
		ApplyLight(S, P);
		if (K >= 1.f) { LightSeconds = 0.f; LightHold = 0.f; }
	}
	else if (bPassing && Look.PassOrder.Num() > 0)
	{
		LightHold += DeltaSeconds;
		if (LightHold >= Look.PassHoldSeconds)
		{
			const int32 At = Look.PassOrder.Find(LightTarget);
			P->SetTimeOfDay(Look.PassOrder[(At + 1) % Look.PassOrder.Num()], true);   // the next frame eases there
			LightHold = 0.f;
		}
	}
	StepLampLights(P);
}

// The rooms' lights at night (2026-11-05, the owner's review asked for the rooms lit at night; the look file's "lamps" says
// how bright, what colour and why): a warm light under each lamp drawn, shining into its room while looking inside - Inside,
// or a floor at a time, where a storey's own lights and those below it shine and the lights of the storeys lifted away do not.
// In the real view the window panes glow as before and no light is added (a light inside casts no shadow, so from outside it
// would light the ground through the walls). Placed again only when what is drawn changes; switched each frame, eased with
// the night. View only: nothing reaches the world.
void ANexaStudioGameMode::StepLampLights(UNexaProjectionSubsystem* P)
{
	if (!P || !GetWorld()) return;
	if (Look.LampLumens <= 0.f) return;
	uint32 Quick = HashCombine(GetTypeHash(P->ShownStamp()), GetTypeHash(P->ActorCount()));
	Quick = HashCombine(Quick, HashCombine(GetTypeHash(P->ProposalGhostCount()), GetTypeHash(P->PendingRefinements())));
	// a draft drawn again holds new pieces, even when as many as before (as RefreshStoreys reads it)
	if (P->DraftPieces().Num()) Quick = HashCombine(Quick, HashCombine(GetTypeHash(P->DraftPieces()[0].Get()), GetTypeHash(P->DraftPieces().Last().Get())));
	if (Quick != LampQuick && !P->IsCreating() && !P->HasPendingProjectionWork())
	{
		LampQuick = Quick;
		TArray<ANexaEntityActor*> Lamps;
		for (uint64 E : P->ProjectedEntities()) if (ANexaEntityActor* A = P->ActorFor(E)) if (A->IsLamp()) Lamps.Add(A);
		// and a draft's (the owner's run of 00:39 looked at a draft, never approved, at night and inside)
		for (const TWeakObjectPtr<ANexaEntityActor>& G : P->DraftPieces()) if (G.IsValid() && G->IsLamp()) Lamps.Add(G.Get());
		while (LampLights.Num() > Lamps.Num()) { if (APointLight* L = LampLights.Pop()) L->Destroy(); }
		while (LampLights.Num() < Lamps.Num())
		{
			APointLight* L = GetWorld()->SpawnActor<APointLight>();
			if (!L) break;
			if (UPointLightComponent* C = Cast<UPointLightComponent>(L->GetLightComponent()))
			{
				C->SetMobility(EComponentMobility::Movable);
				C->SetIntensityUnits(ELightUnits::Lumens);
				C->SetCastShadows(false);
				C->SetSourceRadius(5.f);
				C->SetVisibility(false);
			}
			LampLights.Add(L);
		}
		LampOf.Reset();
		for (int32 i = 0; i < LampLights.Num() && i < Lamps.Num(); ++i)
		{
			LampOf.Add(Lamps[i]);
			const FBox B = Lamps[i]->BaseBoundsCm();
			if (LampLights[i] && B.IsValid) LampLights[i]->SetActorLocation(FVector(B.GetCenter().X, B.GetCenter().Y, B.Min.Z - Look.LampBelowM * 100.f));
		}
		NEXA_UE_LOG(Display, TEXT("NexaLight: %d room lights placed under the lamps drawn (%.0f lm each, reaching %.1f m)"), LampOf.Num(), Look.LampLumens, Look.LampReachM);
	}
	const bool bLooking = P->SeeInside() || P->ShownStorey() >= 0;
	const float Night = bOutdoors ? FMath::Clamp(LightNow.Lamps, 0.f, 1.f) : 0.f;
	for (int32 i = 0; i < LampLights.Num(); ++i)
	{
		UPointLightComponent* C = LampLights[i] ? Cast<UPointLightComponent>(LampLights[i]->GetLightComponent()) : nullptr;
		if (!C) continue;
		const ANexaEntityActor* A = LampOf.IsValidIndex(i) ? LampOf[i].Get() : nullptr;
		const int32 Shown = P->ShownStorey();
		const bool bOn = A && bLooking && Night > 0.01f && (Shown < 0 || P->StoreyIndexOf(A) <= Shown);
		if (C->IsVisible() != bOn) C->SetVisibility(bOn);
		if (bOn)
		{
			C->SetIntensity(Look.LampLumens * Night);
			C->SetLightColor(Look.LampColour);
			C->SetAttenuationRadius(Look.LampReachM * 100.f);
		}
	}
}

void ANexaStudioGameMode::SetCameraGround(bool bHas, float GroundAtCm)
{
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn())) Cam->SetGround(bHas, GroundAtCm);
}

void ANexaStudioGameMode::BeginPlay()
{
	Super::BeginPlay();
	// Engine warnings belong in the log, not printed over the thing a person is looking at.
	GAreScreenMessagesEnabled = false;
	// A window, not full screen, and a window that actually fits the screen it is on. Asking for 1600x900 on a
	// 1280x720 display gave a borderless window the exact size of the desktop: indistinguishable from full screen,
	// with no title bar and no way out except the task manager. So the size is taken from the desktop work area.
	if (!FParse::Param(FCommandLine::Get(), TEXT("fullscreen")))
	{
		if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
		{
			// GetPreferredWorkArea() answers about the window that happens to be active, and before the game window is
			// on a monitor that is the engine's 1280x720 default, not the desktop. On a 1920x1080 screen it reported
			// 1280x672 and the interface was then laid out for a window smaller than the one that appeared. The display
			// metrics are the real thing: they describe the monitor.
			int32 WorkW = 1280, WorkH = 720;
			if (FSlateApplication::IsInitialized())
			{
				FDisplayMetrics Metrics;
				FSlateApplication::Get().GetDisplayMetrics(Metrics);
				const FPlatformRect& Area = Metrics.PrimaryDisplayWorkAreaRect;
				WorkW = FMath::Max(640, Area.Right - Area.Left);
				WorkH = FMath::Max(480, Area.Bottom - Area.Top);
			}
			// The window frame and title bar sit outside the drawing area, so the drawing area must be smaller than
			// the desktop by more than the frame; otherwise the title bar is pushed off the top of the screen and the
			// close button with it, which is what happened on a 1280x720 display.
			const int32 RoomW = FMath::Max(800, WorkW - 80);
			const int32 RoomH = FMath::Max(560, WorkH - 100);
			FIntPoint Fits(FMath::Min(1600, RoomW), FMath::Min(900, RoomH));
			// An explicit -resx/-resy is the person telling us what they want; it wins, clamped to what the screen holds.
			int32 AskedW = 0, AskedH = 0;
			if (FParse::Value(FCommandLine::Get(), TEXT("resx="), AskedW) && FParse::Value(FCommandLine::Get(), TEXT("resy="), AskedH)
			    && AskedW > 0 && AskedH > 0)
			{
				Fits = FIntPoint(FMath::Min(AskedW, RoomW), FMath::Min(AskedH, RoomH));
			}
			// Held against the window as it IS, not only the size saved from the last run (2026-11-04, the owner's run of 07:06:
			// the run before had saved 1200x572, so the saved size already matched and nothing was resized - the window stayed
			// at the launcher's 1600x900 on a 1280x672 desktop, and the owner saw a grey screen with the name alone; the run
			// after would have worked, the one after that failed again)
			const FIntPoint Actual = (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport) ? GEngine->GameViewport->Viewport->GetSizeXY() : Fits;
			if (Settings->GetFullscreenMode() != EWindowMode::Windowed || Settings->GetScreenResolution() != Fits || Actual != Fits)
			{
				Settings->SetFullscreenMode(EWindowMode::Windowed);
				Settings->SetScreenResolution(Fits);
				Settings->ApplySettings(false);
			}
			NEXA_UE_LOG(Display, TEXT("NexaWindow: a window of %dx%d on a desktop of %dx%d"), Fits.X, Fits.Y, WorkW, WorkH);
		}
	}
	UNexaProjectionSubsystem* P = GetWorld()->GetSubsystem<UNexaProjectionSubsystem>();
	FString Path;
	// A saved understanding is asked for before any world is chosen: it is shown in an empty world, because nothing
	// was built from it and nothing may stand beside it that could be mistaken for it. Parsed here, first, because the
	// first packaged run of the restart half parsed it after the fixture had already loaded and showed a piston engine.
	FParse::Value(FCommandLine::Get(), TEXT("NexaUnderstanding="), UnderstandingToLoad);
	const bool bShowUnderstanding = !UnderstandingToLoad.IsEmpty();
	// The application starts EMPTY: a person opens it to say what to make, and nothing must stand there first that they
	// did not ask for (the sample piston assembly used to). The capture and gate harnesses still get the fixture.
	FString HarnessProbe;
	const bool bHarness = FParse::Value(FCommandLine::Get(), TEXT("NexaCapture="), HarnessProbe) || FParse::Value(FCommandLine::Get(), TEXT("NexaUnderstandTest="), HarnessProbe);
	if (!FParse::Value(FCommandLine::Get(), TEXT("NexaWorld="), Path)) Path = bHarness ? FString(TEXT(NEXA4D_ROOT)) / TEXT("backend/assets/fixtures/v1/piston_assembly.json") : FString();
	FString Autosave; if (FParse::Value(FCommandLine::Get(), TEXT("NexaLoadAutosave="), Autosave) && !Autosave.IsEmpty()) Path = Autosave;
	WorldPathUsed = Path;
	FString RecoveryFile;
	if (P && FParse::Value(FCommandLine::Get(), TEXT("NexaRecoveryFile="), RecoveryFile) && !RecoveryFile.IsEmpty()) P->SetRecoveryFile(RecoveryFile);
	float AutosaveSeconds = 0.f;
	if (P && FParse::Value(FCommandLine::Get(), TEXT("NexaAutosaveSeconds="), AutosaveSeconds) && AutosaveSeconds > 0.f) P->SetAutosaveSeconds(AutosaveSeconds);
	// a scripted run that must never start the local model (the picture harness): a sentence the rules do not read is
	// then answered honestly instead of being asked of the model (N8 step 5, 2026-10-14)
	if (P && FParse::Param(FCommandLine::Get(), TEXT("NexaNoModel"))) { P->AllowLocalModel(false); NEXA_UE_LOG(Display, TEXT("NexaModel: not in use for this run (-NexaNoModel)")); }
	bStagePictures = FParse::Param(FCommandLine::Get(), TEXT("NexaStagePictures"));
	const bool bRecover = FParse::Param(FCommandLine::Get(), TEXT("NexaRecover"));
	if (P && bRecover)
	{
		FString RecoverReply;
		bRecovered = P->RecoverIfPresent(RecoverReply);
		NEXA_UE_LOG(Display, TEXT("NexaRecovered: %s"), *RecoverReply);
	}
	FString Sentence; const bool bSpoken = !bRecovered && FParse::Value(FCommandLine::Get(), TEXT("NexaSay="), Sentence) && !Sentence.IsEmpty();
	FParse::Value(FCommandLine::Get(), TEXT("NexaThen="), ThenSentence);
	FString Conversation;
	if (FParse::Value(FCommandLine::Get(), TEXT("NexaConversation="), Conversation) && !Conversation.IsEmpty())
	{
		Conversation.ParseIntoArray(ConversationSentences, TEXT("|"), true);
		bConversationDone = ConversationSentences.Num() == 0;
		NEXA_UE_LOG(Display, TEXT("NexaConversation: %d sentence(s) to say once the request is understood"), ConversationSentences.Num());
	}
	FParse::Value(FCommandLine::Get(), TEXT("NexaWaitShots="), WaitShotEvery);
	FParse::Value(FCommandLine::Get(), TEXT("NexaWaitSayAfter="), WaitSayAfter);
	if (FParse::Value(FCommandLine::Get(), TEXT("NexaWaitSay="), WaitSay) && !WaitSay.IsEmpty())
		NEXA_UE_LOG(Display, TEXT("NexaConversation: \"%s\" is said once while the model works, after %.0f s"), *WaitSay, WaitSayAfter);
	if (P && bSpoken)
	{
		// the product loop: a sentence typed by a person becomes the thing on screen
		WorldPathUsed = TEXT("(spoken) ") + Sentence;
		P->NewWorld(TEXT("spoken"));
		FString Reply;
		if (!P->Say(Sentence, Reply)) { LoadError = TEXT("NOT_UNDERSTOOD: ") + Reply; NEXA_UE_LOG(Error, TEXT("NexaStudio: %s"), *LoadError); }
		else NEXA_UE_LOG(Display, TEXT("NexaSaid: %s -> %s"), *Sentence, *Reply);
	}
	else if (P && !bRecovered && !bShowUnderstanding)
	{
		if (Path.IsEmpty()) { P->NewWorld(TEXT("new")); WorldPathUsed = TEXT("(empty)"); NEXA_UE_LOG(Display, TEXT("NexaStudio: started empty; say what to make")); }
		else if (!P->LoadWorldFile(Path, LoadError)) NEXA_UE_LOG(Error, TEXT("NexaStudio: %s"), *LoadError);
	}
	if (P && bRecovered) WorldPathUsed = TEXT("(brought back) ") + P->RecoveryFile();
	if (P && !UnderstandingToLoad.IsEmpty())
	{
		// A saved understanding is shown in an otherwise empty world: nothing was built from it, so nothing is loaded
		// beside it that could be mistaken for it.
		P->NewWorld(TEXT("understanding"));
		FString Reply;
		if (!P->LoadUnderstanding(UnderstandingToLoad, Reply)) NEXA_UE_LOG(Error, TEXT("NexaStudio: %s"), *Reply);
	}
	// The Entry map has no lights. Use one deterministic key light. Multiple directional lights emitted a forward
	// shading warning into the product viewport and made the evidence dependent on Unreal choosing a winner.
	const float SpecularScale = NexaEnvFloat(TEXT("NEXA_SPECULAR"), 0.f);
	// The renderer picks one directional light for forward shading; with three of equal priority it printed a
	// warning across the viewport. The key light is named as the one to use.
	int32 Priority = 2;
	auto AddLight = [this, SpecularScale, &Priority](FRotator Rot, float Lux, FLinearColor Colour, bool bShadows)
	{
		if (ADirectionalLight* L = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, Rot))
		{
			StudioLights.Add(L);   // kept, so a building's outdoor light can stand in for them (2026-11-04)
			L->SetMobility(EComponentMobility::Movable);
			ULightComponent* C = L->GetLightComponent();
			C->SetIntensity(Lux);
			C->SetLightColor(Colour);
			C->SetCastShadows(bShadows);
			// The engine's basic material is smooth and has no roughness to set, so a light with any specular at all
			// paints a white sheen over the thing's own colour: a stool painted black rendered mid-grey. The rig is
			// therefore diffuse only. A wide source angle made it worse, spreading the sheen across whole faces.
			C->SpecularScale = SpecularScale;
			if (UDirectionalLightComponent* D = Cast<UDirectionalLightComponent>(C)) { D->ForwardShadingPriority = Priority; Priority = FMath::Max(0, Priority - 1); }
			C->MarkRenderStateDirty();
		}
	};
	// 100 lux was measured on a wooden stool at -2 EV: 0.0 % of lit pixels clipped and 56 % of them wood-coloured.
	// 300 and 3000 lux clipped a third of the lit pixels to white at every exposure tried, because faces towards the
	// key light saturate long before the rest of the object is bright enough to see.
	const float KeyLux = NexaEnvFloat(TEXT("NEXA_KEY_LUX"), 260.f);
	NEXA_UE_LOG(Display, TEXT("NexaLight: key=%.1f lux, exposure bias=%.2f, specular=%.3f"), KeyLux, NexaEnvFloat(TEXT("NEXA_EXPOSURE_BIAS"), -4.5f), NexaEnvFloat(TEXT("NEXA_SPECULAR"), 0.f));
	if (APlayerController* PC0 = GetWorld()->GetFirstPlayerController())
		if (AActor* VT0 = PC0->GetViewTarget())
			if (UCameraComponent* Cam0 = VT0->FindComponentByClass<UCameraComponent>()) NexaExposure(Cam0->PostProcessSettings);
	// A shadow-casting movable directional light left every surface in shadow in this configuration (virtual shadow
	// maps are off and entity actors do not cast shadows), so the studio rig is shadowless: key, cool fill, rim.
	const bool bKeyShadows = NexaEnvFloat(TEXT("NEXA_KEY_SHADOWS"), 0.f) > 0.5f;
	// Three shadowless lights, and the ratio between them matters as much as their strength: with a key far stronger
	// than the fill, a face turned towards the key blows out while a face turned away goes black, and the film curve
	// turns anything overexposed towards white, which is how a stool painted black came out grey.
	const float FillShare = NexaEnvFloat(TEXT("NEXA_FILL_SHARE"), 0.80f);
	const float RimShare = NexaEnvFloat(TEXT("NEXA_RIM_SHARE"), 0.50f);
	AddLight(FRotator(-50.f, 35.f, 0.f), KeyLux, FLinearColor(1.00f, 0.97f, 0.92f), bKeyShadows);
	AddLight(FRotator(-20.f, -140.f, 0.f), KeyLux * FillShare, FLinearColor(0.75f, 0.82f, 1.00f), false);
	AddLight(FRotator(35.f, 160.f, 0.f), KeyLux * RimShare, FLinearColor(0.85f, 0.85f, 0.90f), false);
	// A very dim cool bounce pointing up, so the underside of a thing is dark rather than absent.
	//
	// Pitch must be positive here. A directional light with negative pitch shines downwards, and the first version
	// of this line used -60: the light meant to lift undersides was really a second key aimed at the floor, so
	// tilting the camera over the top of the object filled the screen with a bright grey field. It read as the
	// background turning white.
	AddLight(FRotator(60.f, 20.f, 0.f), KeyLux * NexaEnvFloat(TEXT("NEXA_BOUNCE_SHARE"), 0.30f),
	         FLinearColor(0.62f, 0.70f, 0.90f), false);
	EnsureEnvironment();
	// The look of a building (2026-11-04, the owner's request: NEXA-3's look): the sun, casting the house's shadow, and
	// NEXA-3's hemisphere light as five lights without shadows - from above in the sky's colour, from below in the ground's,
	// and from three sides between them (three at 120 degrees light every wall within 7 percent of the same). All hidden until
	// a building stands, an empty world waits for one, or a house is sketched; StepLook decides each frame.
	LoadLook(P);
	if (Look.bLoaded)
	{
		auto Outdoor = [this, SpecularScale](FRotator Rot, bool bShadow) -> ADirectionalLight*
		{
			ADirectionalLight* L = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, Rot);
			if (!L) return nullptr;
			L->SetMobility(EComponentMobility::Movable);
			ULightComponent* C = L->GetLightComponent();
			C->SetCastShadows(bShadow);
			C->SpecularScale = SpecularScale;   // diffuse only, as the studio rig (see AddLight)
			if (UDirectionalLightComponent* D = Cast<UDirectionalLightComponent>(C))
			{
				D->ForwardShadingPriority = bShadow ? 3 : 0;   // the sun is the one the renderer picks
				if (bShadow) D->SetDynamicShadowCascades(2);
			}
			C->SetVisibility(false);
			C->MarkRenderStateDirty();
			return L;
		};
		Sun = Outdoor(FRotator(-30.f, 0.f, 0.f), true);
		FillLights.Add(Outdoor(FRotator(-90.f, 0.f, 0.f), false));   // from above, pointing down: the sky
		FillLights.Add(Outdoor(FRotator(90.f, 0.f, 0.f), false));    // from below, pointing up: the ground
		for (int32 i = 0; i < 3; ++i) FillLights.Add(Outdoor(FRotator(0.f, 120.f * i, 0.f), false));   // three sides
	}
	if (P) HashAtLoad = P->ContentHash();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn());
		if (Cam && P && P->GetKernel())
		{
			const FBox B = NexaRender::WorldBounds(P->GetKernel()->view());
			Cam->FitTo(B); Cam->PresetHome();
			PlaceGround(B);
			NEXA_UE_LOG(Display, TEXT("NexaFrame: bounds min=%s max=%s | cam=%s dist=%.1f | actors=%d"),
				*B.Min.ToString(), *B.Max.ToString(), *Cam->GetActorLocation().ToString(), Cam->DistanceCm, P->ActorCount());
		}
		else NEXA_UE_LOG(Warning, TEXT("NexaFrame: no camera pawn to frame (pawn=%s)"), *GetNameSafe(PC->GetPawn()));
	}
	else NEXA_UE_LOG(Warning, TEXT("NexaFrame: no player controller at BeginPlay"));
	if (NexaEnvFloat(TEXT("NEXA_DUMP_ACTORS"), 0.f) > 0.5f) DumpActors(TEXT("at the start"));
	bCapture = FParse::Value(FCommandLine::Get(), TEXT("NexaCapture="), CaptureDir) && !CaptureDir.IsEmpty();
	bUiShot = FParse::Value(FCommandLine::Get(), TEXT("NexaUiShot="), UiShotDir) && !UiShotDir.IsEmpty();
	// -NexaUiShotDelay=<seconds>  start the picture sequence later, so a run with the model attached is photographed
	// after its passes have landed (no picture is taken while the model loads: that readback crashed D3D12 once)
	float UiShotDelay = 0.f;
	if (bUiShot && FParse::Value(FCommandLine::Get(), TEXT("NexaUiShotDelay="), UiShotDelay) && UiShotDelay > 0.f) UiShotSeconds = -UiShotDelay;
	bCameraTest = FParse::Value(FCommandLine::Get(), TEXT("NexaCameraTest="), CameraTestPath) && !CameraTestPath.IsEmpty();
	bTypingTest = FParse::Value(FCommandLine::Get(), TEXT("NexaTypingTest="), TypingTestPath) && !TypingTestPath.IsEmpty();
	// -NexaUnderstanding=<file>   bring back a saved understanding and show it (the restart half of the milestone)
	// -NexaUnderstandTest=<dir>   the milestone itself, end to end in the packaged application: type the unseen engine
	//                             prompt, wait for the local model, photograph the concept card, save the graph, report
	bUnderstandTest = FParse::Value(FCommandLine::Get(), TEXT("NexaUnderstandTest="), UnderstandTestDir) && !UnderstandTestDir.IsEmpty();
	if (bUnderstandTest) IFileManager::Get().MakeDirectory(*UnderstandTestDir, true);
	if (bUiShot) IFileManager::Get().MakeDirectory(*UiShotDir, true);
	if (bCapture)
	{
		IFileManager::Get().MakeDirectory(*CaptureDir, true);
		StageStart = FPlatformTime::Seconds();
		EnsureCaptureRig();
	}
}

void ANexaStudioGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	Super::EndPlay(Reason);
}

// What the renderer is actually showing, in its own words: used when a picture and the world disagree.
void ANexaStudioGameMode::DumpActors(const TCHAR* When)
{
	UNexaProjectionSubsystem* P = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	if (!P) return;
	// everything in the level, so a surface that belongs to none of our parts can be named
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		NEXA_UE_LOG(Display, TEXT("NexaLevelActor %s %s at=%s"), When, *It->GetClass()->GetName(), *It->GetActorLocation().ToString());
	int32 N = 0;
	for (uint64 E : P->ProjectedEntities())
	{
		if (N++ >= 24) break;
		if (const ANexaEntityActor* A = P->ActorFor(E))
			NEXA_UE_LOG(Display, TEXT("NexaActor %s %-16s at=%s scale=%s colour=%s"), When, *A->EntityName,
				*A->GetActorLocation().ToString(), *A->GetActorScale3D().ToString(), *A->DescribeMaterial());
	}
}

// Photographs of the interface, taken by the engine itself.
//
// The interface is Slate drawn over the viewport, so the scene-capture component used elsewhere in this file cannot
// see it: that component photographs the 3D scene alone. A screenshot request with the UI included captures the
// composited frame, which is what a person actually looks at. Doing it in-engine also means no part of the review
// ever photographs the desktop.
void ANexaStudioGameMode::StepConversation(float DeltaSeconds)
{
	UNexaProjectionSubsystem* P = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	if (!P) return;
	// a step is settled when the model has answered and every build it started has landed
	const bool bSettled = P->HasUnderstanding() && !P->IsUnderstanding() && !P->IsCreating() && !P->HasPendingProjectionWork();
	if (P->IsUnderstanding()) StepWaiting(DeltaSeconds, P); else { WaitClock = 0.f; LastWaitShotAt = 0.f; }
	if (!bSettled) { ConversationWait = 0.f; return; }
	ConversationWait += DeltaSeconds;
	if (!bConversationShotTaken)
	{
		if (ConversationWait < 3.0f) return;   // let the card lay out first
		const FString Name = FString::Printf(TEXT("conversation-%d"), ConversationStep);
		if (bUiShot) FScreenshotRequest::RequestScreenshot(FPaths::Combine(UiShotDir, Name + TEXT(".png")), true, false);
		// the understanding as it stands at this step, beside its picture (2026-10-02, C1-W5-QA): step 0 is the model's own
		// answer, which the frozen evaluator scores; the Studio's last.json is overwritten by every amendment
		if (bUiShot) P->SaveUnderstanding(FPaths::Combine(UiShotDir, FString::Printf(TEXT("understanding-%d.json"), ConversationStep)));
		// the world's content hash at every step, so a run can be judged exactly from its log (N8: taken back = the same hash)
		const FString State = (P->RefusalText().IsEmpty() ? FString::Printf(TEXT("admitted, %d entities in the world"), P->EntityCount()) : TEXT("refused: ") + P->RefusalText())
		                    + FString::Printf(TEXT(", hash %llu"), P->ContentHash());
		// the view, the clock and the draft as they stand at this picture (2026-10-31), so a picture can be judged from the log
		const nexa::revision::Proposal* Open = P->HasOpenProposal() ? P->GetOpenProposal() : nullptr;
		const FString Shown = FString::Printf(TEXT("version %llu, proposal %s, inside %s, time %.2f of %.2f s%s, %d draft pieces (%d glass, %d lifted)"),
			(unsigned long long)P->DesignVersion(), Open ? *FString::Printf(TEXT("#%llu open (%s)"), (unsigned long long)Open->id, Open->new_design ? TEXT("a whole design") : TEXT("a change")) : TEXT("none"),
			P->SeeInside() ? TEXT("on") : TEXT("off"), P->GetTime(), P->GetDuration(), P->IsPlaying() ? TEXT(" playing") : TEXT(""), P->ProposalGhostCount(), P->GlassPieces(), P->LiftedPieces());
		// the room tags as drawn in this picture (2026-11-07: a control's own line reads them before the next paint, so it
		// carried the tags of the view before - 3 tags said where the picture shows none)
		const TSharedPtr<SNexaStudioPanel> ShotPanel = UiPanel();
		const FString TagsDrawn = ShotPanel.IsValid() ? FString::Printf(TEXT("; tags %d [%s]"), ShotPanel->RoomTagsShown(), *ShotPanel->RoomTagNames().Left(300)) : FString();
		NEXA_UE_LOG(Display, TEXT("NexaConversation: step %d settled (%s) - %s; %s%s"), ConversationStep, *Name, *State, *Shown, *TagsDrawn);
		bConversationShotTaken = true;
		return;
	}
	if (ConversationWait < 4.5f) return;       // one more moment for the picture's readback
	if (ConversationStep < ConversationSentences.Num())
	{
		const FString Sentence = ConversationSentences[ConversationStep].TrimStartAndEnd();
		ANexaPlayerController* PC = Cast<ANexaPlayerController>(GetWorld()->GetFirstPlayerController());
		const TSharedPtr<SNexaStudioPanel> Panel = PC ? PC->GetPanel() : nullptr;
		// "@realview", "@inside", "@timeline", "@play", "@pause", "@scrub:0.5", "@takeback", "@putback": a control pressed, not
		// words said (2026-10-31, the owner's run of 09:15: the buttons had never been pressed by any run of mine)
		if (Sentence.StartsWith(TEXT("@")))
		{
			const FString After = PressControl(Sentence.Mid(1));
			NEXA_UE_LOG(Display, TEXT("NexaConversation: step %d pressed \"%s\" -> %s"), ConversationStep + 1, *Sentence, *After);
			++ConversationStep; ConversationWait = 0.f; bConversationShotTaken = false;
			return;
		}
		// through the command bar, as a person types it, so the reply line in the next picture is NEXA's answer to this
		// sentence (until 2026-10-02 it went to the subsystem directly, and every later picture still showed the first
		// build's reply); the subsystem alone when no panel is up
		FString Reply; const bool bDone = Panel.IsValid() ? Panel->SendAsTyped(Sentence, Reply) : P->Say(Sentence, Reply);
		// one log line per step, so the judge (qa/tools/judge-studio-modification.py) reads the whole reply: the contract's
		// blocks (2026-10-28) are joined with " | "
		NEXA_UE_LOG(Display, TEXT("NexaConversation: step %d said \"%s\" -> %s%s"), ConversationStep + 1, *Sentence, bDone ? TEXT("") : TEXT("(refused) "), *Reply.Replace(TEXT("\r\n"), TEXT(" | ")).Replace(TEXT("\n"), TEXT(" | ")));
		++ConversationStep; ConversationWait = 0.f; bConversationShotTaken = false;
		return;
	}
	NEXA_UE_LOG(Display, TEXT("NexaConversation: done after %d sentence(s); the picture sequence continues"), ConversationSentences.Num());
	bConversationDone = true;
}

// While the model works (2026-11-04): what a person sees in those minutes, photographed every WaitShotEvery seconds with
// the progress note, the sketch and the card beside each picture; and one sentence said part-way, through the command bar.
// No picture before the model has answered once: a readback while its 5 GB load ran crashed D3D12 (2026-09).
void ANexaStudioGameMode::StepWaiting(float DeltaSeconds, UNexaProjectionSubsystem* P)
{
	WaitClock += DeltaSeconds;
	if (P->UnderstandingStage() < 1) return;
	FString Note; int32 Stage = -1; P->UnderstandingNoteAndStage(Note, Stage);
	ANexaPlayerController* PC = Cast<ANexaPlayerController>(GetWorld()->GetFirstPlayerController());
	const TSharedPtr<SNexaStudioPanel> Panel = PC ? PC->GetPanel() : nullptr;
	if (bUiShot && WaitShotEvery > 0.f && WaitClock - LastWaitShotAt >= WaitShotEvery)
	{
		LastWaitShotAt = WaitClock;
		const FString Name = FString::Printf(TEXT("waiting-%d-%02d"), ConversationStep, WaitShotIndex++);
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(UiShotDir, Name + TEXT(".png")), true, false);
		NEXA_UE_LOG(Display, TEXT("NexaConversation: waiting (%s) %.0f s into the request - stage %d \"%s\"; %d sketch pieces (%s); card \"%s\"; timeline \"%s\""), *Name, WaitClock, Stage, *Note,
			P->SketchGhostCount(), P->SketchIsAHouse() ? TEXT("a house") : TEXT("parts as glass"), Panel.IsValid() ? *Panel->CardLabel() : TEXT("no panel"),
			Panel.IsValid() ? *Panel->TimelineWords() : TEXT("no panel"));
	}
	if (!WaitSay.IsEmpty() && !bWaitSaid && WaitClock >= WaitSayAfter)
	{
		bWaitSaid = true;
		FString Reply; const bool bDone = Panel.IsValid() ? Panel->SendAsTyped(WaitSay, Reply) : P->Say(WaitSay, Reply);
		NEXA_UE_LOG(Display, TEXT("NexaConversation: during the wait said \"%s\" -> %s%s"), *WaitSay, bDone ? TEXT("") : TEXT("(refused) "), *Reply.Replace(TEXT("\r\n"), TEXT(" | ")).Replace(TEXT("\n"), TEXT(" | ")));
		if (bUiShot) { LastWaitShotAt = WaitClock - WaitShotEvery + 4.f; }   // the next picture, four seconds on, shows the reply
	}
}

// A control pressed for the picture harness (2026-10-31). A mode button is clicked where the panel says it stands - the
// pointer moved there and pressed, as the camera report clicks Inside - so the picture shows what a click shows; the slider,
// play, pause, take back and put back go through the panel's own handlers, the same code their widgets run.
FString ANexaStudioGameMode::PressControl(const FString& Name)
{
	const TSharedPtr<SNexaStudioPanel> Panel = UiPanel();
	if (!Panel.IsValid()) return TEXT("no panel to press");
	const FString N = Name.ToLower().TrimStartAndEnd();
	ENexaMode Mode = ENexaMode::RealView; bool bMode = true;
	if (N == TEXT("realview")) Mode = ENexaMode::RealView; else if (N == TEXT("inside")) Mode = ENexaMode::Inside; else if (N == TEXT("timeline")) Mode = ENexaMode::Timeline; else bMode = false;
	FVector2D At;
	TSharedPtr<SWindow> Window = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetWindow() : nullptr;
	if (bMode && Window.IsValid() && Panel->ModeButtonCentre(Mode, At))
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		Window->BringToFront(true);
		Slate.SetAllUserFocus(Window, EFocusCause::SetDirectly);
		Slate.SetCursorPos(At);
		FPointerEvent Hover(0, At, At, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		Slate.ProcessMouseMoveEvent(Hover);
		FPointerEvent Down(0, At, At, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Down);
		FPointerEvent Up(0, At, At, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		Slate.ProcessMouseButtonUpEvent(Up);
		return FString::Printf(TEXT("clicked at (%.0f, %.0f): %s"), At.X, At.Y, *Panel->PressControl(TEXT("state")));
	}
	return (bMode ? TEXT("button not laid out, pressed through its handler: ") : TEXT("through its handler: ")) + Panel->PressControl(N);
}

void ANexaStudioGameMode::StepUiShot(float DeltaSeconds)
{
	if (!bConversationDone) return;   // the conversation's own pictures come first
	UiShotSeconds += DeltaSeconds;
	UNexaProjectionSubsystem* P = GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr;
	if (!P) return;

	auto Shoot = [this](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::Combine(UiShotDir, FString(Name) + TEXT(".png")), true, false);
	};

	// N9: between the resting picture and the chosen part, the thing at the start of every stage of its build
	if (UiShotStage == 2 && bStagePictures && !bStagePicturesDone) { StepStagePictures(DeltaSeconds, P); return; }

	switch (UiShotStage)
	{
	case 0:   // the moment it is actually being made, because that is when the creation card is up
		if (P->IsCreating() || P->HasPendingProjectionWork()) { Shoot(TEXT("creating")); UiShotStage = 1; }
		else if (UiShotSeconds > 6.0f) { Shoot(TEXT("creating")); UiShotStage = 1; }
		break;
	case 1:   // finished, nothing selected: the resting state
		if (UiShotSeconds > 12.0f && !P->IsCreating() && !P->HasPendingProjectionWork()) { Shoot(TEXT("resting")); UiShotStage = 2; }
		break;
	case 2:   // a part chosen, so the contextual card has something to say
		if (UiShotSeconds > 15.0f)
		{
			const TArray<uint64> Entities = P->ProjectedEntities();
			if (Entities.Num() > 1) P->Select(Entities.Last());
			else if (Entities.Num() == 1) P->Select(Entities[0]);
			if (const TSharedPtr<SNexaStudioPanel> Panel = UiPanel()) Panel->ShowPartTab();   // as a click on the part does
			UiShotStage = 3;
		}
		break;
	case 3:
		if (UiShotSeconds > 16.5f) { Shoot(TEXT("selected")); UiShotStage = 4; }
		break;
	case 4:   // the far end of the timeline: this world assembles itself over time, so t=0 is a pile of parts and
	          // the finished thing only exists at the end. It is also the proof that time drives the world.
		if (UiShotSeconds > 17.5f)
		{
			P->Select(0);
			P->SetTime(P->GetDuration());
			UiShotStage = 5;
		}
		break;
	case 5:
		if (UiShotSeconds > 19.5f) { Shoot(TEXT("assembled")); UiShotStage = 6; }
		break;
	case 6:   // steeply from above, where a lit floor used to fill the frame
		if (UiShotSeconds > 21.0f)
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn()))
				{
					Cam->SetSmoothing(false); Cam->LookFrom(-84.f, 45.f); Cam->SnapToWanted();
				}
			UiShotStage = 7;
		}
		break;
	case 7:
		if (UiShotSeconds > 22.0f) { Shoot(TEXT("from-above")); UiShotStage = 8; }
		break;
	case 8:   // and from underneath, where the ground must step out of the way
		if (UiShotSeconds > 23.0f)
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn()))
				{
					Cam->LookFrom(72.f, 45.f); Cam->SnapToWanted();
				}
			UiShotStage = 9;
		}
		break;
	case 9:
		if (UiShotSeconds > 24.5f) { Shoot(TEXT("from-below")); UiShotStage = 10; }
		break;
	case 10:   // from the front, at eye height: the face with the entrance, as a person would first see the thing
		if (UiShotSeconds > 26.0f)
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn()))
				{
					Cam->LookFrom(-12.f, 90.f); Cam->SnapToWanted();
				}
			UiShotStage = 11;
		}
		break;
	case 11:
		if (UiShotSeconds > 27.5f) { Shoot(TEXT("from-front")); UiShotStage = 12; }
		break;
	// every tab of the one card, from the home angle, one picture each (owner, 2026-10-02: one card with tabs); the Part
	// tab with a part chosen, as a click chooses it; a tab with nothing to show is pictured as the card shows it then
	case 12:
	case 14:
	case 16:
	case 18:
	case 20:
		if (UiShotSeconds > 29.0f + (UiShotStage - 12) * 1.0f)
		{
			const int32 Tab = (UiShotStage - 12) / 2;   // 0 Conversation, 1 Steps, 2 Understood, 3 Part, 4 Parts
			if (Tab == 0)
				if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
					if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn())) { Cam->PresetHome(); Cam->SnapToWanted(); }
			if (Tab == 3)
			{
				const TArray<uint64> Entities = P->ProjectedEntities();
				if (Entities.Num() > 0) P->Select(Entities.Last());
			}
			if (const TSharedPtr<SNexaStudioPanel> Panel = UiPanel()) Panel->ShowTab(Tab);
			++UiShotStage;
		}
		break;
	case 13:
	case 15:
	case 17:
	case 19:
	case 21:
		if (UiShotSeconds > 29.0f + (UiShotStage - 12) * 1.0f)
		{
			static const TCHAR* Names[] = { TEXT("tab-conversation"), TEXT("tab-steps"), TEXT("tab-understood"), TEXT("tab-part"), TEXT("tab-parts") };
			Shoot(Names[(UiShotStage - 13) / 2]);
			++UiShotStage;
		}
		break;
	case 22:
		if (UiShotSeconds > 40.0f) { UiShotStage = 23; FPlatformMisc::RequestExit(false); }
		break;
	default:
		break;
	}
}

// N9: one picture at the start of every construction stage and one at the end, each logged with the time, the stage
// and how many pieces stand (from the world's own evaluation at that time, the same the Studio draws), so a run can be
// judged from its log and its pictures together. The clock is left at the end, where the whole thing stands.
void ANexaStudioGameMode::StepStagePictures(float DeltaSeconds, UNexaProjectionSubsystem* P)
{
	StagePictureSeconds += DeltaSeconds;
	if (StagePictureTimes.Num() == 0)
	{
		if (!P->GetKernel() || P->GetDuration() <= 0.0 || !nexa::creation::hasConstructionStory(P->GetKernel()->view()))
		{
			NEXA_UE_LOG(Display, TEXT("NexaTime: no construction story to picture (duration %.2f s)"), P->GetDuration());
			bStagePicturesDone = true; UiShotSeconds = 12.0f; return;
		}
		for (const auto& S : nexa::behaviour::namedStates(P->GetKernel()->view()))
			if (S.target == nexa::foundation::kNoId) { StagePictureTimes.Add(S.t); StagePictureNames.Add(UTF8_TO_TCHAR(S.name.c_str())); }
		StagePictureTimes.Add(P->GetDuration()); StagePictureNames.Add(TEXT("end"));
		StagePictureSeconds = 0.f;
	}
	if (StagePictureIndex >= StagePictureTimes.Num())
	{
		P->SetTime(P->GetDuration());
		NEXA_UE_LOG(Display, TEXT("NexaTime: %d stage picture(s) taken; the clock rests at the end (%.2f s)"), StagePictureIndex, P->GetDuration());
		bStagePicturesDone = true; UiShotSeconds = 12.0f; return;
	}
	if (!bStagePictureShot)
	{
		const double T = StagePictureTimes[StagePictureIndex];
		P->SetTime(T);
		int32 Standing = 0, Rising = 0, Drawn = 0;
		const auto Snap = nexa::behaviour::stateAt(P->GetKernel()->view(), T);
		for (const auto& Pair : Snap.states)
		{
			if (!P->ActorFor((uint64)Pair.first)) continue;
			++Drawn;
			const nexa::foundation::Property* V = Pair.second.find("built"); double B = 1.0;
			if (V && nexa::foundation::propertyNumber(*V, B)) { if (B >= 1.0 - 1e-9) ++Standing; else if (B > 1e-9) ++Rising; }
			else ++Standing;
		}
		NEXA_UE_LOG(Display, TEXT("NexaTime: t=%.2f s, stage \"%s\" (%s), %d of %d drawn pieces stand, %d rising"), T, *StagePictureNames[StagePictureIndex], *P->StageNameAt(T), Standing, Drawn, Rising);
		bStagePictureShot = true; StagePictureSeconds = 0.f;
		return;
	}
	if (StagePictureSeconds < 1.5f) return;   // let the frame settle on the new state
	FString Name = StagePictureNames[StagePictureIndex].ToLower(); Name.ReplaceInline(TEXT(" "), TEXT("-"));
	FScreenshotRequest::RequestScreenshot(FPaths::Combine(UiShotDir, FString::Printf(TEXT("stage-%d-%s.png"), StagePictureIndex, *Name)), true, false);
	++StagePictureIndex; bStagePictureShot = false; StagePictureSeconds = 0.f;
}

TSharedPtr<SNexaStudioPanel> ANexaStudioGameMode::UiPanel() const
{
	ANexaPlayerController* PC = GetWorld() ? Cast<ANexaPlayerController>(GetWorld()->GetFirstPlayerController()) : nullptr;
	return PC ? PC->GetPanel() : nullptr;
}

void ANexaStudioGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bConversationDone) StepConversation(DeltaSeconds);
	if (bUiShot) StepUiShot(DeltaSeconds);
	if (bCameraTest && !CameraTestDone) StepCameraTest(DeltaSeconds);
	if (bTypingTest && !TypingTestDone) StepTypingTest(DeltaSeconds);
	if (bUnderstandTest) StepUnderstandTest(DeltaSeconds);
	// the camera frames the thing in the part of the view the conversation column leaves free, and keeps it there as the
	// column is dragged wider or narrower (owner ruling 2026-10-02: the column is beside the thing, never over it)
	if (ANexaPlayerController* NPC = Cast<ANexaPlayerController>(GetWorld()->GetFirstPlayerController()))
		if (const TSharedPtr<SNexaStudioPanel> Panel = NPC->GetPanel())
			if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(NPC->GetPawn())) Cam->SetViewInsets(Panel->LeftColumnFraction(), Panel->RightCardFraction());
	if (UNexaProjectionSubsystem* P = GetWorld()->GetSubsystem<UNexaProjectionSubsystem>())
	{
		StepLook(DeltaSeconds, P);   // the look of a building (2026-11-04): which look, the outdoor pieces, the light now
		// when a spoken creation completes, bring the camera to it
		// Deliberately not re-framed while it is being made. The first stage is one coarse block the size of the
		// finished thing, and fitting the camera to that fills the screen with a slab and puts the eye on the floor.
		// The wide view the world was loaded at is the better place to watch something appear from.
		if (P->CreationJustFinished() && P->GetKernel())
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn()))
				{
					const nexa::world::World& W = P->GetKernel()->view();
					const FBox B = NexaRender::WorldBounds(W);
					FString Root; for (uint64 R : W.roots()) if (W.hasEntity(R)) { Root = UTF8_TO_TCHAR(W.entity(R).name.c_str()); break; }
					// a new thing: framed from the home angle. The same thing built again after a sentence: the view the
					// person chose stays (2026-10-02: every change sent the camera home, and pictures jumped); fitted again,
					// from where they look, only when it has grown out of what the camera was fitted to
					const bool bSameThing = !Root.IsEmpty() && Root == LastFramedRoot && LastFramedBounds.IsValid;
					const bool bStillFits = bSameThing && LastFramedBounds.ExpandBy(LastFramedBounds.GetExtent().Size() * 0.1f).IsInside(B);
					if (!bSameThing) { Cam->FitTo(B); Cam->PresetHome(); LastFramedBounds = B; }
					else if (!bStillFits) { Cam->FitTo(B); LastFramedBounds = B; }
					LastFramedRoot = Root;
					PlaceGround(B);
					NEXA_UE_LOG(Display, TEXT("NexaFrame: %s"), !bSameThing ? TEXT("a new thing, framed from the home angle") : bStillFits ? TEXT("the same thing built again; the view is kept") : TEXT("the same thing, grown; fitted again from the same angle"));
				}
			NEXA_UE_LOG(Display, TEXT("NexaCreated: %d parts"), P->EntityCount());
		}
		// a design proposed or sketched while nothing stands (2026-10-30, checkpoint C): nothing was built to frame, so the
		// glass it is drawn as is framed from the home angle, with the ground under it
		else if (P->ProposalJustDrawn() && P->EntityCount() == 0)
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
				if (ANexaCameraPawn* Cam = Cast<ANexaCameraPawn>(PC->GetPawn()))
				{
					const FBox B = P->OverlayBounds();
					if (B.IsValid)
					{
						if (!LastFramedBounds.IsValid || !LastFramedBounds.ExpandBy(LastFramedBounds.GetExtent().Size() * 0.1f).IsInside(B)) { Cam->FitTo(B); Cam->PresetHome(); LastFramedBounds = B; }
						PlaceGround(B);
						NEXA_UE_LOG(Display, TEXT("NexaFrame: a design drawn as glass, nothing built; framed from the home angle"));
					}
				}
		}
	}
	if (bCapture) StepCapture(DeltaSeconds);
}

// ---------------- self-verifying screenshots

void ANexaStudioGameMode::EnsureCaptureRig()
{
	if (ShotTarget && ShotCapture) return;
	ShotTarget = NewObject<UTextureRenderTarget2D>(this);
	ShotTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
	ShotTarget->ClearColor = FLinearColor(0.02f, 0.02f, 0.03f, 1.0f);
	ShotTarget->bAutoGenerateMips = false;
	ShotTarget->InitAutoFormat(1280, 720);
	ShotTarget->UpdateResourceImmediate(true);
	ShotCapture = NewObject<USceneCaptureComponent2D>(this);
	ShotCapture->SetupAttachment(GetRootComponent());
	ShotCapture->RegisterComponentWithWorld(GetWorld());
	ShotCapture->TextureTarget = ShotTarget;
	ShotCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	ShotCapture->bCaptureEveryFrame = false;
	ShotCapture->bCaptureOnMovement = false;
	ShotCapture->bAlwaysPersistRenderingState = true;
	NexaExposure(ShotCapture->PostProcessSettings);
}

// The presented window backbuffer is not dependable in a headless -game process, so evidence frames are rendered
// explicitly through a scene capture and measured before they are written. Returns true once a real frame is stored.
bool ANexaStudioGameMode::TakeShot(const FString& ShotName)
{
	EnsureCaptureRig();
	if (!ShotCapture || !ShotTarget) return true;
	if (PendingShot != ShotName) { PendingShot = ShotName; PendingAttempts = 0; }
	PendingAttempts++;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (AActor* VT = PC->GetViewTarget())
		{
			ShotCapture->SetWorldLocationAndRotation(VT->GetActorLocation(), VT->GetActorRotation());
			if (UCameraComponent* Cam = VT->FindComponentByClass<UCameraComponent>()) ShotCapture->FOVAngle = Cam->FieldOfView;
		}
	}
	if (PendingAttempts == 1) NEXA_UE_LOG(Display, TEXT("NexaShotRig %s: capture at=%s rot=%s fov=%.1f target=%dx%d"),
		*ShotName, *ShotCapture->GetComponentLocation().ToString(), *ShotCapture->GetComponentRotation().ToString(), ShotCapture->FOVAngle, ShotTarget->SizeX, ShotTarget->SizeY);
	ShotCapture->CaptureScene();
	TArray<FColor> Colors;
	FTextureRenderTargetResource* Res = ShotTarget->GameThread_GetRenderTargetResource();
	if (!Res || !Res->ReadPixels(Colors) || Colors.Num() == 0) return PendingAttempts >= 30;
	const int32 Width = ShotTarget->SizeX, Height = ShotTarget->SizeY;
	int64 NonBlack = 0, Dark = 0, Bright = 0; double LumSum = 0.0;
	double Cells[16 * 9] = {}; int32 CellN[16 * 9] = {};
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const FColor C = Colors[Y * Width + X];
			const double L = (0.2126 * C.R + 0.7152 * C.G + 0.0722 * C.B) / 255.0;
			LumSum += L;
			if (C.R > 8 || C.G > 8 || C.B > 8) NonBlack++;
			if (L < 0.02) Dark++;
			if (L > 0.98) Bright++;
			const int32 Cell = FMath::Min(15, X * 16 / FMath::Max(1, Width)) + 16 * FMath::Min(8, Y * 9 / FMath::Max(1, Height));
			Cells[Cell] += L; CellN[Cell]++;
		}
	}
	const int64 Total = static_cast<int64>(Width) * Height;
	FNexaShotResult R;
	R.Name = PendingShot; R.Attempts = PendingAttempts;
	R.NonBlackFraction = Total > 0 ? static_cast<double>(NonBlack) / Total : 0.0;
	R.MeanLuminance = Total > 0 ? LumSum / Total : 0.0;
	R.DarkFraction = Total > 0 ? static_cast<double>(Dark) / Total : 1.0;
	R.BrightFraction = Total > 0 ? static_cast<double>(Bright) / Total : 1.0;
	double CellMean = 0.0, CellMeanSq = 0.0;
	for (int32 I = 0; I < 16 * 9; ++I)   // 144 cells -> 8 bits each folded into a 64-bit signature
	{
		const double Avg = CellN[I] > 0 ? Cells[I] / CellN[I] : 0.0;
		CellMean += Avg; CellMeanSq += Avg * Avg;
		R.Signature = R.Signature * 1099511628211ull ^ static_cast<uint64>(FMath::Clamp(Avg, 0.0, 1.0) * 255.0);
	}
	CellMean /= 144.0; CellMeanSq /= 144.0;
	R.SpatialStdDev = FMath::Sqrt(FMath::Max(0.0, CellMeanSq - CellMean * CellMean));
	R.bAccepted = R.NonBlackFraction >= 0.01 && R.MeanLuminance >= 0.01 && R.MeanLuminance <= 0.90
		&& R.BrightFraction <= 0.50 && R.SpatialStdDev >= 0.015;
	// Retry every rejected visual condition, not only an empty frame. A differently hashed black or clipped-white
	// image is still not evidence. After 30 attempts preserve the failed measurements for the gate.
	if (!R.bAccepted && PendingAttempts < 30) return false;
	for (FColor& C : Colors) C.A = 255;
	const FString File = CaptureDir / (ShotName + TEXT(".png"));
	FImageView View(Colors.GetData(), Width, Height, ERawImageFormat::BGRA8);
	if (!FImageUtils::SaveImageByExtension(*File, View)) NEXA_UE_LOG(Error, TEXT("NexaShot %s: could not write %s"), *ShotName, *File);
	NEXA_UE_LOG(Display, TEXT("NexaShot %s: attempts=%d non_black=%.4f mean_lum=%.4f dark=%.4f bright=%.4f spatial_sd=%.4f sig=%llu accepted=%s"),
		*R.Name, R.Attempts, R.NonBlackFraction, R.MeanLuminance, R.DarkFraction, R.BrightFraction,
		R.SpatialStdDev, R.Signature, R.bAccepted ? TEXT("true") : TEXT("false"));
	Shots.Add(R);
	PendingShot.Reset(); PendingAttempts = 0;
	return true;
}

// stage 0: warm up -> verified screenshot at t=0
// stage 1: seek t=0.10 s -> verified screenshot (timeline visibly changes the world)
// stage 2: schedule 50 background chunks (5,000 parts), record frame times while ticking normally
// stage 3: verified screenshot of the generated world, autosave, report, quit
void ANexaStudioGameMode::StepCapture(float DeltaSeconds)
{
	UNexaProjectionSubsystem* P = GetWorld()->GetSubsystem<UNexaProjectionSubsystem>();
	if (!P) return;
	if (!PendingShot.IsEmpty()) { TakeShot(PendingShot); return; }   // retry in progress: give the renderer another frame
	FrameCounter++;
	// Do not start the sequence on a cold shader cache: material shaders are compiled lazily on first use and the
	// frames before they exist render nothing. Let the world render a few frames so every material is requested,
	// block until the compiler has drained, then start counting.
	if (!bShadersReady)
	{
#if WITH_EDITOR
		if (FrameCounter >= 20 && !bShaderFlushRequested)
		{
			if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
			bShaderFlushRequested = true;
		}
		const bool bStillCompiling = GShaderCompilingManager && GShaderCompilingManager->IsCompiling();
		if ((bShaderFlushRequested && !bStillCompiling) || FPlatformTime::Seconds() - StageStart > 300.0)
		{
			ShaderWaitFrames = FrameCounter; bShadersReady = true; FrameCounter = 0;
		}
#else
		if (FrameCounter >= 20) { ShaderWaitFrames = FrameCounter; bShadersReady = true; FrameCounter = 0; }
#endif
		return;
	}
	switch (CaptureStage)
	{
		case 0:
			if (FrameCounter == 60) { P->SetTime(0.0); TakeShot(TEXT("t0")); }
			if (FrameCounter >= 61) { CaptureStage = 1; FrameCounter = 0; }
			break;
		case 1:
			if (FrameCounter == 1) P->SetTime(0.10);
			if (FrameCounter == 6) TakeShot(TEXT("t0p10"));
			// a world with a timeline is also photographed at its end, where an assembly stands finished
			if (FrameCounter == 8 && P->GetDuration() > 0.0) P->SetTime(P->GetDuration());
			if (FrameCounter == 14 && P->GetDuration() > 0.0) TakeShot(TEXT("tEnd"));
			// a spoken change, photographed after it lands: the second half of the product loop
			if (FrameCounter == 22 && !ThenSentence.IsEmpty())
			{
				FString Reply; const bool bDone = P->Say(ThenSentence, Reply);
				NEXA_UE_LOG(Display, TEXT("NexaThen: %s -> %s%s"), *ThenSentence, bDone ? TEXT("") : TEXT("(refused) "), *Reply);
				ThenReply = Reply; bThenApplied = bDone;
			}
			if (FrameCounter == 30 && !ThenSentence.IsEmpty()) TakeShot(TEXT("after"));
			if (FrameCounter == 31 && NexaEnvFloat(TEXT("NEXA_DUMP_ACTORS"), 0.f) > 0.5f) DumpActors(TEXT("after the change"));
			// the interface itself, from the presented frame
			if (FrameCounter == 36) FScreenshotRequest::RequestScreenshot(CaptureDir / TEXT("ui.png"), true, false);
			if (FrameCounter >= 44)
			{
				// Restart evidence must preserve the clean fixture, not a synthetic performance load.
				FString SaveErr;
				P->ClearRecovery();      // a clean finish leaves nothing unfinished to bring back
				const FString CleanAutosave = CaptureDir / TEXT("autosave.json");
				if (P->SaveWorldFile(CleanAutosave, SaveErr)) HashAtAutosave = P->ContentHash();
				else NEXA_UE_LOG(Error, TEXT("NexaStudio clean autosave failed: %s"), *SaveErr);
				if (P->GetKernel())
				{
					const uint64 Root = P->GetKernel()->view().roots().empty() ? 0 : P->GetKernel()->view().roots()[0];
					for (int32 C = 0; C < 50; ++C)
						P->GetKernel()->scheduleJob("gen", [Root, C](const std::atomic<bool>&) {
							nexa::transactions::WorldChangeSet CS; CS.description = "capture chunk";
							nexa::foundation::PropertyBag G; G.set("primitive", std::string("box")); G.set("x", nexa::foundation::metres(0.05)); G.set("y", nexa::foundation::metres(0.05)); G.set("z", nexa::foundation::metres(0.05));
							for (int32 I = 0; I < 100; ++I)
							{
								nexa::transactions::ChangeOp Op = nexa::transactions::ops::addEntityWith("gen_" + std::to_string(C) + "_" + std::to_string(I), "generated.part", Root, {{"geometry", G}});
								Op.transform.position = { -1.0 + 0.06 * I, 0.8 + 0.06 * C, 0.0 };   // a 100 x 50 field of 5 cm cubes beside the article
								CS.ops.push_back(Op);
							}
							return CS;
						});
				}
				StageStart = FPlatformTime::Seconds(); FrameMs.Reset(); SubsystemTickMs.Reset(); CaptureStage = 2; FrameCounter = 0;
			}
			break;
		case 2:
			FrameMs.Add(DeltaSeconds * 1000.0); SubsystemTickMs.Add(P->LastTickMs);
			// measure until generation is integrated AND the projection has spawned and refined everything (30 s cap)
			if (FPlatformTime::Seconds() - StageStart > 3.0 && P->GetKernel() && P->GetKernel()->pendingJobs() == 0 && !P->HasPendingProjectionWork()) { CaptureStage = 3; FrameCounter = 0; }
			if (FPlatformTime::Seconds() - StageStart > 30.0) { CaptureStage = 3; FrameCounter = 0; }
			break;
		case 3:
			// The generated cube field is a stress workload, not visual product evidence.
			CaptureStage = 4; FrameCounter = 0;
			break;
		case 4:
			if (FrameCounter >= 10) { WriteCaptureReport(); CaptureStage = 5; FGenericPlatformMisc::RequestExit(false); }
			break;
		default: break;
	}
}

static double Pct(TArray<double> V, double P) { if (V.IsEmpty()) return 0.0; V.Sort(); const int32 K = FMath::Clamp(FMath::RoundToInt(P * (V.Num() - 1)), 0, V.Num() - 1); return V[K]; }

void ANexaStudioGameMode::WriteCaptureReport()
{
	UNexaProjectionSubsystem* P = GetWorld()->GetSubsystem<UNexaProjectionSubsystem>();
	FString SaveErr; const FString AutosavePath = CaptureDir / TEXT("autosave.json");
	const bool bSaved = HashAtAutosave != 0 && IFileManager::Get().FileExists(*AutosavePath);
	double MaxFrame = 0, MaxTick = 0; for (double V : FrameMs) MaxFrame = FMath::Max(MaxFrame, V); for (double V : SubsystemTickMs) MaxTick = FMath::Max(MaxTick, V);
	FString J = TEXT("{\n");
	J += FString::Printf(TEXT("  \"world_path\": \"%s\",\n"), *WorldPathUsed.Replace(TEXT("\\"), TEXT("/")));
	J += FString::Printf(TEXT("  \"load_error\": \"%s\",\n"), *LoadError);
	J += FString::Printf(TEXT("  \"hash_at_load\": %llu,\n"), HashAtLoad);
	J += FString::Printf(TEXT("  \"hash_at_autosave\": %llu,\n"), HashAtAutosave);
	J += FString::Printf(TEXT("  \"hash_at_end\": %llu,\n"), P ? P->ContentHash() : 0ull);
	J += FString::Printf(TEXT("  \"entities_at_end\": %d,\n"), P ? P->EntityCount() : 0);
	J += FString::Printf(TEXT("  \"actors_at_end\": %d,\n"), P ? P->ActorCount() : 0);
	J += FString::Printf(TEXT("  \"coarse_at_end\": %d,\n"), P ? P->CoarseCount() : 0);
	J += FString::Printf(TEXT("  \"pending_spawns_at_end\": %d,\n  \"pending_refinements_at_end\": %d,\n"), P ? P->PendingSpawns() : 0, P ? P->PendingRefinements() : 0);
	J += FString::Printf(TEXT("  \"shader_wait_frames\": %d,\n"), ShaderWaitFrames);
	J += FString::Printf(TEXT("  \"frames_measured\": %d,\n"), FrameMs.Num());
	J += FString::Printf(TEXT("  \"frame_ms_p50\": %.3f,\n  \"frame_ms_p95\": %.3f,\n  \"frame_ms_max\": %.3f,\n"), Pct(FrameMs, 0.5), Pct(FrameMs, 0.95), MaxFrame);
	J += FString::Printf(TEXT("  \"subsystem_tick_ms_p95\": %.3f,\n  \"subsystem_tick_ms_max\": %.3f,\n"), Pct(SubsystemTickMs, 0.95), MaxTick);
	J += FString::Printf(TEXT("  \"autosave\": \"%s\",\n  \"autosave_ok\": %s,\n  \"autosave_error\": \"%s\",\n"), *AutosavePath.Replace(TEXT("\\"), TEXT("/")), bSaved ? TEXT("true") : TEXT("false"), *SaveErr);
	J += FString::Printf(TEXT("  \"timeline_duration_s\": %.3f,\n"), P ? P->GetDuration() : 0.0);
	J += FString::Printf(TEXT("  \"recovered\": %s,\n"), bRecovered ? TEXT("true") : TEXT("false"));
	// Whether a surface could look like what it is made of at all. A package that shipped without the plugin's
	// material still produced plausible-looking frames, so the run now states this and the gate can refuse it.
	J += FString::Printf(TEXT("  \"own_surface_material\": %s,\n"), ANexaEntityActor::UsingOwnSurfaceMaterial() ? TEXT("true") : TEXT("false"));
	// inside the home (2026-10-27): the see-through material too, for the same reason - without it "Inside" cannot make the shell glass
	J += FString::Printf(TEXT("  \"glass_material\": %s,\n"), ANexaEntityActor::GlassMaterialAvailable() ? TEXT("true") : TEXT("false"));
	J += FString::Printf(TEXT("  \"then_sentence\": \"%s\",\n  \"then_applied\": %s,\n  \"then_reply\": \"%s\",\n"), *ThenSentence.ReplaceQuotesWithEscapedQuotes(), bThenApplied ? TEXT("true") : TEXT("false"), *ThenReply.Replace(TEXT("\""), TEXT("'")));
	J += TEXT("  \"shots\": [\n");
	for (int32 I = 0; I < Shots.Num(); ++I)
	{
		const FNexaShotResult& S = Shots[I];
		J += FString::Printf(TEXT("    { \"name\": \"%s.png\", \"attempts\": %d, \"non_black_fraction\": %.5f, \"mean_luminance\": %.5f, \"dark_fraction\": %.5f, \"bright_fraction\": %.5f, \"spatial_stddev\": %.5f, \"signature\": %llu, \"accepted\": %s }%s\n"),
			*S.Name, S.Attempts, S.NonBlackFraction, S.MeanLuminance, S.DarkFraction, S.BrightFraction, S.SpatialStdDev,
			S.Signature, S.bAccepted ? TEXT("true") : TEXT("false"), I + 1 < Shots.Num() ? TEXT(",") : TEXT(""));
	}
	J += TEXT("  ]\n}\n");
	FFileHelper::SaveStringToFile(J, *(CaptureDir / TEXT("capture-report.json")));
}
