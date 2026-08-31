#include "Interaction/NexaStoolPlayerController.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Projection/NexaCustodyGateway.h"
#include "Projection/StoolStage.h"

ANexaStoolPlayerController::ANexaStoolPlayerController()
{
	bShowMouseCursor = false;
	PrimaryActorTick.bCanEverTick = true;
}

void ANexaStoolPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bPerfCapture = FParse::Param(FCommandLine::Get(),
	                             TEXT("NexaPerfCapture"));

	UNexaCustodyGateway* Gateway =
		GetGameInstance()->GetSubsystem<UNexaCustodyGateway>();
	if (!Gateway->BootstrapFromProjectTree())
	{
		// red banner, no scene — the refusal path
		bVerified = false;
		HudModel = NexaInteraction::BuildRefusalHud(
			Gateway->GetRefusalReason());
		return;
	}
	bVerified = true;
	Stage = GetWorld()->SpawnActor<ANexaStoolStage>(
		FVector::ZeroVector, FRotator::ZeroRotator);
	Recompute();
	UpdateCamera();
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
	InputComponent->BindAction(TEXT("SwitchArticle"), IE_Pressed, this,
	                           &ANexaStoolPlayerController::OnSwitchArticle);
}

void ANexaStoolPlayerController::OnOrbitYaw(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		CameraYawDeg += Value * 2.0;
		UpdateCamera();
	}
}

void ANexaStoolPlayerController::OnOrbitPitch(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		CameraPitchDeg = FMath::Clamp(CameraPitchDeg + Value * 2.0,
		                              -80.0, 5.0);
		UpdateCamera();
	}
}

void ANexaStoolPlayerController::OnZoom(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		CameraDistanceUu = FMath::Clamp(
			CameraDistanceUu - Value * 20.0, 80.0, 800.0);
		UpdateCamera();
	}
}

void ANexaStoolPlayerController::OnScrub(float Value)
{
	if (bVerified && Value != 0.0f)
	{
		const double DeltaSeconds =
			GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016;
		TimelineT = FMath::Clamp(
			TimelineT + double(Value) * 0.5 * DeltaSeconds, 0.0, 1.0);
		Recompute();
	}
}

void ANexaStoolPlayerController::OnSwitchArticle()
{
	if (bVerified)
	{
		bProposalView = !bProposalView;
		Recompute();
	}
}

void ANexaStoolPlayerController::Recompute()
{
	// one bounded synchronous evaluation per state generation; the guard
	// makes an accidental projection->input feedback loop impossible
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

	if (Stage)
	{
		Stage->BuildFromDescriptors(
			NexaProjection::BuildComponentDescriptors(Article));
	}
	// overlays follow the S2 scenario (the one the proposal exists for)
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
	bInRecompute = false;
}

void ANexaStoolPlayerController::UpdateCamera()
{
	const FVector Target(0.0, 0.0, 60.0);
	const FRotator Rotation(CameraPitchDeg, CameraYawDeg, 0.0);
	const FVector Location =
		Target - Rotation.Vector() * CameraDistanceUu;
	SetInitialLocationAndRotation(Location, Rotation);
	SetControlRotation(Rotation);
	if (GetPawnOrSpectator())
	{
		GetPawnOrSpectator()->SetActorLocation(Location);
	}
}

void ANexaStoolPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (bVerified && Stage)
	{
		Stage->DrawOverlays(Overlay); // projection update only
	}

	if (bPerfCapture && !bPerfDone)
	{
		PerfElapsed += DeltaTime;
		if (PerfElapsed > 5.0) // past warm-up
		{
			++PerfFrames;
			PerfWorstDelta = FMath::Max(PerfWorstDelta, double(DeltaTime));
		}
		if (PerfElapsed >= 20.0)
		{
			bPerfDone = true;
			const double Sampled = PerfElapsed - 5.0;
			const double AvgFps = PerfFrames / Sampled;
			const double WorstFps =
				PerfWorstDelta > 0.0 ? 1.0 / PerfWorstDelta : 0.0;
			const FString Receipt = FString::Printf(
				TEXT("{\n \"schema_version\": \"ps8-perf-receipt-v1.0\",\n")
				TEXT(" \"custody_state\": \"%s\",\n")
				TEXT(" \"sampled_seconds\": %.2f,\n \"frames\": %d,\n")
				TEXT(" \"avg_fps\": %.2f,\n \"worst_frame_fps\": %.2f,\n")
				TEXT(" \"budget_min_fps\": 30.0,\n")
				TEXT(" \"budget_met\": %s\n}\n"),
				bVerified ? TEXT("VERIFIED") : TEXT("REFUSED"),
				Sampled, PerfFrames, AvgFps, WorstFps,
				AvgFps >= 30.0 ? TEXT("true") : TEXT("false"));
			FFileHelper::SaveStringToFile(
				Receipt,
				*FPaths::Combine(FPaths::ProjectSavedDir(),
				                 TEXT("PS8-PERF-RECEIPT.json")),
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			FPlatformMisc::RequestExit(false);
		}
	}
}
