// NEXA CORE - answering a question from what NEXA holds. CHECKPOINT E.
//
// Read-only, and universal: this file knows nothing about stools. It works
// entirely from the evidence catalogue's own handles - names, units,
// standing, values and named absences - so a second domain gets answers for
// free.
//
// Three rules it must obey, all owner findings:
//   1. NEVER invent. A value NEXA does not hold is reported as MISSING by
//      name; that is an answer, not a failure.
//   2. NEVER say "your words meant nothing to me" when it holds facts the
//      question plausibly concerns. An unresolved question is answered with
//      the candidates AND a question about which one - in one message.
//   3. Every number carries its STANDING (verified / declared) and where it
//      came from, so an answer can never read as more solid than its source.
//
// The composer produces text plus the evidence ids it used, and the caller
// records both as an accountable answer record.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaEvidenceCatalog.h"
#include "Nexa/Core/NexaSubjectCatalog.h"

namespace NexaCore
{
	struct FComposedAnswer
	{
		// what NEXA says, one line per element, ready for the transcript
		TArray<FString> Lines;
		// the domain evidence the answer rests on
		TArray<FId> FromEvidenceIds;
		// what it could NOT answer, named rather than silent
		TArray<FString> NotAnswered;
		// the weakest standing among the evidence used
		FString WeakestStanding;
		// true when the answer ends in a question to the human (ambiguous
		// target, or an absence that only the human can supply)
		bool bAsksBack = false;
	};

	// Answers a question about specific handles the interpreter resolved.
	// Matched may be empty: then bAsksDimension decides between "here are
	// the measurements I hold, which did you mean?" and a full inventory.
	FComposedAnswer ComposeAnswer(
		const IEvidenceCatalog& Catalog,
		const TArray<const FEvidenceHandle*>& Matched,
		bool bAsksDimension);

	// "what is there / what can you tell me": everything NEXA holds, by
	// standing, including the named absences.
	FComposedAnswer ComposeInventory(const IEvidenceCatalog& Catalog);

	// "WHAT IS THIS": explains the thing pointed at or named. Says what it
	// is, HOW MUCH IT MAY BE TRUSTED (its category), the quantities NEXA
	// holds about it with their standing, and what it is part of. Read-only
	// - no purpose, no authority, no executor.
	//
	// Subject may be null: then the answer lists what CAN be explained and
	// asks the human to point or name, which is an answer rather than a
	// refusal.
	FComposedAnswer ComposeSubjectExplanation(
		const ISubjectCatalog& Subjects, const IEvidenceCatalog& Evidence,
		const FSubjectHandle* Subject);

	// "what parts are there": the visible things, grouped by how much they
	// may be trusted.
	FComposedAnswer ComposeSubjectInventory(const ISubjectCatalog& Subjects);
}
