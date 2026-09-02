// L5 Load cases - DERIVED from the occupant, never authored.
//
// The whole point of this layer: a load case is not a number somebody typed.
// It is what happens to the stool when a specific person does a specific
// thing. Person + activity + verified geometry -> force, and where it acts.
//
// The honesty boundary, enforced in code:
//
//   vertical force  = measured body mass x gravity x supported fraction
//                     -> DERIVED
//   where it acts   = the solved posture's weight centre
//                     -> DERIVED
//   horizontal push = muscle force. NOT a body dimension, not derivable
//                     from anthropometry
//                     -> UNDERDETERMINED unless a verified scenario in the
//                        frozen article declares it
//   drop impact     = needs a measured drop height and seat stiffness
//                     -> UNDERDETERMINED, always
//
// An Underdetermined case yields NO margin. It appears as a named open
// question. Absent is not zero, and this layer never converts one into the
// other.
//
// Pattern: FACTORY. One builder per posture, selected from a registry, so
// adding an activity cannot change an existing case's numbers.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"
#include "Occupant/OccupantPosture.h"

namespace NexaLoadCases
{
	enum class EStanding : uint8
	{
		Derived,          // every quantity traced to a measurement
		Underdetermined,  // something required is not knowable here
	};

	struct FDerivedLoadCase
	{
		FString Id;                 // e.g. "PERCH_FRONT_EDGE/female-p95"
		FString HumanDescription;   // what the person is doing, in words
		FString PersonLabel;
		NexaOccupant::EPosture Posture = NexaOccupant::EPosture::Upright;

		EStanding Standing = EStanding::Underdetermined;
		FString UnderdeterminedReason;

		double VerticalForceN = 0.0;
		double HorizontalForceN = 0.0;
		FVector ApplicationPointM = FVector::ZeroVector;
		double LeverArmM = 0.0;      // horizontal distance from the axis

		// every sentence needed to justify the numbers above
		TArray<FString> Provenance;
	};

	// Builds one case. Never invents: a quantity it cannot trace makes the
	// case Underdetermined with a named reason.
	FDerivedLoadCase BuildLoadCase(
		NexaOccupant::EPosture Posture,
		const NexaOccupant::FPopulationMember& Person,
		const NexaOccupant::FBodyDimensions& Body,
		const NexaOccupant::FSeatGeometry& Seat,
		const NexaOccupant::FWorkContext& Context,
		const NexaDomain::FArticleRecord& Article);

	// The full set: every posture x every person in the standard population.
	TArray<FDerivedLoadCase> BuildAllLoadCases(
		const NexaOccupant::FAnthropometryDataset& Dataset,
		const NexaOccupant::FSeatGeometry& Seat,
		const NexaOccupant::FWorkContext& Context,
		const NexaDomain::FArticleRecord& Article,
		TArray<FString>& OutRefusals);

	// ---- governing case ------------------------------------------------
	// For each verified component: which activity decides it, and by how
	// much over the runner-up. "Governed by edge-sit, and standing is right
	// behind it" is a different engineering situation from "governed by
	// edge-sit by a mile", so both are reported.
	struct FGoverningResult
	{
		FString ComponentName;
		FString DemandMeaning;      // what the demand number means, in words
		bool bResolved = false;

		FString GoverningCaseId;
		FString GoverningHumanText;
		double GoverningDemand = 0.0;

		FString RunnerUpCaseId;
		double RunnerUpDemand = 0.0;
		double MarginOverRunnerUpPct = 0.0;

		int32 CasesConsidered = 0;
		int32 CasesSkippedUnderdetermined = 0;
	};

	// Demand model, stated plainly because it decides the answer:
	//   seat     : bending demand at the seat, force x distance from the axis
	//   column   : bending demand at the column top
	//   base     : overturning demand about the support edge
	// Each is a COMPARATIVE demand for ranking activities against each
	// other. It is NOT a stress, and nothing here claims a part is adequate.
	TArray<FGoverningResult> ResolveGoverningCases(
		const TArray<FDerivedLoadCase>& Cases,
		const NexaDomain::FArticleRecord& Article);
}
