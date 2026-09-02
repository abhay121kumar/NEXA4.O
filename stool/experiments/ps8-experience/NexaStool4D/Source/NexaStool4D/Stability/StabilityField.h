// L6 Stability - tip-over margin as a FIELD over direction, not a number.
//
// The corner case this layer exists for: a five-star base is weakest
// BETWEEN two legs, not along a leg. A junior checks along a leg, gets a
// comfortable margin, and ships something that tips. So the margin is
// computed for every direction and the minimum is reported with the
// direction it points.
//
// The honest starting point, which this layer refuses to paper over:
//
//   The verified article declares a support RADIUS. A radius is a disc, and
//   a disc has no weak direction. So with only the verified evidence, the
//   field is ISOTROPIC and the application says so - there is no
//   between-legs minimum to find, because no legs have been declared.
//
//   A DECLARED caster layout (leg count, leg reach, caster trail, swivel)
//   turns the disc into a polygon and the circle into a real rose with a
//   minimum between legs. Everything derived from it is labelled DECLARED
//   CONTEXT, never verified.
//
// This is the opposite of hiding a gap: the screen shows the user that the
// weak-direction question cannot be answered from what has been verified,
// and exactly what must be declared to answer it.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"

namespace NexaStability
{
	// DECLARED, not verified. bDeclared stays false until someone declares
	// a layout, and the field stays isotropic until then.
	struct FCasterLayout
	{
		bool bDeclared = false;
		int32 LegCount = 0;
		double LegReachM = 0.0;      // axis to the caster stem
		double CasterTrailM = 0.0;   // stem to the contact patch (swivels)
		double SwivelDeg = 0.0;      // 0 = all trailing outward
		FString Provenance;

		// The worst orientation is all casters swivelled INWARD, which
		// shrinks the contact polygon. Named, not left for the user to find.
		FCasterLayout WorstSwivel() const
		{
			FCasterLayout Worst = *this;
			Worst.SwivelDeg = 180.0;
			return Worst;
		}
	};

	struct FDirectionSample
	{
		double DirectionDeg = 0.0;
		double SupportDistanceM = 0.0;  // axis to the support edge here
		double RestoringNm = 0.0;
		double OverturningNm = 0.0;
		double MarginNm = 0.0;
		bool bBetweenLegs = false;      // this direction bisects two legs
	};

	struct FStabilityField
	{
		bool bComputed = false;
		FString RefusalReason;

		bool bIsotropic = true;         // true when only a radius is known
		FString GeometrySource;         // "verified radius" / "declared ..."

		TArray<FDirectionSample> Samples;   // 360, one per degree
		TArray<FVector2D> SupportPolygonM;  // empty when isotropic

		double MinMarginNm = 0.0;
		double MinDirectionDeg = 0.0;
		bool bMinIsBetweenLegs = false;

		double MaxMarginNm = 0.0;
		double MaxDirectionDeg = 0.0;

		// how much weaker the worst direction is than the best, in percent
		double AnisotropyPct = 0.0;

		// plain sentences for the screen
		TArray<FString> HumanLines;
		TArray<FString> OpenQuestions;
	};

	// The loaded system: total weight and where its centre of mass sits
	// horizontally, plus any horizontal push.
	struct FLoadedState
	{
		double TotalWeightN = 0.0;
		FVector2D ComOffsetM = FVector2D::ZeroVector;
		double HorizontalForceN = 0.0;
		FVector2D ForceDirection = FVector2D(1.0, 0.0);
		double ForceHeightM = 0.0;
	};

	// Distance from the axis to the support boundary in one direction.
	// Isotropic when the layout is undeclared.
	double SupportDistanceInDirection(double VerifiedRadiusM,
	                                  const FCasterLayout& Layout,
	                                  double DirectionDeg);

	// Caster contact points for a declared layout, in order around the axis.
	TArray<FVector2D> BuildSupportPolygon(const FCasterLayout& Layout);

	FStabilityField ComputeStabilityField(
		const NexaDomain::FArticleRecord& Article,
		const FLoadedState& Load, const FCasterLayout& Layout);
}
