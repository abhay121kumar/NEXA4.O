// L7 Motion - the whole adjustment envelope, not one height.
//
// A height-adjustable stool is not one shape. It is an envelope of shapes,
// and the combination that governs is usually an extreme of several things
// at once: tallest seat AND heaviest person AND perched on the edge. A
// senior engineer hunts that combination by hand. This layer finds it.
//
// It also answers the question CAD answers worst: "what breaks if I raise
// the seat?" - by reporting, for each fit measure, the SUB-RANGE of heights
// where it passes. The answer becomes "works between 520 and 610 mm", not a
// single yes or no at one height.
//
// The gas-lift range is DECLARED context. The verified article describes one
// height. Sweeping requires knowing the travel, and that has to be declared.
//
// Object pool: a full sweep is heights x postures x people, and each step
// re-solves postures. The result arrays are reserved once and reused, so
// scrubbing does not churn the heap every frame.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"
#include "LoadCases/LoadCaseFactory.h"
#include "Occupant/OccupantPosture.h"
#include "Stability/StabilityField.h"

namespace NexaMotion
{
	// DECLARED: the travel of the gas lift.
	struct FTravelRange
	{
		bool bDeclared = false;
		double MinSeatZM = 0.0;
		double MaxSeatZM = 0.0;
		int32 Steps = 0;            // how many heights to evaluate
		FString Provenance;

		double SeatZAtStep(int32 Step) const;
	};

	// one height, one person, one activity
	struct FSweepPoint
	{
		double SeatZM = 0.0;
		FString PersonLabel;
		NexaOccupant::EPosture Posture = NexaOccupant::EPosture::Upright;

		bool bFeetReach = false;
		double FeetReachGapMm = 0.0;
		bool bElbowKnown = false;
		double ElbowToBenchMm = 0.0;
		bool bPressureKnown = false;
		double MeanPressureKPa = 0.0;
		bool bStabilityKnown = false;
		double MinMarginNm = 0.0;
	};

	// the sub-range of seat heights over which one named check passes
	struct FPassBand
	{
		FString CheckName;
		bool bAnyPass = false;
		double LowestPassingSeatZM = 0.0;
		double HighestPassingSeatZM = 0.0;
		FString HumanLine;
	};

	// a pinch or collision found somewhere in the travel
	struct FTravelConflict
	{
		FString PairName;
		double FirstSeatZM = 0.0;
		double LastSeatZM = 0.0;
		FString HumanLine;
	};

	struct FSweepResult
	{
		bool bComputed = false;
		FString RefusalReason;

		TArray<FSweepPoint> Points;
		TArray<FPassBand> PassBands;
		TArray<FTravelConflict> Conflicts;

		// the combination a senior engineer would go looking for
		bool bGoverningFound = false;
		double GoverningSeatZM = 0.0;
		FString GoverningPersonLabel;
		NexaOccupant::EPosture GoverningPosture =
			NexaOccupant::EPosture::Upright;
		double GoverningMinMarginNm = 0.0;
		FString GoverningHumanLine;

		TArray<FString> HumanLines;
		TArray<FString> OpenQuestions;
	};

	// Sweeps the declared travel. Refuses, with a reason, when the travel or
	// the occupant data is missing - and never substitutes one height for
	// the whole envelope.
	FSweepResult SweepTravel(
		const NexaDomain::FArticleRecord& Article,
		const NexaOccupant::FAnthropometryDataset& Dataset,
		const NexaOccupant::FWorkContext& Context,
		const FTravelRange& Travel,
		const NexaStability::FCasterLayout& Layout);
}
