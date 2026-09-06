#include "Nexa/Core/NexaEvidenceCatalog.h"

namespace NexaCore
{

const TCHAR* EvidenceStandingName(EEvidenceStanding Standing)
{
	switch (Standing)
	{
	case EEvidenceStanding::Verified: return TEXT("VERIFIED");
	case EEvidenceStanding::Declared: return TEXT("DECLARED");
	case EEvidenceStanding::Derived:  return TEXT("DERIVED");
	case EEvidenceStanding::Absent:   return TEXT("ABSENT");
	default:                          return TEXT("UNKNOWN");
	}
}

const FEvidenceHandle* IEvidenceCatalog::Find(const FId& EvidenceId) const
{
	for (const FEvidenceHandle& Handle : Handles())
	{
		if (Handle.EvidenceId == EvidenceId)
		{
			return &Handle;
		}
	}
	return nullptr;
}

TArray<const FEvidenceHandle*> IEvidenceCatalog::MatchByText(
	const FString& LowerText) const
{
	// WHOLE-WORD matching. It used to be a plain substring test, and a live
	// failure showed why that is not acceptable: a longer word the human
	// typed contained a shorter term hidden inside it, so NEXA answered a
	// question nobody had asked. Punctuation becomes whitespace first, and
	// a multi-word term must appear as a phrase with word boundaries at
	// both ends.
	const FString Padded = NormaliseForWordMatch(LowerText);
	TArray<const FEvidenceHandle*> Matches;
	for (const FEvidenceHandle& Handle : Handles())
	{
		for (const FString& Term : Handle.HumanTerms)
		{
			if (ContainsWholeTerm(Padded, Term))
			{
				Matches.AddUnique(&Handle);
				break;
			}
		}
	}
	return Matches;
}

} // namespace NexaCore
