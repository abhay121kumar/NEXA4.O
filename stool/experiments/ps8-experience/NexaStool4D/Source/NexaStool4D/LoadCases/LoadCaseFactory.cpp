#include "LoadCases/LoadCaseFactory.h"

namespace NexaLoadCases
{

using NexaOccupant::EPosture;

namespace
{
	// Does the frozen article declare a horizontal force for a scenario
	// that matches this activity? If it does, the horizontal component is
	// traceable to the verified evidence. If not, it stays unknown.
	bool FindDeclaredHorizontalForce(
		const NexaDomain::FArticleRecord& Article, EPosture Posture,
		double& OutForceN, double& OutHeightM, FString& OutScenarioId)
	{
		// Only the lean/push activities have a horizontal component at all.
		if (Posture != EPosture::LeanBack && Posture != EPosture::ReachSide
			&& Posture != EPosture::LeanForwardToWork)
		{
			return false;
		}
		// the strongest declared push in the verified article governs
		const NexaDomain::FScenarioRecord* Worst = nullptr;
		for (const NexaDomain::FScenarioRecord& Scenario : Article.Scenarios)
		{
			if (!(Scenario.HorizontalForce > 0.0))
			{
				continue;
			}
			if (!Worst || Scenario.HorizontalForce > Worst->HorizontalForce)
			{
				Worst = &Scenario;
			}
		}
		if (!Worst)
		{
			return false;
		}
		OutForceN = Worst->HorizontalForce;
		OutHeightM = Worst->ForceHeight;
		OutScenarioId = Worst->Id;
		return true;
	}
}

FDerivedLoadCase BuildLoadCase(
	EPosture Posture, const NexaOccupant::FPopulationMember& Person,
	const NexaOccupant::FBodyDimensions& Body,
	const NexaOccupant::FSeatGeometry& Seat,
	const NexaOccupant::FWorkContext& Context,
	const NexaDomain::FArticleRecord& Article)
{
	FDerivedLoadCase Case;
	Case.Posture = Posture;
	Case.PersonLabel = Person.HumanLabel;
	Case.Id = FString::Printf(TEXT("%s/%s-p%d"),
	                          NexaOccupant::PostureName(Posture),
	                          *Person.Sex, Person.Percentile);
	Case.HumanDescription = FString::Printf(
		TEXT("%s, %s"), *Person.HumanLabel,
		NexaOccupant::PostureHumanText(Posture));

	if (!Body.bResolved)
	{
		Case.UnderdeterminedReason =
			TEXT("body dimensions for this person are not available");
		return Case;
	}
	const NexaOccupant::FSeatedPosture Solved =
		NexaOccupant::SolvePosture(Posture, Body, Seat, Context);
	if (!Solved.bSolved)
	{
		Case.UnderdeterminedReason = Solved.RefusalReason;
		return Case;
	}
	if (!(Article.Gravity > 0.0))
	{
		Case.UnderdeterminedReason =
			TEXT("the verified article declares no gravity value");
		return Case;
	}

	// ---- vertical: fully derived ------------------------------------
	// Standing on the seat puts the WHOLE body weight on the seat through
	// the feet, so the supported fraction from the posture (which describes
	// the buttocks) does not apply. The load path is different; the total
	// weight is the same.
	const bool bStanding = (Posture == EPosture::StandOnSeat);
	const double VerticalFraction =
		bStanding ? 1.0 : Solved.SupportedWeightFraction;
	Case.VerticalForceN = Body.WeightKg * Article.Gravity * VerticalFraction;
	Case.ApplicationPointM = Solved.WeightCentreM;
	Case.LeverArmM = FMath::Sqrt(
		Solved.WeightCentreM.X * Solved.WeightCentreM.X
		+ Solved.WeightCentreM.Y * Solved.WeightCentreM.Y);

	Case.Provenance.Add(FString::Printf(
		TEXT("body mass %.1f kg is the %s %dth-percentile measured weight "
		     "from dataset %s"),
		Body.WeightKg, *Person.Sex, Person.Percentile, *Body.DatasetId));
	Case.Provenance.Add(FString::Printf(
		TEXT("gravity %.4f m/s2 comes from the verified article"),
		Article.Gravity));
	Case.Provenance.Add(FString::Printf(
		TEXT("%.0f%% of her weight bears on the seat in this activity; the "
		     "rest goes through her feet%s"),
		VerticalFraction * 100.0,
		Solved.bFeetTakeLoad
			? TEXT("")
			: TEXT(" - but her feet do not reach, so all of it returns to "
			       "the seat")));
	Case.Provenance.Add(FString::Printf(
		TEXT("it bears %.0f mm from the stool axis, taken from her solved "
		     "posture, not from a chosen offset"),
		Case.LeverArmM * 1000.0));

	// ---- the sit-down impact can never be derived here --------------
	if (Posture == EPosture::SitDownImpact)
	{
		Case.Standing = EStanding::Underdetermined;
		Case.UnderdeterminedReason =
			TEXT("a drop into the seat multiplies the static force, and the "
			     "multiplier needs a measured drop height and seat "
			     "stiffness. Neither is available, so no impact force is "
			     "produced. Declaring them would answer this.");
		return Case;
	}

	// ---- horizontal: only if the verified article declares it -------
	double DeclaredForceN = 0.0;
	double DeclaredHeightM = 0.0;
	FString ScenarioId;
	const bool bWantsHorizontal =
		(Posture == EPosture::LeanBack || Posture == EPosture::ReachSide
			|| Posture == EPosture::LeanForwardToWork);
	if (bWantsHorizontal)
	{
		if (FindDeclaredHorizontalForce(Article, Posture, DeclaredForceN,
		                                DeclaredHeightM, ScenarioId))
		{
			Case.HorizontalForceN = DeclaredForceN;
			Case.Provenance.Add(FString::Printf(
				TEXT("the sideways push of %.1f N at %.3f m comes from "
				     "verified scenario %s - it is NOT derived from her body"),
				DeclaredForceN, DeclaredHeightM, *ScenarioId));
		}
		else
		{
			Case.Standing = EStanding::Underdetermined;
			Case.UnderdeterminedReason = FString::Printf(
				TEXT("this activity involves pushing, and how hard she "
				     "pushes is muscle force, not a body dimension. The "
				     "verified article declares no push force, so no "
				     "margin is produced for '%s'."),
				NexaOccupant::PostureHumanText(Posture));
			return Case;
		}
	}

	Case.Standing = EStanding::Derived;
	return Case;
}

TArray<FDerivedLoadCase> BuildAllLoadCases(
	const NexaOccupant::FAnthropometryDataset& Dataset,
	const NexaOccupant::FSeatGeometry& Seat,
	const NexaOccupant::FWorkContext& Context,
	const NexaDomain::FArticleRecord& Article,
	TArray<FString>& OutRefusals)
{
	TArray<FDerivedLoadCase> Cases;
	OutRefusals.Reset();

	if (!Dataset.bLoaded)
	{
		OutRefusals.Add(
			TEXT("no load cases at all: without a sourced body-dimension "
			     "dataset there is no person to derive them from"));
		return Cases;
	}

	for (const NexaOccupant::FPopulationMember& Person
	     : NexaOccupant::StandardPopulation())
	{
		NexaOccupant::FBodyDimensions Body;
		FString Error;
		if (!NexaOccupant::ResolveDimensions(Dataset, Person.Sex,
		                                     Person.Percentile, Body, Error))
		{
			OutRefusals.Add(FString::Printf(TEXT("%s: %s"),
			                                *Person.HumanLabel, *Error));
			continue;
		}
		for (const EPosture Posture : NexaOccupant::AllPostures())
		{
			Cases.Add(BuildLoadCase(Posture, Person, Body, Seat, Context,
			                        Article));
		}
	}
	return Cases;
}

TArray<FGoverningResult> ResolveGoverningCases(
	const TArray<FDerivedLoadCase>& Cases,
	const NexaDomain::FArticleRecord& Article)
{
	TArray<FGoverningResult> Results;

	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		FGoverningResult Result;
		Result.ComponentName = Component.Name;

		// what "demand" means for this component, in words the user reads
		const bool bIsBase =
			Component.Name.Equals(TEXT("base"), ESearchCase::CaseSensitive);
		const bool bIsSeat =
			Component.Name.Equals(TEXT("seat"), ESearchCase::CaseSensitive);
		if (bIsBase)
		{
			Result.DemandMeaning =
				TEXT("how hard this activity tries to tip the stool over");
		}
		else if (bIsSeat)
		{
			Result.DemandMeaning =
				TEXT("how hard this activity tries to bend the seat away "
				     "from its centre");
		}
		else
		{
			Result.DemandMeaning =
				TEXT("how hard this activity tries to bend the column");
		}

		double Best = -1.0;
		double Second = -1.0;
		for (const FDerivedLoadCase& Case : Cases)
		{
			if (Case.Standing != EStanding::Derived)
			{
				++Result.CasesSkippedUnderdetermined;
				continue;
			}
			++Result.CasesConsidered;

			// Comparative demand. Same formula for every activity, so the
			// RANKING is meaningful even though the number is not a stress.
			double Demand = 0.0;
			if (bIsBase)
			{
				// overturning about the support edge, plus any declared push
				Demand = Case.VerticalForceN * Case.LeverArmM
					+ Case.HorizontalForceN * Article.SeatTopZ;
			}
			else if (bIsSeat)
			{
				Demand = Case.VerticalForceN * Case.LeverArmM;
			}
			else
			{
				const double HeightAboveColumn = FMath::Max(
					0.0, Case.ApplicationPointM.Z - Component.BaseZ);
				Demand = Case.VerticalForceN * Case.LeverArmM
					+ Case.HorizontalForceN * HeightAboveColumn;
			}

			if (Demand > Best)
			{
				Second = Best;
				Result.RunnerUpCaseId = Result.GoverningCaseId;
				Best = Demand;
				Result.GoverningCaseId = Case.Id;
				Result.GoverningHumanText = Case.HumanDescription;
			}
			else if (Demand > Second)
			{
				Second = Demand;
				Result.RunnerUpCaseId = Case.Id;
			}
		}

		if (Best > 0.0)
		{
			Result.bResolved = true;
			Result.GoverningDemand = Best;
			Result.RunnerUpDemand = FMath::Max(0.0, Second);
			Result.MarginOverRunnerUpPct = Second > 0.0
				? (Best - Second) / Second * 100.0
				: 0.0;
		}
		Results.Add(Result);
	}
	return Results;
}

} // namespace NexaLoadCases
