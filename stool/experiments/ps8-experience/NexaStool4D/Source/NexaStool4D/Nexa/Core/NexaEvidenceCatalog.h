// NEXA CORE - the evidence catalogue interface. CP2.
//
// This is the dependency inversion that keeps the core universal.
//
// The core needs to know things like "the human said 'bench' - is that a
// quantity I can look up, is it verified or merely declared, and what is its
// value?" It must NOT know that a bench exists, or that stools have seats.
//
// So the core defines this interface and asks questions through it. The stool
// implementation lives in Nexa/Evidence/ and is the ONLY place that knows
// what a seat height is. Point the same core at a different domain and only
// the catalogue changes.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	// How much weight a value may carry. The distinction is the whole point:
	// the earlier chain proved that treating a declared number as a verified
	// one is how a project ends up lying to itself.
	enum class EEvidenceStanding : uint8
	{
		Verified,   // custody-verified bytes; a hash stands behind it
		Declared,   // someone stated it; true only if the statement is true
		Derived,    // computed from other evidence, and names its operands
		Absent,     // known to be needed and known not to be here
	};

	const TCHAR* EvidenceStandingName(EEvidenceStanding Standing);

	// One addressable quantity or fact.
	struct FEvidenceHandle
	{
		FId EvidenceId;                 // stable, appears in provenance
		FString HumanName;              // "seat height"
		TArray<FString> HumanTerms;     // words a person might use for it
		FString Unit;                   // "m", "kg", "N.m", "" for non-numeric
		EEvidenceStanding Standing = EEvidenceStanding::Absent;
		bool bNumeric = false;
		double Value = 0.0;
		FString TextValue;              // for non-numeric facts
		bool bAdjustable = false;       // can be configured without modifying
		double AdjustableMin = 0.0;
		double AdjustableMax = 0.0;
		FString SourceNote;             // where it came from, in words

		bool IsUsable() const
		{
			return Standing != EEvidenceStanding::Absent;
		}
	};

	// The core asks a catalogue; a catalogue answers. Nothing more.
	class IEvidenceCatalog
	{
	public:
		virtual ~IEvidenceCatalog() = default;

		// Everything this domain can currently answer about.
		virtual const TArray<FEvidenceHandle>& Handles() const = 0;

		// A short, human-readable description of what this catalogue covers,
		// used when NEXA has to explain the edge of its own knowledge.
		virtual FString DomainDescription() const = 0;

		// Convenience the core implements once, over Handles().
		const FEvidenceHandle* Find(const FId& EvidenceId) const;
		// Matches a lower-cased human word against HumanTerms. Returns every
		// handle whose terms appear in the text.
		TArray<const FEvidenceHandle*> MatchByText(
			const FString& LowerText) const;
	};
}
