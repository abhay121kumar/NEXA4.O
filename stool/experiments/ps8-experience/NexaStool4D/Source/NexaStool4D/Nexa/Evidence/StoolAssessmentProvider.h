// NEXA EVIDENCE - the stool's assessments. CP4.
//
// The second and last stool-aware file in the loop. It answers the core's
// assessment interface by REUSING the machinery the prototype already
// proved: the occupant posture solver, the fit evaluation, and the frozen
// stability anchors. Nothing here invents a number; everything traces to
// the evidence handles the catalogue already publishes.
//
// The what-if path is the important part: AssessWith re-runs the SAME fit
// evaluation with one adjustable quantity proposed, so a consequence NEXA
// reports is a recomputed finding from the domain model, never canned text.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAssessment.h"
#include "Occupant/OccupantPosture.h"

namespace NexaDomain { struct FEvidencePackage; }
namespace NexaOccupant { struct FAnthropometryDataset; }

namespace NexaEvidence
{
	class FStoolAssessmentProvider final
		: public NexaCore::IAssessmentProvider
	{
	public:
		// Null inputs are legitimate: each missing input turns the
		// assessments that need it into "not computable, because ...",
		// which is what lets the reasoner reach INFORMATION_REQUEST or HOLD
		// honestly.
		void Bind(const NexaDomain::FEvidencePackage* InPackage,
		          const NexaOccupant::FWorkContext* InContext,
		          const NexaOccupant::FAnthropometryDataset* InAnthropometry);

		virtual TArray<NexaCore::FAssessment> Assess() const override;

		virtual bool AssessWith(
			const NexaCore::FId& AdjustableId, double ProposedValue,
			TArray<NexaCore::FAssessment>& OutAssessments,
			FString& OutError) const override;

	private:
		const NexaDomain::FEvidencePackage* Package = nullptr;
		const NexaOccupant::FWorkContext* Context = nullptr;
		const NexaOccupant::FAnthropometryDataset* Anthropometry = nullptr;

		// one implementation serves both Assess and AssessWith, so the
		// current state and the what-if can never be computed differently
		TArray<NexaCore::FAssessment> AssessInternal(
			const NexaOccupant::FWorkContext& EffectiveContext) const;
	};
}
