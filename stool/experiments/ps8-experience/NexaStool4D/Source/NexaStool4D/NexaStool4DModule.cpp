// NEXA PS8 primary game module.
// Boundary: this application is projection and interaction only. The verdict
// source is the frozen PS5 kernel + independent verifier; every number shown
// must trace to a hash-verified frozen artifact or be recomputed and compared
// against one. A disagreement is displayed as DISAGREEMENT, never hidden.

#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, NexaStool4D, "NexaStool4D");
