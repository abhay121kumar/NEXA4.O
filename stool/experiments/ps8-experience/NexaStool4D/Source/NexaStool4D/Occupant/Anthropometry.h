// L4 Occupant - body dimensions, loaded from a sourced dataset or REFUSED.
//
// Plain C++, no UObject, so the automation tests can drive it headlessly.
//
// The rule this file exists to enforce: THERE IS NO AUTHORED BODY DIMENSION
// ANYWHERE IN THIS APPLICATION. Every millimetre of the occupant comes from
// a dataset file that carries its own citation and source hashes. With no
// dataset the occupant is ABSENT - which is a different claim from zero, and
// the code keeps the two apart.
//
// The dataset shipped with PS8 is the ANSUR II 2012 public release, with
// percentiles recomputed from the raw subject rows by build_anthropometry.py
// and cross-checked between two independently hosted copies.

#pragma once

#include "CoreMinimal.h"

namespace NexaOccupant
{
	// one measured dimension of the population
	struct FMeasure
	{
		FString Unit;          // "m" or "kg" - enforced on load
		FString Purpose;       // why the stool needs this measure
		FString SourceColumn;  // the column it came from, for traceability
		int32 SampleSize = 0;
		double P5 = 0.0;
		double P50 = 0.0;
		double P95 = 0.0;

		double ForPercentile(int32 Percentile) const;
	};

	struct FDatasetCopy
	{
		FString Label;
		FString Host;
		FString MaleSha256;
		FString FemaleSha256;
	};

	struct FAnthropometryDataset
	{
		bool bLoaded = false;
		FString DatasetId;
		FString Citation;
		FString PopulationCaveat;   // shown on screen, never suppressed
		FString PercentileMethod;
		FString CrossCheckResult;
		FString FileSha256;         // hash of the dataset file itself
		TArray<FDatasetCopy> Copies;
		TMap<FString, FMeasure> Male;
		TMap<FString, FMeasure> Female;

		const TMap<FString, FMeasure>* ForSex(const FString& Sex) const;
	};

	// The measures the stool needs. Load fails if any is missing, so a
	// truncated dataset cannot silently produce a half-solved occupant.
	const TArray<FString>& RequiredMeasureKeys();

	// Fail-closed: false with a named reason on a missing file, bad JSON, a
	// wrong schema version, a missing measure, a wrong unit, or a
	// cross-check that did not agree.
	bool LoadAnthropometryFromFile(const FString& FilePath,
	                               FAnthropometryDataset& OutDataset,
	                               FString& OutError);

	// Where the dataset lives, derived from the project location so it is
	// always on the project's own drive.
	FString DefaultDatasetPath();

	// A resolved individual: the numbers one specific person is built from.
	struct FBodyDimensions
	{
		bool bResolved = false;
		FString Sex;
		int32 Percentile = 0;
		FString DatasetId;

		double StatureM = 0.0;
		double SittingHeightM = 0.0;
		double PoplitealHeightM = 0.0;        // knee underside to floor
		double ButtockPoplitealLengthM = 0.0; // seated thigh length
		double ElbowRestHeightM = 0.0;        // seat surface to elbow
		double ThighClearanceM = 0.0;         // seated thigh thickness
		double HipBreadthSittingM = 0.0;
		double ShoulderElbowLengthM = 0.0;
		double ForearmHandLengthM = 0.0;
		double BiacromialBreadthM = 0.0;
		double ButtockKneeLengthM = 0.0;      // buttock to front of knee
		double KneeHeightSittingM = 0.0;      // floor to top of knee
		double AcromialHeightM = 0.0;         // STANDING floor to shoulder
		double ThumbTipReachM = 0.0;          // measured functional reach
		double EyeHeightSittingM = 0.0;       // seat surface to eye
		double OverheadReachSittingM = 0.0;   // seated overhead reach
		double FootLengthM = 0.0;             // ankle to toe
		double AnkleHeightM = 0.0;            // floor to ankle joint
		double WeightKg = 0.0;

		// Derived, not assumed: the head-top-to-shoulder drop is a rigid
		// neck/shoulder relationship, so it is the same standing and
		// seated. Both operands are measured.
		double HeadToShoulderDropM() const
		{
			return StatureM - AcromialHeightM;
		}
	};

	// Refuses (false + reason) when the dataset is not loaded or the
	// percentile is not one the dataset carries. Never substitutes a guess.
	bool ResolveDimensions(const FAnthropometryDataset& Dataset,
	                       const FString& Sex, int32 Percentile,
	                       FBodyDimensions& OutDimensions,
	                       FString& OutError);

	// the six people the application evaluates: both sexes x 5/50/95
	struct FPopulationMember
	{
		FString Sex;
		int32 Percentile;
		FString HumanLabel;   // e.g. "smallest woman (5th percentile)"
	};

	const TArray<FPopulationMember>& StandardPopulation();
}
