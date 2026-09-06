// L4 Occupant - postures, fit findings, and seat pressure.
//
// A posture is SOLVED from body segment lengths and the stool's verified
// geometry. No joint is hand-placed. The output is deliberately two things:
//
//   FSeatedPosture - where the body actually is, in metres (for drawing and
//                    for deriving load cases);
//   FOccupantFit   - five signed millimetre gaps a non-engineer can read
//                    without training ("her feet are 41 mm short").
//
// The context the stool sits in (bench height, distance to the work,
// footring) is NOT part of the verified article. It arrives as
// FWorkContext, every field flagged as DECLARED, and the screen labels it
// so. Declaring a context is how a question gets answered; pretending a
// declared number was verified is how a project gets lied to.

#pragma once

#include "CoreMinimal.h"
#include "Occupant/Anthropometry.h"

namespace NexaOccupant
{
	enum class EPosture : uint8
	{
		Upright,
		LeanForwardToWork,
		PerchFrontEdge,
		ReachSide,
		StandOnSeat,
		SitDownImpact,
		LeanBack,
	};

	const TCHAR* PostureName(EPosture Posture);
	// what the person is doing, in words the user reads on screen
	const TCHAR* PostureHumanText(EPosture Posture);
	const TArray<EPosture>& AllPostures();

	// Everything about the situation that is NOT in the verified article.
	// bDeclared is false until someone actually declares it; an undeclared
	// context produces named refusals, not default numbers.
	struct FWorkContext
	{
		bool bDeclared = false;
		double BenchHeightM = 0.0;        // floor to work surface
		double WorkDistanceM = 0.0;       // seat centre to the work point
		bool bFootringDeclared = false;
		double FootringHeightM = 0.0;     // floor to footring top
		double FootringRadiusM = 0.0;
		FString Provenance;               // who declared it, and when
	};

	// The stool as the occupant meets it: taken from the VERIFIED article,
	// never declared.
	struct FSeatGeometry
	{
		double SeatTopZM = 0.0;      // floor to seat surface
		double SeatRadiusM = 0.0;
		double SupportRadiusM = 0.0;
	};

	// solved body positions, metres, origin at the stool axis on the floor
	struct FSeatedPosture
	{
		bool bSolved = false;
		FString RefusalReason;
		EPosture Posture = EPosture::Upright;

		FVector HipM = FVector::ZeroVector;
		FVector KneeM = FVector::ZeroVector;
		FVector AnkleM = FVector::ZeroVector;
		FVector FootM = FVector::ZeroVector;
		FVector ShoulderM = FVector::ZeroVector;
		FVector ElbowM = FVector::ZeroVector;
		FVector HandM = FVector::ZeroVector;
		FVector HeadM = FVector::ZeroVector;

		// where the body's weight actually bears, and how much of it
		FVector WeightCentreM = FVector::ZeroVector;
		double SupportedWeightFraction = 0.0;  // 1.0 = all on the seat
		double SeatContactLengthM = 0.0;       // thigh length in contact
		bool bFeetTakeLoad = false;
	};

	// Five findings, each a signed millimetre gap. Negative always means
	// "short of / below"; positive means "beyond / above".
	struct FOccupantFit
	{
		bool bEvaluated = false;

		bool bFeetReachKnown = false;
		double FeetReachGapMm = 0.0;     // <0: feet dangling
		bool bFootringKnown = false;
		double FootringGapMm = 0.0;
		bool bElbowKnown = false;
		double ElbowToBenchMm = 0.0;     // <0: elbow below the bench
		double SeatDepthGapMm = 0.0;     // >0: front edge behind the knee
		bool bReachKnown = false;
		double ReachGapMm = 0.0;         // <0: cannot reach the work

		// one plain sentence per finding, ready to draw
		TArray<FString> HumanLines;
		// what could not be answered, and what would have to be declared
		TArray<FString> OpenQuestions;
	};

	// Pressure is COMPUTED. Comfort is REFUSED - there is no sourced comfort
	// criterion, so this type carries no comfort field at all. It cannot be
	// added by accident.
	struct FSeatPressure
	{
		bool bComputed = false;
		double NormalForceN = 0.0;
		double ContactAreaM2 = 0.0;
		double MeanPressureKPa = 0.0;
		// the three things this number is NOT
		TArray<FString> Limitations;
	};

	// A declared footring only helps if it sits at or above where the foot
	// would otherwise hang. Exposed so the fit evaluation and the posture
	// solver cannot disagree about it.
	// Physical contact tolerance for support questions. A footring 0.1 mm
	// below where a sole hangs supports it exactly as well as one at the
	// same height: soles are not points and neither manufacture nor
	// measurement resolves below this. Without a stated tolerance the gate
	// is an exact floating-point >= - and a derived requirement that sits
	// exactly ON that boundary fails it after one round trip through
	// decimal text (a live run proved it: required 0.330000000000000071,
	// proposed 0.33 parsed as 0.329999999999999960, physically identical).
	inline constexpr double KContactToleranceM = 0.0005;

	bool FootringSupports(const FWorkContext& Context, double HangingFootZ);

	// Solves one posture. Refuses (bSolved=false + reason) when the body is
	// unresolved or the geometry is unusable.
	FSeatedPosture SolvePosture(EPosture Posture,
	                            const FBodyDimensions& Body,
	                            const FSeatGeometry& Seat,
	                            const FWorkContext& Context);

	FOccupantFit EvaluateFit(const FSeatedPosture& Posture,
	                         const FBodyDimensions& Body,
	                         const FSeatGeometry& Seat,
	                         const FWorkContext& Context);

	FSeatPressure ComputeSeatPressure(const FSeatedPosture& Posture,
	                                  const FBodyDimensions& Body,
	                                  const FSeatGeometry& Seat,
	                                  double GravityMs2);
}
