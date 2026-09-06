#include "Nexa/Evidence/StoolCapabilityCatalog.h"

namespace NexaEvidence
{
	NexaCore::FCapabilityRegistry BuildStoolCapabilityRegistry()
	{
		NexaCore::FCapabilityRegistry Registry;
		FString Error;

		NexaCore::FCapabilityDescription Explain;
		Explain.CapabilityId = TEXT("CAP-EXPLAIN-SUBJECT");
		Explain.Version = TEXT("1");
		Explain.Operation = TEXT("explain");
		Explain.Effect = NexaCore::ECapabilityEffect::ReadOnly;
		Explain.SupportedTargetTypes = { TEXT("subject") };
		Explain.bAvailable = true;
		Registry.Add(Explain, Error);

		NexaCore::FCapabilityDescription Footring;
		Footring.CapabilityId = TEXT("CAP-CONFIGURE-FOOTRING-HEIGHT");
		Footring.Version = TEXT("1");
		Footring.Operation = TEXT("set-height");
		Footring.Effect = NexaCore::ECapabilityEffect::ConfigurationProposal;
		Footring.SupportedTargetTypes = { TEXT("footring") };
		Footring.ExecutorId = TEXT("bounded-candidate-writer");
		Footring.IndependentVerifierId = TEXT("stool-independent-check-v1");
		Footring.AllowedWriteRoots = { TEXT("proposals/") };
		Footring.bAvailable = true;
		Registry.Add(Footring, Error);

		NexaCore::FCapabilityDescription Colour;
		Colour.CapabilityId = TEXT("CAP-CHANGE-PRESENTATION-COLOUR");
		Colour.Version = TEXT("1");
		Colour.Operation = TEXT("change-colour");
		Colour.Effect = NexaCore::ECapabilityEffect::PresentationProposal;
		Colour.SupportedTargetTypes = { TEXT("subject") };
		Colour.bAvailable = false;
		Colour.AvailabilityReason =
			TEXT("HOLD [CAPABILITY_UNAVAILABLE]: no bounded renderer adapter "
			     "and no independent visual verifier");
		Registry.Add(Colour, Error);

		NexaCore::FCapabilityDescription SeatSize;
		SeatSize.CapabilityId = TEXT("CAP-MODIFY-SEAT-SIZE");
		SeatSize.Version = TEXT("1");
		SeatSize.Operation = TEXT("set-size");
		SeatSize.Effect = NexaCore::ECapabilityEffect::ModificationProposal;
		SeatSize.SupportedTargetTypes = { TEXT("seat") };
		SeatSize.bAvailable = false;
		SeatSize.AvailabilityReason =
			TEXT("HOLD [CAPABILITY_UNAVAILABLE]: no geometry proposal format, "
			     "consequence model, or independent verifier");
		Registry.Add(SeatSize, Error);

		NexaCore::FCapabilityDescription None;
		None.CapabilityId = TEXT("CAP-NO-ACTION");
		None.Version = TEXT("1");
		None.Operation = TEXT("no-action");
		None.Effect = NexaCore::ECapabilityEffect::NoAction;
		None.SupportedTargetTypes = { TEXT("any") };
		None.bAvailable = true;
		Registry.Add(None, Error);

		return Registry;
	}
}
