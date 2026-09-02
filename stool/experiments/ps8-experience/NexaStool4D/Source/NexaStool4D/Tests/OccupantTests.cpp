// Tests for L4-L8: occupant, derived load cases, stability field, travel
// sweep, design timeline.
//
// What these tests are actually for: proving the REFUSALS. It is easy to
// write code that produces a number for everything; the whole value of this
// layer is that it declines to produce numbers it cannot justify. So most of
// what follows checks that something is absent, not that something is
// present.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "History/DesignTimeline.h"
#include "Projection/OverlayPalette.h"
#include "LoadCases/LoadCaseFactory.h"
#include "Motion/TravelSweep.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"
#include "Stability/StabilityField.h"

namespace
{
	constexpr EAutomationTestFlags OccupantTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// A dataset built in code, used ONLY to drive the geometry tests. It is
	// deliberately not the shipped dataset: these tests must pass whether or
	// not the real file is present, and they must never become a place where
	// a body dimension is authored into the product.
	NexaOccupant::FAnthropometryDataset MakeTestDataset()
	{
		NexaOccupant::FAnthropometryDataset Dataset;
		Dataset.bLoaded = true;
		Dataset.DatasetId = TEXT("TEST-FIXTURE-NOT-A-REAL-POPULATION");
		Dataset.Citation = TEXT("synthetic fixture for automation tests");
		Dataset.PopulationCaveat =
			TEXT("not a real population: test fixture only");
		auto Add = [](TMap<FString, NexaOccupant::FMeasure>& Table,
		              const TCHAR* Key, const TCHAR* Unit, double P5,
		              double P50, double P95)
		{
			NexaOccupant::FMeasure Measure;
			Measure.Unit = Unit;
			Measure.SampleSize = 100;
			Measure.P5 = P5;
			Measure.P50 = P50;
			Measure.P95 = P95;
			Table.Add(Key, Measure);
		};
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			TMap<FString, NexaOccupant::FMeasure>& Table =
				Pass == 0 ? Dataset.Male : Dataset.Female;
			const double Scale = Pass == 0 ? 1.0 : 0.93;
			Add(Table, TEXT("stature"), TEXT("m"),
			    1.65 * Scale, 1.75 * Scale, 1.87 * Scale);
			Add(Table, TEXT("sitting_height"), TEXT("m"),
			    0.85 * Scale, 0.91 * Scale, 0.97 * Scale);
			Add(Table, TEXT("popliteal_height"), TEXT("m"),
			    0.39 * Scale, 0.43 * Scale, 0.47 * Scale);
			Add(Table, TEXT("buttock_popliteal_length"), TEXT("m"),
			    0.46 * Scale, 0.50 * Scale, 0.55 * Scale);
			Add(Table, TEXT("elbow_rest_height"), TEXT("m"),
			    0.20 * Scale, 0.25 * Scale, 0.29 * Scale);
			Add(Table, TEXT("thigh_clearance"), TEXT("m"),
			    0.14 * Scale, 0.16 * Scale, 0.19 * Scale);
			Add(Table, TEXT("hip_breadth_sitting"), TEXT("m"),
			    0.33 * Scale, 0.36 * Scale, 0.41 * Scale);
			Add(Table, TEXT("shoulder_elbow_length"), TEXT("m"),
			    0.34 * Scale, 0.37 * Scale, 0.40 * Scale);
			Add(Table, TEXT("forearm_hand_length"), TEXT("m"),
			    0.46 * Scale, 0.49 * Scale, 0.53 * Scale);
			Add(Table, TEXT("biacromial_breadth"), TEXT("m"),
			    0.37 * Scale, 0.40 * Scale, 0.43 * Scale);
			Add(Table, TEXT("buttock_knee_length"), TEXT("m"),
			    0.55 * Scale, 0.60 * Scale, 0.65 * Scale);
			Add(Table, TEXT("knee_height_sitting"), TEXT("m"),
			    0.50 * Scale, 0.54 * Scale, 0.58 * Scale);
			Add(Table, TEXT("acromial_height"), TEXT("m"),
			    1.34 * Scale, 1.43 * Scale, 1.53 * Scale);
			Add(Table, TEXT("thumb_tip_reach"), TEXT("m"),
			    0.74 * Scale, 0.80 * Scale, 0.86 * Scale);
			Add(Table, TEXT("eye_height_sitting"), TEXT("m"),
			    0.75 * Scale, 0.80 * Scale, 0.86 * Scale);
			Add(Table, TEXT("overhead_reach_sitting"), TEXT("m"),
			    1.31 * Scale, 1.40 * Scale, 1.50 * Scale);
			Add(Table, TEXT("foot_length"), TEXT("m"),
			    0.24 * Scale, 0.27 * Scale, 0.29 * Scale);
			Add(Table, TEXT("lateral_malleolus_height"), TEXT("m"),
			    0.06 * Scale, 0.07 * Scale, 0.08 * Scale);
			Add(Table, TEXT("weight_kg"), TEXT("kg"),
			    64.0 * Scale, 85.0 * Scale, 111.0 * Scale);
		}
		return Dataset;
	}

	NexaDomain::FArticleRecord MakeTestArticle()
	{
		NexaDomain::FArticleRecord Article;
		Article.ArticleVersion = TEXT("test");
		Article.Gravity = 9.80665;
		Article.SupportRadius = 0.30;
		Article.SeatTopZ = 0.60;
		Article.PersonMass = 75.0;

		NexaDomain::FComponentRecord Base;
		Base.Name = TEXT("base");
		Base.Radius = 0.30; Base.Height = 0.04; Base.BaseZ = 0.0;
		Base.Density = 2700.0;
		NexaDomain::FComponentRecord Column;
		Column.Name = TEXT("column");
		Column.Radius = 0.03; Column.Height = 0.52; Column.BaseZ = 0.04;
		Column.Density = 7850.0;
		NexaDomain::FComponentRecord Seat;
		Seat.Name = TEXT("seat");
		Seat.Radius = 0.18; Seat.Height = 0.04; Seat.BaseZ = 0.56;
		Seat.Density = 600.0;
		Article.Components.Add(Base);
		Article.Components.Add(Column);
		Article.Components.Add(Seat);
		return Article;
	}

	NexaOccupant::FSeatGeometry MakeSeat(double SeatTopZ)
	{
		NexaOccupant::FSeatGeometry Seat;
		Seat.SeatTopZM = SeatTopZ;
		Seat.SeatRadiusM = 0.18;
		Seat.SupportRadiusM = 0.30;
		return Seat;
	}
}

// ---------------------------------------------------------------------
// 1. With no dataset, the occupant is ABSENT - and absent is not zero.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOccupantRefusalTest,
	"NexaStool4D.Occupant.RefusesWithoutDataset", OccupantTestFlags)
bool FNexaOccupantRefusalTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Empty;
	UTEST_FALSE(TEXT("an empty dataset is not loaded"), Empty.bLoaded);

	NexaOccupant::FBodyDimensions Body;
	FString Error;
	UTEST_FALSE(TEXT("resolving a person is refused"),
	            NexaOccupant::ResolveDimensions(Empty, TEXT("female"), 50,
	                                            Body, Error));
	UTEST_FALSE(TEXT("the refusal names a reason"), Error.IsEmpty());
	UTEST_FALSE(TEXT("no body is produced"), Body.bResolved);
	// the numbers must be absent, not zeroed into a usable-looking person
	UTEST_EQUAL(TEXT("weight is not invented"), Body.WeightKg, 0.0);

	// and no load cases at all - not a set of zero-force cases
	NexaDomain::FArticleRecord Article = MakeTestArticle();
	NexaOccupant::FWorkContext Context;
	TArray<FString> Refusals;
	const TArray<NexaLoadCases::FDerivedLoadCase> Cases =
		NexaLoadCases::BuildAllLoadCases(Empty, MakeSeat(0.60), Context,
		                                 Article, Refusals);
	UTEST_EQUAL(TEXT("no load cases are produced"), Cases.Num(), 0);
	UTEST_TRUE(TEXT("the reason is recorded"), Refusals.Num() > 0);

	// a percentile the dataset does not carry is refused, never interpolated
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	UTEST_FALSE(TEXT("p73 is refused, not interpolated"),
	            NexaOccupant::ResolveDimensions(Dataset, TEXT("female"), 73,
	                                            Body, Error));
	UTEST_TRUE(TEXT("the refusal says it will not interpolate"),
	           Error.Contains(TEXT("interpolate")));
	return true;
}

// ---------------------------------------------------------------------
// 2. Feet reach: the finding must follow the geometry, both ways.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOccupantFitTest,
	"NexaStool4D.Occupant.FitFindings", OccupantTestFlags)
bool FNexaOccupantFitTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	NexaOccupant::FBodyDimensions Small;
	FString Error;
	UTEST_TRUE(TEXT("small woman resolves"),
	           NexaOccupant::ResolveDimensions(Dataset, TEXT("female"), 5,
	                                           Small, Error));

	// her knee-to-floor height is 0.39 * 0.93 = 0.3627 m.
	// A seat well above that: feet cannot reach.
	NexaOccupant::FWorkContext Context;
	const NexaOccupant::FSeatedPosture HighPosture =
		NexaOccupant::SolvePosture(NexaOccupant::EPosture::Upright, Small,
		                           MakeSeat(0.60), Context);
	UTEST_TRUE(TEXT("posture solves"), HighPosture.bSolved);
	const NexaOccupant::FOccupantFit HighFit = NexaOccupant::EvaluateFit(
		HighPosture, Small, MakeSeat(0.60), Context);
	UTEST_TRUE(TEXT("feet reach is known"), HighFit.bFeetReachKnown);
	UTEST_TRUE(TEXT("at 600 mm her feet do NOT reach"),
	           HighFit.FeetReachGapMm < 0.0);
	UTEST_FALSE(TEXT("dangling feet carry no load"),
	            HighPosture.bFeetTakeLoad);
	// dangling feet mean ALL her weight returns to the seat
	UTEST_EQUAL_TOLERANCE(TEXT("all weight on the seat"),
	                      HighPosture.SupportedWeightFraction, 1.0, 1e-9);

	// A seat at her popliteal height: feet reach.
	const NexaOccupant::FSeatedPosture LowPosture =
		NexaOccupant::SolvePosture(NexaOccupant::EPosture::Upright, Small,
		                           MakeSeat(0.36), Context);
	const NexaOccupant::FOccupantFit LowFit = NexaOccupant::EvaluateFit(
		LowPosture, Small, MakeSeat(0.36), Context);
	UTEST_TRUE(TEXT("at 360 mm her feet DO reach"),
	           LowFit.FeetReachGapMm >= 0.0);
	UTEST_TRUE(TEXT("feet now carry load"), LowPosture.bFeetTakeLoad);

	// Undeclared context must produce OPEN QUESTIONS, not numbers.
	UTEST_FALSE(TEXT("elbow is unknown without a bench"),
	            HighFit.bElbowKnown);
	UTEST_FALSE(TEXT("reach is unknown without a work distance"),
	            HighFit.bReachKnown);
	UTEST_TRUE(TEXT("the open questions are named"),
	           HighFit.OpenQuestions.Num() >= 2);

	// Declare a bench and the elbow finding appears.
	NexaOccupant::FWorkContext Declared;
	Declared.bDeclared = true;
	Declared.BenchHeightM = 0.90;
	Declared.WorkDistanceM = 0.45;
	Declared.Provenance = TEXT("test declaration");
	const NexaOccupant::FOccupantFit DeclaredFit =
		NexaOccupant::EvaluateFit(HighPosture, Small, MakeSeat(0.60),
		                          Declared);
	UTEST_TRUE(TEXT("elbow is now known"), DeclaredFit.bElbowKnown);
	UTEST_TRUE(TEXT("reach is now known"), DeclaredFit.bReachKnown);
	// seat 0.60 + her elbow rest 0.2325 = 0.8325, bench 0.90 -> below
	UTEST_TRUE(TEXT("her elbow is below the bench"),
	           DeclaredFit.ElbowToBenchMm < 0.0);
	return true;
}

// ---------------------------------------------------------------------
// 3. Pressure is computed; comfort is refused.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSeatPressureTest,
	"NexaStool4D.Occupant.PressureNoComfort", OccupantTestFlags)
bool FNexaSeatPressureTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	NexaOccupant::FBodyDimensions Body;
	FString Error;
	UTEST_TRUE(TEXT("person resolves"),
	           NexaOccupant::ResolveDimensions(Dataset, TEXT("male"), 95,
	                                           Body, Error));
	NexaOccupant::FWorkContext Context;
	const NexaOccupant::FSeatGeometry Seat = MakeSeat(0.60);
	const NexaOccupant::FSeatedPosture Posture = NexaOccupant::SolvePosture(
		NexaOccupant::EPosture::Upright, Body, Seat, Context);
	const NexaOccupant::FSeatPressure Pressure =
		NexaOccupant::ComputeSeatPressure(Posture, Body, Seat, 9.80665);

	UTEST_TRUE(TEXT("pressure is computed"), Pressure.bComputed);
	UTEST_TRUE(TEXT("the force is his real weight"),
	           Pressure.NormalForceN > 1000.0);
	UTEST_TRUE(TEXT("a positive contact area"), Pressure.ContactAreaM2 > 0.0);
	UTEST_TRUE(TEXT("a physically sensible pressure"),
	           Pressure.MeanPressureKPa > 1.0
	           && Pressure.MeanPressureKPa < 200.0);

	// pressure = force / area, recomputed independently here
	const double Expected =
		Pressure.NormalForceN / Pressure.ContactAreaM2 / 1000.0;
	UTEST_EQUAL_TOLERANCE(TEXT("pressure is force over area"),
	                      Pressure.MeanPressureKPa, Expected, 1e-9);

	// the three limitations must travel with the number
	UTEST_EQUAL(TEXT("three limitations are stated"),
	            Pressure.Limitations.Num(), 3);
	bool bSaysNoComfort = false;
	for (const FString& Line : Pressure.Limitations)
	{
		if (Line.Contains(TEXT("NO COMFORT JUDGEMENT")))
		{
			bSaysNoComfort = true;
		}
	}
	UTEST_TRUE(TEXT("it states that no comfort judgement is made"),
	           bSaysNoComfort);

	// standing on the seat: no buttock contact, so NO pressure number
	const NexaOccupant::FSeatedPosture Standing = NexaOccupant::SolvePosture(
		NexaOccupant::EPosture::StandOnSeat, Body, Seat, Context);
	const NexaOccupant::FSeatPressure StandingPressure =
		NexaOccupant::ComputeSeatPressure(Standing, Body, Seat, 9.80665);
	UTEST_FALSE(TEXT("no seat pressure while standing on it"),
	            StandingPressure.bComputed);
	UTEST_TRUE(TEXT("and it says why"),
	           StandingPressure.Limitations.Num() > 0);
	return true;
}

// ---------------------------------------------------------------------
// 4. Load cases: derived where derivable, refused where not.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaLoadCaseDerivationTest,
	"NexaStool4D.LoadCases.DerivedNotAuthored", OccupantTestFlags)
bool FNexaLoadCaseDerivationTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	NexaDomain::FArticleRecord Article = MakeTestArticle();
	// no scenarios declared: nothing declares a horizontal push
	NexaOccupant::FWorkContext Context;
	TArray<FString> Refusals;
	TArray<NexaLoadCases::FDerivedLoadCase> Cases =
		NexaLoadCases::BuildAllLoadCases(Dataset, MakeSeat(0.60), Context,
		                                 Article, Refusals);
	UTEST_EQUAL(TEXT("6 people x 7 activities"), Cases.Num(), 42);

	int32 Derived = 0;
	int32 Underdetermined = 0;
	bool bImpactRefused = false;
	bool bLeanBackRefused = false;
	for (const NexaLoadCases::FDerivedLoadCase& Case : Cases)
	{
		if (Case.Standing == NexaLoadCases::EStanding::Derived)
		{
			++Derived;
			// a derived case must carry its justification
			UTEST_TRUE(TEXT("a derived case explains itself"),
			           Case.Provenance.Num() >= 4);
			UTEST_TRUE(TEXT("a derived case has a real vertical force"),
			           Case.VerticalForceN > 100.0);
		}
		else
		{
			++Underdetermined;
			UTEST_FALSE(TEXT("an underdetermined case names its reason"),
			            Case.UnderdeterminedReason.IsEmpty());
			if (Case.Posture == NexaOccupant::EPosture::SitDownImpact)
			{
				bImpactRefused = true;
			}
			if (Case.Posture == NexaOccupant::EPosture::LeanBack)
			{
				bLeanBackRefused = true;
			}
		}
	}
	UTEST_TRUE(TEXT("some cases are derivable"), Derived > 0);
	UTEST_TRUE(TEXT("the drop impact is always refused"), bImpactRefused);
	UTEST_TRUE(TEXT("leaning back is refused with no declared push"),
	           bLeanBackRefused);
	// 6 people x (impact + lean-back + reach-side + lean-forward) = 24
	UTEST_EQUAL(TEXT("exactly the push and impact cases are refused"),
	            Underdetermined, 24);

	// Now declare a push in the verified article. The push cases become
	// derivable - but the drop impact must STILL be refused, because a
	// declared push says nothing about drop height or seat stiffness.
	NexaDomain::FScenarioRecord Scenario;
	Scenario.Id = TEXT("S-PUSH");
	Scenario.HorizontalForce = 150.0;
	Scenario.ForceHeight = 0.60;
	Scenario.PersonOffset = 0.10;
	Article.Scenarios.Add(Scenario);

	Cases = NexaLoadCases::BuildAllLoadCases(Dataset, MakeSeat(0.60),
	                                         Context, Article, Refusals);
	int32 StillRefused = 0;
	bool bImpactStillRefused = false;
	bool bPushNowDerived = false;
	for (const NexaLoadCases::FDerivedLoadCase& Case : Cases)
	{
		if (Case.Standing != NexaLoadCases::EStanding::Derived)
		{
			++StillRefused;
			if (Case.Posture == NexaOccupant::EPosture::SitDownImpact)
			{
				bImpactStillRefused = true;
			}
		}
		else if (Case.Posture == NexaOccupant::EPosture::LeanBack)
		{
			bPushNowDerived = true;
			UTEST_EQUAL_TOLERANCE(TEXT("it uses the DECLARED push"),
			                      Case.HorizontalForceN, 150.0, 1e-9);
		}
	}
	UTEST_TRUE(TEXT("the push cases are now derivable"), bPushNowDerived);
	UTEST_TRUE(TEXT("the drop impact is STILL refused"),
	           bImpactStillRefused);
	UTEST_EQUAL(TEXT("only the 6 impact cases remain refused"),
	            StillRefused, 6);
	return true;
}

// ---------------------------------------------------------------------
// 5. Governing case: heavier + further out must win, and the ranking must
//    ignore underdetermined cases entirely.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaGoverningCaseTest,
	"NexaStool4D.LoadCases.GoverningCase", OccupantTestFlags)
bool FNexaGoverningCaseTest::RunTest(const FString& Parameters)
{
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	NexaDomain::FArticleRecord Article = MakeTestArticle();
	NexaOccupant::FWorkContext Context;
	TArray<FString> Refusals;
	const TArray<NexaLoadCases::FDerivedLoadCase> Cases =
		NexaLoadCases::BuildAllLoadCases(Dataset, MakeSeat(0.60), Context,
		                                 Article, Refusals);
	const TArray<NexaLoadCases::FGoverningResult> Results =
		NexaLoadCases::ResolveGoverningCases(Cases, Article);

	UTEST_EQUAL(TEXT("one result per verified component"), Results.Num(), 3);
	for (const NexaLoadCases::FGoverningResult& Result : Results)
	{
		UTEST_TRUE(FString::Printf(TEXT("%s resolved"), *Result.ComponentName),
		           Result.bResolved);
		UTEST_FALSE(TEXT("the demand is explained in words"),
		            Result.DemandMeaning.IsEmpty());
		UTEST_TRUE(TEXT("underdetermined cases were skipped, not counted"),
		           Result.CasesSkippedUnderdetermined > 0);
		UTEST_TRUE(TEXT("some cases were considered"),
		           Result.CasesConsidered > 0);
		// the heaviest person perched furthest forward should govern:
		// it is the largest man, and not the upright posture
		UTEST_TRUE(TEXT("the governing case is a large person"),
		           Result.GoverningCaseId.Contains(TEXT("male-p95")));
		UTEST_FALSE(TEXT("upright never governs"),
		            Result.GoverningCaseId.StartsWith(TEXT("UPRIGHT")));
	}
	return true;
}

// ---------------------------------------------------------------------
// 6. Stability: a radius is isotropic and SAYS so; a declared leg layout
//    produces a real minimum, and it must land BETWEEN legs.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaStabilityFieldTest,
	"NexaStool4D.Stability.FieldAndRose", OccupantTestFlags)
bool FNexaStabilityFieldTest::RunTest(const FString& Parameters)
{
	NexaDomain::FArticleRecord Article = MakeTestArticle();
	NexaStability::FLoadedState Load;
	Load.TotalWeightN = 1000.0;
	Load.ComOffsetM = FVector2D::ZeroVector;
	Load.HorizontalForceN = 0.0;
	Load.ForceHeightM = 0.60;

	// --- undeclared layout: a disc ---
	NexaStability::FCasterLayout NoLayout;
	const NexaStability::FStabilityField Disc =
		NexaStability::ComputeStabilityField(Article, Load, NoLayout);
	UTEST_TRUE(TEXT("the field computes"), Disc.bComputed);
	UTEST_TRUE(TEXT("a radius alone is isotropic"), Disc.bIsotropic);
	UTEST_EQUAL(TEXT("360 samples"), Disc.Samples.Num(), 360);
	UTEST_EQUAL(TEXT("no polygon exists"), Disc.SupportPolygonM.Num(), 0);
	UTEST_EQUAL_TOLERANCE(TEXT("no anisotropy at all"), Disc.AnisotropyPct,
	                      0.0, 1e-9);
	// and it must SAY that the weak-direction question is unanswered
	bool bSaysUnanswerable = false;
	for (const FString& Line : Disc.OpenQuestions)
	{
		if (Line.Contains(TEXT("no weak direction to find")))
		{
			bSaysUnanswerable = true;
		}
	}
	UTEST_TRUE(TEXT("it states that no weak direction can be found"),
	           bSaysUnanswerable);

	// --- declared 5-star layout: a polygon with a real weak direction ---
	NexaStability::FCasterLayout Layout;
	Layout.bDeclared = true;
	Layout.LegCount = 5;
	Layout.LegReachM = 0.28;
	Layout.CasterTrailM = 0.02;
	Layout.SwivelDeg = 0.0;
	Layout.Provenance = TEXT("test declaration");

	const NexaStability::FStabilityField Rose =
		NexaStability::ComputeStabilityField(Article, Load, Layout);
	UTEST_FALSE(TEXT("a declared layout is NOT isotropic"),
	            Rose.bIsotropic);
	UTEST_EQUAL(TEXT("five caster contacts"), Rose.SupportPolygonM.Num(), 5);
	UTEST_TRUE(TEXT("there is real anisotropy"), Rose.AnisotropyPct > 1.0);
	UTEST_TRUE(TEXT("the weakest direction is BETWEEN two legs"),
	           Rose.bMinIsBetweenLegs);
	UTEST_TRUE(TEXT("the weak direction is weaker than the strong one"),
	           Rose.MinMarginNm < Rose.MaxMarginNm);
	UTEST_TRUE(TEXT("it is labelled declared context"),
	           Rose.GeometrySource.Contains(TEXT("DECLARED CONTEXT")));

	// the minimum support distance must be at a between-legs direction
	const NexaStability::FDirectionSample& MinSample =
		Rose.Samples[int32(Rose.MinDirectionDeg)];
	for (const NexaStability::FDirectionSample& Sample : Rose.Samples)
	{
		UTEST_TRUE(TEXT("no sample beats the reported minimum"),
		           Sample.MarginNm >= MinSample.MarginNm - 1e-9);
	}

	// --- swivelling the casters inward must SHRINK the polygon ---
	const NexaStability::FStabilityField Worst =
		NexaStability::ComputeStabilityField(Article, Load,
		                                     Layout.WorstSwivel());
	UTEST_TRUE(TEXT("casters swivelled inward reduce the margin"),
	           Worst.MinMarginNm < Rose.MinMarginNm);
	return true;
}

// ---------------------------------------------------------------------
// 7. Travel sweep: one height is not an envelope, and the sweep must find
//    the governing combination.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTravelSweepTest,
	"NexaStool4D.Motion.TravelSweep", OccupantTestFlags)
bool FNexaTravelSweepTest::RunTest(const FString& Parameters)
{
	NexaDomain::FArticleRecord Article = MakeTestArticle();
	NexaOccupant::FAnthropometryDataset Dataset = MakeTestDataset();
	NexaOccupant::FWorkContext Context;
	Context.bDeclared = true;
	Context.BenchHeightM = 0.90;
	Context.WorkDistanceM = 0.45;
	NexaStability::FCasterLayout Layout;

	// undeclared travel must REFUSE, not silently examine one height
	NexaMotion::FTravelRange NoTravel;
	const NexaMotion::FSweepResult Refused = NexaMotion::SweepTravel(
		Article, Dataset, Context, NoTravel, Layout);
	UTEST_FALSE(TEXT("an undeclared travel is refused"), Refused.bComputed);
	UTEST_TRUE(TEXT("the refusal explains itself"),
	           Refused.RefusalReason.Contains(TEXT("not an envelope")));
	UTEST_EQUAL(TEXT("no points were examined"), Refused.Points.Num(), 0);

	// declared travel
	NexaMotion::FTravelRange Travel;
	Travel.bDeclared = true;
	Travel.MinSeatZM = 0.45;
	Travel.MaxSeatZM = 0.70;
	Travel.Steps = 6;
	Travel.Provenance = TEXT("test declaration");

	const NexaMotion::FSweepResult Sweep = NexaMotion::SweepTravel(
		Article, Dataset, Context, Travel, Layout);
	UTEST_TRUE(TEXT("the sweep computes"), Sweep.bComputed);
	// 6 heights x 6 people x 7 activities
	UTEST_EQUAL(TEXT("every combination is examined"), Sweep.Points.Num(),
	            6 * 6 * 7);
	UTEST_TRUE(TEXT("a governing combination is found"),
	           Sweep.bGoverningFound);
	UTEST_TRUE(TEXT("the governing seat height is inside the travel"),
	           Sweep.GoverningSeatZM >= Travel.MinSeatZM - 1e-9
	           && Sweep.GoverningSeatZM <= Travel.MaxSeatZM + 1e-9);

	// pass bands: the answer is a range, not a yes/no
	UTEST_TRUE(TEXT("pass bands are reported"), Sweep.PassBands.Num() >= 2);
	bool bFoundFeetBand = false;
	for (const NexaMotion::FPassBand& Band : Sweep.PassBands)
	{
		if (Band.CheckName.Contains(TEXT("Feet reach")))
		{
			bFoundFeetBand = true;
			UTEST_TRUE(TEXT("somebody's feet reach somewhere in the travel"),
			           Band.bAnyPass);
			// the lowest seat height must be where feet reach best
			UTEST_TRUE(TEXT("the passing band starts low in the travel"),
			           Band.LowestPassingSeatZM < 0.55);
		}
	}
	UTEST_TRUE(TEXT("the feet band exists"), bFoundFeetBand);

	// the travel is declared context and must be labelled as such
	bool bSaysDeclared = false;
	for (const FString& Line : Sweep.OpenQuestions)
	{
		if (Line.Contains(TEXT("DECLARED context")))
		{
			bSaysDeclared = true;
		}
	}
	UTEST_TRUE(TEXT("the travel is labelled declared"), bSaysDeclared);
	return true;
}

// ---------------------------------------------------------------------
// 8. The timeline: staleness must propagate transitively, cycles must be
//    refused, and a past moment must show what was believed THEN.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDesignTimelineTest,
	"NexaStool4D.History.StalenessPropagation", OccupantTestFlags)
bool FNexaDesignTimelineTest::RunTest(const FString& Parameters)
{
	NexaHistory::FDesignTimeline Timeline;
	FString Error;

	Timeline.DeclareInput(TEXT("bench_height"), TEXT("bench is 900 mm"), 100);
	Timeline.DeclareInput(TEXT("seat_height"), TEXT("seat is 600 mm"), 100);

	// a chain: seat height -> elbow finding -> posture advice
	UTEST_TRUE(TEXT("first conclusion"),
	           Timeline.AddConclusion(
		           TEXT("elbow_fit"), TEXT("her elbow is 68 mm below the "
		                                   "bench"),
		           { TEXT("bench_height"), TEXT("seat_height") }, 110,
		           Error));
	UTEST_TRUE(TEXT("second conclusion depends on the first"),
	           Timeline.AddConclusion(
		           TEXT("posture_advice"),
		           TEXT("she works with raised shoulders"),
		           { TEXT("elbow_fit") }, 120, Error));
	UTEST_TRUE(TEXT("an independent conclusion"),
	           Timeline.AddConclusion(
		           TEXT("floor_choice"), TEXT("glides suit this floor"),
		           { TEXT("floor_type") }, 130, Error));

	// a conclusion with no dependencies is refused: it could never go stale
	UTEST_FALSE(TEXT("a dependency-free conclusion is refused"),
	            Timeline.AddConclusion(TEXT("floating"), TEXT("something"),
	                                   {}, 140, Error));
	UTEST_TRUE(TEXT("and it says why"),
	           Error.Contains(TEXT("never be found stale")));

	// self-dependency is refused
	UTEST_FALSE(TEXT("self-dependency is refused"),
	            Timeline.AddConclusion(TEXT("loop"), TEXT("x"),
	                                   { TEXT("loop") }, 150, Error));
	UTEST_TRUE(TEXT("and it says why"), Error.Contains(TEXT("itself")));

	// A THIRD level of the chain is legitimate and must be ACCEPTED: it
	// depends on posture_advice, which depends on elbow_fit. Nothing
	// depends on it, so no cycle exists. This is the case that must not be
	// confused with a cycle - and it makes the staleness test three levels
	// deep instead of two.
	UTEST_TRUE(TEXT("a legitimate third level is accepted"),
	           Timeline.AddConclusion(
		           TEXT("shoulder_strain"),
		           TEXT("raised shoulders all day will tire her"),
		           { TEXT("posture_advice") }, 150, Error));

	// Re-using an existing id is refused. This is what structurally
	// prevents a cycle from ever being built: ids are unique, the log is
	// append-only, and a fresh id has no dependents, so a new conclusion
	// can never be reached from its own dependencies.
	UTEST_FALSE(TEXT("re-using an id is refused"),
	            Timeline.AddConclusion(TEXT("elbow_fit"), TEXT("z"),
	                                   { TEXT("bench_height") }, 160,
	                                   Error));
	UTEST_TRUE(TEXT("it points at recomputation instead"),
	           Error.Contains(TEXT("recomputation")));
	UTEST_TRUE(TEXT("the graph is acyclic"), Timeline.IsAcyclic());

	NexaHistory::EConclusionState State2;
	UTEST_EQUAL(TEXT("nothing is stale yet"),
	            Timeline.CountInState(NexaHistory::EConclusionState::Stale),
	            0);

	// change the seat height: elbow_fit AND posture_advice must go stale,
	// floor_choice must not
	const int32 Marked = Timeline.ChangeInput(
		TEXT("seat_height"), TEXT("seat raised to 660 mm"), 200);
	// three levels deep: elbow_fit -> posture_advice -> shoulder_strain
	UTEST_EQUAL(TEXT("three conclusions were invalidated, transitively"),
	            Marked, 3);
	UTEST_EQUAL(TEXT("three are now stale"),
	            Timeline.CountInState(NexaHistory::EConclusionState::Stale),
	            3);
	UTEST_TRUE(TEXT("the third level went stale too"),
	           Timeline.StateAt(TEXT("shoulder_strain"), 300, State2)
	           && State2 == NexaHistory::EConclusionState::Stale);

	NexaHistory::EConclusionState State;
	UTEST_TRUE(TEXT("elbow_fit has a state now"),
	           Timeline.StateAt(TEXT("elbow_fit"), 300, State));
	UTEST_TRUE(TEXT("elbow_fit is stale now"),
	           State == NexaHistory::EConclusionState::Stale);
	UTEST_TRUE(TEXT("posture_advice is stale now (transitive)"),
	           Timeline.StateAt(TEXT("posture_advice"), 300, State)
	           && State == NexaHistory::EConclusionState::Stale);
	UTEST_TRUE(TEXT("floor_choice is untouched"),
	           Timeline.StateAt(TEXT("floor_choice"), 300, State)
	           && State == NexaHistory::EConclusionState::Fresh);

	// scrub BACK before the change: it was believed then
	UTEST_TRUE(TEXT("at t=150 elbow_fit was believed"),
	           Timeline.StateAt(TEXT("elbow_fit"), 150, State)
	           && State == NexaHistory::EConclusionState::Fresh);
	// and before it existed at all, there is no state
	UTEST_FALSE(TEXT("at t=105 it did not exist"),
	            Timeline.StateAt(TEXT("elbow_fit"), 105, State));

	// the past view must say "believed at the time, now known out of date"
	const TArray<FString> Past = Timeline.HumanLinesAt(150);
	bool bSaysBelievedThen = false;
	for (const FString& Line : Past)
	{
		if (Line.Contains(TEXT("believed at the time")))
		{
			bSaysBelievedThen = true;
		}
	}
	UTEST_TRUE(TEXT("the past view is honest about what is now wrong"),
	           bSaysBelievedThen);

	// the change event records exactly what it knocked over
	bool bFoundChange = false;
	for (const NexaHistory::FDesignEvent& Event : Timeline.Events())
	{
		if (Event.Kind == NexaHistory::EEventKind::InputChanged)
		{
			bFoundChange = true;
			UTEST_EQUAL(TEXT("the event names all three casualties"),
			            Event.Invalidated.Num(), 3);
		}
	}
	UTEST_TRUE(TEXT("the change is on the record"), bFoundChange);
	return true;
}

// ---------------------------------------------------------------------
// 9. The shipped dataset, if present, must be usable and honest. If it is
//    absent the test PASSES with a note - the application is required to
//    work without it.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaShippedDatasetTest,
	"NexaStool4D.Occupant.ShippedDataset", OccupantTestFlags)
bool FNexaShippedDatasetTest::RunTest(const FString& Parameters)
{
	const FString Path = NexaOccupant::DefaultDatasetPath();
	NexaOccupant::FAnthropometryDataset Dataset;
	FString Error;
	if (!NexaOccupant::LoadAnthropometryFromFile(Path, Dataset, Error))
	{
		AddInfo(FString::Printf(
			TEXT("no shipped dataset at %s (%s) - the application is "
			     "required to run without one, so this is not a failure"),
			*Path, *Error));
		return true;
	}

	UTEST_TRUE(TEXT("it loaded"), Dataset.bLoaded);
	UTEST_FALSE(TEXT("it carries a citation"), Dataset.Citation.IsEmpty());
	UTEST_FALSE(TEXT("it carries a population caveat"),
	            Dataset.PopulationCaveat.IsEmpty());
	UTEST_TRUE(TEXT("it was cross-checked between two copies"),
	           Dataset.Copies.Num() >= 2);
	UTEST_TRUE(TEXT("the cross-check agreed"),
	           Dataset.CrossCheckResult.Equals(TEXT("AGREE")));
	UTEST_EQUAL(TEXT("every required measure is present for men"),
	            Dataset.Male.Num(),
	            NexaOccupant::RequiredMeasureKeys().Num());
	UTEST_EQUAL(TEXT("every required measure is present for women"),
	            Dataset.Female.Num(),
	            NexaOccupant::RequiredMeasureKeys().Num());

	// every person in the standard population must resolve, and the numbers
	// must be physically possible for a human being
	for (const NexaOccupant::FPopulationMember& Person
	     : NexaOccupant::StandardPopulation())
	{
		NexaOccupant::FBodyDimensions Body;
		UTEST_TRUE(FString::Printf(TEXT("%s resolves"), *Person.HumanLabel),
		           NexaOccupant::ResolveDimensions(Dataset, Person.Sex,
		                                           Person.Percentile, Body,
		                                           Error));
		UTEST_TRUE(TEXT("a plausible stature"),
		           Body.StatureM > 1.2 && Body.StatureM < 2.2);
		UTEST_TRUE(TEXT("a plausible knee-to-floor height"),
		           Body.PoplitealHeightM > 0.25
		           && Body.PoplitealHeightM < 0.60);
		UTEST_TRUE(TEXT("a plausible weight"),
		           Body.WeightKg > 35.0 && Body.WeightKg < 200.0);
		UTEST_TRUE(TEXT("the shoulder is below the head"),
		           Body.HeadToShoulderDropM() > 0.15
		           && Body.HeadToShoulderDropM() < 0.45);
		UTEST_TRUE(TEXT("a plausible functional reach"),
		           Body.ThumbTipReachM > 0.55
		           && Body.ThumbTipReachM < 1.05);
	}
	return true;
}

// ---------------------------------------------------------------------
// 10. The new overlays must not be mistaken for evidence by the render
//     check. This test exists because they WERE: the first stability rose
//     used a green curve and a yellow-orange highlight, and the render
//     check counted them as force-arrow and stability-ring pixels. The
//     drawing had contaminated the instrument that measures the drawing.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOverlayPaletteTest,
	"NexaStool4D.Projection.OverlayPaletteIsDisjoint", OccupantTestFlags)
bool FNexaOverlayPaletteTest::RunTest(const FString& Parameters)
{
	// first: the predicates must actually match the evidence colours they
	// are supposed to find, or this test proves nothing
	UTEST_TRUE(TEXT("the green predicate finds the force arrow"),
	           NexaProjection::RenderCheckIsGreen(
		           NexaProjection::EvidenceArrowColor));
	UTEST_TRUE(TEXT("the yellow predicate finds the stability ring"),
	           NexaProjection::RenderCheckIsYellow(
		           NexaProjection::EvidenceRingColor));
	UTEST_TRUE(TEXT("the cyan predicate finds the article COM"),
	           NexaProjection::RenderCheckIsCyan(
		           NexaProjection::EvidenceArticleComColor));
	UTEST_TRUE(TEXT("the magenta predicate finds the combined COM"),
	           NexaProjection::RenderCheckIsMagenta(
		           NexaProjection::EvidenceCombinedComColor));

	// now: NO new overlay colour may satisfy ANY of them
	for (const TPair<FString, FColor>& Entry
	     : NexaProjection::NonReservedOverlayColors())
	{
		UTEST_FALSE(FString::Printf(
			            TEXT("%s must not read as the force arrow"),
			            *Entry.Key),
		            NexaProjection::RenderCheckIsGreen(Entry.Value));
		UTEST_FALSE(FString::Printf(
			            TEXT("%s must not read as the stability ring"),
			            *Entry.Key),
		            NexaProjection::RenderCheckIsYellow(Entry.Value));
		UTEST_FALSE(FString::Printf(
			            TEXT("%s must not read as the article COM"),
			            *Entry.Key),
		            NexaProjection::RenderCheckIsCyan(Entry.Value));
		UTEST_FALSE(FString::Printf(
			            TEXT("%s must not read as the combined COM"),
			            *Entry.Key),
		            NexaProjection::RenderCheckIsMagenta(Entry.Value));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
