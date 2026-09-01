#include "Interaction/NexaStoolPlayerController.h"

#include "Diagnostics/NexaRunLogSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Projection/NexaCustodyGateway.h"
#include "Projection/StoolStage.h"
#include "UnrealClient.h"

namespace
{
	// frames to let each capture step settle before the next request
	constexpr int32 StepSettleFrames = 12;
	constexpr double CaptureWarmupSeconds = 3.0;
	// how far the camera stands off-axis, as a fraction of its distance:
	// places the article beside the HUD panel instead of behind it
	constexpr double LateralFramingFraction = 0.32;

	// --- smooth orbit tuning (presentation only; no physics depends on it) ---
	constexpr double MouseOrbitSensitivity = 2.2;   // degrees per mouse unit
	constexpr double KeyOrbitDegreesPerSecond = 90.0;
	constexpr double ZoomStepUu = 26.0;
	constexpr double MinPitchDeg = -89.0;           // fully overhead
	constexpr double MaxPitchDeg = 80.0;            // fully from below
	constexpr double MinDistanceUu = 55.0;
	constexpr double MaxDistanceUu = 1400.0;
	// easing rate: higher follows the hand more tightly, lower glides more
	constexpr double OrbitEaseSpeed = 14.0;
	constexpr double ZoomEaseSpeed = 10.0;
}

ANexaStoolPlayerController::ANexaStoolPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	PrimaryActorTick.bCanEverTick = true;
}

void ANexaStoolPlayerController::LogEvent(const FString& Category,
                                          const FString& Message) const
{
	if (const UGameInstance* Instance = GetGameInstance())
	{
		if (UNexaRunLogSubsystem* Log =
			Instance->GetSubsystem<UNexaRunLogSubsystem>())
		{
			Log->Event(Category, Message);
		}
	}
}

void ANexaStoolPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// This is a windowed inspection application, not a first-person game.
	// Capture only while a mouse button is held and release the pointer when
	// the drag ends.  Permanent viewport capture made the native Windows
	// title-bar Close button unreachable even though the cursor was visible.
	FInputModeGameAndUI WindowedInputMode;
	WindowedInputMode.SetHideCursorDuringCapture(false);
	WindowedInputMode.SetLockMouseToViewportBehavior(
		EMouseLockMode::DoNotLock);
	SetInputMode(WindowedInputMode);
	bShowMouseCursor = true;

	if (FParse::Param(FCommandLine::Get(), TEXT("NexaRenderCapture")))
	{
		CaptureMode = ENexaCaptureMode::RenderCapture;
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("NexaPerfCapture")))
	{
		CaptureMode = ENexaCaptureMode::PerfCapture;
	}
	else if (FParse::Param(FCommandLine::Get(), TEXT("NexaQualifySession")))
	{
		CaptureMode = ENexaCaptureMode::QualifySession;
	}
	SessionLogPath = FPaths::Combine(FPaths::ProjectSavedDir(),
	                                 TEXT("PS8-SESSION-EVENTS.jsonl"));

	UNexaCustodyGateway* Gateway =
		GetGameInstance()->GetSubsystem<UNexaCustodyGateway>();
	LogEvent(TEXT("startup"),
	         FString::Printf(TEXT("capture mode=%d; verifying the frozen "
	                              "evidence package"), int32(CaptureMode)));
	if (!Gateway->BootstrapFromProjectTree())
	{
		bVerified = false;
		HudModel = NexaInteraction::BuildRefusalHud(
			Gateway->GetRefusalReason());
		// the single most useful line for debugging a failed launch
		LogEvent(TEXT("CUSTODY"),
		         FString::Printf(TEXT("REFUSED — no scene. Reason: %s"),
		                         *Gateway->GetRefusalReason()));
		return;
	}
	bVerified = true;

	const NexaDomain::FEvidencePackage& Package = Gateway->GetPackage();
	Stage = GetWorld()->SpawnActor<ANexaStoolStage>(
		FVector::ZeroVector, FRotator::ZeroRotator);
	const NexaProjection::FArticleBounds Bounds =
		NexaProjection::ComputeArticleBounds(Package.Baseline);
	Stage->BuildEnvironment(Bounds.MaxRadiusM * 6.0);
	RebuildGeometry();

	// framing derived from the verified bounds: aim at the article's
	// mid-height and stand close enough that the stool is genuinely
	// inspectable, then shift it laterally clear of the HUD panel
	// (eighth review: the panel occluded the seat, and a stool that
	// occupies almost no pixels is not inspectable either)
	// The verified article ends at the seat plane; the reference-inspired
	// backrest extends above it. Framing may include that presentation shell,
	// but no physics calculation consumes the added height.
	CameraTargetZUu = Bounds.TopZM * 0.74 * 100.0;
	CameraDistanceUu = FMath::Max(Bounds.TopZM, Bounds.MaxRadiusM * 2.0)
		* 100.0 * 1.32;
	// the eased orbit starts already settled on this framing, and F
	// returns here from any angle
	DesiredYawDeg = HomeYawDeg = CameraYawDeg;
	DesiredPitchDeg = HomePitchDeg = CameraPitchDeg;
	DesiredDistanceUu = HomeDistanceUu = CameraDistanceUu;
	// the spectator pawn's own WASD movement would fight the orbit rig;
	// the controller owns the camera pose
	if (APawn* Possessed = GetPawnOrSpectator())
	{
		Possessed->DisableInput(this);
	}
	UpdateCamera();

	TMap<FString, FString> Fields;
	Fields.Add(TEXT("session_kind"),
	           CaptureMode == ENexaCaptureMode::QualifySession
	           ? TEXT("MACHINE_QUALIFICATION") : TEXT("OWNER_SESSION"));
	Fields.Add(TEXT("stability_sha256"), Package.StabilitySha256);
	Fields.Add(TEXT("proposal_state_sha256"),
	           Package.ProposalStateSha256);
	Fields.Add(TEXT("mass_properties_sha256"),
	           Package.MassPropertiesSha256);
	Fields.Add(TEXT("contract_sha256"), Package.ContractSha256);
	WriteSessionEvent(TEXT("SESSION_START"), Fields);
	LogEvent(TEXT("CUSTODY"),
	         FString::Printf(
		         TEXT("VERIFIED — contract %s… stability %s… proposals=%d; "
		              "framing target_z=%.1f uu distance=%.1f uu"),
		         *Package.ContractSha256.Left(12),
		         *Package.StabilitySha256.Left(12),
		         Package.Proposals.Num(), CameraTargetZUu,
		         CameraDistanceUu));
	RefreshProjection();
}

void ANexaStoolPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindAxis(TEXT("OrbitYaw"), this,
	                         &ANexaStoolPlayerController::OnOrbitYaw);
	InputComponent->BindAxis(TEXT("OrbitPitch"), this,
	                         &ANexaStoolPlayerController::OnOrbitPitch);
	InputComponent->BindAxis(TEXT("Zoom"), this,
	                         &ANexaStoolPlayerController::OnZoom);
	InputComponent->BindAxis(TEXT("Scrub"), this,
	                         &ANexaStoolPlayerController::OnScrub);
	InputComponent->BindAction(TEXT("SelectSubject"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnSelect);
	InputComponent->BindAction(TEXT("PlayPause"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnPlayPause);
	InputComponent->BindAction(TEXT("Replay"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnReplay);
	InputComponent->BindAction(TEXT("SwitchArticle"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnSwitchArticle);
	InputComponent->BindAction(
		TEXT("ToggleExplanation"), IE_Pressed, this,
		&ANexaStoolPlayerController::OnToggleExplanation);
	InputComponent->BindAction(
		TEXT("RequestAcceptance"), IE_Pressed, this,
		&ANexaStoolPlayerController::OnRequestAcceptance);
	InputComponent->BindAction(
		TEXT("RequestRejection"), IE_Pressed, this,
		&ANexaStoolPlayerController::OnRequestRejection);
	InputComponent->BindAction(TEXT("HudScrollUp"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnScrollUp);
	InputComponent->BindAction(TEXT("HudScrollDown"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnScrollDown);
	InputComponent->BindAxis(TEXT("KeyOrbitYaw"), this,
	                         &ANexaStoolPlayerController::OnKeyOrbitYaw);
	InputComponent->BindAxis(TEXT("KeyOrbitPitch"), this,
	                         &ANexaStoolPlayerController::OnKeyOrbitPitch);
	InputComponent->BindAction(TEXT("FrameReset"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnFrameReset);
}

void ANexaStoolPlayerController::OnOrbitYaw(float Value)
{
	// hold either mouse button to orbit: left-drag is the natural gesture,
	// and a left CLICK (press-release without motion) still selects
	if (bVerified && Value != 0.0f
		&& (IsInputKeyDown(EKeys::RightMouseButton)
		    || IsInputKeyDown(EKeys::LeftMouseButton)))
	{
		DesiredYawDeg += Value * MouseOrbitSensitivity;
	}
}

void ANexaStoolPlayerController::OnOrbitPitch(float Value)
{
	if (bVerified && Value != 0.0f
		&& (IsInputKeyDown(EKeys::RightMouseButton)
		    || IsInputKeyDown(EKeys::LeftMouseButton)))
	{
		DesiredPitchDeg = FMath::Clamp(
			DesiredPitchDeg + Value * MouseOrbitSensitivity,
			MinPitchDeg, MaxPitchDeg);
	}
}

void ANexaStoolPlayerController::OnKeyOrbitYaw(float Value)
{
	if (bVerified && Value != 0.0f && GetWorld())
	{
		DesiredYawDeg += Value * KeyOrbitDegreesPerSecond
			* GetWorld()->GetDeltaSeconds();
	}
}

void ANexaStoolPlayerController::OnKeyOrbitPitch(float Value)
{
	if (bVerified && Value != 0.0f && GetWorld())
	{
		DesiredPitchDeg = FMath::Clamp(
			DesiredPitchDeg + Value * KeyOrbitDegreesPerSecond
			* GetWorld()->GetDeltaSeconds(),
			MinPitchDeg, MaxPitchDeg);
	}
}

void ANexaStoolPlayerController::OnFrameReset()
{
	if (bVerified)
	{
		DesiredYawDeg = HomeYawDeg;
		DesiredPitchDeg = HomePitchDeg;
		DesiredDistanceUu = HomeDistanceUu;
	}
}

void ANexaStoolPlayerController::OnZoom(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		DesiredDistanceUu = FMath::Clamp(
			DesiredDistanceUu - Value * ZoomStepUu,
			MinDistanceUu, MaxDistanceUu);
	}
}

void ANexaStoolPlayerController::TickCamera(float DeltaTime)
{
	if (!bVerified)
	{
		return;
	}
	// ease the live pose toward the desired one; shortest-path on yaw so a
	// full turn never unwinds the long way round
	const double YawDelta =
		FMath::FindDeltaAngleDegrees(CameraYawDeg, DesiredYawDeg);
	const double PitchDelta = DesiredPitchDeg - CameraPitchDeg;
	const double DistanceDelta = DesiredDistanceUu - CameraDistanceUu;

	// Settle dead-zone: once the pose has arrived, stop touching the
	// camera at all. Nudging it by micro-amounts every frame keeps the
	// renderer re-resolving dynamic shadows and produced periodic hitches
	// that broke the frozen MINIMUM frame-rate rule while the view was
	// standing still.
	if (FMath::Abs(YawDelta) < 0.02 && FMath::Abs(PitchDelta) < 0.02
		&& FMath::Abs(DistanceDelta) < 0.05)
	{
		if (!bCameraSettled)
		{
			CameraYawDeg = DesiredYawDeg;
			CameraPitchDeg = DesiredPitchDeg;
			CameraDistanceUu = DesiredDistanceUu;
			UpdateCamera();
			bCameraSettled = true;
		}
		return;
	}
	bCameraSettled = false;
	CameraYawDeg = FMath::FInterpTo(
		CameraYawDeg, CameraYawDeg + YawDelta, DeltaTime, OrbitEaseSpeed);
	CameraPitchDeg = FMath::FInterpTo(CameraPitchDeg, DesiredPitchDeg,
	                                  DeltaTime, OrbitEaseSpeed);
	CameraDistanceUu = FMath::FInterpTo(CameraDistanceUu,
	                                    DesiredDistanceUu, DeltaTime,
	                                    ZoomEaseSpeed);
	UpdateCamera();
}

void ANexaStoolPlayerController::OnScrub(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		const double DeltaSeconds =
			GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016;
		TimelineT = FMath::Clamp(
			TimelineT + double(Value) * 0.5 * DeltaSeconds, 0.0, 1.0);
		RefreshProjection();
	}
}

bool ANexaStoolPlayerController::SelectByWorldTrace(const FVector& Target)
{
	if (!bVerified || !Stage || !GetWorld())
	{
		return false;
	}
	FVector CameraLocation;
	FRotator CameraRotation;
	GetPlayerViewPoint(CameraLocation, CameraRotation);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.bTraceComplex = false;
	if (GetWorld()->LineTraceSingleByChannel(
		Hit, CameraLocation, Target, ECC_Visibility, Params))
	{
		const FString Subject =
			Stage->SubjectIdForComponent(Hit.GetComponent());
		if (!Subject.IsEmpty())
		{
			SelectedSubject = Subject;
			TMap<FString, FString> Fields;
			Fields.Add(TEXT("subject_id"), Subject);
			WriteSessionEvent(TEXT("VIEW_SUBJECT"), Fields);
			RefreshProjection();
			return true;
		}
	}
	return false;
}

void ANexaStoolPlayerController::OnSelect()
{
	if (!bVerified || !Stage)
	{
		return;
	}
	FHitResult Hit;
	if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		const FString Subject =
			Stage->SubjectIdForComponent(Hit.GetComponent());
		if (!Subject.IsEmpty())
		{
			SelectedSubject = Subject;
			TMap<FString, FString> Fields;
			Fields.Add(TEXT("subject_id"), Subject);
			WriteSessionEvent(TEXT("VIEW_SUBJECT"), Fields);
			RefreshProjection();
			return;
		}
	}
	SelectedSubject.Reset();
	RefreshProjection();
}

void ANexaStoolPlayerController::OnPlayPause()
{
	if (!bVerified)
	{
		return;
	}
	bPlaying = !bPlaying;
	TMap<FString, FString> Fields;
	Fields.Add(TEXT("t"), FString::SanitizeFloat(TimelineT));
	WriteSessionEvent(bPlaying ? TEXT("PLAY") : TEXT("PAUSE"), Fields);
	RefreshProjection();
}

void ANexaStoolPlayerController::OnReplay()
{
	if (!bVerified)
	{
		return;
	}
	TimelineT = 0.0;
	bPlaying = false;
	TMap<FString, FString> Fields;
	Fields.Add(TEXT("t"), TEXT("0.0"));
	WriteSessionEvent(TEXT("REPLAY_RESET"), Fields);
	RefreshProjection();
}

void ANexaStoolPlayerController::OnSwitchArticle()
{
	if (!bVerified)
	{
		return;
	}
	bProposalView = !bProposalView;
	TMap<FString, FString> Fields;
	Fields.Add(TEXT("view"),
	           bProposalView ? TEXT("PS001-PROPOSAL-1") : TEXT("BASELINE"));
	WriteSessionEvent(TEXT("SWITCH_VIEW"), Fields);
	RebuildGeometry();
	RefreshProjection();
}

void ANexaStoolPlayerController::OnToggleExplanation()
{
	if (!bVerified)
	{
		return;
	}
	bExplanationOpen = !bExplanationOpen;
	if (bExplanationOpen)
	{
		TMap<FString, FString> Fields;
		Fields.Add(TEXT("scenario_id"), TEXT("S2-EDGE-LEAN-STRONG-PUSH"));
		WriteSessionEvent(TEXT("EXPLANATION_OPENED"), Fields);
	}
	RefreshProjection();
}

void ANexaStoolPlayerController::OnRequestAcceptance()
{
	if (!bVerified)
	{
		return;
	}
	TMap<FString, FString> Fields;
	Fields.Add(TEXT("proposal_id"), TEXT("PS001-PROPOSAL-1"));
	Fields.Add(TEXT("intent"), TEXT("ACCEPTANCE_REQUEST"));
	WriteSessionEvent(TEXT("DECISION_REQUEST"), Fields);
	RefreshProjection();
}

void ANexaStoolPlayerController::OnRequestRejection()
{
	if (!bVerified)
	{
		return;
	}
	TMap<FString, FString> Fields;
	Fields.Add(TEXT("proposal_id"), TEXT("PS001-PROPOSAL-1"));
	Fields.Add(TEXT("intent"), TEXT("REJECTION_REQUEST"));
	WriteSessionEvent(TEXT("DECISION_REQUEST"), Fields);
	RefreshProjection();
}

void ANexaStoolPlayerController::OnScrollUp()
{
	HudScrollLines = FMath::Max(0, HudScrollLines - 3);
}

void ANexaStoolPlayerController::OnScrollDown()
{
	HudScrollLines = FMath::Min(HudModel.Lines.Num(), HudScrollLines + 3);
}

void ANexaStoolPlayerController::RebuildGeometry()
{
	if (!Stage)
	{
		return;
	}
	UNexaCustodyGateway* Gateway =
		GetGameInstance()->GetSubsystem<UNexaCustodyGateway>();
	const NexaDomain::FEvidencePackage& Package = Gateway->GetPackage();
	const NexaDomain::FArticleRecord& Article =
		bProposalView ? Package.Proposals[0].Article : Package.Baseline;
	const TArray<NexaProjection::FComponentDescriptor> Descriptors =
		NexaProjection::BuildComponentDescriptors(Article);
	Stage->BuildFromDescriptors(Descriptors);
	LogEvent(TEXT("scene"),
	         FString::Printf(
		         TEXT("geometry built for %s (article v%s): %d verified "
		              "components, build #%d"),
		         bProposalView ? TEXT("PROPOSAL") : TEXT("BASELINE"),
		         *Article.ArticleVersion, Descriptors.Num(),
		         Stage->GetBuildCount()));
}

void ANexaStoolPlayerController::RefreshProjection()
{
	if (bInRecompute || !bVerified)
	{
		return;
	}
	bInRecompute = true;
	UNexaCustodyGateway* Gateway =
		GetGameInstance()->GetSubsystem<UNexaCustodyGateway>();
	const NexaDomain::FEvidencePackage& Package = Gateway->GetPackage();
	const NexaDomain::FArticleRecord& Article =
		bProposalView ? Package.Proposals[0].Article : Package.Baseline;
	const NexaDomain::FScenarioRecord* Scenario = &Article.Scenarios[0];
	for (const NexaDomain::FScenarioRecord& Candidate : Article.Scenarios)
	{
		if (Candidate.Id == TEXT("S2-EDGE-LEAN-STRONG-PUSH"))
		{
			Scenario = &Candidate;
		}
	}
	Overlay = NexaProjection::BuildOverlayModel(Article, *Scenario,
	                                            TimelineT);
	HudModel = NexaInteraction::BuildHudModel(Package, bProposalView,
	                                          TimelineT);
	if (!SelectedSubject.IsEmpty())
	{
		HudModel.Lines.Add(TEXT("--- SELECTED SUBJECT ---"));
		HudModel.Lines.Append(NexaInteraction::BuildSubjectPanel(
			Package, bProposalView, SelectedSubject));
	}
	if (bExplanationOpen)
	{
		HudModel.Lines.Add(TEXT("--- EXPLANATION / EVIDENCE ---"));
		HudModel.Lines.Append(NexaInteraction::BuildExplanationPanel(
			Package, bProposalView, TEXT("S2-EDGE-LEAN-STRONG-PUSH")));
	}
	++HudRevision;   // the drawing layer re-wraps only when this changes

	// DISAGREEMENT is the loudest failure the experience can show: a
	// projected number that does not match its frozen anchor. Record it
	// once per onset so the run log names the moment it appeared.
	bool bDisagreementNow = false;
	for (const FString& Line : HudModel.Lines)
	{
		if (Line.Contains(TEXT("DISAGREEMENT")))
		{
			bDisagreementNow = true;
			if (!bDisagreementActive)
			{
				LogEvent(TEXT("DISAGREEMENT"), Line);
			}
		}
	}
	bDisagreementActive = bDisagreementNow;
	bInRecompute = false;
}

void ANexaStoolPlayerController::UpdateCamera()
{
	const FVector Target(0.0, 0.0, CameraTargetZUu);
	const FRotator Rotation(CameraPitchDeg, CameraYawDeg, 0.0);
	FVector Location = Target - Rotation.Vector() * CameraDistanceUu;
	// lateral framing shift: standing off to one side puts the article in
	// the clear region beside the HUD panel, so evidence text and geometry
	// never occlude each other (eighth review)
	const FVector Right =
		FRotationMatrix(Rotation).GetScaledAxis(EAxis::Y);
	Location -= Right * (LateralFramingFraction * CameraDistanceUu);
	SetControlRotation(Rotation);
	if (GetPawnOrSpectator())
	{
		GetPawnOrSpectator()->SetActorLocation(Location);
	}
}

void ANexaStoolPlayerController::WriteSessionEvent(
	const FString& Action, const TMap<FString, FString>& Fields)
{
	FString Line = FString::Printf(
		TEXT("{\"utc\": \"%s\", \"action\": \"%s\""),
		*FDateTime::UtcNow().ToIso8601(), *Action);
	for (const TPair<FString, FString>& Field : Fields)
	{
		Line += FString::Printf(TEXT(", \"%s\": \"%s\""), *Field.Key,
		                        *Field.Value);
	}
	Line += TEXT("}") LINE_TERMINATOR;
	FFileHelper::SaveStringToFile(
		Line, *SessionLogPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);

	// mirror every material act into the debug run log, so a failed
	// session can be reconstructed from one file
	FString Detail = Action;
	for (const TPair<FString, FString>& Field : Fields)
	{
		Detail += FString::Printf(TEXT(" %s=%s"), *Field.Key,
		                          *Field.Value);
	}
	LogEvent(TEXT("interaction"), Detail);
}

void ANexaStoolPlayerController::RequestFrame(const FString& FileName)
{
	FScreenshotRequest::RequestScreenshot(
		FPaths::Combine(FPaths::ProjectSavedDir(), FileName), true, false);
}

void ANexaStoolPlayerController::WriteRegionReceipt()
{
	int32 SizeX = 0, SizeY = 0;
	GetViewportSize(SizeX, SizeY);
	FString Regions;
	auto AddPoint = [&](const FString& Name, const FVector& World)
	{
		FVector2D Screen;
		const bool bOk = ProjectWorldLocationToScreen(World, Screen);
		Regions += FString::Printf(
			TEXT("%s  \"%s\": {\"projected\": %s, \"x\": %.1f, "
			     "\"y\": %.1f}"),
			Regions.IsEmpty() ? TEXT("") : TEXT(",\n"), *Name,
			bOk ? TEXT("true") : TEXT("false"), Screen.X, Screen.Y);
	};
	// exact projected geometry boxes: the clipping test must not depend on
	// shadow pixels, which a frame difference legitimately includes
	FString Boxes;
	FVector2D ArticleMin(TNumericLimits<double>::Max(),
	                     TNumericLimits<double>::Max());
	FVector2D ArticleMax(-TNumericLimits<double>::Max(),
	                     -TNumericLimits<double>::Max());
	for (const TCHAR* Name : { TEXT("base"), TEXT("column"), TEXT("seat") })
	{
		FVector World;
		if (!Stage || !Stage->GetComponentWorldLocation(Name, World))
		{
			continue;
		}
		AddPoint(Name, World);
		FVector Origin, Extent;
		if (!Stage->GetComponentBounds(Name, Origin, Extent))
		{
			continue;
		}
		FVector2D BoxMin(TNumericLimits<double>::Max(),
		                 TNumericLimits<double>::Max());
		FVector2D BoxMax(-TNumericLimits<double>::Max(),
		                 -TNumericLimits<double>::Max());
		for (int32 Corner = 0; Corner < 8; ++Corner)
		{
			const FVector Point = Origin + FVector(
				(Corner & 1) ? Extent.X : -Extent.X,
				(Corner & 2) ? Extent.Y : -Extent.Y,
				(Corner & 4) ? Extent.Z : -Extent.Z);
			FVector2D Screen;
			if (ProjectWorldLocationToScreen(Point, Screen))
			{
				BoxMin.X = FMath::Min(BoxMin.X, Screen.X);
				BoxMin.Y = FMath::Min(BoxMin.Y, Screen.Y);
				BoxMax.X = FMath::Max(BoxMax.X, Screen.X);
				BoxMax.Y = FMath::Max(BoxMax.Y, Screen.Y);
			}
		}
		ArticleMin.X = FMath::Min(ArticleMin.X, BoxMin.X);
		ArticleMin.Y = FMath::Min(ArticleMin.Y, BoxMin.Y);
		ArticleMax.X = FMath::Max(ArticleMax.X, BoxMax.X);
		ArticleMax.Y = FMath::Max(ArticleMax.Y, BoxMax.Y);
		Boxes += FString::Printf(
			TEXT("%s  \"%s\": [%.1f, %.1f, %.1f, %.1f]"),
			Boxes.IsEmpty() ? TEXT("") : TEXT(",\n"), Name,
			BoxMin.X, BoxMin.Y, BoxMax.X, BoxMax.Y);
	}
	Boxes += FString::Printf(
		TEXT(",\n  \"article\": [%.1f, %.1f, %.1f, %.1f]"),
		ArticleMin.X, ArticleMin.Y, ArticleMax.X, ArticleMax.Y);
	AddPoint(TEXT("arrow_start"), FVector(Overlay.ForceStartM) * 100.0
	         + FVector(0, 0, 2.0));
	AddPoint(TEXT("arrow_end"), FVector(Overlay.ForceEndM) * 100.0
	         + FVector(0, 0, 2.0));
	AddPoint(TEXT("article_com"), FVector(Overlay.ArticleComM) * 100.0);
	AddPoint(TEXT("combined_com"), FVector(Overlay.CombinedComM) * 100.0);

	const FString Receipt = FString::Printf(
		TEXT("{\n \"schema_version\": \"ps8-render-regions-v1.0\",\n")
		TEXT(" \"viewport\": [%d, %d],\n")
		TEXT(" \"timeline_t\": %.3f,\n")
		TEXT(" \"applied_force_n\": %.3f,\n")
		TEXT(" \"arrow_length_m\": %.6f,\n")
		TEXT(" \"draw_force_arrow\": %s,\n")
		TEXT(" \"projected_boxes\": {\n%s\n },\n")
		TEXT(" \"points\": {\n%s\n }\n}\n"),
		SizeX, SizeY, TimelineT, Overlay.AppliedForceN,
		Overlay.ArrowLengthM,
		Overlay.bDrawForceArrow ? TEXT("true") : TEXT("false"),
		*Boxes, *Regions);
	FFileHelper::SaveStringToFile(
		Receipt,
		*FPaths::Combine(FPaths::ProjectSavedDir(),
		                 TEXT("PS8-RENDER-REGIONS.json")),
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void ANexaStoolPlayerController::TickRenderCapture(float DeltaTime)
{
	// a deterministic frame sequence; each step settles before the next.
	// Differencing these frames segments the stool from the floor with no
	// color heuristics (eighth review).
	PerfElapsed += DeltaTime;
	if (PerfElapsed < CaptureWarmupSeconds)
	{
		return;
	}
	if (++StepFrames < StepSettleFrames)
	{
		return;
	}
	StepFrames = 0;
	switch (CaptureStep)
	{
	case 0: // zero load: the arrow must be absent
		TimelineT = 0.0;
		RefreshProjection();
		break;
	case 1:
		RequestFrame(TEXT("PS8-RENDER-T0.png"));
		break;
	case 2: // full load, everything visible
		TimelineT = 1.0;
		RefreshProjection();
		break;
	case 3:
		RequestFrame(TEXT("PS8-RENDER-ALL.png"));
		break;
	case 4:
		Stage->SetComponentHidden(TEXT("base"), true);
		break;
	case 5:
		RequestFrame(TEXT("PS8-RENDER-NO-BASE.png"));
		break;
	case 6:
		Stage->SetComponentHidden(TEXT("base"), false);
		Stage->SetComponentHidden(TEXT("column"), true);
		break;
	case 7:
		RequestFrame(TEXT("PS8-RENDER-NO-COLUMN.png"));
		break;
	case 8:
		Stage->SetComponentHidden(TEXT("column"), false);
		Stage->SetComponentHidden(TEXT("seat"), true);
		break;
	case 9:
		RequestFrame(TEXT("PS8-RENDER-NO-SEAT.png"));
		break;
	case 10:
		Stage->SetComponentHidden(TEXT("seat"), false);
		Stage->SetStoolComponentsHidden(true);
		break;
	case 11:
		RequestFrame(TEXT("PS8-RENDER-NO-STOOL.png"));
		break;
	case 12:
		Stage->SetStoolComponentsHidden(false);
		WriteRegionReceipt();
		break;
	default:
		FPlatformMisc::RequestExit(false);
		return;
	}
	++CaptureStep;
}

void ANexaStoolPlayerController::TickPerfCapture(float DeltaTime)
{
	// frame-time sampling ONLY — no screenshots, nothing else competing.
	// The frozen contract states a MINIMUM interactive frame rate, so the
	// verdict is taken from the worst sampled frame (eighth review).
	PerfElapsed += DeltaTime;
	if (PerfElapsed <= 5.0)
	{
		return;
	}
	++PerfFrames;
	PerfDeltas.Add(double(DeltaTime));
	PerfWorstDelta = FMath::Max(PerfWorstDelta, double(DeltaTime));
	if (PerfElapsed < 20.0 || bPerfDone)
	{
		return;
	}
	bPerfDone = true;
	const double Sampled = PerfElapsed - 5.0;
	const double AvgFps = PerfFrames / Sampled;
	const double WorstFps =
		PerfWorstDelta > 0.0 ? 1.0 / PerfWorstDelta : 0.0;
	TArray<double> Sorted = PerfDeltas;
	Sorted.Sort();
	const int32 Index99 =
		FMath::Clamp(int32(Sorted.Num() * 0.99), 0, Sorted.Num() - 1);
	const double P99Fps =
		Sorted.Num() > 0 && Sorted[Index99] > 0.0
		? 1.0 / Sorted[Index99] : 0.0;
	// informational only: how much of the window missed the budget. The
	// VERDICT stays strictly on the minimum, as the frozen contract words
	// it — a percentile rule would have to be preregistered in a new
	// contract, never reinterpreted after measuring.
	int32 FramesBelowBudget = 0;
	for (const double Delta : PerfDeltas)
	{
		if (Delta > 1.0 / 30.0)
		{
			++FramesBelowBudget;
		}
	}
	const FString Receipt = FString::Printf(
		TEXT("{\n \"schema_version\": \"ps8-perf-receipt-v1.1\",\n")
		TEXT(" \"mode\": \"perf-only (no screenshots, no other capture "
		     "activity)\",\n")
		TEXT(" \"custody_state\": \"%s\",\n")
		TEXT(" \"sampled_seconds\": %.2f,\n \"frames\": %d,\n")
		TEXT(" \"avg_fps\": %.2f,\n \"p99_frame_fps\": %.2f,\n")
		TEXT(" \"min_frame_fps\": %.2f,\n")
		TEXT(" \"frames_below_30fps\": %d,\n")
		TEXT(" \"budget_min_fps\": 30.0,\n")
		TEXT(" \"verdict_rule\": \"the frozen contract states a MINIMUM "
		     "interactive frame rate: budget_met requires min_frame_fps "
		     ">= 30\",\n")
		TEXT(" \"budget_met\": %s\n}\n"),
		bVerified ? TEXT("VERIFIED") : TEXT("REFUSED"),
		Sampled, PerfFrames, AvgFps, P99Fps, WorstFps, FramesBelowBudget,
		WorstFps >= 30.0 ? TEXT("true") : TEXT("false"));
	FFileHelper::SaveStringToFile(
		Receipt,
		*FPaths::Combine(FPaths::ProjectSavedDir(),
		                 TEXT("PS8-PERF-RECEIPT.json")),
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FPlatformMisc::RequestExit(false);
}

void ANexaStoolPlayerController::TickQualifySession(float DeltaTime)
{
	// drives the REAL handlers through every required interaction class;
	// the session log records session_kind MACHINE_QUALIFICATION
	PerfElapsed += DeltaTime;
	if (PerfElapsed < CaptureWarmupSeconds)
	{
		return;
	}
	if (++StepFrames < StepSettleFrames)
	{
		return;
	}
	StepFrames = 0;
	FVector World;
	switch (CaptureStep)
	{
	case 0:
		if (Stage && Stage->GetComponentWorldLocation(TEXT("seat"), World))
		{
			SelectByWorldTrace(World);
		}
		break;
	case 1:
		OnPlayPause();            // PLAY
		break;
	case 2:
		break;                    // let the timeline advance
	case 3:
		OnPlayPause();            // PAUSE
		break;
	case 4:
		TimelineT = 1.0;          // reach full load through the tick path
		bPlaying = true;
		break;
	case 5:
		break;                    // FULL_LOAD_REACHED fires in the tick
	case 6:
		OnReplay();               // REPLAY_RESET
		break;
	case 7:
		OnSwitchArticle();        // SWITCH_VIEW -> proposal
		break;
	case 8:
		if (Stage && Stage->GetComponentWorldLocation(TEXT("base"), World))
		{
			SelectByWorldTrace(World);
		}
		break;
	case 9:
		OnToggleExplanation();    // EXPLANATION_OPENED
		break;
	case 10:
		OnRequestAcceptance();    // DECISION_REQUEST
		break;
	case 11:
		OnSwitchArticle();        // back to BASELINE
		break;
	default:
		FPlatformMisc::RequestExit(false);
		return;
	}
	++CaptureStep;
}

void ANexaStoolPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	TickCamera(DeltaTime);   // eased orbit, every frame
	if (bVerified && bPlaying)
	{
		TimelineT = FMath::Clamp(TimelineT + 0.25 * double(DeltaTime),
		                         0.0, 1.0);
		if (TimelineT >= 1.0)
		{
			bPlaying = false;
			TMap<FString, FString> Fields;
			Fields.Add(TEXT("t"), TEXT("1.0"));
			WriteSessionEvent(TEXT("FULL_LOAD_REACHED"), Fields);
		}
		RefreshProjection();
	}
	if (bVerified && Stage)
	{
		Stage->DrawOverlays(Overlay);
	}

	switch (CaptureMode)
	{
	case ENexaCaptureMode::RenderCapture:
		TickRenderCapture(DeltaTime);
		break;
	case ENexaCaptureMode::PerfCapture:
		TickPerfCapture(DeltaTime);
		break;
	case ENexaCaptureMode::QualifySession:
		TickQualifySession(DeltaTime);
		break;
	default:
		break;
	}
}
