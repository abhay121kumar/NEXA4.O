// L3 Interaction v1.2 — eighth-review corrections.
//
// Event rule unchanged: user input -> ONE synchronous evaluation ->
// projection update; a projection update can never create an input event;
// no retry; re-entrancy guarded.
//
// v1.2 changes:
//   - THREE separate non-overlapping machine modes, so no measurement is
//     polluted by another activity:
//       -NexaRenderCapture   : frame sequence for the render check
//                              (all / minus-base / minus-column /
//                              minus-seat / minus-stool / t=0) plus a
//                              screen-region receipt; NO perf claim;
//       -NexaPerfCapture     : frame-time sampling only, no screenshots;
//                              budget_met requires the MINIMUM frame rate
//                              to meet the frozen 30 fps rule;
//       -NexaQualifySession  : drives the REAL input handlers through every
//                              required interaction class and exits, so the
//                              session log contains a complete bounded
//                              session. It is labelled
//                              MACHINE_QUALIFICATION — it is never
//                              presented as an owner session.
//   - the force arrow is not drawn at zero load (model-level).
//
// Controls: RMB-drag orbit, wheel zoom, LMB select, arrows scrub,
// Space play/pause, R replay, Tab switch view, E explanation,
// F2/F3 acceptance/rejection request, PageUp/PageDown scroll the HUD.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/HudModel.h"
#include "Occupant/NexaOccupantSubsystem.h"
#include "Projection/SceneDescriptors.h"

#include "NexaStoolPlayerController.generated.h"

class ANexaStoolStage;

UENUM()
enum class ENexaCaptureMode : uint8
{
	None,
	RenderCapture,
	PerfCapture,
	QualifySession,
	// -NexaOrbitCapture: walks a full 360 degrees of yaw at two pitches and
	// writes one frame per step, so the whole orbit can be inspected instead
	// of trusted. Built because "it looks fine" from one angle kept being
	// wrong from another.
	OrbitCapture,
};

UCLASS()
class ANexaStoolPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANexaStoolPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	const NexaInteraction::FHudModel& GetHudModel() const
	{
		return HudModel;
	}

	int32 GetHudScrollLines() const { return HudScrollLines; }

	// bumped whenever the HUD model is rebuilt, so the drawing layer can
	// cache its word-wrapping instead of re-measuring the font every frame
	// (that re-measurement was costing ~20 ms of game thread)
	int32 GetHudRevision() const { return HudRevision; }

private:
	void OnOrbitYaw(float Value);
	void OnOrbitPitch(float Value);
	void OnZoom(float Value);
	void OnScrub(float Value);
	void OnSelect();
	void OnPlayPause();
	void OnReplay();
	void OnSwitchArticle();
	void OnToggleExplanation();
	void OnRequestAcceptance();
	void OnRequestRejection();
	void OnScrollUp();
	void OnScrollDown();
	void OnKeyOrbitYaw(float Value);
	void OnKeyOrbitPitch(float Value);
	void OnFrameReset();

	// L4-L6 controls: who is sitting, what they are doing, and what is drawn
	void OnCyclePerson();
	void OnCyclePosture();
	void OnToggleOccupant();
	void OnToggleRose();
	void DrawOccupantLayer() const;

	// Frames the camera on everything CURRENTLY VISIBLE, not on the article
	// alone. The stool is 0.64 m tall; a person on it reaches about 1.5 m,
	// so article-only framing clipped her head off the top of the screen.
	//
	// Deliberately one rule, not a special case: the framing fits what is
	// shown. Hide the occupant (H) and it tightens back onto the stool. The
	// machine capture modes hide her, so their framing is unchanged - which
	// matters, because the render check requires the stool to cover at least
	// 2% of the frame and fitting a whole person would drop it to about
	// 1.3%. That threshold is not something to relax after measuring.
	void ReframeToFitVisible(bool bSnapImmediately);

	// ONE place decides whether the body is on screen, so the mesh update
	// and the camera framing can never disagree about it.
	//
	// She is hidden only in RENDER CAPTURE, and only because a lit mesh's
	// on-screen colour moves with the lighting - unlike an unlit debug line
	// it cannot be guaranteed disjoint from the render check's reserved
	// evidence colour bands. She stays VISIBLE in the performance capture on
	// purpose: a frame-rate measurement that quietly drops part of the
	// product is not measuring the product.
	bool ShouldShowOccupant() const;

	// True once the shader compiler and the PSO precacher are both idle, so
	// the engine can draw final materials. Every machine measurement waits
	// on this.
	bool IsEngineReadyForMeasurement() const;

	// forwards to the run-log subsystem when one exists (never required:
	// the experience must work with logging absent)
	void LogEvent(const FString& Category, const FString& Message) const;

	void RebuildGeometry();
	void RefreshProjection();
	// smooth, damped orbit: input moves the DESIRED pose, and the live
	// camera eases toward it every frame (owner feedback: rotation must
	// feel smooth and reach any angle)
	void TickCamera(float DeltaTime);
	void UpdateCamera();
	void WriteSessionEvent(const FString& Action,
	                       const TMap<FString, FString>& Fields);

	// real raycast selection toward a world point (qualification driver
	// uses the same identity path as a human click)
	bool SelectByWorldTrace(const FVector& Target);

	void TickRenderCapture(float DeltaTime);
	void TickPerfCapture(float DeltaTime);
	void TickQualifySession(float DeltaTime);
	void TickOrbitCapture(float DeltaTime);
	void RequestFrame(const FString& FileName);
	void WriteRegionReceipt();

	UPROPERTY()
	TObjectPtr<ANexaStoolStage> Stage;

	NexaInteraction::FHudModel HudModel;
	NexaProjection::FOverlayModel Overlay;
	// one evaluation per change, shared by the HUD text and the drawn body,
	// so the two can never disagree about the same person
	FNexaOccupantSnapshot OccupantSnapshot;
	bool bOccupantSnapshotValid = false;

	// The occupant evaluation is CACHED, and this is not an optimisation
	// detail - it is a correctness statement about what she depends on.
	//
	// Who is sitting, in what activity, on which article: those decide the
	// posture, the load cases and the stability field. The scenario TIME
	// does not. RefreshProjection runs every frame while the load animates,
	// and rebuilding 42 load cases with their provenance sentences plus a
	// 360-direction stability field at 60 Hz cost the frozen minimum
	// frame-rate rule outright: min fps fell to 14.9 with 7 frames under 30.
	// So the snapshot is recomputed only when one of its real inputs moves.
	int32 CachedOccupantPersonIndex = -1;
	NexaOccupant::EPosture CachedOccupantPosture =
		NexaOccupant::EPosture::Upright;
	bool bCachedOccupantProposalView = false;
	bool bCachedOccupantVisible = false;
	bool bOccupantCacheFilled = false;
	TArray<FString> CachedOccupantPanelLines;
	// set for the single un-measured record frame at the end of a render
	// capture, so that one frame may show her
	bool bOccupantShownForRecordFrame = false;
	bool bVerified = false;
	bool bProposalView = false;
	bool bInRecompute = false;
	bool bPlaying = false;
	bool bExplanationOpen = false;
	FString SelectedSubject;
	double TimelineT = 0.0;
	// live (eased) pose
	double CameraYawDeg = 45.0;
	double CameraPitchDeg = -18.0;
	double CameraDistanceUu = 260.0;
	// The aim point. X and Y stay ZERO for the stool alone, so the render
	// check's framing is bit-for-bit what it always was. They move only when
	// the occupant is fitted, because she sits and reaches FORWARD of the
	// stool axis: aiming at the axis made her swing across the frame and off
	// the edge as the view orbited, which the 360-degree capture exposed.
	double CameraTargetXUu = 0.0;
	double CameraTargetYUu = 0.0;
	double CameraTargetZUu = 40.0;
	// desired pose that input writes to, and the home pose F returns to
	double DesiredYawDeg = 45.0;
	double DesiredPitchDeg = -18.0;
	double DesiredDistanceUu = 260.0;
	double HomeYawDeg = 45.0;
	double HomePitchDeg = -18.0;
	double HomeDistanceUu = 260.0;
	bool bCameraSettled = false;
	bool bDisagreementActive = false;
	int32 HudScrollLines = 0;
	int32 HudRevision = 0;
	FString SessionLogPath;

	ENexaCaptureMode CaptureMode = ENexaCaptureMode::None;
	int32 CaptureStep = 0;
	int32 StepFrames = 0;

	double PerfElapsed = 0.0;
	int32 PerfFrames = 0;
	double PerfWorstDelta = 0.0;
	TArray<double> PerfDeltas;
	bool bPerfDone = false;
	// perf warm-up gate: sampling must not overlap shader compilation
	bool bPerfSamplingStarted = false;
	bool bPerfEngineSettled = false;
	double PerfWarmupSeconds = 0.0;
	double PerfLastBusyElapsed = 0.0;
	bool bPerfGcDone = false;
	double PerfGcAtElapsed = 0.0;
	bool bCaptureEngineReady = false;
	double CaptureReadyHoldSeconds = 0.0;
};
