#include "NexaPlayerController.h"
#include "NexaLog.h"

#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWindow.h"
#include "Engine/World.h"
#include "NexaCameraPawn.h"
#include "NexaProjectionSubsystem.h"
#include "NexaRenderModel.h"
#include "NexaStudioPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWeakWidget.h"

void ANexaPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bShowMouseCursor = true;
	FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	PrimaryActorTick.bCanEverTick = true;
	SetActorTickEnabled(true);
	ShowPanel();
}

void ANexaPlayerController::ShowPanel()
{
	if (!GEngine || !GEngine->GameViewport || Panel.IsValid()) return;
	Panel = SNew(SNexaStudioPanel).Subsystem(Projection()).Camera(CameraPawn())
		.OnPick(FNexaPickAt::CreateUObject(this, &ANexaPlayerController::PickAt));
	GEngine->GameViewport->AddViewportWidgetContent(SNew(SWeakWidget).PossiblyNullContent(Panel.ToSharedRef()), 10);

}

void ANexaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ANexaPlayerController::OnPreset1);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ANexaPlayerController::OnPreset2);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ANexaPlayerController::OnPreset3);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ANexaPlayerController::OnPreset4);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ANexaPlayerController::OnTogglePlay);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANexaPlayerController::OnEscape);
}

// Escape is the way out. While a sentence is being typed it only leaves the box, so a half-typed thought does not
// close the application; pressed again, with nothing focused, it closes it. There is a Close button as well: this
// application once opened full screen with no visible way to leave it.
void ANexaPlayerController::OnEscape()
{
	if (Panel.IsValid() && Panel->IsTyping())
	{
		FSlateApplication::Get().ClearKeyboardFocus(EFocusCause::SetDirectly);
		return;
	}
	FPlatformMisc::RequestExit(false);
}

void ANexaPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = FPlatformTime::Seconds();
	if (Panel.IsValid() && Now - LastPanelRefresh > 1.0) { Panel->RefreshHierarchy(); Panel->RefreshDetails(); LastPanelRefresh = Now; }

	// Reported once, a few seconds in, when the viewport has a real size. The interface is laid out in the viewport's
	// units, so a viewport larger than the window is what pushes right- and bottom-aligned controls off the screen.
	if (!bReportedGeometry && Now > 4.0 && GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
	{
		const FIntPoint Size = GEngine->GameViewport->Viewport->GetSizeXY();
		if (Size.X > 0)
		{
			bReportedGeometry = true;
			FVector2D Client(0, 0);
			if (TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow()) Client = Window->GetClientSizeInScreen();
			NEXA_UE_LOG(Display, TEXT("NexaViewport: viewport %dx%d, window client %.0fx%.0f, DPI scale %.2f"),
				Size.X, Size.Y, Client.X, Client.Y, GEngine->GameViewport->GetDPIScale());
		}
	}
}

ANexaCameraPawn* ANexaPlayerController::CameraPawn() const { return Cast<ANexaCameraPawn>(GetPawn()); }
UNexaProjectionSubsystem* ANexaPlayerController::Projection() const { return GetWorld() ? GetWorld()->GetSubsystem<UNexaProjectionSubsystem>() : nullptr; }

// Selection is asked for by the world surface, which knows a click from a drag. The trace lives here because the
// player controller owns it; the widget owns only the gesture.
void ANexaPlayerController::PickAt(FVector2D ScreenPosition)
{
	FHitResult Hit;
	if (!GetHitResultAtScreenPosition(ScreenPosition, ECC_Visibility, false, Hit))
	{
		if (UNexaProjectionSubsystem* Clear = Projection()) { Clear->Select(0); if (Panel.IsValid()) Panel->RefreshDetails(); }
		return;
	}
	UNexaProjectionSubsystem* P = Projection();
	if (!P) return;
	const uint64 Id = P->EntityFor(Hit.GetActor());
	const double T0 = FPlatformTime::Seconds();
	P->Select(Id);                                  // an empty pick clears the selection, which closes the card
	if (Panel.IsValid()) { Panel->RefreshDetails(); if (Id) Panel->ShowPartTab(); }   // the part the person clicked: its tab
	// N10: the selection, measured from the click to the card standing (the programme's 100 ms)
	P->LastSelectMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	NEXA_UE_LOG(Display, TEXT("NexaSelect: %.1f ms from the click to the card (%s)"), P->LastSelectMs,
		Id && P->GetKernel() && P->GetKernel()->view().hasEntity(Id) ? UTF8_TO_TCHAR(P->GetKernel()->view().entity(Id).name.c_str()) : TEXT("nothing"));
}

void ANexaPlayerController::OnPreset1() { if (CameraPawn()) CameraPawn()->PresetHome(); }
void ANexaPlayerController::OnPreset2() { if (CameraPawn()) CameraPawn()->PresetTop(); }
void ANexaPlayerController::OnPreset3() { if (CameraPawn()) CameraPawn()->PresetSide(); }
void ANexaPlayerController::OnPreset4() { if (CameraPawn() && Projection() && Projection()->GetKernel()) CameraPawn()->FitTo(NexaRender::WorldBounds(Projection()->GetKernel()->view())); }
void ANexaPlayerController::OnTogglePlay() { if (UNexaProjectionSubsystem* P = Projection()) { if (P->IsPlaying()) P->Pause(); else P->Play(); } }
