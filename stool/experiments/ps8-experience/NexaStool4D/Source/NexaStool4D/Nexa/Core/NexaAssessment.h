// NEXA CORE - assessments: how the core asks a domain "is this satisfied?"
// CP4.
//
// The reasoner must establish gaps, derive routes and expose consequences
// without knowing what a stool is. The catalogue (CP2) gave it QUANTITIES;
// this interface gives it JUDGEMENTS-WITH-PROVENANCE:
//
//   an assessment is one named question the domain can check against its own
//   records - satisfied, unsatisfied, or not computable - with the evidence
//   ids it rests on, and, when unsatisfied, what value of which adjustable
//   quantity would satisfy it and how that value was derived.
//
// The domain also answers WHAT-IF: the same assessments recomputed with one
// adjustable quantity set to a proposed value. That is where consequences
// come from - not canned text, but the domain's own model re-run. The stool
// implementation reuses the occupant/fit machinery that already exists,
// which is exactly the reuse CP4 requires.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaEvidenceCatalog.h"

namespace NexaCore
{
	struct FAssessment
	{
		FId AssessmentId;              // stable, e.g. "AS-FEET-REACH"
		FString Question;              // in plain words
		// which evidence handles this assessment is ABOUT, so the reasoner
		// can tie it to what the human referred to
		TArray<FId> ConcernsEvidenceIds;

		bool bComputable = false;      // false: a decisive fact is missing
		FString NotComputableBecause;
		bool bSatisfied = false;
		FString Finding;               // the result, in plain words

		TArray<FId> BasedOnEvidenceIds;
		EEvidenceStanding WeakestInputStanding = EEvidenceStanding::Absent;

		// when unsatisfied and repairable by configuration:
		FId AdjustableTargetId;        // which handle could be set
		bool bRequiredValueDerived = false;
		double RequiredValue = 0.0;
		FString RequiredValueUnit;
		FString RequiredValueDerivation;   // how, in words, for the record
	};

	class IAssessmentProvider
	{
	public:
		virtual ~IAssessmentProvider() = default;

		// every assessment the domain can currently state, computed fresh
		virtual TArray<FAssessment> Assess() const = 0;

		// the same assessments with ONE adjustable quantity proposed to a
		// new value. Used for consequences and for constraint checking.
		// False when the id is unknown or not adjustable.
		virtual bool AssessWith(const FId& AdjustableId, double ProposedValue,
		                        TArray<FAssessment>& OutAssessments,
		                        FString& OutError) const = 0;
	};

	// INDEPENDENT recomputation (CP6, corrected). An implementation of this
	// interface must NOT call the assessment provider or share its
	// calculation code path: it goes back to the FROZEN INPUTS (the verified
	// package, the sourced dataset) and re-derives the requirement with its
	// own arithmetic. Formulas may be shared on paper - code paths may not.
	// The verifier requires the production model and this recomputation to
	// AGREE before any proposed value can be accepted; a disagreement
	// between them is itself a rejection, whichever of the two is wrong.
	class IIndependentCheck
	{
	public:
		virtual ~IIndependentCheck() = default;

		// Re-derives the required value for the (assessment, target) pair
		// from frozen inputs. False with OutError when this pair is not
		// independently checkable - which the verifier treats as
		// RESULT-UNVERIFIABLE, never as a pass.
		virtual bool Recompute(const FId& AssessmentId, const FId& TargetId,
		                       double& OutRequired, FString& OutUnit,
		                       FString& OutDerivation,
		                       FString& OutError) const = 0;
	};
}
