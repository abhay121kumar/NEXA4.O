// NEXA CORE - typed capability discovery. R5.
// A capability description is not a decision, authority grant or execution.

#pragma once

#include "CoreMinimal.h"

namespace NexaCore
{
	enum class ECapabilityEffect : uint8
	{
		ReadOnly,
		PresentationProposal,
		ConfigurationProposal,
		ModificationProposal,
		NoAction,
	};

	struct FCapabilityDescription
	{
		FString CapabilityId;
		FString Version;
		FString Operation;
		ECapabilityEffect Effect = ECapabilityEffect::ReadOnly;
		TArray<FString> SupportedTargetTypes;
		FString ExecutorId;
		FString IndependentVerifierId;
		TArray<FString> AllowedWriteRoots;
		bool bAvailable = false;
		FString AvailabilityReason;

		bool IsMutation() const
		{
			return Effect == ECapabilityEffect::PresentationProposal
				|| Effect == ECapabilityEffect::ConfigurationProposal
				|| Effect == ECapabilityEffect::ModificationProposal;
		}
	};

	class FCapabilityRegistry
	{
	public:
		bool Add(const FCapabilityDescription& Description, FString& OutError);
		TArray<FCapabilityDescription> Find(const FString& Operation,
		                                    const FString& TargetType) const;
		const TArray<FCapabilityDescription>& All() const { return Entries; }

	private:
		TArray<FCapabilityDescription> Entries;
	};
}

