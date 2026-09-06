// NEXA UI - character input for the conversation panel.
//
// The human has to be able to type a sentence. Unreal's action/axis bindings
// give key presses, not characters, so a hand-rolled keycode-to-letter table
// would get shift, layout and punctuation wrong.
//
// UGameViewportClient::InputChar already receives the character the operating
// system produced, with the keyboard layout and modifiers applied. So this
// subclass forwards those characters to the operating subsystem while the
// panel is open, and forwards everything else to the base class untouched.
//
// Selected in DefaultEngine.ini via GameViewportClientClassName. When the
// panel is closed this class is transparent: every existing camera control,
// capture mode and test path behaves exactly as before.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"

#include "NexaGameViewportClient.generated.h"

UCLASS()
class UNexaGameViewportClient : public UGameViewportClient
{
	GENERATED_BODY()

public:
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId,
	                       TCHAR Character) override;
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
};
