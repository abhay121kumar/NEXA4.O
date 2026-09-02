#include "Motion/TravelSweep.h"

namespace NexaMotion
{

using NexaOccupant::EPosture;

double FTravelRange::SeatZAtStep(int32 Step) const
{
	if (Steps <= 1)
	{
		return MinSeatZM;
	}
	const double Fraction =
		double(FMath::Clamp(Step, 0, Steps - 1)) / double(Steps - 1);
	return MinSeatZM + (MaxSeatZM - MinSeatZM) * Fraction;
}

namespace
{
	// The seat radius is not in the record as a single field; it is the
	// radius of the component named "seat". Taken from the verified article,
	// never assumed.
	bool FindSeatGeometry(const NexaDomain::FArticleRecord& Article,
	                      double SeatZM, NexaOccupant::FSeatGeometry& Out)
	{
		for (const NexaDomain::FComponentRecord& Component
		     : Article.Components)
		{
			if (Component.Name.Equals(TEXT("seat"),
			                          ESearchCase::CaseSensitive))
			{
				Out.SeatTopZM = SeatZM;
				Out.SeatRadiusM = Component.Radius;
				Out.SupportRadiusM = Article.SupportRadius;
				return Component.Radius > 0.0;
			}
		}
		return false;
	}

	// total article mass, recomputed from the verified components
	double ArticleMassKg(const NexaDomain::FArticleRecord& Article)
	{
		double Total = 0.0;
		for (const NexaDomain::FComponentRecord& Component
		     : Article.Components)
		{
			const double Volume = UE_DOUBLE_PI * Component.Radius
				* Component.Radius * Component.Height;
			Total += Volume * Component.Density;
		}
		return Total;
	}

	void RecordBand(TArray<FPassBand>& Bands, const FString& Name,
	                bool bAnyPass, double Lowest, double Highest,
	                const FString& Unit)
	{
		FPassBand Band;
		Band.CheckName = Name;
		Band.bAnyPass = bAnyPass;
		Band.LowestPassingSeatZM = Lowest;
		Band.HighestPassingSeatZM = Highest;
		Band.HumanLine = bAnyPass
			? FString::Printf(
				TEXT("%s: works with the seat between %.0f and %.0f mm%s"),
				*Name, Lowest * 1000.0, Highest * 1000.0, *Unit)
			: FString::Printf(
				TEXT("%s: does NOT work at ANY height in the declared "
				     "travel"), *Name);
		Bands.Add(Band);
	}
}

FSweepResult SweepTravel(const NexaDomain::FArticleRecord& Article,
                         const NexaOccupant::FAnthropometryDataset& Dataset,
                         const NexaOccupant::FWorkContext& Context,
                         const FTravelRange& Travel,
                         const NexaStability::FCasterLayout& Layout)
{
	FSweepResult Result;

	if (!Travel.bDeclared || Travel.Steps < 2
		|| !(Travel.MaxSeatZM > Travel.MinSeatZM))
	{
		Result.RefusalReason =
			TEXT("no seat-height travel has been declared, so only one "
			     "height can be examined - and one height is not an "
			     "envelope");
		Result.OpenQuestions.Add(
			TEXT("declare the gas-lift travel (lowest and highest seat "
			     "height) to see which combination of height, person and "
			     "activity actually governs"));
		return Result;
	}
	if (!Dataset.bLoaded)
	{
		Result.RefusalReason =
			TEXT("no sourced body-dimension dataset, so there is nobody to "
			     "sweep the travel with");
		return Result;
	}
	if (!(Article.Gravity > 0.0))
	{
		Result.RefusalReason =
			TEXT("the verified article declares no gravity value");
		return Result;
	}

	const double ArticleKg = ArticleMassKg(Article);
	const TArray<NexaOccupant::FPopulationMember>& People =
		NexaOccupant::StandardPopulation();
	const TArray<EPosture>& Postures = NexaOccupant::AllPostures();

	// object pool: one reservation for the whole sweep
	Result.Points.Reserve(Travel.Steps * People.Num() * Postures.Num());

	// pass-band trackers
	bool bAnyFeet = false, bAnyElbow = false, bAnyStable = false;
	double FeetLow = 0.0, FeetHigh = 0.0;
	double ElbowLow = 0.0, ElbowHigh = 0.0;
	double StableLow = 0.0, StableHigh = 0.0;
	// conflict trackers
	bool bAnyThighFoul = false;
	double ThighFoulFirst = 0.0, ThighFoulLast = 0.0;

	double WorstMargin = TNumericLimits<double>::Max();

	for (int32 Step = 0; Step < Travel.Steps; ++Step)
	{
		const double SeatZM = Travel.SeatZAtStep(Step);
		NexaOccupant::FSeatGeometry Seat;
		if (!FindSeatGeometry(Article, SeatZM, Seat))
		{
			Result.RefusalReason =
				TEXT("the verified article has no component named 'seat' "
				     "with a usable radius");
			return Result;
		}

		// height-level checks that do not depend on the activity
		bool bFeetPassHere = false;
		bool bElbowPassHere = false;
		bool bStablePassHere = true;

		for (const NexaOccupant::FPopulationMember& Person : People)
		{
			NexaOccupant::FBodyDimensions Body;
			FString Error;
			if (!NexaOccupant::ResolveDimensions(Dataset, Person.Sex,
			                                     Person.Percentile, Body,
			                                     Error))
			{
				continue;
			}

			// thigh fouling the bench is a height/person fact, not an
			// activity fact
			if (Context.bDeclared && Context.BenchHeightM > 0.0)
			{
				const double ThighTopZ = SeatZM + Body.ThighClearanceM;
				if (ThighTopZ > Context.BenchHeightM)
				{
					if (!bAnyThighFoul)
					{
						bAnyThighFoul = true;
						ThighFoulFirst = SeatZM;
					}
					ThighFoulLast = SeatZM;
				}
			}

			for (const EPosture Posture : Postures)
			{
				const NexaOccupant::FSeatedPosture Solved =
					NexaOccupant::SolvePosture(Posture, Body, Seat, Context);
				if (!Solved.bSolved)
				{
					continue;
				}
				const NexaOccupant::FOccupantFit Fit =
					NexaOccupant::EvaluateFit(Solved, Body, Seat, Context);
				const NexaOccupant::FSeatPressure Pressure =
					NexaOccupant::ComputeSeatPressure(Solved, Body, Seat,
					                                  Article.Gravity);

				FSweepPoint Point;
				Point.SeatZM = SeatZM;
				Point.PersonLabel = Person.HumanLabel;
				Point.Posture = Posture;
				Point.bFeetReach = Fit.bFeetReachKnown
					&& Fit.FeetReachGapMm >= 0.0;
				Point.FeetReachGapMm = Fit.FeetReachGapMm;
				Point.bElbowKnown = Fit.bElbowKnown;
				Point.ElbowToBenchMm = Fit.ElbowToBenchMm;
				Point.bPressureKnown = Pressure.bComputed;
				Point.MeanPressureKPa = Pressure.MeanPressureKPa;

				bFeetPassHere = bFeetPassHere || Point.bFeetReach;
				if (Fit.bElbowKnown
					&& FMath::Abs(Fit.ElbowToBenchMm) <= 25.0)
				{
					bElbowPassHere = true;
				}

				// stability for this loaded state
				const double OccupantN =
					Body.WeightKg * Article.Gravity
					* (Posture == EPosture::StandOnSeat
						? 1.0 : Solved.SupportedWeightFraction);
				NexaStability::FLoadedState Load;
				Load.TotalWeightN =
					ArticleKg * Article.Gravity + OccupantN;
				Load.ComOffsetM = FVector2D(
					Solved.WeightCentreM.X * OccupantN / FMath::Max(
						1e-9, Load.TotalWeightN),
					Solved.WeightCentreM.Y * OccupantN / FMath::Max(
						1e-9, Load.TotalWeightN));
				Load.HorizontalForceN = 0.0;   // no declared push in a sweep
				Load.ForceHeightM = SeatZM;

				const NexaStability::FStabilityField Field =
					NexaStability::ComputeStabilityField(Article, Load,
					                                     Layout);
				if (Field.bComputed)
				{
					Point.bStabilityKnown = true;
					Point.MinMarginNm = Field.MinMarginNm;
					if (Field.MinMarginNm < 0.0)
					{
						bStablePassHere = false;
					}
					if (Field.MinMarginNm < WorstMargin)
					{
						WorstMargin = Field.MinMarginNm;
						Result.bGoverningFound = true;
						Result.GoverningSeatZM = SeatZM;
						Result.GoverningPersonLabel = Person.HumanLabel;
						Result.GoverningPosture = Posture;
						Result.GoverningMinMarginNm = Field.MinMarginNm;
					}
				}
				Result.Points.Add(Point);
			}
		}

		// widen the pass bands
		if (bFeetPassHere)
		{
			if (!bAnyFeet) { bAnyFeet = true; FeetLow = SeatZM; }
			FeetHigh = SeatZM;
		}
		if (bElbowPassHere)
		{
			if (!bAnyElbow) { bAnyElbow = true; ElbowLow = SeatZM; }
			ElbowHigh = SeatZM;
		}
		if (bStablePassHere)
		{
			if (!bAnyStable) { bAnyStable = true; StableLow = SeatZM; }
			StableHigh = SeatZM;
		}
	}

	RecordBand(Result.PassBands,
	           TEXT("Feet reach the floor (someone in the population)"),
	           bAnyFeet, FeetLow, FeetHigh, TEXT(""));
	if (Context.bDeclared && Context.BenchHeightM > 0.0)
	{
		RecordBand(Result.PassBands,
		           TEXT("Elbow level with the bench (within 25 mm)"),
		           bAnyElbow, ElbowLow, ElbowHigh, TEXT(""));
	}
	else
	{
		Result.OpenQuestions.Add(
			TEXT("no bench height declared, so the elbow band cannot be "
			     "computed"));
	}
	RecordBand(Result.PassBands, TEXT("Stays upright under the whole "
	                                  "population"),
	           bAnyStable, StableLow, StableHigh, TEXT(""));

	if (bAnyThighFoul)
	{
		FTravelConflict Conflict;
		Conflict.PairName = TEXT("thigh / underside of bench");
		Conflict.FirstSeatZM = ThighFoulFirst;
		Conflict.LastSeatZM = ThighFoulLast;
		Conflict.HumanLine = FString::Printf(
			TEXT("Thighs foul the bench once the seat is above %.0f mm "
			     "(checked up to %.0f mm)."),
			ThighFoulFirst * 1000.0, ThighFoulLast * 1000.0);
		Result.Conflicts.Add(Conflict);
	}

	if (Result.bGoverningFound)
	{
		Result.GoverningHumanLine = FString::Printf(
			TEXT("Worst case in the whole travel: %s, %s, seat at %.0f mm "
			     "(margin %.1f N.m)."),
			*Result.GoverningPersonLabel,
			NexaOccupant::PostureHumanText(Result.GoverningPosture),
			Result.GoverningSeatZM * 1000.0, Result.GoverningMinMarginNm);
		Result.HumanLines.Add(Result.GoverningHumanLine);
	}
	Result.HumanLines.Add(FString::Printf(
		TEXT("Examined %d combinations across %d seat heights."),
		Result.Points.Num(), Travel.Steps));
	Result.OpenQuestions.Add(
		TEXT("the seat-height travel is DECLARED context, not part of the "
		     "verified article"));

	Result.bComputed = true;
	return Result;
}

} // namespace NexaMotion
