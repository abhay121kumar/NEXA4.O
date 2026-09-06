// NEXA CORE — THE SPATIAL REFERENCE. Checkpoint R2.
//
// What it is for: letting a human point at something they cannot name.
// They draw around it; NEXA works out what they meant, says so, and asks
// when it cannot tell. That is all. A circle is a REFERENCE, never an
// instruction: nothing here forms a purpose, requests authority or
// dispatches anything.
//
// DOMAIN-FREE, and the layering test enforces it. There is no stool, no
// seat, no footring and no person in this file. It knows only:
//   - a stroke, in normalised screen coordinates;
//   - the view it was drawn in;
//   - a tally of which SUBJECT ID each sample of that stroke landed on.
// Who those subjects are is the Evidence layer's business.
//
// Two things are deliberate and worth stating, because they are the
// difference between grounding and guessing:
//
//   1. NORMALISED COORDINATES AND A RECORDED VIEW. The stroke is stored
//      in [0,1] with the yaw, pitch, distance, aim point, field of view
//      and viewport it was drawn in. So it can be replayed, compared
//      against a later view, and shown to have been drawn somewhere
//      else. A reference nobody can replay is not accountable.
//
//   2. RESOLUTION HAPPENS ONCE, AND THE ANSWER IS A SUBJECT. Not a
//      rectangle of pixels. Once the human has been told which thing
//      NEXA understood, the camera may move freely and the reference
//      still means that thing.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	// a point on the screen, 0..1 across and down, so nothing here
	// depends on the window size
	struct FStrokePoint
	{
		double X = 0.0;
		double Y = 0.0;
	};

	// The view a stroke was drawn in. Stored with the stroke so a later
	// camera move can be DETECTED rather than silently ignored.
	struct FViewSnapshot
	{
		double YawDeg = 0.0;
		double PitchDeg = 0.0;
		double DistanceUu = 0.0;
		double TargetXUu = 0.0;
		double TargetYUu = 0.0;
		double TargetZUu = 0.0;
		double FovDeg = 0.0;
		int32 ViewportWidth = 0;
		int32 ViewportHeight = 0;

		// Same view, within a stated tolerance. The tolerance is an
		// argument because "has the camera moved" is a question about
		// what the human would notice, not a floating-point identity.
		bool Matches(const FViewSnapshot& Other,
		             double AngleToleranceDeg = 0.5,
		             double DistanceToleranceUu = 1.0) const;
	};

	enum class EStrokeKind : uint8
	{
		Point,   // a tap: one place on the screen
		Lasso,   // a closed-enough loop with area
	};

	const TCHAR* StrokeKindName(EStrokeKind Kind);

	struct FStrokeRecord
	{
		FId StrokeId;
		EStrokeKind Kind = EStrokeKind::Point;
		TArray<FStrokePoint> Points;
		FString Actor;          // who drew it - never inferred
		FString Utc;            // when
		FViewSnapshot View;     // what they were looking at
		// what NEXA decided it referred to, filled in once and then left
		// alone; empty when nothing could be resolved
		FString ResolvedSubjectId;
		double ResolvedConfidence = 0.0;
		bool bAmbiguous = false;
		FString Note;
	};

	// ---- geometry, pure ------------------------------------------------

	// Even-odd crossing test. A point exactly on an edge counts as
	// INSIDE: the human drew through it, so excluding it would be a
	// surprise they cannot see.
	bool PointInPolygon(const TArray<FStrokePoint>& Polygon,
	                    const FStrokePoint& Point);

	// Unsigned shoelace area, in normalised units (so 1.0 is the whole
	// screen). Fewer than three points has no area.
	double PolygonArea(const TArray<FStrokePoint>& Polygon);

	// Axis-aligned bounds; false when there are no points.
	bool PolygonBounds(const TArray<FStrokePoint>& Polygon,
	                   FStrokePoint& OutMin, FStrokePoint& OutMax);

	FStrokePoint PolygonCentroid(const TArray<FStrokePoint>& Polygon);

	// Below this normalised area a drag is a TAP, not a lasso. Small
	// enough that a deliberate circle around a thin part still counts;
	// large enough that a shaky click does not become a region.
	inline constexpr double MinLassoArea = 0.0004;   // 2% x 2% of screen

	// Classifies what the human actually drew. A stroke with no points is
	// not a stroke at all and is refused, with the reason said out loud
	// rather than silently treated as a tap at the origin.
	bool ClassifyStroke(const TArray<FStrokePoint>& Points,
	                    EStrokeKind& OutKind, FString& OutWhyNot);

	// ---- resolution ----------------------------------------------------

	// What a caller must measure, stated as three counts rather than
	// two, because the two ratios below are taken on DIFFERENT grids and
	// pretending otherwise is how the first two attempts went wrong
	// (both recorded on the R2 ledger):
	//
	//   Samples          - of the samples taken INSIDE the loop, how many
	//                      were this subject. Feeds OCCUPANCY, whose
	//                      denominator is every sample in the loop that
	//                      hit something.
	//   OwnSamplesInside - of the samples taken over THIS SUBJECT's own
	//                      extent, how many fell inside the loop.
	//   OwnSamplesTotal  - how many of that subject's own samples exist
	//                      at all. Feeds ENCLOSURE together with the
	//                      line above.
	//
	// A caller that cannot measure a subject's own extent leaves the
	// last two at zero and gets occupancy alone - never an invented
	// certainty.
	struct FSubjectTally
	{
		FString SubjectId;
		int32 Samples = 0;
		int32 OwnSamplesInside = 0;
		int32 OwnSamplesTotal = 0;
		// How far this subject's middle sits from the middle of the
		// stroke, as a fraction of the stroke's own half-extent. Zero
		// means the human centred their loop on it; one means it is out
		// at the edge of what they drew. Negative means the caller could
		// not measure it.
		//
		// This exists because of a recorded live failure: a single-point
		// annotation is trivially "completely enclosed" by ANY loop that
		// happens to contain it, so specificity alone handed a loop
		// drawn around the footring to a centre-of-mass marker sitting
		// off to one side of it. Enclosing something is only pointing at
		// it if you also aimed at it.
		double CentreOffset = -1.0;
		// WHICH LAYER this subject belongs to. Higher means "drawn on
		// top to be pointed at".
		//
		// This is the architectural answer to two correction cycles that
		// both failed (rule 7, recorded on the R2 ledger). Ratios alone
		// cannot say which of several nested things a person meant, and
		// every attempt to rank them turned on a hair - 0.97 against
		// 0.80 deciding between completely different answers.
		//
		// What was missing is not a better ratio, it is a fact the scene
		// already knows: an ANNOTATION exists in order to be pointed at,
		// and it is drawn on top of the thing it describes. Circling a
		// marker means the marker, not the surface behind it - the same
		// way circling a dimension line in any drawing means the
		// dimension. The Evidence layer supplies the layer number, so
		// this file still knows nothing about stools.
		int32 Layer = 0;
	};

	// The two layers a scene actually has, from the pen's point of view.
	// Named here so both the rule and the callers use the same words.
	inline constexpr int32 LayerSubstance = 0;   // the things themselves
	inline constexpr int32 LayerAnnotation = 1;  // drawn on top, to be
	                                             // pointed at

	struct FSpatialCandidate
	{
		FString SubjectId;
		int32 Samples = 0;
		// HOW MUCH OF THE LOOP IS THIS THING
		double Occupancy = 0.0;
		// HOW MUCH OF THIS THING IS IN THE LOOP
		double Enclosure = 0.0;
		// the better of the two, because they are the two ways a person
		// actually points at something
		double Coverage = 0.0;
		double Confidence = 0.0;   // reported as it is, never inflated
		double CentreOffset = -1.0;
		int32 Layer = 0;
	};

	struct FSpatialResolution
	{
		TArray<FSpatialCandidate> Candidates;   // best first
		bool bResolved = false;      // exactly one thing, clearly
		bool bAmbiguous = false;     // more than one, and NEXA must ask
		bool bNothingThere = false;  // the human circled emptiness
		FString Note;                // in words, for the human
	};

	// THE AMBIGUITY RULE, fixed before any live stroke existed so it
	// cannot be tuned to make a demonstration succeed:
	//   - nothing hit                        -> bNothingThere
	//   - leader's coverage >= 0.60 AND the runner-up is not within 0.25
	//     of it relatively                   -> bResolved
	//   - otherwise                          -> bAmbiguous, and NEXA asks
	// A leader that is merely ahead is NOT a decision. Rounding to it is
	// exactly the "silently picks the nearest convenient target" failure
	// this checkpoint exists to prevent.
	//
	// COVERAGE was corrected on 2026-09-05 after a recorded live failure
	// (see the R2 ledger). It began as occupancy alone - what share of
	// the loop is this thing - and that measure can never identify a
	// thin ring or a single marker, because the solid BEHIND them fills
	// most of the loop however carefully the human draws. So coverage is
	// now the better of two measures:
	//
	//   occupancy = this subject's samples / all samples that hit
	//               something          ("my loop is full of it")
	//   enclosure = this subject's samples inside / its samples anywhere
	//               on screen          ("I drew right around it")
	//
	// Those are the two ways a person points at something, and either is
	// a clear act of pointing. The thresholds below are UNCHANGED and now
	// apply to that score.
	inline constexpr double ClearCoverageFloor = 0.60;
	inline constexpr double RunnerUpMargin = 0.25;

	// SPECIFICITY, the second half of the same correction (2026-09-05).
	// Circling a marker that sits on a large flat thing scores high BOTH
	// ways - the marker is completely enclosed, and the loop is almost
	// entirely the thing behind it - so the rule above called it
	// ambiguous and asked. Asking there is defensible, but it misses
	// what the human actually did: they drew a small loop right around
	// ONE whole thing, which is a more specific act than covering part
	// of a bigger one.
	//
	// So: if EXACTLY ONE candidate is almost completely enclosed, that
	// one is the reference. If two or more are, the human wrapped
	// several things and NEXA still asks - which is exactly what should
	// happen to a big loop thrown over half the scene.
	inline constexpr double CompleteEnclosure = 0.90;

	// ... and it must be the thing the human AIMED at, not something
	// that merely fell inside the loop. Beyond this fraction of the
	// stroke's half-extent from the middle, a fully-enclosed thing is
	// treated as incidental and specificity does not fire for it.
	inline constexpr double CentredEnough = 0.60;

	// ARCHITECTURAL REVIEW, 2026-09-05 (anti-infinite-loop rule 7, after
	// two correction cycles on the same held-out case).
	//
	// What the second cycle showed: a loop drawn around the footring
	// necessarily also contains the lift collar and the column, and each
	// of them is completely enclosed and centred. Which of several
	// nested things a person "meant" is NOT recoverable from geometry -
	// and a rule that ranks them anyway is precisely the "silently picks
	// a convenient target" failure this checkpoint exists to prevent.
	// Worse, the deciding margin was a hair of enclosure: 0.97 against
	// 0.80 chose between two completely different answers.
	//
	// So the rule stops trying. Specificity fires only when ONE thing is
	// clearly enclosed and nothing else is even substantially enclosed.
	// Otherwise NEXA ASKS and lets the human say which one - which the
	// checkpoint's pass condition explicitly allows, and which is the
	// only honest answer to a genuinely ambiguous act of pointing.
	inline constexpr double SubstantialEnclosure = 0.50;

	// A candidate must be genuinely present to be considered at all - a
	// stray sample or two on the edge of a loop is not something the
	// human pointed at.
	inline constexpr double PresentAtAll = 0.15;

	FSpatialResolution ResolveSpatialReference(
		const TArray<FSubjectTally>& Tallies, int32 SamplesTaken,
		int32 SamplesThatHitNothing);
}
