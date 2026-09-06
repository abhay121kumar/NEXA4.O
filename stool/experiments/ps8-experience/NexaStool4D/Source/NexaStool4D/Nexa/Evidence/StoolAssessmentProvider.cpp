#include "Nexa/Evidence/StoolAssessmentProvider.h"

#include "Domain/StoolRecords.h"
#include "Occupant/Anthropometry.h"

namespace NexaEvidence
{

using NexaCore::EEvidenceStanding;
using NexaCore::FAssessment;

void FStoolAssessmentProvider::Bind(
	const NexaDomain::FEvidencePackage* InPackage,
	const NexaOccupant::FWorkContext* InContext,
	const NexaOccupant::FAnthropometryDataset* InAnthropometry)
{
	Package = InPackage;
	Context = InContext;
	Anthropometry = InAnthropometry;
}

TArray<FAssessment> FStoolAssessmentProvider::Assess() const
{
	static const NexaOccupant::FWorkContext EmptyContext;
	return AssessInternal(Context ? *Context : EmptyContext);
}

bool FStoolAssessmentProvider::AssessWith(
	const NexaCore::FId& AdjustableId, double ProposedValue,
	TArray<FAssessment>& OutAssessments, FString& OutError) const
{
	// the ONLY adjustable this domain currently declares. Anything else is
	// a refusal, not a guess.
	if (!AdjustableId.Equals(TEXT("EV-FOOTRING-HEIGHT"),
	                         ESearchCase::IgnoreCase))
	{
		OutError = FString::Printf(
			TEXT("'%s' is not an adjustable quantity in this domain"),
			*AdjustableId);
		return false;
	}
	if (!Context || !Context->bFootringDeclared)
	{
		OutError = TEXT("no footring is declared, so its height cannot be "
		                "proposed");
		return false;
	}
	NexaOccupant::FWorkContext Proposed = *Context;
	Proposed.FootringHeightM = ProposedValue;
	OutAssessments = AssessInternal(Proposed);
	return true;
}

TArray<FAssessment> FStoolAssessmentProvider::AssessInternal(
	const NexaOccupant::FWorkContext& EffectiveContext) const
{
	TArray<FAssessment> Assessments;

	// ---- the seat, from the VERIFIED article ------------------------
	NexaOccupant::FSeatGeometry Seat;
	if (Package)
	{
		Seat.SeatTopZM = Package->Baseline.SeatTopZ;
		Seat.SupportRadiusM = Package->Baseline.SupportRadius;
		for (const NexaDomain::FComponentRecord& Component
		     : Package->Baseline.Components)
		{
			if (Component.Name.Equals(TEXT("seat"),
			                          ESearchCase::CaseSensitive))
			{
				Seat.SeatRadiusM = Component.Radius;
			}
		}
	}

	// ---- the smallest user, from the sourced dataset -----------------
	NexaOccupant::FBodyDimensions Small;
	FString ResolveError;
	const bool bBodyOk = Anthropometry
		&& NexaOccupant::ResolveDimensions(*Anthropometry, TEXT("female"), 5,
		                                   Small, ResolveError);

	// ================= AS-STABILITY ===================================
	{
		FAssessment Assessment;
		Assessment.AssessmentId = TEXT("AS-STABILITY");
		Assessment.Question =
			TEXT("does the stool keep its frozen stability margin above the "
			     "contract threshold?");
		Assessment.ConcernsEvidenceIds = { TEXT("EV-WORST-MARGIN"),
		                                   TEXT("EV-MARGIN-THRESHOLD") };
		if (Package && Package->StabilityAnchors.Num() > 0)
		{
			double Worst = Package->StabilityAnchors[0].MarginNm;
			FString WorstId = Package->StabilityAnchors[0].Id;
			for (const NexaDomain::FScenarioAnchor& Anchor
			     : Package->StabilityAnchors)
			{
				if (Anchor.MarginNm < Worst)
				{
					Worst = Anchor.MarginNm;
					WorstId = Anchor.Id;
				}
			}
			Assessment.bComputable = true;
			Assessment.bSatisfied = Worst >= Package->MarginThresholdNm;
			Assessment.Finding = FString::Printf(
				TEXT("worst frozen margin %.3f N.m against threshold %.1f "
				     "N.m (scenario %s); the frozen anchors do not depend on "
				     "the footring"),
				Worst, Package->MarginThresholdNm, *WorstId);
			Assessment.BasedOnEvidenceIds = Assessment.ConcernsEvidenceIds;
			Assessment.WeakestInputStanding = EEvidenceStanding::Verified;
		}
		else
		{
			Assessment.NotComputableBecause =
				TEXT("the verified evidence package is not loaded");
		}
		Assessments.Add(Assessment);
	}

	// ================= AS-FEET-SUPPORT ================================
	{
		FAssessment Assessment;
		Assessment.AssessmentId = TEXT("AS-FEET-SUPPORT");
		Assessment.Question =
			TEXT("are the smallest user's feet supported when seated?");
		Assessment.ConcernsEvidenceIds = { TEXT("EV-SEAT-HEIGHT"),
		                                   TEXT("EV-SMALLEST-KNEE-HEIGHT"),
		                                   TEXT("EV-FOOTRING-HEIGHT") };
		if (!Package || !(Seat.SeatTopZM > 0.0))
		{
			Assessment.NotComputableBecause =
				TEXT("no verified seat height");
		}
		else if (!bBodyOk)
		{
			Assessment.NotComputableBecause = TEXT(
				"no sourced body dimensions, so there is no person to check");
		}
		else
		{
			const NexaOccupant::FSeatedPosture Posture =
				NexaOccupant::SolvePosture(NexaOccupant::EPosture::Upright,
				                           Small, Seat, EffectiveContext);
			Assessment.bComputable = Posture.bSolved;
			if (!Posture.bSolved)
			{
				Assessment.NotComputableBecause = Posture.RefusalReason;
			}
			else
			{
				const NexaOccupant::FOccupantFit Fit =
					NexaOccupant::EvaluateFit(Posture, Small, Seat,
					                          EffectiveContext);
				Assessment.bSatisfied = Posture.bFeetTakeLoad;
				if (Fit.bFeetReachKnown && Fit.FeetReachGapMm >= 0.0)
				{
					Assessment.Finding = FString::Printf(
						TEXT("her feet reach the floor with %.0f mm to "
						     "spare"), Fit.FeetReachGapMm);
				}
				else if (Posture.bFeetTakeLoad)
				{
					Assessment.Finding =
						TEXT("her feet do not reach the floor but the "
						     "footring catches them");
				}
				else
				{
					Assessment.Finding = FString::Printf(
						TEXT("her feet hang unsupported (floor %.0f mm away"
						     "%s)"),
						Fit.bFeetReachKnown ? -Fit.FeetReachGapMm : 0.0,
						EffectiveContext.bFootringDeclared
							? *FString::Printf(
								TEXT("; the footring is %.0f mm too low"),
								Fit.bFootringKnown ? -Fit.FootringGapMm
								                   : 0.0)
							: TEXT("; no footring is declared"));
				}
				Assessment.BasedOnEvidenceIds = {
					TEXT("EV-SEAT-HEIGHT"), TEXT("EV-SMALLEST-KNEE-HEIGHT") };
				Assessment.WeakestInputStanding =
					EffectiveContext.bFootringDeclared
						? EEvidenceStanding::Declared
						: EEvidenceStanding::Verified;

				// A footring declared with no usable radius is a ring that
				// cannot support anything; proposing a height for it would
				// be proposing a repair that cannot work. The test probe
				// exposed exactly this: the gate refused support at radius
				// zero while the repair still recommended raising it.
				const bool bFootringUsable =
					EffectiveContext.bFootringDeclared
					&& EffectiveContext.FootringRadiusM > 0.0;
				if (!Assessment.bSatisfied
					&& EffectiveContext.bFootringDeclared
					&& !bFootringUsable)
				{
					Assessment.Finding += TEXT(" [the declared footring has "
					                           "no usable radius, so no "
					                           "height would help]");
				}
				if (!Assessment.bSatisfied && bFootringUsable)
				{
					// the repair is a CONFIGURATION: set the footring where
					// her soles actually hang. Derived from two measured
					// quantities; the derivation is recorded in words.
					Assessment.AdjustableTargetId =
						TEXT("EV-FOOTRING-HEIGHT");
					Assessment.bRequiredValueDerived = true;
					Assessment.RequiredValue =
						Seat.SeatTopZM - Small.PoplitealHeightM;
					Assessment.RequiredValueUnit = TEXT("m");
					Assessment.RequiredValueDerivation = FString::Printf(
						TEXT("seat height %.3f m minus her knee-to-floor "
						     "height %.3f m = %.3f m, where her soles "
						     "actually hang"),
						Seat.SeatTopZM, Small.PoplitealHeightM,
						Assessment.RequiredValue);
				}
			}
		}
		Assessments.Add(Assessment);
	}

	// ================= AS-ELBOW-BENCH =================================
	{
		FAssessment Assessment;
		Assessment.AssessmentId = TEXT("AS-ELBOW-BENCH");
		Assessment.Question =
			TEXT("does the smallest user's elbow land at the bench?");
		Assessment.ConcernsEvidenceIds = { TEXT("EV-BENCH-HEIGHT"),
		                                   TEXT("EV-SMALLEST-ELBOW-REST") };
		if (!EffectiveContext.bDeclared
			|| !(EffectiveContext.BenchHeightM > 0.0))
		{
			Assessment.NotComputableBecause =
				TEXT("no bench height has been declared");
		}
		else if (!bBodyOk || !Package)
		{
			Assessment.NotComputableBecause =
				TEXT("body dimensions or the verified seat are missing");
		}
		else
		{
			const double ElbowZ = Seat.SeatTopZM + Small.ElbowRestHeightM;
			const double DeltaMm =
				(ElbowZ - EffectiveContext.BenchHeightM) * 1000.0;
			Assessment.bComputable = true;
			Assessment.bSatisfied = FMath::Abs(DeltaMm) <= 25.0;
			Assessment.Finding = FString::Printf(
				TEXT("her elbow sits %+.0f mm relative to the bench "
				     "(within 25 mm counts as level)"), DeltaMm);
			Assessment.BasedOnEvidenceIds = Assessment.ConcernsEvidenceIds;
			Assessment.WeakestInputStanding = EEvidenceStanding::Declared;
			if (!Assessment.bSatisfied)
			{
				// repairable only by seat height - and the catalogue says
				// the seat's travel is ABSENT, so there is NO adjustable
				// target: this failing finding leads to modification or
				// investigation, never to a fabricated adjustment
				Assessment.bRequiredValueDerived = true;
				Assessment.RequiredValue =
					EffectiveContext.BenchHeightM - Small.ElbowRestHeightM;
				Assessment.RequiredValueUnit = TEXT("m");
				Assessment.RequiredValueDerivation = FString::Printf(
					TEXT("bench %.3f m minus her elbow rest height %.3f m = "
					     "required seat height %.3f m; the article declares "
					     "no seat adjustment range"),
					EffectiveContext.BenchHeightM, Small.ElbowRestHeightM,
					Assessment.RequiredValue);
			}
		}
		Assessments.Add(Assessment);
	}

	return Assessments;
}

} // namespace NexaEvidence
