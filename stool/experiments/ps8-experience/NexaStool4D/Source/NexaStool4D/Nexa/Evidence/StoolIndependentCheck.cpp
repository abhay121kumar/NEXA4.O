#include "Nexa/Evidence/StoolIndependentCheck.h"

#include "Domain/StoolRecords.h"
#include "Occupant/Anthropometry.h"
// OccupantPosture.h is included ONLY for the FWorkContext INPUT struct (the
// declared bench/footring numbers). None of its functions - SolvePosture,
// EvaluateFit, FootringSupports - may be called here: independence is about
// the calculation path, and the VerifierSharesNoExecutorLogic-style source
// scan enforces exactly that on this file.
#include "Occupant/OccupantPosture.h"

namespace NexaEvidence
{

void FStoolIndependentCheck::Bind(
	const NexaDomain::FEvidencePackage* InPackage,
	const NexaOccupant::FWorkContext* InContext,
	const NexaOccupant::FAnthropometryDataset* InAnthropometry)
{
	Package = InPackage;
	Context = InContext;
	Anthropometry = InAnthropometry;
}

bool FStoolIndependentCheck::Recompute(const NexaCore::FId& AssessmentId,
                                       const NexaCore::FId& TargetId,
                                       double& OutRequired, FString& OutUnit,
                                       FString& OutDerivation,
                                       FString& OutError) const
{
	// the frozen inputs, read directly - no provider, no posture solver
	if (!Package)
	{
		OutError = TEXT("no verified package bound");
		return false;
	}
	if (!Anthropometry)
	{
		OutError = TEXT("no dataset bound");
		return false;
	}

	// the smallest user's numbers, straight from the percentile table -
	// this is the INPUT, not the production calculation
	auto FemaleP5 = [this](const TCHAR* Key, double& Out) -> bool
	{
		if (const NexaOccupant::FMeasure* Measure =
			    Anthropometry->Female.Find(Key))
		{
			Out = Measure->P5;
			return true;
		}
		return false;
	};

	if (AssessmentId == TEXT("AS-FEET-SUPPORT")
		&& TargetId == TEXT("EV-FOOTRING-HEIGHT"))
	{
		// frozen formula: the soles of a seated person hang at
		// (seat top) - (popliteal height); a supporting ring sits there
		double Popliteal = 0.0;
		if (!FemaleP5(TEXT("popliteal_height"), Popliteal))
		{
			OutError = TEXT("the dataset carries no popliteal_height");
			return false;
		}
		if (!(Package->Baseline.SeatTopZ > 0.0))
		{
			OutError = TEXT("the package carries no seat height");
			return false;
		}
		OutRequired = Package->Baseline.SeatTopZ - Popliteal;
		OutUnit = TEXT("m");
		OutDerivation = FString::Printf(
			TEXT("independent: seat top %.3f m minus dataset female p5 "
			     "popliteal height %.3f m = %.3f m"),
			Package->Baseline.SeatTopZ, Popliteal, OutRequired);
		return true;
	}

	if (AssessmentId == TEXT("AS-ELBOW-BENCH")
		&& TargetId == TEXT("EV-SEAT-HEIGHT"))
	{
		// frozen formula: elbow lands at the bench when
		// (seat top) + (elbow rest height) = (bench height)
		double ElbowRest = 0.0;
		if (!FemaleP5(TEXT("elbow_rest_height"), ElbowRest))
		{
			OutError = TEXT("the dataset carries no elbow_rest_height");
			return false;
		}
		if (!Context || !Context->bDeclared || !(Context->BenchHeightM > 0.0))
		{
			OutError = TEXT("no declared bench height");
			return false;
		}
		OutRequired = Context->BenchHeightM - ElbowRest;
		OutUnit = TEXT("m");
		OutDerivation = FString::Printf(
			TEXT("independent: bench %.3f m minus dataset female p5 elbow "
			     "rest height %.3f m = %.3f m"),
			Context->BenchHeightM, ElbowRest, OutRequired);
		return true;
	}

	OutError = FString::Printf(
		TEXT("no independent derivation exists for assessment '%s' with "
		     "target '%s' - and without one, no result for it can be "
		     "accepted"), *AssessmentId, *TargetId);
	return false;
}

} // namespace NexaEvidence
