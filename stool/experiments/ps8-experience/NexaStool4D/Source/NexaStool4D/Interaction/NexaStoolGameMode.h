// L3 Interaction — wiring: spectator pawn, the custody-gated controller,
// and the verbatim-drawing HUD. No gameplay, no physics simulation — the
// world is a projection stage.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "NexaStoolGameMode.generated.h"

UCLASS()
class ANexaStoolGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANexaStoolGameMode();
};
