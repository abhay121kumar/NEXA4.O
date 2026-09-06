#include "Nexa/Core/NexaCapability.h"

namespace NexaCore
{
	bool FCapabilityRegistry::Add(const FCapabilityDescription& D,
	                              FString& OutError)
	{
		if (D.CapabilityId.IsEmpty() || D.Version.IsEmpty()
			|| D.Operation.IsEmpty() || D.SupportedTargetTypes.IsEmpty())
		{
			OutError = TEXT("CAPABILITY_ID_VERSION_OPERATION_OR_TARGET_MISSING");
			return false;
		}
		if (Entries.ContainsByPredicate([&D](const FCapabilityDescription& E)
			{ return E.CapabilityId == D.CapabilityId; }))
		{
			OutError = TEXT("DUPLICATE_CAPABILITY_ID");
			return false;
		}
		if (D.IsMutation() && D.bAvailable
			&& (D.ExecutorId.IsEmpty() || D.IndependentVerifierId.IsEmpty()
				|| D.AllowedWriteRoots.IsEmpty()))
		{
			OutError = TEXT("MUTATION_BOUNDARY_EXECUTOR_OR_VERIFIER_MISSING");
			return false;
		}
		if (!D.bAvailable && D.AvailabilityReason.IsEmpty())
		{
			OutError = TEXT("UNAVAILABLE_CAPABILITY_REASON_MISSING");
			return false;
		}
		Entries.Add(D);
		return true;
	}

	TArray<FCapabilityDescription> FCapabilityRegistry::Find(
		const FString& Operation, const FString& TargetType) const
	{
		TArray<FCapabilityDescription> Matches;
		for (const FCapabilityDescription& Entry : Entries)
		{
			if (Entry.Operation.Equals(Operation, ESearchCase::IgnoreCase)
				&& Entry.SupportedTargetTypes.ContainsByPredicate(
					[&TargetType](const FString& Type)
					{ return Type.Equals(TargetType, ESearchCase::IgnoreCase); }))
			{
				Matches.Add(Entry);
			}
		}
		return Matches;
	}
}
