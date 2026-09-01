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
	void RequestFrame(const FString& FileName);
	void WriteRegionReceipt();

	UPROPERTY()
	TObjectPtr<ANexaStoolStage> Stage;

	NexaInteraction::FHudModel HudModel;
	NexaProjection::FOverlayModel Overlay;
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
};
