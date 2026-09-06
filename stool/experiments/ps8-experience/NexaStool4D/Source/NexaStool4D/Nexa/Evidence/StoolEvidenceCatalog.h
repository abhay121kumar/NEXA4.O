// NEXA EVIDENCE - the stool domain, exposed through the core's interface.
//
// This file is where domain knowledge is ALLOWED to live. It is the only
// place in the NEXA loop that knows a stool has a seat, that a bench has a
// height, or that a person has a popliteal height.
//
// It reads the already-verified PS8 records, the declared workstation
// context and the sourced anthropometry, and publishes them as
// FEvidenceHandle values with the right standing on each: VERIFIED for
// custody-checked article geometry, DECLARED for the workstation context,
// DERIVED for anything computed, ABSENT for what is genuinely not known.
//
// The core never sees any of these types. Swap this class for another
// domain's catalogue and the loop is unchanged - that is the test of whether
// the boundary is real.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaEvidenceCatalog.h"

namespace NexaDomain { struct FEvidencePackage; }
namespace NexaOccupant { struct FWorkContext; struct FAnthropometryDataset; }

namespace NexaEvidence
{
	class FStoolEvidenceCatalog final : public NexaCore::IEvidenceCatalog
	{
	public:
		// Builds the handle set from whatever is actually available. Any
		// input that is missing produces ABSENT handles rather than being
		// silently omitted, because "we never asked" and "we asked and there
		// is nothing" are different situations and the human deserves to see
		// which one applies.
		void Build(const NexaDomain::FEvidencePackage* Package,
		           const NexaOccupant::FWorkContext* Context,
		           const NexaOccupant::FAnthropometryDataset* Anthropometry);

		virtual const TArray<NexaCore::FEvidenceHandle>& Handles()
			const override
		{
			return HandleList;
		}

		virtual FString DomainDescription() const override;

		bool IsBuilt() const { return bBuilt; }
		const TArray<FString>& BuildNotes() const { return Notes; }

	private:
		TArray<NexaCore::FEvidenceHandle> HandleList;
		TArray<FString> Notes;
		bool bBuilt = false;

		void Add(const FString& Id, const FString& Name,
		         const TArray<FString>& Terms, const FString& Unit,
		         NexaCore::EEvidenceStanding Standing, double Value,
		         const FString& SourceNote);
		void AddAbsent(const FString& Id, const FString& Name,
		               const TArray<FString>& Terms, const FString& Unit,
		               const FString& WhyAbsent);
	};
}
