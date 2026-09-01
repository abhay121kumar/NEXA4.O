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

private:
	// word-wrapping needs font measurement, which is game-thread work; it
	// is cached and recomputed only when the model or the viewport changes
	TArray<FString> WrappedCache;
	int32 CachedRevision = -1;
	int32 CachedWidth = -1;
	bool bCachedBanner = false;
};
