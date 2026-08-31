// L1 Domain — canonical vocabulary.
//
// Verdict words are a fixed 1:1 mapping from this enum (design v1.1 Rev A):
// presentation may style them, never rephrase them. An unknown verdict
// string in an artifact is a fail-closed parse refusal, never a default.

#pragma once

#include "CoreMinimal.h"

namespace NexaDomain
{
	enum class EVerdict : uint8
	{
		BoundedScenarioSatisfied,
		BoundedScenarioNotSatisfied,
		Underdetermined,
		Hold,
		InformationRequest,
		Disagreement,
	};

	// exact canonical strings — the only spellings that may ever be shown
	inline const TCHAR* VerdictText(EVerdict Verdict)
	{
		switch (Verdict)
		{
		case EVerdict::BoundedScenarioSatisfied:
			return TEXT("BOUNDED_SCENARIO_SATISFIED");
		case EVerdict::BoundedScenarioNotSatisfied:
			return TEXT("BOUNDED_SCENARIO_NOT_SATISFIED");
		case EVerdict::Underdetermined:
			return TEXT("UNDERDETERMINED");
		case EVerdict::Hold:
			return TEXT("HOLD");
		case EVerdict::InformationRequest:
			return TEXT("INFORMATION_REQUEST");
		case EVerdict::Disagreement:
			return TEXT("DISAGREEMENT");
		}
		return TEXT("DISAGREEMENT"); // unreachable; fail toward the loud word
	}

	// fail-closed inverse: unknown artifact spellings are refusals.
	// NOTE: FString's == is case-INsensitive in UE; canonical vocabulary
	// demands exact bytes, so every comparison here is CaseSensitive
	// (caught by ToleranceAndCanonicalVerdicts).
	inline bool ParseVerdict(const FString& Text, EVerdict& OutVerdict)
	{
		if (Text.Equals(TEXT("BOUNDED_SCENARIO_SATISFIED"),
		                ESearchCase::CaseSensitive))
		{
			OutVerdict = EVerdict::BoundedScenarioSatisfied;
		}
		else if (Text.Equals(TEXT("BOUNDED_SCENARIO_NOT_SATISFIED"),
		                     ESearchCase::CaseSensitive))
		{
			OutVerdict = EVerdict::BoundedScenarioNotSatisfied;
		}
		else if (Text.Equals(TEXT("UNDERDETERMINED"),
		                     ESearchCase::CaseSensitive))
		{
			OutVerdict = EVerdict::Underdetermined;
		}
		else if (Text.Equals(TEXT("HOLD"), ESearchCase::CaseSensitive))
		{
			OutVerdict = EVerdict::Hold;
		}
		else if (Text.Equals(TEXT("INFORMATION_REQUEST"),
		                     ESearchCase::CaseSensitive))
		{
			OutVerdict = EVerdict::InformationRequest;
		}
		else if (Text.Equals(TEXT("DISAGREEMENT"),
		                     ESearchCase::CaseSensitive))
		{
			// sixth canonical display state: full six-value round-trip
			OutVerdict = EVerdict::Disagreement;
		}
		else
		{
			return false;
		}
		return true;
	}

	// F-STABILITY-VERDICT, exactly as frozen in the contract.
	// A non-finite input is a COMPUTATIONAL disagreement, never a physical
	// verdict (NaN would otherwise fall through both comparisons into
	// UNDERDETERMINED — L1 review defect 6).
	inline EVerdict VerdictFromMargin(double MarginNm, double ThresholdNm)
	{
		if (!FMath::IsFinite(MarginNm) || !FMath::IsFinite(ThresholdNm))
		{
			return EVerdict::Disagreement;
		}
		if (MarginNm >= ThresholdNm)
		{
			return EVerdict::BoundedScenarioSatisfied;
		}
		if (MarginNm < 0.0)
		{
			return EVerdict::BoundedScenarioNotSatisfied;
		}
		return EVerdict::Underdetermined;
	}
}
