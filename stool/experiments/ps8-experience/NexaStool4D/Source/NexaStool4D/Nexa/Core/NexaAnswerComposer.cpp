#include "Nexa/Core/NexaAnswerComposer.h"

namespace NexaCore
{

namespace
{
	// One handle, said the way a person would read it: name, value, unit,
	// standing in words, and where it came from.
	FString SayHandle(const FEvidenceHandle& Handle)
	{
		if (Handle.Standing == EEvidenceStanding::Absent)
		{
			return FString::Printf(
				TEXT("  %s: I do not have this. %s"),
				*Handle.HumanName, *Handle.SourceNote);
		}
		const TCHAR* Standing =
			Handle.Standing == EEvidenceStanding::Verified
				? TEXT("verified")
				: (Handle.Standing == EEvidenceStanding::Declared
					   ? TEXT("declared, not measured")
					   : TEXT("derived"));
		if (Handle.bNumeric)
		{
			return FString::Printf(TEXT("  %s: %.3f %s (%s - %s)"),
			                       *Handle.HumanName, Handle.Value,
			                       *Handle.Unit, Standing,
			                       *Handle.SourceNote);
		}
		return FString::Printf(TEXT("  %s: %s (%s - %s)"), *Handle.HumanName,
		                       *Handle.TextValue, Standing,
		                       *Handle.SourceNote);
	}

	// Length-shaped units. Unit-based, not word-based, so this stays
	// domain-free: a question about a size is a question about quantities
	// measured in a length unit, whatever the domain calls them.
	bool IsLengthUnit(const FString& Unit)
	{
		return Unit == TEXT("m") || Unit == TEXT("mm")
			|| Unit == TEXT("cm");
	}

	void NoteStanding(FComposedAnswer& Answer, EEvidenceStanding Standing)
	{
		// weakest wins: absent < declared < derived < verified
		const auto Rank = [](const FString& Name) -> int32
		{
			if (Name == TEXT("ABSENT")) { return 0; }
			if (Name == TEXT("DECLARED")) { return 1; }
			if (Name == TEXT("DERIVED")) { return 2; }
			if (Name == TEXT("VERIFIED")) { return 3; }
			return 4;
		};
		const FString Incoming = EvidenceStandingName(Standing);
		if (Answer.WeakestStanding.IsEmpty()
			|| Rank(Incoming) < Rank(Answer.WeakestStanding))
		{
			Answer.WeakestStanding = Incoming;
		}
	}
}

FComposedAnswer ComposeAnswer(
	const IEvidenceCatalog& Catalog,
	const TArray<const FEvidenceHandle*>& Matched,
	bool bAsksDimension)
{
	FComposedAnswer Answer;

	// ---- 1. the question named things NEXA holds: answer them ---------
	if (Matched.Num() > 0)
	{
		bool bAnyUsable = false;
		for (const FEvidenceHandle* Handle : Matched)
		{
			Answer.Lines.Add(SayHandle(*Handle));
			if (Handle->Standing == EEvidenceStanding::Absent)
			{
				// a named absence IS an answer - and the only person who
				// can close it is the human
				Answer.NotAnswered.Add(Handle->HumanName);
				Answer.bAsksBack = true;
			}
			else
			{
				Answer.FromEvidenceIds.AddUnique(Handle->EvidenceId);
				bAnyUsable = true;
			}
			NoteStanding(Answer, Handle->Standing);
		}
		if (!bAnyUsable)
		{
			Answer.Lines.Insert(
				TEXT("I can only tell you what is missing here:"), 0);
			Answer.Lines.Add(
				TEXT("If you can give me those numbers, I will use them - "
				     "I will not invent them."));
		}
		return Answer;
	}

	// ---- 2. a size question with no named target: answer with the
	//         candidates AND ask which. Never a refusal.
	if (bAsksDimension)
	{
		TArray<const FEvidenceHandle*> Measurements;
		for (const FEvidenceHandle& Handle : Catalog.Handles())
		{
			if (Handle.bNumeric && IsLengthUnit(Handle.Unit)
				&& Handle.Standing != EEvidenceStanding::Absent)
			{
				Measurements.Add(&Handle);
			}
		}
		if (Measurements.Num() > 0)
		{
			Answer.Lines.Add(
				TEXT("You asked about a size, and there is more than one "
				     "measurement here. These are the ones I hold:"));
			for (const FEvidenceHandle* Handle : Measurements)
			{
				Answer.Lines.Add(SayHandle(*Handle));
				Answer.FromEvidenceIds.AddUnique(Handle->EvidenceId);
				NoteStanding(Answer, Handle->Standing);
			}
			Answer.Lines.Add(
				TEXT("Which of those did you mean? Name it and I will "
				     "answer just that one."));
			Answer.bAsksBack = true;
			return Answer;
		}
	}

	// ---- 3. nothing resolvable: say what CAN be discussed -------------
	FComposedAnswer Inventory = ComposeInventory(Catalog);
	Inventory.Lines.Insert(
		TEXT("I could not tell which of these your question is about, so "
		     "here is everything I hold:"), 0);
	Inventory.Lines.Add(
		TEXT("Point me at one of those and I will answer it directly."));
	Inventory.bAsksBack = true;
	return Inventory;
}

FComposedAnswer ComposeInventory(const IEvidenceCatalog& Catalog)
{
	FComposedAnswer Answer;
	TArray<const FEvidenceHandle*> Verified;
	TArray<const FEvidenceHandle*> Declared;
	TArray<const FEvidenceHandle*> Absent;
	for (const FEvidenceHandle& Handle : Catalog.Handles())
	{
		switch (Handle.Standing)
		{
		case EEvidenceStanding::Verified:
			Verified.Add(&Handle);
			break;
		case EEvidenceStanding::Absent:
			Absent.Add(&Handle);
			break;
		default:
			Declared.Add(&Handle);
			break;
		}
	}

	if (Verified.Num() > 0)
	{
		Answer.Lines.Add(TEXT("Measured and verified:"));
		for (const FEvidenceHandle* Handle : Verified)
		{
			Answer.Lines.Add(SayHandle(*Handle));
			Answer.FromEvidenceIds.AddUnique(Handle->EvidenceId);
			NoteStanding(Answer, Handle->Standing);
		}
	}
	if (Declared.Num() > 0)
	{
		Answer.Lines.Add(TEXT("Told to me, not measured:"));
		for (const FEvidenceHandle* Handle : Declared)
		{
			Answer.Lines.Add(SayHandle(*Handle));
			Answer.FromEvidenceIds.AddUnique(Handle->EvidenceId);
			NoteStanding(Answer, Handle->Standing);
		}
	}
	if (Absent.Num() > 0)
	{
		Answer.Lines.Add(TEXT("Things I know I am missing:"));
		for (const FEvidenceHandle* Handle : Absent)
		{
			Answer.Lines.Add(SayHandle(*Handle));
			Answer.NotAnswered.Add(Handle->HumanName);
			NoteStanding(Answer, Handle->Standing);
		}
	}
	if (Answer.Lines.Num() == 0)
	{
		Answer.Lines.Add(
			TEXT("I hold nothing yet - no verified article is loaded, so "
			     "there is nothing I could honestly tell you."));
		Answer.NotAnswered.Add(TEXT("the entire catalogue is empty"));
		Answer.WeakestStanding = TEXT("ABSENT");
	}
	return Answer;
}

FComposedAnswer ComposeSubjectExplanation(
	const ISubjectCatalog& Subjects, const IEvidenceCatalog& Evidence,
	const FSubjectHandle* Subject)
{
	FComposedAnswer Answer;
	if (!Subject)
	{
		// nothing pointed at and nothing named: ANSWER with what can be
		// explained, and ask. Never "your words meant nothing".
		Answer = ComposeSubjectInventory(Subjects);
		Answer.Lines.Insert(
			TEXT("I cannot tell which thing you mean. Click it in the "
			     "view, or name it from this list:"), 0);
		Answer.Lines.Add(
			TEXT("Point at one or name it, and I will explain that one."));
		Answer.bAsksBack = true;
		return Answer;
	}

	Answer.Lines.Add(FString::Printf(TEXT("%s - %s."), *Subject->HumanName,
	                                 *Subject->WhatItIs));
	// THE HONESTY LINE: how much this thing may be trusted, always said,
	// never left for the human to guess from how solid it looks.
	Answer.Lines.Add(FString::Printf(
		TEXT("  Standing: %s - %s."),
		SubjectCategoryName(Subject->Category),
		SubjectCategoryHumanText(Subject->Category)));
	if (!Subject->PartOfSubjectId.IsEmpty())
	{
		if (const FSubjectHandle* Parent =
			    Subjects.FindSubject(Subject->PartOfSubjectId))
		{
			Answer.Lines.Add(FString::Printf(TEXT("  It is part of %s."),
			                                 *Parent->HumanName));
		}
	}

	// the quantities NEXA actually holds about it, each with its standing
	bool bAnyNumber = false;
	for (const FId& EvidenceId : Subject->EvidenceIds)
	{
		if (const FEvidenceHandle* Handle = Evidence.Find(EvidenceId))
		{
			Answer.Lines.Add(SayHandle(*Handle));
			if (Handle->Standing == EEvidenceStanding::Absent)
			{
				Answer.NotAnswered.Add(Handle->HumanName);
			}
			else
			{
				Answer.FromEvidenceIds.AddUnique(Handle->EvidenceId);
				bAnyNumber = true;
			}
			NoteStanding(Answer, Handle->Standing);
		}
	}
	if (!bAnyNumber)
	{
		Answer.Lines.Add(
			TEXT("  I hold no measurement of my own for this one, so I "
			     "will not quote a number for it."));
		Answer.NotAnswered.AddUnique(FString::Printf(
			TEXT("no measured quantity for %s"), *Subject->HumanName));
	}
	if (!Subject->ProvenanceNote.IsEmpty())
	{
		Answer.Lines.Add(FString::Printf(TEXT("  Where this comes from: "
		                                      "%s."),
		                                 *Subject->ProvenanceNote));
	}
	if (!Subject->bClickable)
	{
		// This used to say "you cannot click this one in the view yet".
		// Since the pen exists that is no longer true - the human can
		// draw around it, and in the owner's own live run they did
		// exactly that and were then told they could not point at it.
		// A stale limitation stated as a fact is worse than no note at
		// all, because it teaches the human not to try.
		Answer.Lines.Add(
			TEXT("  A plain click does not select this one - draw around "
			     "it with the pen, or just name it."));
	}
	return Answer;
}

FComposedAnswer ComposeSubjectInventory(const ISubjectCatalog& Subjects)
{
	FComposedAnswer Answer;
	const ESubjectCategory Order[] = {
		ESubjectCategory::VerifiedGeometry,
		ESubjectCategory::DeclaredContext,
		ESubjectCategory::AnalyticalOverlay,
		ESubjectCategory::Person,
		ESubjectCategory::PresentationOnly,
	};
	for (const ESubjectCategory Category : Order)
	{
		bool bHeaderWritten = false;
		for (const FSubjectHandle& Subject : Subjects.Subjects())
		{
			if (Subject.Category != Category)
			{
				continue;
			}
			if (!bHeaderWritten)
			{
				Answer.Lines.Add(FString::Printf(
					TEXT("%s (%s):"), SubjectCategoryName(Category),
					SubjectCategoryHumanText(Category)));
				bHeaderWritten = true;
			}
			Answer.Lines.Add(FString::Printf(
				TEXT("  %s%s"), *Subject.HumanName,
				Subject.bClickable ? TEXT("") : TEXT("  (name it, cannot "
				                                     "be clicked yet)")));
			for (const FId& EvidenceId : Subject.EvidenceIds)
			{
				Answer.FromEvidenceIds.AddUnique(EvidenceId);
			}
		}
	}
	if (Answer.Lines.Num() == 0)
	{
		Answer.Lines.Add(
			TEXT("There is nothing in the view yet - no verified article "
			     "is loaded."));
		Answer.NotAnswered.Add(TEXT("the view is empty"));
	}
	if (Answer.WeakestStanding.IsEmpty())
	{
		// an inventory of THINGS carries no single number, so it claims no
		// standing of its own; each thing states its own above
		Answer.WeakestStanding = TEXT("");
	}
	return Answer;
}

} // namespace NexaCore
