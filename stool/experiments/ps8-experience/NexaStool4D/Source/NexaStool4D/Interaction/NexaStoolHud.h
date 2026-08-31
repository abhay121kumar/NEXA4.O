// L3 Interaction — the drawing layer. Renders the HUD model's lines
// VERBATIM (verdict words come only through the canonical map inside the
// model; this class can style, never rephrase). The red custody banner
// covers the screen top on refusal.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "NexaStoolHud.generated.h"

UCLASS()
class ANexaStoolHud : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
