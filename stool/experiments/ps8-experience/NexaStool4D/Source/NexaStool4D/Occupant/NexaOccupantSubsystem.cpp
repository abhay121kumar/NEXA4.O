#include "Occupant/NexaOccupantSubsystem.h"

#include "Custody/NexaJson.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void UNexaOccupantSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// once per process, and only once
	const FString Path = NexaOccupant::DefaultDatasetPath();
	if (!NexaOccupant::LoadAnthropometryFromFile(Path, Dataset, DatasetError))
	{
		// NOT an error state for the application: the experience must run
		// with the occupant absent, and say so.
		Dataset = NexaOccupant::FAnthropometryDataset();
	}
	LoadDeclaredContext();
	RebuildEffectiveContext();
}

void UNexaOccupantSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UNexaOccupantSubsystem::LoadDeclaredContext()
{
	// ProjectDir = .../stool/experiments/ps8-experience/NexaStool4D/
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(),
		TEXT("../data/context/PS8-DECLARED-CONTEXT-v1.0.json")));

	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		return;   // nothing declared: everything stays an open question
	}
	FString ParseError;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
		NexaCustody::ParseStrictJson(Bytes, ParseError);
	if (!Root.IsValid()
		|| Root->Type != NexaCustody::ENexaJsonType::Object)
	{
		return;
	}

	FString Provenance;
	Root->TryGetString(TEXT("provenance"), Provenance);
	// A declaration with no provenance is refused outright: an anonymous
	// declared number is indistinguishable from an invented one.
	if (Provenance.Len() < 10)
	{
		return;
	}

	if (const NexaCustody::FNexaJsonValue* Work = Root->Find(TEXT("work")))
	{
		double Bench = 0.0;
		double Distance = 0.0;
		if (Work->TryGetNumber(TEXT("bench_height_m"), Bench)
			&& Work->TryGetNumber(TEXT("work_distance_m"), Distance)
			&& Bench > 0.0 && Distance > 0.0)
		{
			Context.bDeclared = true;
			Context.BenchHeightM = Bench;
			Context.WorkDistanceM = Distance;
			Context.Provenance = Provenance;
		}
		double FootringHeight = 0.0;
		double FootringRadius = 0.0;
		if (Work->TryGetNumber(TEXT("footring_height_m"), FootringHeight)
			&& Work->TryGetNumber(TEXT("footring_radius_m"), FootringRadius)
			&& FootringHeight > 0.0 && FootringRadius > 0.0)
		{
			Context.bFootringDeclared = true;
			Context.FootringHeightM = FootringHeight;
			Context.FootringRadiusM = FootringRadius;
		}
	}

	if (const NexaCustody::FNexaJsonValue* Legs = Root->Find(TEXT("base")))
	{
		double LegCount = 0.0;
		double LegReach = 0.0;
		double Trail = 0.0;
		if (Legs->TryGetNumber(TEXT("leg_count"), LegCount)
			&& Legs->TryGetNumber(TEXT("leg_reach_m"), LegReach)
			&& Legs->TryGetNumber(TEXT("caster_trail_m"), Trail)
			&& LegCount >= 3.0 && LegReach > 0.0 && Trail >= 0.0)
		{
			CasterLayout.bDeclared = true;
			CasterLayout.LegCount = int32(LegCount);
			CasterLayout.LegReachM = LegReach;
			CasterLayout.CasterTrailM = Trail;
			double Swivel = 0.0;
			Legs->TryGetNumber(TEXT("swivel_deg"), Swivel);
			CasterLayout.SwivelDeg = Swivel;
			CasterLayout.Provenance = Provenance;
		}
	}

	if (const NexaCustody::FNexaJsonValue* Lift = Root->Find(TEXT("travel")))
	{
		double MinZ = 0.0;
		double MaxZ = 0.0;
		double Steps = 0.0;
		if (Lift->TryGetNumber(TEXT("min_seat_z_m"), MinZ)
			&& Lift->TryGetNumber(TEXT("max_seat_z_m"), MaxZ)
			&& Lift->TryGetNumber(TEXT("steps"), Steps)
			&& MaxZ > MinZ && Steps >= 2.0)
		{
			Travel.bDeclared = true;
			Travel.MinSeatZM = MinZ;
			Travel.MaxSeatZM = MaxZ;
			Travel.Steps = int32(Steps);
			Travel.Provenance = Provenance;
		}
	}
}

void UNexaOccupantSubsystem::CyclePerson(int32 Delta)
{
	const int32 Count = NexaOccupant::StandardPopulation().Num();
	if (Count <= 0)
	{
		return;
	}
	PersonIndex = ((PersonIndex + Delta) % Count + Count) % Count;
	InvalidateSweep();
}

void UNexaOccupantSubsystem::CyclePosture(int32 Delta)
{
	const TArray<NexaOccupant::EPosture>& Postures =
		NexaOccupant::AllPostures();
	int32 Index = Postures.IndexOfByKey(CurrentPosture);
	if (Index == INDEX_NONE)
	{
		Index = 0;
	}
	const int32 Count = Postures.Num();
	Index = ((Index + Delta) % Count + Count) % Count;
	CurrentPosture = Postures[Index];
}

void UNexaOccupantSubsystem::RebuildEffectiveContext()
{
	EffectiveContext = Context;
	if (bFootringOverride)
	{
		EffectiveContext.FootringHeightM = FootringOverrideM;
	}
	// any cached sweep was computed against the previous effective
	// context; it is stale by definition
	InvalidateSweep();
}

void UNexaOccupantSubsystem::SetFootringProposalOverride(double HeightM)
{
	bFootringOverride = true;
	FootringOverrideM = HeightM;
	RebuildEffectiveContext();
}

void UNexaOccupantSubsystem::ClearFootringProposalOverride()
{
	bFootringOverride = false;
	FootringOverrideM = 0.0;
	RebuildEffectiveContext();
}

FNexaOccupantSnapshot UNexaOccupantSubsystem::Evaluate(
	const NexaDomain::FArticleRecord& Article) const
{
	FNexaOccupantSnapshot Snapshot;

	if (!Dataset.bLoaded)
	{
		Snapshot.UnavailableReason = DatasetError.IsEmpty()
			? TEXT("no sourced body-dimension dataset is loaded")
			: DatasetError;
		return Snapshot;
	}

	// find the seat from the VERIFIED article, never assumed
	NexaOccupant::FSeatGeometry Seat;
	Seat.SeatTopZM = Article.SeatTopZ;
	Seat.SupportRadiusM = Article.SupportRadius;
	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		if (Component.Name.Equals(TEXT("seat"), ESearchCase::CaseSensitive))
		{
			Seat.SeatRadiusM = Component.Radius;
		}
	}
	if (!(Seat.SeatTopZM > 0.0) || !(Seat.SeatRadiusM > 0.0))
	{
		Snapshot.UnavailableReason =
			TEXT("the verified article gives no usable seat");
		return Snapshot;
	}

	const TArray<NexaOccupant::FPopulationMember>& People =
		NexaOccupant::StandardPopulation();
	Snapshot.Person = People[FMath::Clamp(PersonIndex, 0, People.Num() - 1)];

	FString Error;
	if (!NexaOccupant::ResolveDimensions(Dataset, Snapshot.Person.Sex,
	                                     Snapshot.Person.Percentile,
	                                     Snapshot.Body, Error))
	{
		Snapshot.UnavailableReason = Error;
		return Snapshot;
	}

	Snapshot.Posture = NexaOccupant::SolvePosture(
		CurrentPosture, Snapshot.Body, Seat, EffectiveContext);
	if (!Snapshot.Posture.bSolved)
	{
		Snapshot.UnavailableReason = Snapshot.Posture.RefusalReason;
		return Snapshot;
	}
	Snapshot.Fit = NexaOccupant::EvaluateFit(Snapshot.Posture, Snapshot.Body,
	                                         Seat, EffectiveContext);
	Snapshot.Pressure = NexaOccupant::ComputeSeatPressure(
		Snapshot.Posture, Snapshot.Body, Seat, Article.Gravity);

	TArray<FString> Refusals;
	Snapshot.LoadCases = NexaLoadCases::BuildAllLoadCases(
		Dataset, Seat, EffectiveContext, Article, Refusals);
	for (const NexaLoadCases::FDerivedLoadCase& Case : Snapshot.LoadCases)
	{
		if (Case.Standing == NexaLoadCases::EStanding::Derived)
		{
			++Snapshot.DerivedCaseCount;
		}
		else
		{
			++Snapshot.RefusedCaseCount;
		}
	}
	Snapshot.Governing =
		NexaLoadCases::ResolveGoverningCases(Snapshot.LoadCases, Article);

	// the stability field for THIS person in THIS activity
	double ArticleKg = 0.0;
	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		ArticleKg += UE_DOUBLE_PI * Component.Radius * Component.Radius
			* Component.Height * Component.Density;
	}
	const double OccupantN = Snapshot.Body.WeightKg * Article.Gravity
		* (CurrentPosture == NexaOccupant::EPosture::StandOnSeat
			? 1.0 : Snapshot.Posture.SupportedWeightFraction);
	NexaStability::FLoadedState Load;
	Load.TotalWeightN = ArticleKg * Article.Gravity + OccupantN;
	if (Load.TotalWeightN > 0.0)
	{
		Load.ComOffsetM = FVector2D(
			Snapshot.Posture.WeightCentreM.X * OccupantN / Load.TotalWeightN,
			Snapshot.Posture.WeightCentreM.Y * OccupantN / Load.TotalWeightN);
	}
	// any declared push in the verified article applies here too
	for (const NexaDomain::FScenarioRecord& Scenario : Article.Scenarios)
	{
		if (Scenario.HorizontalForce > Load.HorizontalForceN)
		{
			Load.HorizontalForceN = Scenario.HorizontalForce;
			Load.ForceHeightM = Scenario.ForceHeight;
			Load.ForceDirection = FVector2D(Scenario.DirX, Scenario.DirY);
		}
	}
	Snapshot.Field = NexaStability::ComputeStabilityField(Article, Load,
	                                                      CasterLayout);
	Snapshot.bOccupantAvailable = true;
	return Snapshot;
}

const NexaMotion::FSweepResult& UNexaOccupantSubsystem::GetSweep(
	const NexaDomain::FArticleRecord& Article)
{
	if (!bSweepValid)
	{
		CachedSweep = NexaMotion::SweepTravel(Article, Dataset,
		                                      EffectiveContext,
		                                      Travel, CasterLayout);
		bSweepValid = true;
	}
	return CachedSweep;
}
