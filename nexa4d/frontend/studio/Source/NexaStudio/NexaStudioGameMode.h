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
	FBox LastGroundBounds = FBox(ForceInit);   // what the room was last sized around, so a change of look sizes it again
	// ---- The look of a building (2026-11-04, the owner's request: the look of the owner's NEXA-3 viewer, from
	// backend/assets/knowledge/vocabulary/look-v1.json). A building, a house being sketched, or an empty world stands outdoors:
	// grass to the horizon in the sky's haze, the plot and the road the brief gave, NEXA-3's trees, a sun that casts the house's
	// shadow, and the light of the time of day the person chose (morning, afternoon, evening, night, or the day passing). Anything
	// else keeps the white room and the studio lights. View only: nothing here reaches the world.
	// FillTint (2026-11-05, the owner's review of the night): the fills' colours are multiplied by it - a moonlit blue at night, none by day
	struct FTimeOfDay { FString Id, Word; float CompassDeg = 0.f, ElevationDeg = 0.f, SunStrength = 0.f, Fill = 0.f, Exposure = 1.f; FLinearColor SunColour = FLinearColor::White, SkyTint = FLinearColor::White, FillTint = FLinearColor::White; bool bLamps = false; };
	struct FLightState { float CompassDeg = 0.f, ElevationDeg = 0.f, Sun = 0.f, Fill = 0.f, Exposure = 1.f, Lamps = 0.f; FLinearColor SunColour = FLinearColor::White, Sky = FLinearColor::White, FillTint = FLinearColor::White; };
	struct FLook
	{
		bool bLoaded = false;
		TArray<FTimeOfDay> Times; FString DefaultTime; float ChangeSeconds = 2.f, PassChangeSeconds = 7.f, PassHoldSeconds = 2.5f; TArray<FString> PassOrder;
		FLinearColor FillSky = FLinearColor::White, FillGround = FLinearColor::Gray; float LuxPerStrength = 26.f, FillTopScale = 1.f, FillSideScale = 1.f, FillSideGroundShare = 0.5f, ExposureBias = -4.5f, ShadowDistanceFactor = 4.f, ShadowMinM = 100.f;
		float HazeStartM = 55.f, HazeFullM = 260.f, HazeDensity = 0.02f, HazeBrightness = 25.f;
		FLinearColor Ground = FLinearColor::Green; float GroundBelowM = 0.2f, GroundReachM = 600.f;
		// what the ground, the plot's lawn and the road are covered with (2026-11-15, the look file's "covered_with"): the
		// word whose surface picture each shows, by the same texture list as a wall or a floor; empty: its flat colour
		FString GroundOf, PlotOf, RoadOf;
		FLinearColor Plot = FLinearColor::Green; float PlotBelowM = 0.02f, PlotThicknessM = 0.04f, NoPlotMarginM = 3.f;
		FLinearColor Road = FLinearColor::Gray, Curb = FLinearColor::Gray; float RoadWidthM = 4.8f, RoadGapM = 0.45f, RoadTopBelowM = 0.06f, RoadThicknessM = 0.06f, CurbGapM = 0.3f, CurbWidthM = 0.22f, CurbTopM = 0.04f, CurbBottomBelowM = 0.06f, RoadReachM = 260.f;
		FLinearColor Trunk = FLinearColor::Gray; TArray<FLinearColor> Greens; float TrunkHeightM = 2.7f, TrunkRadiusM = 0.14f, SpreadM = 2.4f, DepthM = 2.f, BaseM = 2.6f, RiseM = 1.8f, RadiusM = 0.55f, RadiusExtraM = 0.65f;
		int32 Clusters = 9, DistantCount = 14; float DistantRadiusM = 150.f, DistantScale = 3.f;
		struct FNearTree { float OffSideM = 0.f, Along = 0.f, Scale = 1.f; }; TArray<FNearTree> Near;
		float LampLumens = 0.f, LampReachM = 4.f, LampBelowM = 0.15f; FLinearColor LampColour = FLinearColor::White;   // the rooms' lights at night
	};
	FLook Look;
	void LoadLook(class UNexaProjectionSubsystem* P);   // the look file, and the times of day handed to the subsystem for its buttons
	void StepLook(float DeltaSeconds, class UNexaProjectionSubsystem* P);   // which look, where the outdoor pieces stand, the light now
	void SetOutdoors(bool bOn);
	void PlaceOutdoors(class UNexaProjectionSubsystem* P);
	void ApplyLight(const FLightState& S, class UNexaProjectionSubsystem* P);
	FLightState LightOf(const FString& TimeId) const;
	class AStaticMeshActor* OutdoorPiece(class UStaticMesh* Mesh, const FLinearColor& Colour, bool bCastShadow);
	void ShowOutdoorSurface(class AStaticMeshActor* Piece, const TCHAR* KindWord, const FString& CoveredWith, const FLinearColor& Colour);
	void SetExposureBias(float Bias);
	bool bOutdoors = false, bLookDecided = false;
	float NotABuildingFor = 0.f;   // how long what is drawn has not been a building (seconds)
	UPROPERTY() TArray<TObjectPtr<class ADirectionalLight>> StudioLights;
	UPROPERTY() TArray<TObjectPtr<class ADirectionalLight>> FillLights;   // the hemisphere: above, below, three from the sides
	UPROPERTY() TObjectPtr<class ADirectionalLight> Sun;
	UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> OutdoorPieces;
	uint32 OutdoorSignature = 0, OutdoorQuick = 0;
	// the rooms' lights at night (2026-11-05, the owner's review: interior illumination): one warm light under each lamp drawn,
	// shining while looking inside; placed again when what is drawn changes (StepLampLights)
	UPROPERTY() TArray<TObjectPtr<class APointLight>> LampLights;
	TArray<TWeakObjectPtr<class ANexaEntityActor>> LampOf;
	uint32 LampQuick = 0;
	void StepLampLights(class UNexaProjectionSubsystem* P);
	void SetCameraGround(bool bHas, float GroundAtCm);   // outdoors the eye stays above the ground a building stands on
	bool bDayWasPassing = false;
	FLightState LightFrom, LightTo, LightNow;
	FString LightTarget;                 // the time of day the light is going to (or stands at)
	float LightClock = 0.f, LightSeconds = 0.f, LightHold = 0.f;
	bool bLightSet = false;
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
