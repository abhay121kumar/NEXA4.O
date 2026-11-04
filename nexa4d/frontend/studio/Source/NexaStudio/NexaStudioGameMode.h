// Game mode: loads the world file (-NexaWorld=<path>, else the piston fixture), frames the camera, and runs the
// -NexaCapture=<dir> evidence sequence when asked (screenshots at two times, frame-time measurement during
// background generation, autosave, restart proof).
//
// Screenshots are evidence, so they are self-verifying: every requested shot is inspected pixel by pixel on the way
// out (fraction of non-black pixels, mean luminance, a coarse content signature) and re-requested until the frame is
// a real render. The measurements go into capture-report.json so the Phase 3 gate can assert them mechanically
// instead of trusting a file size.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NexaStudioGameMode.generated.h"

USTRUCT()
struct FNexaShotResult
{
	GENERATED_BODY()
	FString Name;
	int32 Attempts = 0;
	double NonBlackFraction = 0.0;
	double MeanLuminance = 0.0;
	double DarkFraction = 0.0;
	double BrightFraction = 0.0;
	double SpatialStdDev = 0.0;
	uint64 Signature = 0;      // coarse 16x9 luminance signature: two shots of the same scene at different times differ here
	bool bAccepted = false;
};

UCLASS()
class ANexaStudioGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ANexaStudioGameMode();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void StepCapture(float DeltaSeconds);
	void StepUiShot(float DeltaSeconds);
	TSharedPtr<class SNexaStudioPanel> UiPanel() const;   // the interface the person sees, for the picture sequence
	void StepCameraTest(float DeltaSeconds);
	void StepTypingTest(float DeltaSeconds);   // -NexaTypingTest=<file>: keys typed into the sentence box reach only the box (2026-10-23)
	void StepUnderstandTest(float DeltaSeconds);
	void WriteCameraTest();
	void EnsureEnvironment();
	void PlaceGround(const FBox& BoundsCm);
	// The camera frames a NEW thing from the home angle; the same thing built again after a change keeps the person's
	// view, and is fitted again only when it has outgrown what the camera was last fitted to (2026-10-02).
	FString LastFramedRoot;
	FBox LastFramedBounds = FBox(ForceInit);
	void WriteCaptureReport();
	void EnsureCaptureRig();
	bool TakeShot(const FString& ShotName);   // captures, measures, writes the PNG; true once a real frame is stored

	FString CaptureDir;
	bool bCapture = false;
	UPROPERTY() TObjectPtr<class AExponentialHeightFog> Air;
	UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> Walls;
	TArray<FVector> WallNormals;
	bool GroundPlaced = false;
	float FramingClock = 0.f;
	FString CameraTestPath;
	FString UnderstandingToLoad, UnderstandTestDir, UnderstandReply;
	bool bUnderstandTest = false, bUnderstandAccepted = false;
	int32 UnderstandStage = 0;
	float UnderstandSeconds = 0.f, UnderstandLandedAt = 0.f;
	bool bCameraTest = false, CameraTestDone = false;
	float CameraTestSeconds = 0.f;
	TArray<FString> CameraTestLines;
	FString TypingTestPath;
	bool bTypingTest = false, TypingTestDone = false, bTypingPlaying0 = false;
	int32 TypingTestStage = 0;
	float TypingTestSeconds = 0.f, TypingDistance0 = 0.f;
	FQuat TypingRot0 = FQuat::Identity;
	TArray<FString> TypingTestLines;
	FString UiShotDir;
	bool bUiShot = false;
	int32 UiShotStage = 0;
	float UiShotSeconds = 0.f;
	int32 CaptureStage = 0;
	int32 FrameCounter = 0;
	int32 ShaderWaitFrames = 0;
	bool bShaderFlushRequested = false;
	bool bShadersReady = false;

	TArray<FNexaShotResult> Shots;
	UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> ShotTarget;
	UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> ShotCapture;
	FString PendingShot;             // shot being retried across ticks; empty when nothing is in flight
	int32 PendingAttempts = 0;

	double StageStart = 0.0;
	TArray<double> FrameMs;
	TArray<double> SubsystemTickMs;
	FString WorldPathUsed;
	FString ThenSentence, ThenReply;
	bool bThenApplied = false;
	// -NexaConversation="s1|s2|...": once a spoken request has been understood and everything it built has landed, say
	// each sentence in turn through Say() and photograph every step (board cell C1-W2-DO). The picture sequence of
	// -NexaUiShot waits until the conversation is over. Harness only: without the flag nothing here runs.
	TArray<FString> ConversationSentences;
	int32 ConversationStep = 0;            // sentences said so far
	float ConversationWait = 0.f;          // seconds the screen has been settled
	bool bConversationShotTaken = false;   // the picture of the current step is taken
	// while the model works (2026-11-04, the owner's run of 2026-10-31: seventeen minutes of the screen no run of mine had
	// ever photographed): -NexaWaitShots=<seconds> takes a picture that often, -NexaWaitSay=<sentence> says one sentence
	// part-way, as the owner asked "why it is taking much time?"
	float WaitShotEvery = 0.f, WaitClock = 0.f, LastWaitShotAt = 0.f, WaitSayAfter = 90.f;
	int32 WaitShotIndex = 0;
	FString WaitSay;
	bool bWaitSaid = false;
	void StepWaiting(float DeltaSeconds, class UNexaProjectionSubsystem* P);
	bool bConversationDone = true;
	void StepConversation(float DeltaSeconds);
	/** A conversation line that starts with "@" is a control pressed, not words said (2026-10-31): a mode button is clicked
	 *  through Slate where the panel can say where it stands, the rest through the panel's own handler. Returns the state. */
	FString PressControl(const FString& Name);
	bool bRecovered = false;
	// N9: -NexaStagePictures photographs the built thing at the start of every construction stage and at the end, once
	// the conversation is over and the resting picture is taken; the times and names come from the world's own named
	// states, so the harness names no stage. Harness only.
	bool bStagePictures = false, bStagePicturesDone = false, bStagePictureShot = false;
	int32 StagePictureIndex = 0;
	float StagePictureSeconds = 0.f;
	TArray<double> StagePictureTimes;
	TArray<FString> StagePictureNames;
	void StepStagePictures(float DeltaSeconds, class UNexaProjectionSubsystem* P);
	void DumpActors(const TCHAR* When);
	uint64 HashAtLoad = 0;
	uint64 HashAtAutosave = 0;
	FString LoadError;
};
