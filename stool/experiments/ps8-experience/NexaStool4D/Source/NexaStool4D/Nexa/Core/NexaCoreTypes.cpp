#include "Nexa/Core/NexaCoreTypes.h"

#include "Misc/DateTime.h"

namespace NexaCore
{

FString NormaliseForWordMatch(const FString& Text)
{
	FString Cleaned;
	Cleaned.Reserve(Text.Len());
	for (const TCHAR Character : Text.ToLower())
	{
		Cleaned.AppendChar(FChar::IsAlnum(Character) ? Character
		                                             : TEXT(' '));
	}
	TArray<FString> Words;
	Cleaned.ParseIntoArrayWS(Words);
	return FString::Printf(TEXT(" %s "), *FString::Join(Words, TEXT(" ")));
}

bool ContainsWholeTerm(const FString& PaddedNormalisedText,
                       const FString& Term)
{
	if (Term.IsEmpty())
	{
		return false;
	}
	// the TERM is normalised identically, so "doesn't work" and
	// "doesn t work" are the same phrase to both sides
	const FString NormalisedTerm = NormaliseForWordMatch(Term);
	if (NormalisedTerm.Len() <= 2)
	{
		return false;
	}
	return PaddedNormalisedText.Contains(NormalisedTerm);
}

FId MakeId(const FString& Prefix, int32 Ordinal)
{
	return FString::Printf(TEXT("%s-%04d"), *Prefix, Ordinal);
}

FString UtcNow()
{
	return FDateTime::UtcNow().ToString(TEXT("%Y-%m-%dT%H:%M:%S.%sZ"));
}

const TCHAR* JudgementName(EUnderstandingJudgement Judgement)
{
	switch (Judgement)
	{
	case EUnderstandingJudgement::Pending:    return TEXT("PENDING");
	case EUnderstandingJudgement::Accepted:   return TEXT("ACCEPTED");
	case EUnderstandingJudgement::Corrected:  return TEXT("CORRECTED");
	case EUnderstandingJudgement::Unresolved: return TEXT("UNRESOLVED");
	default:                                  return TEXT("UNKNOWN");
	}
}

const TCHAR* PurposeStatusName(EPurposeStatus Status)
{
	switch (Status)
	{
	case EPurposeStatus::Forming:    return TEXT("FORMING");
	case EPurposeStatus::Accepted:   return TEXT("ACCEPTED");
	case EPurposeStatus::Revised:    return TEXT("REVISED");
	case EPurposeStatus::Unresolved: return TEXT("UNRESOLVED");
	default:                         return TEXT("UNKNOWN");
	}
}

const TCHAR* RouteKindName(ERouteKind Kind)
{
	switch (Kind)
	{
	case ERouteKind::NoChange:            return TEXT("NO_CHANGE");
	case ERouteKind::InformationRequest:  return TEXT("INFORMATION_REQUEST");
	case ERouteKind::ConfigureExisting:   return TEXT("CONFIGURE_EXISTING");
	case ERouteKind::BoundedModification: return TEXT("BOUNDED_MODIFICATION");
	case ERouteKind::Investigation:       return TEXT("INVESTIGATION");
	case ERouteKind::Hold:                return TEXT("HOLD");
	default:                              return TEXT("UNKNOWN");
	}
}

const TCHAR* RouteKindHumanText(ERouteKind Kind)
{
	switch (Kind)
	{
	case ERouteKind::NoChange:
		return TEXT("nothing needs to change");
	case ERouteKind::InformationRequest:
		return TEXT("something must be found out first");
	case ERouteKind::ConfigureExisting:
		return TEXT("set what the stool already adjusts to");
	case ERouteKind::BoundedModification:
		return TEXT("change the article itself, within stated bounds");
	case ERouteKind::Investigation:
		return TEXT("look into it further before deciding");
	case ERouteKind::Hold:
		return TEXT("hold: no direction can honestly be chosen yet");
	default:
		return TEXT("unknown");
	}
}

const TArray<ERouteKind>& AllRouteKinds()
{
	static TArray<ERouteKind> Kinds;
	if (Kinds.Num() == 0)
	{
		Kinds.Add(ERouteKind::NoChange);
		Kinds.Add(ERouteKind::InformationRequest);
		Kinds.Add(ERouteKind::ConfigureExisting);
		Kinds.Add(ERouteKind::BoundedModification);
		Kinds.Add(ERouteKind::Investigation);
		Kinds.Add(ERouteKind::Hold);
	}
	return Kinds;
}

const TCHAR* RouteStandingName(ERouteStanding Standing)
{
	switch (Standing)
	{
	case ERouteStanding::Derived:          return TEXT("DERIVED");
	case ERouteStanding::Underdetermined:  return TEXT("UNDERDETERMINED");
	case ERouteStanding::Inadmissible:     return TEXT("INADMISSIBLE");
	default:                               return TEXT("UNKNOWN");
	}
}

const TCHAR* VerificationVerdictName(EVerificationVerdict Verdict)
{
	switch (Verdict)
	{
	case EVerificationVerdict::NotRun:              return TEXT("NOT_RUN");
	case EVerificationVerdict::Accepted:            return TEXT("ACCEPTED");
	case EVerificationVerdict::Rejected:            return TEXT("REJECTED");
	case EVerificationVerdict::CorrectionRequested:
		return TEXT("CORRECTION_REQUESTED");
	default:                                        return TEXT("UNKNOWN");
	}
}

const TCHAR* AuthorityStateName(EAuthorityState State)
{
	switch (State)
	{
	case EAuthorityState::NotRequested: return TEXT("NOT_REQUESTED");
	case EAuthorityState::Requested:    return TEXT("REQUESTED");
	case EAuthorityState::Granted:      return TEXT("GRANTED");
	case EAuthorityState::Refused:      return TEXT("REFUSED");
	default:                            return TEXT("UNKNOWN");
	}
}

const TCHAR* HoldConditionName(EHoldCondition Condition)
{
	switch (Condition)
	{
	case EHoldCondition::None:
		return TEXT("NONE");
	case EHoldCondition::MissingDecisiveFact:
		return TEXT("MISSING_DECISIVE_FACT");
	case EHoldCondition::RoutesInseparable:
		return TEXT("ROUTES_INSEPARABLE");
	case EHoldCondition::WouldWorsenDeclaredConstraint:
		return TEXT("WOULD_WORSEN_DECLARED_CONSTRAINT");
	case EHoldCondition::AuthorityRefused:
		return TEXT("AUTHORITY_REFUSED");
	case EHoldCondition::ResultUnverifiable:
		return TEXT("RESULT_UNVERIFIABLE");
	case EHoldCondition::PurposeUnresolved:
		return TEXT("PURPOSE_UNRESOLVED");
	default:
		return TEXT("UNKNOWN");
	}
}

const TCHAR* HoldConditionHumanText(EHoldCondition Condition)
{
	switch (Condition)
	{
	case EHoldCondition::MissingDecisiveFact:
		return TEXT("a fact that would decide this is missing, and it cannot "
		            "be worked out from the evidence on hand");
	case EHoldCondition::RoutesInseparable:
		return TEXT("two different directions look equally good on the "
		            "evidence available, so choosing one would be a guess");
	case EHoldCondition::WouldWorsenDeclaredConstraint:
		return TEXT("the only direction that would meet the request would "
		            "make something worse that you asked to protect");
	case EHoldCondition::AuthorityRefused:
		return TEXT("permission for the only workable direction was not "
		            "given");
	case EHoldCondition::ResultUnverifiable:
		return TEXT("the work came back but could not be checked "
		            "independently, so it will not be accepted");
	case EHoldCondition::PurposeUnresolved:
		return TEXT("what you want is still not settled, so there is nothing "
		            "to work toward yet");
	default:
		return TEXT("no hold");
	}
}

FString EscapeJson(const FString& Text)
{
	FString Out;
	Out.Reserve(Text.Len() + 16);
	for (const TCHAR Character : Text)
	{
		switch (Character)
		{
		case TEXT('\"'): Out += TEXT("\\\""); break;
		case TEXT('\\'): Out += TEXT("\\\\"); break;
		case TEXT('\n'): Out += TEXT("\\n");  break;
		case TEXT('\r'): Out += TEXT("\\r");  break;
		case TEXT('\t'): Out += TEXT("\\t");  break;
		default:
			if (Character < 0x20)
			{
				Out += FString::Printf(TEXT("\\u%04x"), int32(Character));
			}
			else
			{
				Out.AppendChar(Character);
			}
			break;
		}
	}
	return Out;
}

} // namespace NexaCore
