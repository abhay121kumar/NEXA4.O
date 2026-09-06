#include "Nexa/Core/NexaSpatialReference.h"

#include "Algo/Sort.h"

namespace NexaCore
{

bool FViewSnapshot::Matches(const FViewSnapshot& Other,
                            double AngleToleranceDeg,
                            double DistanceToleranceUu) const
{
	// Yaw wraps, so 359.9 and 0.1 are the same view.
	auto AngleClose = [AngleToleranceDeg](double A, double B)
	{
		double Delta = FMath::Fmod(FMath::Abs(A - B), 360.0);
		if (Delta > 180.0)
		{
			Delta = 360.0 - Delta;
		}
		return Delta <= AngleToleranceDeg;
	};
	return AngleClose(YawDeg, Other.YawDeg)
		&& AngleClose(PitchDeg, Other.PitchDeg)
		&& AngleClose(FovDeg, Other.FovDeg)
		&& FMath::Abs(DistanceUu - Other.DistanceUu) <= DistanceToleranceUu
		&& FMath::Abs(TargetXUu - Other.TargetXUu) <= DistanceToleranceUu
		&& FMath::Abs(TargetYUu - Other.TargetYUu) <= DistanceToleranceUu
		&& FMath::Abs(TargetZUu - Other.TargetZUu) <= DistanceToleranceUu
		&& ViewportWidth == Other.ViewportWidth
		&& ViewportHeight == Other.ViewportHeight;
}

const TCHAR* StrokeKindName(EStrokeKind Kind)
{
	switch (Kind)
	{
	case EStrokeKind::Point: return TEXT("POINT");
	case EStrokeKind::Lasso: return TEXT("LASSO");
	}
	return TEXT("POINT");
}

bool PointInPolygon(const TArray<FStrokePoint>& Polygon,
                    const FStrokePoint& Point)
{
	const int32 Count = Polygon.Num();
	if (Count < 3)
	{
		return false;
	}
	// On-edge counts as inside: the human drew their line through that
	// pixel, so excluding it would be a surprise they cannot see.
	for (int32 Index = 0, Prev = Count - 1; Index < Count;
	     Prev = Index++)
	{
		const FStrokePoint& A = Polygon[Prev];
		const FStrokePoint& B = Polygon[Index];
		const double Cross = (B.X - A.X) * (Point.Y - A.Y)
			- (B.Y - A.Y) * (Point.X - A.X);
		const double Along = (Point.X - A.X) * (Point.X - B.X)
			+ (Point.Y - A.Y) * (Point.Y - B.Y);
		if (FMath::Abs(Cross) < 1e-12 && Along <= 1e-12)
		{
			return true;
		}
	}
	bool bInside = false;
	for (int32 Index = 0, Prev = Count - 1; Index < Count;
	     Prev = Index++)
	{
		const FStrokePoint& A = Polygon[Prev];
		const FStrokePoint& B = Polygon[Index];
		if ((B.Y > Point.Y) != (A.Y > Point.Y))
		{
			const double T = (Point.Y - B.Y) / (A.Y - B.Y);
			if (Point.X < B.X + T * (A.X - B.X))
			{
				bInside = !bInside;
			}
		}
	}
	return bInside;
}

double PolygonArea(const TArray<FStrokePoint>& Polygon)
{
	if (Polygon.Num() < 3)
	{
		return 0.0;
	}
	double Twice = 0.0;
	for (int32 Index = 0, Prev = Polygon.Num() - 1;
	     Index < Polygon.Num(); Prev = Index++)
	{
		Twice += Polygon[Prev].X * Polygon[Index].Y
			- Polygon[Index].X * Polygon[Prev].Y;
	}
	return FMath::Abs(Twice) * 0.5;
}

bool PolygonBounds(const TArray<FStrokePoint>& Polygon,
                   FStrokePoint& OutMin, FStrokePoint& OutMax)
{
	if (Polygon.Num() == 0)
	{
		return false;
	}
	OutMin = OutMax = Polygon[0];
	for (const FStrokePoint& Point : Polygon)
	{
		OutMin.X = FMath::Min(OutMin.X, Point.X);
		OutMin.Y = FMath::Min(OutMin.Y, Point.Y);
		OutMax.X = FMath::Max(OutMax.X, Point.X);
		OutMax.Y = FMath::Max(OutMax.Y, Point.Y);
	}
	return true;
}

FStrokePoint PolygonCentroid(const TArray<FStrokePoint>& Polygon)
{
	FStrokePoint Centre;
	if (Polygon.Num() == 0)
	{
		return Centre;
	}
	// The area centroid is undefined for a zero-area stroke, so the mean
	// of the points is used there - which is what a human means by "the
	// middle of what I drew" for a tap or a straight line anyway.
	const double Area = PolygonArea(Polygon);
	if (Area < 1e-12)
	{
		for (const FStrokePoint& Point : Polygon)
		{
			Centre.X += Point.X;
			Centre.Y += Point.Y;
		}
		Centre.X /= double(Polygon.Num());
		Centre.Y /= double(Polygon.Num());
		return Centre;
	}
	double Cx = 0.0, Cy = 0.0, Twice = 0.0;
	for (int32 Index = 0, Prev = Polygon.Num() - 1;
	     Index < Polygon.Num(); Prev = Index++)
	{
		const double Cross = Polygon[Prev].X * Polygon[Index].Y
			- Polygon[Index].X * Polygon[Prev].Y;
		Twice += Cross;
		Cx += (Polygon[Prev].X + Polygon[Index].X) * Cross;
		Cy += (Polygon[Prev].Y + Polygon[Index].Y) * Cross;
	}
	if (FMath::Abs(Twice) < 1e-12)
	{
		return Centre;
	}
	Centre.X = Cx / (3.0 * Twice);
	Centre.Y = Cy / (3.0 * Twice);
	return Centre;
}

bool ClassifyStroke(const TArray<FStrokePoint>& Points,
                    EStrokeKind& OutKind, FString& OutWhyNot)
{
	if (Points.Num() == 0)
	{
		OutWhyNot = TEXT("there were no points in that stroke, so there is "
		                 "nothing for me to read");
		return false;
	}
	OutKind = PolygonArea(Points) >= MinLassoArea
		? EStrokeKind::Lasso
		: EStrokeKind::Point;
	return true;
}

FSpatialResolution ResolveSpatialReference(
	const TArray<FSubjectTally>& Tallies, int32 SamplesTaken,
	int32 SamplesThatHitNothing)
{
	FSpatialResolution Resolution;
	int32 Hits = 0;
	for (const FSubjectTally& Tally : Tallies)
	{
		Hits += FMath::Max(0, Tally.Samples);
	}
	if (Hits <= 0)
	{
		Resolution.bNothingThere = true;
		Resolution.Note = SamplesTaken > 0
			? TEXT("nothing I hold evidence about is inside what you drew")
			: TEXT("that stroke covered no part of the view I could sample");
		return Resolution;
	}
	for (const FSubjectTally& Tally : Tallies)
	{
		if (Tally.Samples <= 0 || Tally.SubjectId.IsEmpty())
		{
			continue;
		}
		FSpatialCandidate Candidate;
		Candidate.SubjectId = Tally.SubjectId;
		Candidate.Samples = Tally.Samples;
		Candidate.Occupancy = double(Tally.Samples) / double(Hits);
		// A caller that cannot say how much of the subject is visible
		// gets occupancy alone - never a made-up enclosure of 1.0, which
		// would turn "I do not know" into "I am certain".
		Candidate.Enclosure = Tally.OwnSamplesTotal > 0
			? FMath::Min(1.0, double(Tally.OwnSamplesInside)
				               / double(Tally.OwnSamplesTotal))
			: 0.0;
		Candidate.Coverage =
			FMath::Max(Candidate.Occupancy, Candidate.Enclosure);
		Candidate.Confidence = Candidate.Coverage;
		Candidate.CentreOffset = Tally.CentreOffset;
		Candidate.Layer = Tally.Layer;
		Resolution.Candidates.Add(Candidate);
	}
	Algo::Sort(Resolution.Candidates,
	           [](const FSpatialCandidate& A, const FSpatialCandidate& B)
	           {
		           if (A.Coverage != B.Coverage)
		           {
			           return A.Coverage > B.Coverage;
		           }
		           // a stable, stated tie-break so the same stroke always
		           // reads the same way - and it is alphabetical, NOT
		           // "whichever one we can act on"
		           return A.SubjectId < B.SubjectId;
	           });
	if (Resolution.Candidates.Num() == 0)
	{
		Resolution.bNothingThere = true;
		Resolution.Note = TEXT("nothing I hold evidence about is inside "
		                       "what you drew");
		return Resolution;
	}
	// LAYERS FIRST. If the stroke caught anything from the ANNOTATION
	// layer - a marker, a measured ring, a computed result drawn on top
	// - then the human was pointing at an annotation, because that is
	// what annotations are for. The geometry underneath is what the
	// annotation is ABOUT, not a rival reading of the same gesture.
	//
	// Within that layer the ordinary rules then apply: exactly one thing
	// genuinely present resolves, several still ASK.
	{
		int32 TopLayer = LayerSubstance;
		for (const FSpatialCandidate& Candidate : Resolution.Candidates)
		{
			if (Candidate.Coverage >= PresentAtAll)
			{
				TopLayer = FMath::Max(TopLayer, Candidate.Layer);
			}
		}
		if (TopLayer > LayerSubstance)
		{
			TArray<FSpatialCandidate> OnTop;
			for (const FSpatialCandidate& Candidate
			     : Resolution.Candidates)
			{
				if (Candidate.Layer == TopLayer
					&& Candidate.Coverage >= PresentAtAll)
				{
					OnTop.Add(Candidate);
				}
			}
			if (OnTop.Num() == 1)
			{
				Resolution.Candidates = OnTop;
				Resolution.bResolved = true;
				Resolution.Note = FString::Printf(
					TEXT("it is the only marked-up thing inside what you "
					     "drew (%.0f%% of it)"),
					OnTop[0].Enclosure > OnTop[0].Occupancy
						? OnTop[0].Enclosure * 100.0
						: OnTop[0].Occupancy * 100.0);
				return Resolution;
			}
			if (OnTop.Num() > 1)
			{
				// several annotations inside: ask between THOSE, and do
				// not clutter the question with the geometry behind them
				Resolution.Candidates = OnTop;
				Resolution.bAmbiguous = true;
				Resolution.Note = FString::Printf(
					TEXT("what you drew covers %d marked-up things, so I "
					     "will not choose for you"), OnTop.Num());
				return Resolution;
			}
		}
	}

	// SPECIFICITY: did the human draw right around exactly one thing?
	// That is an unambiguous act of pointing even when a larger thing
	// behind it fills more of the loop.
	int32 CompletelyEnclosed = 0;
	int32 EnclosedIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Resolution.Candidates.Num(); ++Index)
	{
		const FSpatialCandidate& Candidate = Resolution.Candidates[Index];
		if (Candidate.Enclosure < CompleteEnclosure)
		{
			continue;
		}
		// enclosed AND aimed at. A marker that merely fell inside the
		// loop, off to one side, is incidental - see the recorded
		// failure where exactly that took a loop drawn around the
		// footring.
		if (Candidate.CentreOffset >= 0.0
			&& Candidate.CentreOffset > CentredEnough)
		{
			continue;
		}
		++CompletelyEnclosed;
		if (EnclosedIndex == INDEX_NONE)
		{
			EnclosedIndex = Index;
		}
	}
	// ... and nothing ELSE may be substantially enclosed. A loop around
	// one thing that also wraps most of another is not a clear act of
	// pointing at either, however the two happen to rank.
	int32 SubstantiallyEnclosed = 0;
	for (const FSpatialCandidate& Candidate : Resolution.Candidates)
	{
		if (Candidate.Enclosure >= SubstantialEnclosure)
		{
			++SubstantiallyEnclosed;
		}
	}
	if (CompletelyEnclosed == 1 && SubstantiallyEnclosed <= 1)
	{
		// move it to the front so the caller's "best first" holds, then
		// report it as the reference
		if (EnclosedIndex != 0)
		{
			Resolution.Candidates.Swap(0, EnclosedIndex);
		}
		Resolution.bResolved = true;
		Resolution.Note = FString::Printf(
			TEXT("you drew right around it (%.0f%% of it is inside your "
			     "stroke, and it is the only thing you enclosed)"),
			Resolution.Candidates[0].Enclosure * 100.0);
		return Resolution;
	}

	const FSpatialCandidate& Leader = Resolution.Candidates[0];
	const bool bRunnerUpTooClose =
		Resolution.Candidates.Num() > 1
		&& (Leader.Coverage - Resolution.Candidates[1].Coverage)
			   < RunnerUpMargin;
	if (Leader.Coverage >= ClearCoverageFloor && !bRunnerUpTooClose)
	{
		Resolution.bResolved = true;
		// say WHICH way it read the pointing, because "you drew right
		// around it" and "your loop is full of it" are different
		// observations and the human can check either one
		Resolution.Note = Leader.Enclosure >= Leader.Occupancy
			? FString::Printf(
				  TEXT("you drew around %.0f%% of it"),
				  Leader.Enclosure * 100.0)
			: FString::Printf(
				  TEXT("%.0f%% of what you drew is that one"),
				  Leader.Occupancy * 100.0);
		return Resolution;
	}
	// Being ahead is not being chosen. NEXA asks.
	Resolution.bAmbiguous = true;
	Resolution.Note = Resolution.Candidates.Num() > 1
		? FString::Printf(
			  TEXT("what you drew covers more than one thing (%.0f%% and "
			       "%.0f%%), so I will not choose for you"),
			  Leader.Coverage * 100.0,
			  Resolution.Candidates[1].Coverage * 100.0)
		: FString::Printf(
			  TEXT("only %.0f%% of what you drew is that one, which is "
			       "not enough for me to be sure"),
			  Leader.Coverage * 100.0);
	return Resolution;
}

} // namespace NexaCore
