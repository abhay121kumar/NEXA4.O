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
#include "Interaction/NexaViewPresets.h"
#include "Nexa/Core/NexaSpatialReference.h"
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
	// -NexaUiShots: cycles the frozen UI acceptance resolutions (1280x720,
	// 1600x900, 1920x1080), captures one screenshot of the product surface
	// at each, then exits. Screenshots are evidence FOR the owner review,
	// never a substitute for it.
	UiShots,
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

	// ---- the product surface (owner correction 2) --------------------
	// True when this session shows the Slate conversation panel and hides
	// the legacy debug text by default. Capture modes keep the legacy HUD
	// EXACTLY as frozen, so the render checks stay bit-comparable.
	bool UsesProductSurface() const
	{
		return CaptureMode == ENexaCaptureMode::None
			|| CaptureMode == ENexaCaptureMode::QualifySession
			|| CaptureMode == ENexaCaptureMode::UiShots;
	}
	bool IsDebugPanelShown() const { return bShowDebugPanel; }

	// visible camera recovery: a user must never be stranded at a bad angle
	// ---- CHECKPOINT R2: the spatial pen ------------------------------
	// The human draws around something they cannot name; NEXA works out
	// what they meant, says so, and asks when it cannot tell. A stroke
	// is a REFERENCE - it forms no purpose, requests no authority and
	// dispatches nothing.
	void OnSelectReleased();
	void TogglePenMode();
	void ClearPenStroke();
	bool IsPenMode() const { return bPenMode; }
	bool IsPenDrawing() const { return bPenDrawing; }
	// the live stroke, and the last committed one, in normalised screen
	// coordinates - the HUD draws them, the record keeps them
	const TArray<NexaCore::FStrokePoint>& LivePenPoints() const
	{
		return PenPoints;
	}
	bool HasCommittedStroke() const { return bHasCommittedStroke; }
	const NexaCore::FStrokeRecord& CommittedStroke() const
	{
		return LastStroke;
	}
	// false once the camera has moved away from the view the stroke was
	// drawn in - said out loud rather than letting the drawing quietly
	// sit over a different part of the scene
	bool CommittedStrokeMatchesThisView() const;
	// which subject is highlighted right now, if any
	const FString& HighlightedSubject() const { return HighlightSubject; }
	// the view as it is at this instant, for stroke records
	NexaCore::FViewSnapshot ViewSnapshotNow() const;

	// the pose the view is currently heading to, and where it started -
	// public so a test can assert what a preset did without standing up
	// a world (the presets themselves are pure rules in NexaViewPresets.h)
	NexaView::FViewPose CurrentViewPose() const;
	NexaView::FViewPose HomeViewPose() const;
	void AdoptViewPose(const NexaView::FViewPose& Pose);

	void CameraPresetHome();
	void CameraPresetTop();
	void CameraPresetSide();
	void CameraPresetFit();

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

	// CP2 conversation controls. The camera keys are deliberately suspended
	// while the panel is open (the viewport client swallows them), so a
	// letter typed into a sentence can never also orbit the view.
	void OnTalkToNexa();
	void OnNexaAccept();
	void OnNexaUnresolved();
	// CP5/CP6: one pair of keys for the loop's open question. PROCEED (F7)
	// grants the authority / accepts the verified result / orders the
	// correction; DECLINE (F8) refuses or rejects it. The subsystem routes
	// by the loop stage, so a key can never act on a stage it cannot see.
	void OnNexaProceed();
	void OnNexaDecline();
	// F9: the legacy evidence dump, hidden by default on the product
	// surface, still one key away for anyone who wants the raw lines
	void OnToggleDebugPanel();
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
	// where the transcript stood before the owner's replayed sentence,
	// so the drill logs only NEXA's reply to it
	int32 OwnerSentenceMark = 0;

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
	// ---- R2 pen state ------------------------------------------------
	bool bPenMode = false;
	bool bPenDrawing = false;
	TArray<NexaCore::FStrokePoint> PenPoints;
	NexaCore::FStrokeRecord LastStroke;
	bool bHasCommittedStroke = false;
	FString HighlightSubject;

	// the drill's way of drawing: circle a point whose position is known
	bool DrillCircleWorldPoint(const FVector& WorldM,
	                           double RadiusFraction,
	                           const FString& Label);
	bool DrillCircleScreenPoint(const NexaCore::FStrokePoint& Centre,
	                            double RadiusFraction,
	                            const FString& Label);
	void BeginPenStroke();
	void ExtendPenStroke();
	void CommitPenStroke();
	// samples the stroke: traces the geometry under it and tests the
	// analytical overlays' own anchor points against it
	void TallySubjectsUnderStroke(
		const TArray<NexaCore::FStrokePoint>& Points,
		NexaCore::EStrokeKind Kind,
		TArray<NexaCore::FSubjectTally>& OutTallies,
		int32& OutSamples, int32& OutMisses) const;
	// projects a world point to normalised screen coordinates
	bool WorldToNormalised(const FVector& WorldUu,
	                       NexaCore::FStrokePoint& OutPoint) const;
	bool NormalisedToWorldRay(const NexaCore::FStrokePoint& Point,
	                          FVector& OutOrigin,
	                          FVector& OutDirection) const;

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
	bool bShowDebugPanel = false;   // legacy dump, off by default
	// capability F.2: refresh the projection when an accepted proposal
	// changes the effective context, so the occupant re-solve is visible
	bool bLastOverrideSeen = false;
	double LastOverrideValueSeen = 0.0;
	int32 UiShotStep = 0;           // -NexaUiShots driver state
	// builds and attaches the Slate panel + camera toolbar
	void CreateProductSurface();
	void TickUiShots(float DeltaTime);
	FString SessionLogPath;

	ENexaCaptureMode CaptureMode = ENexaCaptureMode::None;
	int32 CaptureStep = 0;
	// qualify-session only: bounded wait for the executor task to leave
	// flight before the driver reads the outcome
	int32 QualifyWaitSteps = 0;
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
