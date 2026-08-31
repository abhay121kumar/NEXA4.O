#include "Interaction/NexaStoolGameMode.h"

#include "GameFramework/SpectatorPawn.h"
#include "Interaction/NexaStoolHud.h"
#include "Interaction/NexaStoolPlayerController.h"

ANexaStoolGameMode::ANexaStoolGameMode()
{
	PlayerControllerClass = ANexaStoolPlayerController::StaticClass();
	HUDClass = ANexaStoolHud::StaticClass();
	DefaultPawnClass = ASpectatorPawn::StaticClass();
}
