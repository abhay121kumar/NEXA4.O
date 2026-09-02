// L4 Occupant - one complete evaluation, as plain data.
//
// Deliberately NOT in the subsystem header: the HUD model layer is
// UObject-free so it stays headlessly testable, and it needs this type. A
// plain struct in its own header lets both the subsystem and the HUD depend
// on the DATA without the HUD depending on the engine.
//
// Everything for one moment is computed together, so no two lines on the
// screen can disagree about the same person.

#pragma once

#include "CoreMinimal.h"
#include "LoadCases/LoadCaseFactory.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"
#include "Stability/StabilityField.h"

struct FNexaOccupantSnapshot
{
	bool bOccupantAvailable = false;
	FString UnavailableReason;

	NexaOccupant::FPopulationMember Person;
	NexaOccupant::FBodyDimensions Body;
	NexaOccupant::FSeatedPosture Posture;
	NexaOccupant::FOccupantFit Fit;
	NexaOccupant::FSeatPressure Pressure;

	TArray<NexaLoadCases::FDerivedLoadCase> LoadCases;
	TArray<NexaLoadCases::FGoverningResult> Governing;
	NexaStability::FStabilityField Field;

	int32 DerivedCaseCount = 0;
	int32 RefusedCaseCount = 0;
};
