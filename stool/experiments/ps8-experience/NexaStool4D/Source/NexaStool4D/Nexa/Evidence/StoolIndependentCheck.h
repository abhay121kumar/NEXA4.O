// NEXA EVIDENCE - the stool domain's INDEPENDENT recomputation. CP6.
//
// This class never CALLS SolvePosture, EvaluateFit, FootringSupports or the
// assessment provider (a source-scan test enforces it; the posture header is
// included only for the FWorkContext input struct). It reads the frozen
// inputs directly - the verified package's numbers and the dataset's
// percentile table - and re-derives each requirement with its own
// arithmetic. Same frozen formulas on paper; disjoint code path in fact.
// That is the difference between "the verifier re-ran the same function"
// (which repeats the function's bugs) and a second, independent derivation
// (which catches them - either side disagreeing blocks acceptance).

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAssessment.h"

namespace NexaDomain
{
	struct FEvidencePackage;
}
namespace NexaOccupant
{
	struct FWorkContext;
	struct FAnthropometryDataset;
}

namespace NexaEvidence
{
	class FStoolIndependentCheck final : public NexaCore::IIndependentCheck
	{
	public:
		void Bind(const NexaDomain::FEvidencePackage* InPackage,
		          const NexaOccupant::FWorkContext* InContext,
		          const NexaOccupant::FAnthropometryDataset* InAnthropometry);

		virtual bool Recompute(const NexaCore::FId& AssessmentId,
		                       const NexaCore::FId& TargetId,
		                       double& OutRequired, FString& OutUnit,
		                       FString& OutDerivation,
		                       FString& OutError) const override;

	private:
		const NexaDomain::FEvidencePackage* Package = nullptr;
		const NexaOccupant::FWorkContext* Context = nullptr;
		const NexaOccupant::FAnthropometryDataset* Anthropometry = nullptr;
	};
}
