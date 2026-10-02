// Keys and picking. The mouse is handled in Slate by SNexaWorldSurface, because mouse axis bindings here only
// fire while the game viewport holds the capture, and with a cursor over a Slate interface it never does:
// measured through the real event path, a 240-pixel drag turned the camera by 0.0 degrees.
// Keys 1/2/3/4 = Home/Top/Side/Fit, space = play/pause, Escape leaves the box you are typing in, or closes
// the application when you are not typing.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NexaStudioPanel.h"
#include "NexaPlayerController.generated.h"

class ANexaCameraPawn;
class UNexaProjectionSubsystem;

UCLASS()
class ANexaPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaSeconds) override;
	void ShowPanel();
	/** The panel, for the conversation harness, which sends its sentences through the command bar as a person does. */
	TSharedPtr<SNexaStudioPanel> GetPanel() const { return Panel; }

private:
	void PickAt(FVector2D ScreenPosition);
	void OnPreset1(); void OnPreset2(); void OnPreset3(); void OnPreset4(); void OnTogglePlay();
	void OnEscape();

	ANexaCameraPawn* CameraPawn() const;
	UNexaProjectionSubsystem* Projection() const;

	TSharedPtr<SNexaStudioPanel> Panel;
	double LastPanelRefresh = 0.0;
	bool bReportedGeometry = false;
};
