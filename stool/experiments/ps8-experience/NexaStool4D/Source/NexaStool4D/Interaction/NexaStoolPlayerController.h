// L3 Interaction — orbit / scrub / switch, under the binding event rule:
//   user input event -> ONE synchronous evaluation -> projection update.
// A projection update can never create another input event; there is no
// retry and no queue. Recompute() is the single evaluation point and is
// re-entrancy-guarded (the loop-rule test relies on that guard).
//
// Controls: mouse X/Y orbit, wheel zoom, Left/Right arrows scrub t,
// Tab switches baseline <-> proposal.
//
// -NexaPerfCapture: after a 5 s warm-up, samples 15 s of frame times,
// writes PS8-PERF-RECEIPT.json (min/avg fps vs the 30 fps budget) into
// Saved/, then exits — the retained performance receipt.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/HudModel.h"
#include "Projection/SceneDescriptors.h"

#include "NexaStoolPlayerController.generated.h"

class ANexaStoolStage;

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

private:
	// input handlers (the only producers of evaluations)
	void OnOrbitYaw(float Value);
	void OnOrbitPitch(float Value);
	void OnZoom(float Value);
	void OnScrub(float Value);
	void OnSwitchArticle();

	// the ONE synchronous evaluation per state generation
	void Recompute();
	void UpdateCamera();

	UPROPERTY()
	TObjectPtr<ANexaStoolStage> Stage;

	NexaInteraction::FHudModel HudModel;
	NexaProjection::FOverlayModel Overlay;
	bool bVerified = false;
	bool bProposalView = false;
	bool bInRecompute = false; // loop-rule re-entrancy guard
	double TimelineT = 0.0;
	double CameraYawDeg = 45.0;
	double CameraPitchDeg = -20.0;
	double CameraDistanceUu = 250.0;

	// perf capture state
	bool bPerfCapture = false;
	double PerfElapsed = 0.0;
	int32 PerfFrames = 0;
	double PerfWorstDelta = 0.0;
	bool bPerfDone = false;
};
