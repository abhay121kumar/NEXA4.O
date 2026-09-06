// NEXA CORE - what can be SEEN and pointed at. Walls 2 and 3.
//
// The evidence catalogue (IEvidenceCatalog) answers "what is the number".
// This one answers "what is that THING" - the object the human is looking
// at or clicking on. They are deliberately separate: a quantity has a
// value, a unit and a standing; a subject has an identity, a nature, a
// parent and a category. Merging them would give one type two jobs.
//
// Universal by construction: no domain word appears here. A subject's
// meaning arrives as text from whichever domain implements the interface,
// so a second domain becomes answerable without touching the core.
//
// THE HONESTY THIS EXISTS FOR: a viewer shows verified geometry, declared
// context, analytical overlays and pure decoration in the same picture, and
// they look equally real. The category on every subject is what lets NEXA
// say "that shape is presentation only - no calculation uses it" instead of
// letting a decorative shell pass for evidence.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	enum class ESubjectCategory : uint8
	{
		VerifiedGeometry,   // dimensions from the custody-verified record
		DeclaredContext,    // told to NEXA, not measured by it
		AnalyticalOverlay,  // a computed result drawn as a marker
		PresentationOnly,   // shown to communicate; no calculation uses it
		Person,             // a modelled human, from a sourced dataset
	};

	// One line a human can read, for each category. Lives here rather than
	// in the answer composer so the composer needs no vocabulary of its own.
	const TCHAR* SubjectCategoryName(ESubjectCategory Category);
	const TCHAR* SubjectCategoryHumanText(ESubjectCategory Category);

	struct FSubjectHandle
	{
		FId SubjectId;                  // stable; matches the scene's tag
		FString HumanName;              // "the seat"
		TArray<FString> HumanTerms;     // words a person might point with
		FString WhatItIs;               // one plain sentence
		ESubjectCategory Category = ESubjectCategory::PresentationOnly;
		FId PartOfSubjectId;            // parent, when it is part of one
		TArray<FId> EvidenceIds;        // the quantities NEXA holds about it
		FString ProvenanceNote;         // where its identity comes from
		// true when the human can click it in the view. False is not a
		// defect to hide: NEXA says "you cannot click that yet, but you can
		// name it" rather than pretending the click failed.
		bool bClickable = false;
	};

	class ISubjectCatalog
	{
	public:
		virtual ~ISubjectCatalog() = default;

		virtual const TArray<FSubjectHandle>& Subjects() const = 0;

		// Exact id lookup - what a click resolves to.
		const FSubjectHandle* FindSubject(const FId& SubjectId) const;

		// Whole-word matching over the subjects' own terms, so a sentence
		// can name a thing NEXA cannot yet be pointed at.
		TArray<const FSubjectHandle*> MatchSubjectsByText(
			const FString& LowerText) const;
	};
}
