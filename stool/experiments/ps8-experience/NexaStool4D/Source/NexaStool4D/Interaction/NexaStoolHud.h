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

	// CP2: the NEXA conversation panel, drawn on the RIGHT so it never
	// overlaps the evidence panel on the left. Wrapping is cached on its own
	// revision counter for the same reason the evidence panel's is - font
	// measurement is game-thread work and cost 20 ms/frame when uncached.
	TArray<struct FNexaHudLine> NexaWrappedCache;
	int32 CachedNexaRevision = -1;
	int32 CachedNexaWidth = -1;

	void DrawNexaPanel(class UCanvas* InCanvas, class UFont* Font);
	// CHECKPOINT R2: the pen's stroke, its label and the pen's own state
	void DrawPenStroke(class UCanvas* InCanvas, class UFont* Font,
	                   const class ANexaStoolPlayerController& Controller);
};

// one wrapped line plus the role it came from, so colour survives wrapping
struct FNexaHudLine
{
	FString Text;
	uint8 Role = 0;
};
