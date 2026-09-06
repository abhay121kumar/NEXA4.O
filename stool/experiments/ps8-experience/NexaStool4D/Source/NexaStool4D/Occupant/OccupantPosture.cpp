#include "Occupant/OccupantPosture.h"

namespace NexaOccupant
{

namespace
{
	// Posture shape parameters. These are NOT body dimensions - they are how
	// far the body shifts in each named activity, expressed as fractions of
	// the person's OWN measured segments, so they scale with the person and
	// no absolute millimetre is authored here.
	struct FPostureShape
	{
		// how far forward the hip sits, as a fraction of thigh length
		// (0 = fully back on the seat, 0.5 = perched on the front edge)
		double HipForwardFractionOfThigh;
		// torso lean from vertical, radians, applied at the hip
		double TorsoLeanRad;
		// fraction of body weight carried by the SEAT (the rest goes to the
		// feet or, when standing, entirely to the feet)
		double SeatWeightFraction;
		// dynamic amplification on the vertical force
		double DynamicFactor;
		bool bStandingOnSeat;
	};

	constexpr double DegToRad = UE_DOUBLE_PI / 180.0;

	FPostureShape ShapeFor(EPosture Posture)
	{
		switch (Posture)
		{
		case EPosture::Upright:
			return { 0.10,  0.0 * DegToRad, 1.00, 1.0, false };
		case EPosture::LeanForwardToWork:
			return { 0.25, 30.0 * DegToRad, 0.85, 1.0, false };
		case EPosture::PerchFrontEdge:
			return { 0.50, 15.0 * DegToRad, 0.60, 1.0, false };
		case EPosture::ReachSide:
			return { 0.30, 25.0 * DegToRad, 0.85, 1.0, false };
		case EPosture::StandOnSeat:
			return { 0.30,  0.0 * DegToRad, 0.00, 1.0, true  };
		case EPosture::SitDownImpact:
			// The person is landing. The 1.0 factor here is a PLACEHOLDER
			// that is never used as a result: the load-case factory marks
			// this case Underdetermined because a real dynamic factor needs
			// a measured drop height and seat stiffness, neither of which
			// this application has.
			return { 0.10,  0.0 * DegToRad, 1.00, 1.0, false };
		case EPosture::LeanBack:
			return { 0.05, -15.0 * DegToRad, 1.00, 1.0, false };
		default:
			return { 0.10, 0.0, 1.00, 1.0, false };
		}
	}
}

const TCHAR* PostureName(EPosture Posture)
{
	switch (Posture)
	{
	case EPosture::Upright:           return TEXT("UPRIGHT");
	case EPosture::LeanForwardToWork: return TEXT("LEAN_FORWARD_TO_WORK");
	case EPosture::PerchFrontEdge:    return TEXT("PERCH_FRONT_EDGE");
	case EPosture::ReachSide:         return TEXT("REACH_SIDE");
	case EPosture::StandOnSeat:       return TEXT("STAND_ON_SEAT");
	case EPosture::SitDownImpact:     return TEXT("SIT_DOWN_IMPACT");
	case EPosture::LeanBack:          return TEXT("LEAN_BACK");
	default:                          return TEXT("UNKNOWN");
	}
}

const TCHAR* PostureHumanText(EPosture Posture)
{
	switch (Posture)
	{
	case EPosture::Upright:
		return TEXT("sitting back, weight centred");
	case EPosture::LeanForwardToWork:
		return TEXT("leaning in over the work");
	case EPosture::PerchFrontEdge:
		return TEXT("perched on the front edge of the seat");
	case EPosture::ReachSide:
		return TEXT("twisting to reach sideways");
	case EPosture::StandOnSeat:
		return TEXT("standing on the seat to reach up");
	case EPosture::SitDownImpact:
		return TEXT("dropping down into the seat");
	case EPosture::LeanBack:
		return TEXT("leaning back away from the work");
	default:
		return TEXT("unknown activity");
	}
}

const TArray<EPosture>& AllPostures()
{
	static TArray<EPosture> Postures;
	if (Postures.Num() == 0)
	{
		Postures.Add(EPosture::Upright);
		Postures.Add(EPosture::LeanForwardToWork);
		Postures.Add(EPosture::PerchFrontEdge);
		Postures.Add(EPosture::ReachSide);
		Postures.Add(EPosture::StandOnSeat);
		Postures.Add(EPosture::SitDownImpact);
		Postures.Add(EPosture::LeanBack);
	}
	return Postures;
}

FSeatedPosture SolvePosture(EPosture Posture, const FBodyDimensions& Body,
                            const FSeatGeometry& Seat,
                            const FWorkContext& Context)
{
	FSeatedPosture Result;
	Result.Posture = Posture;

	if (!Body.bResolved)
	{
		Result.RefusalReason =
			TEXT("no body dimensions resolved for this person");
		return Result;
	}
	if (!(Seat.SeatTopZM > 0.0) || !(Seat.SeatRadiusM > 0.0))
	{
		Result.RefusalReason =
			TEXT("the verified article gives no usable seat height or radius");
		return Result;
	}

	const FPostureShape Shape = ShapeFor(Posture);
	const double ThighM = Body.ButtockPoplitealLengthM;

	// ---- lower body -------------------------------------------------
	// The hip sits ON the seat surface, offset forward by a fraction of the
	// person's own thigh length, clamped so it can never leave the seat.
	const double MaxHipForward = FMath::Max(0.0, Seat.SeatRadiusM * 0.9);
	const double HipForwardM = FMath::Min(
		Shape.HipForwardFractionOfThigh * ThighM, MaxHipForward);

	if (Shape.bStandingOnSeat)
	{
		// standing: the feet are on the seat, the body rises from there
		Result.FootM = FVector(HipForwardM, 0.0, Seat.SeatTopZM);
		Result.AnkleM = Result.FootM + FVector(0.0, 0.0, 0.05);
		Result.KneeM = FVector(HipForwardM, 0.0,
		                       Seat.SeatTopZM + Body.KneeHeightSittingM);
		Result.HipM = FVector(
			HipForwardM, 0.0,
			Seat.SeatTopZM + (Body.StatureM - Body.SittingHeightM));
		Result.SupportedWeightFraction = 0.0;
		Result.SeatContactLengthM = 0.0;
		Result.bFeetTakeLoad = true;
		Result.WeightCentreM = FVector(HipForwardM, 0.0, Seat.SeatTopZM);
	}
	else
	{
		Result.HipM = FVector(HipForwardM, 0.0, Seat.SeatTopZM);
		// The thigh runs forward, horizontal, at the seat surface. Its
		// length is her measured buttock-to-back-of-knee dimension, so the
		// knee lands where her own thigh puts it.
		const double KneeX = HipForwardM + ThighM;
		Result.KneeM = FVector(KneeX, 0.0, Seat.SeatTopZM);

		// The lower leg hangs VERTICALLY from the knee - the ankle is
		// directly below it, never diagonally out to one side. Its length is
		// (knee underside to floor) minus (floor to ankle joint): both are
		// measured, so the segment is derived, not chosen.
		const double LowerLegM = FMath::Max(
			0.05, Body.PoplitealHeightM - Body.AnkleHeightM);
		const double AnkleZIfHanging =
			Seat.SeatTopZM - LowerLegM;
		// The height at which her soles hang, computed as ONE expression:
		// seat minus knee-to-floor. The assessment provider derives the
		// required footring height with this exact formula, so the check
		// here must use the identical expression - the ankle-relative
		// derivation is the same algebra but NOT the same floating-point
		// value, and a footring set exactly at the derived height failed
		// support by one bit until the two were unified.
		const double SoleHangZ = Seat.SeatTopZM - Body.PoplitealHeightM;

		if (SoleHangZ <= 0.0)
		{
			// the lower leg is long enough to stand on the floor
			Result.AnkleM = FVector(KneeX, 0.0, Body.AnkleHeightM);
			Result.bFeetTakeLoad = true;
		}
		else if (FootringSupports(Context, SoleHangZ))
		{
			Result.AnkleM = FVector(
				FMath::Max(KneeX, Context.FootringRadiusM), 0.0,
				Context.FootringHeightM + Body.AnkleHeightM);
			Result.bFeetTakeLoad = true;
		}
		else
		{
			Result.AnkleM = FVector(KneeX, 0.0, AnkleZIfHanging);
			Result.bFeetTakeLoad = false;   // dangling: no load path
		}
		// the foot projects forward of the ankle by her measured foot
		// length, at the height of whatever it is standing on
		Result.FootM = Result.AnkleM
			+ FVector(Body.FootLengthM * 0.75, 0.0, -Body.AnkleHeightM);

		// Weight split: the declared fraction is only achievable if the feet
		// actually have something to push against. Dangling feet carry
		// nothing, so ALL the weight returns to the seat - which is exactly
		// why a too-high stool raises seat pressure.
		Result.SupportedWeightFraction =
			Result.bFeetTakeLoad ? Shape.SeatWeightFraction : 1.0;

		// contact length: the part of the thigh still over the seat
		const double SeatFrontFromHip = Seat.SeatRadiusM - HipForwardM;
		Result.SeatContactLengthM =
			FMath::Clamp(SeatFrontFromHip + Seat.SeatRadiusM, 0.0, ThighM);
		Result.WeightCentreM = FVector(
			HipForwardM + Result.SeatContactLengthM * 0.25, 0.0,
			Seat.SeatTopZM);
	}

	// ---- upper body -------------------------------------------------
	// head top and eye come straight from seated measurements; the shoulder
	// is derived from the head-top-to-shoulder drop (see the header)
	// Hip-to-head-top is the person's sitting height in BOTH cases: seated,
	// the hip is at the seat pan and sitting height is measured from there;
	// standing on the seat, the hip was already placed at
	// (stature - sitting height) above the feet, so adding sitting height
	// again lands the head at exactly stature above the feet.
	const double UprightHeadTopZ = Result.HipM.Z + Body.SittingHeightM;
	const double UprightShoulderZ =
		UprightHeadTopZ - Body.HeadToShoulderDropM();

	// lean rotates the torso about the hip
	const double TorsoLengthM =
		FMath::Max(0.05, UprightShoulderZ - Result.HipM.Z);
	const double LeanSin = FMath::Sin(Shape.TorsoLeanRad);
	const double LeanCos = FMath::Cos(Shape.TorsoLeanRad);
	Result.ShoulderM = FVector(Result.HipM.X + TorsoLengthM * LeanSin, 0.0,
	                           Result.HipM.Z + TorsoLengthM * LeanCos);
	const double HeadLengthM =
		FMath::Max(0.0, UprightHeadTopZ - UprightShoulderZ);
	Result.HeadM = Result.ShoulderM
		+ FVector(HeadLengthM * LeanSin, 0.0, HeadLengthM * LeanCos);

	// The arm: the upper arm hangs from the shoulder and the forearm reaches
	// forward. The elbow height is NOT a chosen fraction of anything - it is
	// her measured elbow rest height above the seat, which is the same
	// measurement the bench comparison uses. Using it here means the drawn
	// elbow and the elbow finding on screen can never disagree.
	const double ForearmM = Body.ForearmHandLengthM;
	double ReachDirX = 1.0;
	double ReachDirY = 0.0;
	if (Posture == EPosture::ReachSide)
	{
		ReachDirX = 0.0;
		ReachDirY = 1.0;
	}
	const double ElbowZ = Shape.bStandingOnSeat
		? Result.ShoulderM.Z - Body.ShoulderElbowLengthM
		: Seat.SeatTopZM + Body.ElbowRestHeightM;
	// the upper arm leans with the torso, so the elbow tracks the shoulder
	Result.ElbowM = FVector(Result.ShoulderM.X, 0.0, ElbowZ);
	// the forearm reaches horizontally toward the work
	Result.HandM = Result.ElbowM
		+ FVector(ReachDirX * ForearmM, ReachDirY * ForearmM, 0.0);

	// the lean shifts where the weight bears, forward of the hip
	if (!Shape.bStandingOnSeat)
	{
		Result.WeightCentreM.X += TorsoLengthM * LeanSin * 0.5;
	}

	// ---- facing ------------------------------------------------------
	// Everything above is solved in a body-local frame where the person
	// faces +X. The verified article is three coaxial cylinders and is
	// rotationally symmetric, so it declares no facing at all - which means
	// the facing is a PRESENTATION convention, not evidence. The
	// presentation backrest sits at +Y, so the person must face -Y to have
	// her back against it. One rotation applied to every joint at the end,
	// rather than a facing term smeared through the solver.
	//
	// Nothing physical changes: every lever arm used downstream is the
	// distance from the stool axis, and rotating about that axis leaves all
	// of those distances identical.
	auto FaceAwayFromBackrest = [](FVector& Point)
	{
		const double LocalX = Point.X;
		const double LocalY = Point.Y;
		Point.X = LocalY;     // local +Y (her left) -> world +X
		Point.Y = -LocalX;    // local +X (forward)  -> world -Y
	};
	FaceAwayFromBackrest(Result.HipM);
	FaceAwayFromBackrest(Result.KneeM);
	FaceAwayFromBackrest(Result.AnkleM);
	FaceAwayFromBackrest(Result.FootM);
	FaceAwayFromBackrest(Result.ShoulderM);
	FaceAwayFromBackrest(Result.ElbowM);
	FaceAwayFromBackrest(Result.HandM);
	FaceAwayFromBackrest(Result.HeadM);
	FaceAwayFromBackrest(Result.WeightCentreM);

	Result.bSolved = true;
	return Result;
}

bool FootringSupports(const FWorkContext& Context, double HangingFootZ)
{
	// the footring only helps if it sits at (within the stated physical
	// contact tolerance) or above where the foot would otherwise hang
	return Context.bFootringDeclared
		&& Context.FootringHeightM >= HangingFootZ - KContactToleranceM
		&& Context.FootringRadiusM > 0.0;
}

FOccupantFit EvaluateFit(const FSeatedPosture& Posture,
                         const FBodyDimensions& Body,
                         const FSeatGeometry& Seat,
                         const FWorkContext& Context)
{
	FOccupantFit Fit;
	if (!Posture.bSolved || !Body.bResolved)
	{
		Fit.OpenQuestions.Add(TEXT("nothing can be said about fit: the "
		                           "occupant could not be placed"));
		return Fit;
	}
	Fit.bEvaluated = true;

	// 1. do the feet reach the floor?
	Fit.bFeetReachKnown = true;
	Fit.FeetReachGapMm =
		(Body.PoplitealHeightM - Seat.SeatTopZM) * 1000.0;
	if (Fit.FeetReachGapMm >= 0.0)
	{
		Fit.HumanLines.Add(FString::Printf(
			TEXT("Feet reach the floor (%.0f mm of room to spare)."),
			Fit.FeetReachGapMm));
	}
	else
	{
		Fit.HumanLines.Add(FString::Printf(
			TEXT("Feet do NOT reach the floor - %.0f mm short."),
			-Fit.FeetReachGapMm));
	}

	// 2. does a footring catch the feet?
	if (Context.bFootringDeclared)
	{
		Fit.bFootringKnown = true;
		const double HangingFootZ =
			FMath::Max(0.0, Seat.SeatTopZM - Body.PoplitealHeightM);
		Fit.FootringGapMm =
			(Context.FootringHeightM - HangingFootZ) * 1000.0;
		Fit.HumanLines.Add(Fit.FootringGapMm >= 0.0
			? FString::Printf(
				TEXT("The footring catches her feet (%.0f mm above where "
				     "they hang)."), Fit.FootringGapMm)
			: FString::Printf(
				TEXT("The footring is %.0f mm too LOW to catch her feet."),
				-Fit.FootringGapMm));
	}
	else if (Fit.FeetReachGapMm < 0.0)
	{
		Fit.OpenQuestions.Add(
			TEXT("her feet do not reach the floor and no footring has been "
			     "declared - declare a footring height to answer this"));
	}

	// 3. does the elbow land at the bench?
	if (Context.bDeclared && Context.BenchHeightM > 0.0)
	{
		Fit.bElbowKnown = true;
		const double ElbowZ = Seat.SeatTopZM + Body.ElbowRestHeightM;
		Fit.ElbowToBenchMm = (ElbowZ - Context.BenchHeightM) * 1000.0;
		if (FMath::Abs(Fit.ElbowToBenchMm) <= 25.0)
		{
			Fit.HumanLines.Add(FString::Printf(
				TEXT("Her elbow lands level with the bench (%+.0f mm)."),
				Fit.ElbowToBenchMm));
		}
		else if (Fit.ElbowToBenchMm < 0.0)
		{
			Fit.HumanLines.Add(FString::Printf(
				TEXT("Her elbow sits %.0f mm BELOW the bench - she works "
				     "with raised shoulders."), -Fit.ElbowToBenchMm));
		}
		else
		{
			Fit.HumanLines.Add(FString::Printf(
				TEXT("Her elbow sits %.0f mm ABOVE the bench - she works "
				     "with bent wrists."), Fit.ElbowToBenchMm));
		}

		// thigh clearance under the bench: thigh_clearance is measured
		// directly as seat surface to the top of the thigh, so no
		// difference of two other measures is needed
		const double ThighTopZ = Seat.SeatTopZM + Body.ThighClearanceM;
		const double ClearanceMm =
			(Context.BenchHeightM - ThighTopZ) * 1000.0;
		Fit.HumanLines.Add(ClearanceMm >= 0.0
			? FString::Printf(
				TEXT("Her thighs clear the underside of the bench by "
				     "%.0f mm."), ClearanceMm)
			: FString::Printf(
				TEXT("Her thighs FOUL the bench by %.0f mm."),
				-ClearanceMm));
	}
	else
	{
		Fit.OpenQuestions.Add(
			TEXT("no bench height has been declared, so nothing can be said "
			     "about her elbow or thigh clearance"));
	}

	// 4. seat depth against the thigh
	Fit.SeatDepthGapMm =
		(Seat.SeatRadiusM * 2.0 - Body.ButtockPoplitealLengthM) * 1000.0;
	Fit.HumanLines.Add(Fit.SeatDepthGapMm > 0.0
		? FString::Printf(
			TEXT("The seat is %.0f mm deeper than her thigh - the front "
			     "edge presses behind her knee."), Fit.SeatDepthGapMm)
		: FString::Printf(
			TEXT("The seat is %.0f mm shallower than her thigh."),
			-Fit.SeatDepthGapMm));

	// 5. can she reach the work?
	if (Context.bDeclared && Context.WorkDistanceM > 0.0)
	{
		Fit.bReachKnown = true;
		// How far forward her shoulder sits, measured as horizontal distance
		// from the stool axis. Using the radial distance rather than one
		// coordinate keeps this correct whichever way the occupant faces -
		// the stool is rotationally symmetric, so only the distance means
		// anything.
		const double ShoulderOutM =
			FVector2D(Posture.ShoulderM.X, Posture.ShoulderM.Y).Size();
		const double ShoulderToWorkM =
			FMath::Abs(Context.WorkDistanceM - ShoulderOutM);
		Fit.ReachGapMm =
			(Body.ThumbTipReachM - ShoulderToWorkM) * 1000.0;
		Fit.HumanLines.Add(Fit.ReachGapMm >= 0.0
			? FString::Printf(
				TEXT("She can reach the work (%.0f mm of reach left)."),
				Fit.ReachGapMm)
			: FString::Printf(
				TEXT("She CANNOT reach the work - %.0f mm short."),
				-Fit.ReachGapMm));
		Fit.OpenQuestions.Add(
			TEXT("reach is compared in the horizontal plane only; work far "
			     "above or below her shoulder needs less reach than this "
			     "check assumes"));
	}
	else
	{
		Fit.OpenQuestions.Add(
			TEXT("no distance to the work has been declared, so reach "
			     "cannot be checked"));
	}

	return Fit;
}

FSeatPressure ComputeSeatPressure(const FSeatedPosture& Posture,
                                  const FBodyDimensions& Body,
                                  const FSeatGeometry& Seat,
                                  double GravityMs2)
{
	FSeatPressure Pressure;
	if (!Posture.bSolved || !Body.bResolved || !(GravityMs2 > 0.0))
	{
		return Pressure;
	}
	if (Posture.SupportedWeightFraction <= 0.0
		|| Posture.SeatContactLengthM <= 0.0)
	{
		// standing on the seat: the contact is the soles, not the buttocks,
		// and this application has no foot contact area measure. Say so.
		Pressure.Limitations.Add(
			TEXT("no seat pressure in this activity: her weight is on her "
			     "feet, and this application has no measured sole contact "
			     "area"));
		return Pressure;
	}

	Pressure.NormalForceN =
		Body.WeightKg * GravityMs2 * Posture.SupportedWeightFraction;

	// contact patch: an ellipse of her measured seated hip breadth by the
	// length of thigh actually over the seat
	const double SemiWidthM = Body.HipBreadthSittingM * 0.5;
	const double SemiLengthM = Posture.SeatContactLengthM * 0.5;
	Pressure.ContactAreaM2 = UE_DOUBLE_PI * SemiWidthM * SemiLengthM;
	if (!(Pressure.ContactAreaM2 > 0.0))
	{
		return Pressure;
	}
	Pressure.MeanPressureKPa =
		Pressure.NormalForceN / Pressure.ContactAreaM2 / 1000.0;
	Pressure.bComputed = true;

	// The three things this number is not. These travel WITH the number.
	Pressure.Limitations.Add(
		TEXT("this is the MEAN pressure over the contact patch; peak "
		     "pressure under the sit bones is higher and is not computed - "
		     "that needs soft-tissue modelling this application does not "
		     "have"));
	Pressure.Limitations.Add(
		TEXT("rigid contact: no foam compression is modelled, so a padded "
		     "seat will measure lower than this"));
	Pressure.Limitations.Add(
		TEXT("NO COMFORT JUDGEMENT is made from this number - there is no "
		     "sourced comfort criterion in this application"));
	return Pressure;
}

} // namespace NexaOccupant
