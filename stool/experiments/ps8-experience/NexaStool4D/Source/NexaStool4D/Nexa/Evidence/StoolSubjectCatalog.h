// NEXA EVIDENCE - the stool domain's visible subjects. Walls 2 and 3.
//
// One entry for every thing a human can see in the view, with the category
// that says how much it may be trusted. The ids are the SAME strings the
// scene puts in its component tags, so a click resolves straight into this
// catalogue with nothing in between to get out of step.
//
// It never invents: a subject's measurements are references to evidence ids
// the evidence catalogue holds, and the presentation shell is declared as
// carrying no dimensions at all.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaSubjectCatalog.h"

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
	class FStoolSubjectCatalog final : public NexaCore::ISubjectCatalog
	{
	public:
		void Build(const NexaDomain::FEvidencePackage* Package,
		           const NexaOccupant::FWorkContext* Context,
		           const NexaOccupant::FAnthropometryDataset* Anthropometry);

		virtual const TArray<NexaCore::FSubjectHandle>& Subjects()
			const override
		{
			return List;
		}

		bool IsBuilt() const { return bBuilt; }

	private:
		TArray<NexaCore::FSubjectHandle> List;
		bool bBuilt = false;

		void Add(const FString& Id, const FString& Name,
		         const TArray<FString>& Terms, const FString& WhatItIs,
		         NexaCore::ESubjectCategory Category,
		         const FString& PartOf, const TArray<FString>& EvidenceIds,
		         const FString& Provenance, bool bClickable);
	};
}
