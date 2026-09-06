#include "Nexa/Core/NexaSubjectCatalog.h"

namespace NexaCore
{

const TCHAR* SubjectCategoryName(ESubjectCategory Category)
{
	switch (Category)
	{
	case ESubjectCategory::VerifiedGeometry:  return TEXT("VERIFIED");
	case ESubjectCategory::DeclaredContext:   return TEXT("DECLARED");
	case ESubjectCategory::AnalyticalOverlay: return TEXT("COMPUTED");
	case ESubjectCategory::PresentationOnly:  return TEXT("PRESENTATION");
	case ESubjectCategory::Person:            return TEXT("MODELLED_PERSON");
	default:                                  return TEXT("UNKNOWN");
	}
}

const TCHAR* SubjectCategoryHumanText(ESubjectCategory Category)
{
	switch (Category)
	{
	case ESubjectCategory::VerifiedGeometry:
		return TEXT("its shape and size come from the custody-verified "
		            "record, and the calculations use it");
	case ESubjectCategory::DeclaredContext:
		return TEXT("someone told me this; I did not measure it, and I say "
		            "so wherever it affects an answer");
	case ESubjectCategory::AnalyticalOverlay:
		return TEXT("this is a computed result drawn as a marker - it is "
		            "not part of the object, it is what the numbers say");
	case ESubjectCategory::PresentationOnly:
		return TEXT("this is shown only to make the picture "
		            "understandable; no calculation uses it, and it "
		            "carries no dimensions I would trust");
	case ESubjectCategory::Person:
		return TEXT("a person modelled from a sourced measurement dataset, "
		            "not a drawing - the body sizes are real percentile "
		            "figures");
	default:
		return TEXT("");
	}
}

const FSubjectHandle* ISubjectCatalog::FindSubject(
	const FId& SubjectId) const
{
	for (const FSubjectHandle& Subject : Subjects())
	{
		if (Subject.SubjectId.Equals(SubjectId, ESearchCase::IgnoreCase))
		{
			return &Subject;
		}
	}
	return nullptr;
}

TArray<const FSubjectHandle*> ISubjectCatalog::MatchSubjectsByText(
	const FString& LowerText) const
{
	// WHOLE-WORD matching, deliberately. Substring matching is what made a
	// longer word resolve to a shorter term hidden inside it, and answer a
	// question the human never asked - a live failure the owner caught. A
	// term of several words must appear as a phrase with word boundaries on
	// both ends. (The domain word that failed is deliberately not named
	// here: this file must stay free of any domain's vocabulary, and a test
	// enforces that on the text itself.)
	const FString Padded = NormaliseForWordMatch(LowerText);
	TArray<const FSubjectHandle*> Matches;
	for (const FSubjectHandle& Subject : Subjects())
	{
		for (const FString& Term : Subject.HumanTerms)
		{
			if (ContainsWholeTerm(Padded, Term))
			{
				Matches.AddUnique(&Subject);
				break;
			}
		}
	}
	return Matches;
}

} // namespace NexaCore
