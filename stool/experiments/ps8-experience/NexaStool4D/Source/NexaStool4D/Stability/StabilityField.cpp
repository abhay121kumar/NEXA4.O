#include "Stability/StabilityField.h"

namespace NexaStability
{

namespace
{
	constexpr double DegToRad = UE_DOUBLE_PI / 180.0;
	constexpr int32 SampleCount = 360;

	// Where does a ray from the axis leave a convex polygon? Returns the
	// distance, or -1 when the ray misses (which cannot happen for a convex
	// polygon containing the origin, and is reported rather than guessed).
	double RayExitDistance(const TArray<FVector2D>& Polygon,
	                       const FVector2D& Direction)
	{
		double Best = -1.0;
		const int32 Count = Polygon.Num();
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector2D A = Polygon[Index];
			const FVector2D B = Polygon[(Index + 1) % Count];
			const FVector2D Edge = B - A;
			// solve  s * Direction = A + t * Edge,  0 <= t <= 1,  s >= 0
			const double Denominator =
				Direction.X * Edge.Y - Direction.Y * Edge.X;
			if (FMath::IsNearlyZero(Denominator, 1e-12))
			{
				continue;   // parallel
			}
			const double T =
				(Direction.X * A.Y - Direction.Y * A.X) / -Denominator;
			if (T < -1e-9 || T > 1.0 + 1e-9)
			{
				continue;
			}
			const FVector2D Point = A + Edge * T;
			const double S = Point.X * Direction.X + Point.Y * Direction.Y;
			if (S > 1e-9 && (Best < 0.0 || S < Best))
			{
				Best = S;
			}
		}
		return Best;
	}
}

TArray<FVector2D> BuildSupportPolygon(const FCasterLayout& Layout)
{
	TArray<FVector2D> Polygon;
	if (!Layout.bDeclared || Layout.LegCount < 3
		|| !(Layout.LegReachM > 0.0))
	{
		return Polygon;   // undeclared or unusable: no polygon, stay a disc
	}
	const double StepDeg = 360.0 / double(Layout.LegCount);
	for (int32 Leg = 0; Leg < Layout.LegCount; ++Leg)
	{
		const double LegAngleRad = Leg * StepDeg * DegToRad;
		const FVector2D StemDirection(FMath::Cos(LegAngleRad),
		                              FMath::Sin(LegAngleRad));
		const FVector2D Stem = StemDirection * Layout.LegReachM;

		// The caster contact sits one trail length from the stem, in the
		// direction the caster happens to be swivelled. Swivel 0 trails
		// straight outward (largest polygon); 180 tucks it inward
		// (smallest). This is the shrink a static model never shows.
		const double SwivelRad = Layout.SwivelDeg * DegToRad;
		const FVector2D TrailDirection(
			FMath::Cos(LegAngleRad + SwivelRad),
			FMath::Sin(LegAngleRad + SwivelRad));
		Polygon.Add(Stem + TrailDirection * Layout.CasterTrailM);
	}
	return Polygon;
}

double SupportDistanceInDirection(double VerifiedRadiusM,
                                  const FCasterLayout& Layout,
                                  double DirectionDeg)
{
	const TArray<FVector2D> Polygon = BuildSupportPolygon(Layout);
	if (Polygon.Num() < 3)
	{
		return VerifiedRadiusM;   // a disc: the same in every direction
	}
	const double Rad = DirectionDeg * DegToRad;
	const FVector2D Direction(FMath::Cos(Rad), FMath::Sin(Rad));
	const double Distance = RayExitDistance(Polygon, Direction);
	return Distance > 0.0 ? Distance : VerifiedRadiusM;
}

FStabilityField ComputeStabilityField(
	const NexaDomain::FArticleRecord& Article, const FLoadedState& Load,
	const FCasterLayout& Layout)
{
	FStabilityField Field;

	if (!(Article.SupportRadius > 0.0))
	{
		Field.RefusalReason =
			TEXT("the verified article declares no support radius, so no "
			     "tipping margin can be computed at all");
		return Field;
	}
	if (!(Load.TotalWeightN > 0.0))
	{
		Field.RefusalReason =
			TEXT("no loaded weight: with no person and no article mass there "
			     "is nothing to tip");
		return Field;
	}

	Field.SupportPolygonM = BuildSupportPolygon(Layout);
	Field.bIsotropic = (Field.SupportPolygonM.Num() < 3);
	Field.GeometrySource = Field.bIsotropic
		? TEXT("verified support radius (a disc - no legs declared)")
		: FString::Printf(
			TEXT("DECLARED CONTEXT: %d legs, %.0f mm reach, %.0f mm caster "
			     "trail, swivelled %.0f deg"),
			Layout.LegCount, Layout.LegReachM * 1000.0,
			Layout.CasterTrailM * 1000.0, Layout.SwivelDeg);

	// which directions bisect two legs - the classic weak directions
	const double LegStepDeg = (!Field.bIsotropic && Layout.LegCount > 0)
		? 360.0 / double(Layout.LegCount) : 0.0;

	Field.Samples.Reserve(SampleCount);
	double MinMargin = TNumericLimits<double>::Max();
	double MaxMargin = -TNumericLimits<double>::Max();

	for (int32 Step = 0; Step < SampleCount; ++Step)
	{
		const double DirectionDeg = double(Step);
		const double Rad = DirectionDeg * DegToRad;
		const FVector2D Direction(FMath::Cos(Rad), FMath::Sin(Rad));

		FDirectionSample Sample;
		Sample.DirectionDeg = DirectionDeg;
		Sample.SupportDistanceM = SupportDistanceInDirection(
			Article.SupportRadius, Layout, DirectionDeg);

		// The centre of mass sits off the axis, so the lever arm to the
		// tipping edge in THIS direction is shortened by however much the
		// mass has already moved that way.
		const double ComAlong =
			Load.ComOffsetM.X * Direction.X + Load.ComOffsetM.Y * Direction.Y;
		const double EffectiveArm =
			FMath::Max(0.0, Sample.SupportDistanceM - ComAlong);
		Sample.RestoringNm = Load.TotalWeightN * EffectiveArm;

		// only the component of the push that acts along this direction
		// contributes to tipping this way
		const double PushAlong =
			Load.HorizontalForceN
			* FMath::Max(0.0, Load.ForceDirection.X * Direction.X
				+ Load.ForceDirection.Y * Direction.Y);
		Sample.OverturningNm = PushAlong * Load.ForceHeightM;
		Sample.MarginNm = Sample.RestoringNm - Sample.OverturningNm;

		if (LegStepDeg > 0.0)
		{
			// Legs sit at 0, step, 2*step, ... so the bisectors - the
			// classic weak directions - sit at half a step past each leg.
			// A direction is "between legs" when its phase within one leg
			// spacing is at that half-step point.
			const double Phase =
				FMath::Fmod(DirectionDeg + 720.0, LegStepDeg);
			Sample.bBetweenLegs =
				FMath::Abs(Phase - LegStepDeg * 0.5) < 1.0;
		}

		if (Sample.MarginNm < MinMargin)
		{
			MinMargin = Sample.MarginNm;
			Field.MinDirectionDeg = DirectionDeg;
			Field.bMinIsBetweenLegs = Sample.bBetweenLegs;
		}
		if (Sample.MarginNm > MaxMargin)
		{
			MaxMargin = Sample.MarginNm;
			Field.MaxDirectionDeg = DirectionDeg;
		}
		Field.Samples.Add(Sample);
	}

	Field.MinMarginNm = MinMargin;
	Field.MaxMarginNm = MaxMargin;
	Field.AnisotropyPct = (FMath::Abs(MaxMargin) > 1e-9)
		? (MaxMargin - MinMargin) / FMath::Abs(MaxMargin) * 100.0
		: 0.0;
	Field.bComputed = true;

	// ---- what the screen says ---------------------------------------
	if (Field.bIsotropic)
	{
		Field.HumanLines.Add(FString::Printf(
			TEXT("Tipping resistance is the SAME in every direction "
			     "(%.1f N.m)."), Field.MinMarginNm));
		Field.OpenQuestions.Add(
			TEXT("the verified article declares a support radius, not a leg "
			     "layout - so there is no weak direction to find. Declare "
			     "the leg count, leg reach and caster trail to see where "
			     "this stool is actually weakest."));
	}
	else
	{
		Field.HumanLines.Add(FString::Printf(
			TEXT("Weakest push direction: %.0f deg (%.1f N.m)%s."),
			Field.MinDirectionDeg, Field.MinMarginNm,
			Field.bMinIsBetweenLegs
				? TEXT(" - BETWEEN two legs, as expected")
				: TEXT(" - along a leg, which is unusual and worth checking")));
		Field.HumanLines.Add(FString::Printf(
			TEXT("Strongest direction: %.0f deg (%.1f N.m). The weak "
			     "direction is %.0f%% worse."),
			Field.MaxDirectionDeg, Field.MaxMarginNm, Field.AnisotropyPct));
		Field.HumanLines.Add(
			TEXT("Leg layout is DECLARED CONTEXT, not part of the verified "
			     "article - these directions are only as good as that "
			     "declaration."));
	}
	if (Field.MinMarginNm < 0.0)
	{
		Field.HumanLines.Add(
			TEXT("In the weakest direction the margin is NEGATIVE: under "
			     "this load and this push, it goes over."));
	}
	return Field;
}

} // namespace NexaStability
