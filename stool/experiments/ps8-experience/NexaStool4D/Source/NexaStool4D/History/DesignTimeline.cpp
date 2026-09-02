#include "History/DesignTimeline.h"

namespace NexaHistory
{

const TCHAR* StateName(EConclusionState State)
{
	switch (State)
	{
	case EConclusionState::Fresh:      return TEXT("up to date");
	case EConclusionState::Stale:      return TEXT("OUT OF DATE");
	case EConclusionState::Superseded: return TEXT("replaced");
	default:                           return TEXT("unknown");
	}
}

const TCHAR* EventKindName(EEventKind Kind)
{
	switch (Kind)
	{
	case EEventKind::InputDeclared: return TEXT("declared");
	case EEventKind::InputChanged:  return TEXT("changed");
	case EEventKind::Concluded:     return TEXT("concluded");
	case EEventKind::Recomputed:    return TEXT("recomputed");
	default:                        return TEXT("unknown");
	}
}

const FConclusion* FDesignTimeline::Find(const FString& Id) const
{
	for (const FConclusion& Item : ConclusionList)
	{
		if (Item.Id.Equals(Id, ESearchCase::CaseSensitive))
		{
			return &Item;
		}
	}
	return nullptr;
}

FConclusion* FDesignTimeline::FindMutable(const FString& Id)
{
	for (FConclusion& Item : ConclusionList)
	{
		if (Item.Id.Equals(Id, ESearchCase::CaseSensitive))
		{
			return &Item;
		}
	}
	return nullptr;
}

bool FDesignTimeline::DeclareInput(const FString& InputId,
                                  const FString& HumanText,
                                  int64 EpochSeconds)
{
	if (InputId.IsEmpty())
	{
		return false;
	}
	DeclaredInputs.Add(InputId);
	FDesignEvent Event;
	Event.EpochSeconds = EpochSeconds;
	Event.Kind = EEventKind::InputDeclared;
	Event.SubjectId = InputId;
	Event.HumanText = HumanText;
	EventLog.Add(Event);
	return true;
}

bool FDesignTimeline::DependsOnTransitively(const FString& CandidateId,
                                           const FString& TargetId,
                                           TSet<FString>& Visiting) const
{
	if (CandidateId.Equals(TargetId, ESearchCase::CaseSensitive))
	{
		return true;
	}
	if (Visiting.Contains(CandidateId))
	{
		return false;   // already on this path; do not loop forever
	}
	Visiting.Add(CandidateId);
	const FConclusion* Node = Find(CandidateId);
	if (!Node)
	{
		return false;   // an input: a leaf, depends on nothing
	}
	for (const FString& Dependency : Node->DependsOn)
	{
		if (DependsOnTransitively(Dependency, TargetId, Visiting))
		{
			return true;
		}
	}
	return false;
}

bool FDesignTimeline::AddConclusion(const FString& Id,
                                    const FString& HumanText,
                                    const TArray<FString>& DependsOn,
                                    int64 EpochSeconds, FString& OutError)
{
	if (Id.IsEmpty())
	{
		OutError = TEXT("a conclusion must have an id");
		return false;
	}
	if (Find(Id))
	{
		OutError = FString::Printf(
			TEXT("conclusion '%s' already exists; record a recomputation "
			     "instead of overwriting it"), *Id);
		return false;
	}
	if (DependsOn.Num() == 0)
	{
		OutError = FString::Printf(
			TEXT("conclusion '%s' declares no dependencies - a conclusion "
			     "that depends on nothing can never be found stale"), *Id);
		return false;
	}
	// a conclusion may not depend on itself, directly or through others
	for (const FString& Dependency : DependsOn)
	{
		if (Dependency.Equals(Id, ESearchCase::CaseSensitive))
		{
			OutError = FString::Printf(
				TEXT("conclusion '%s' depends on itself"), *Id);
			return false;
		}
		TSet<FString> Visiting;
		if (DependsOnTransitively(Dependency, Id, Visiting))
		{
			OutError = FString::Printf(
				TEXT("conclusion '%s' would create a dependency cycle "
				     "through '%s'"), *Id, *Dependency);
			return false;
		}
	}

	FConclusion Conclusion;
	Conclusion.Id = Id;
	Conclusion.HumanText = HumanText;
	Conclusion.DependsOn = DependsOn;
	Conclusion.ComputedAtEpoch = EpochSeconds;
	Conclusion.State = EConclusionState::Fresh;
	ConclusionList.Add(Conclusion);

	FDesignEvent Event;
	Event.EpochSeconds = EpochSeconds;
	Event.Kind = EEventKind::Concluded;
	Event.SubjectId = Id;
	Event.HumanText = HumanText;
	EventLog.Add(Event);
	return true;
}

void FDesignTimeline::CollectDependents(const FString& SubjectId,
                                        TSet<FString>& OutDependents) const
{
	// repeat until nothing new appears: this closes the transitive set
	bool bAdded = true;
	while (bAdded)
	{
		bAdded = false;
		for (const FConclusion& Item : ConclusionList)
		{
			if (OutDependents.Contains(Item.Id))
			{
				continue;
			}
			for (const FString& Dependency : Item.DependsOn)
			{
				if (Dependency.Equals(SubjectId, ESearchCase::CaseSensitive)
					|| OutDependents.Contains(Dependency))
				{
					OutDependents.Add(Item.Id);
					bAdded = true;
					break;
				}
			}
		}
	}
}

int32 FDesignTimeline::ChangeInput(const FString& InputId,
                                   const FString& HumanText,
                                   int64 EpochSeconds)
{
	TSet<FString> Dependents;
	CollectDependents(InputId, Dependents);

	FDesignEvent Event;
	Event.EpochSeconds = EpochSeconds;
	Event.Kind = EEventKind::InputChanged;
	Event.SubjectId = InputId;
	Event.HumanText = HumanText;

	int32 Marked = 0;
	for (const FString& Id : Dependents)
	{
		FConclusion* Item = FindMutable(Id);
		if (!Item || Item->State == EConclusionState::Stale)
		{
			continue;
		}
		Item->State = EConclusionState::Stale;
		Event.Invalidated.Add(Id);
		++Marked;
	}
	// stable order, so the same change always reports the same list
	Event.Invalidated.Sort();
	EventLog.Add(Event);
	return Marked;
}

bool FDesignTimeline::StateAt(const FString& ConclusionId,
                              int64 EpochSeconds,
                              EConclusionState& OutState) const
{
	const FConclusion* Node = Find(ConclusionId);
	if (!Node || Node->ComputedAtEpoch > EpochSeconds)
	{
		return false;   // it did not exist yet at that moment
	}
	// it was believed when computed; it became stale at the first change
	// event after that which invalidated it
	OutState = EConclusionState::Fresh;
	for (const FDesignEvent& Event : EventLog)
	{
		if (Event.EpochSeconds > EpochSeconds)
		{
			break;
		}
		if (Event.Kind != EEventKind::InputChanged)
		{
			continue;
		}
		if (Event.Invalidated.Contains(ConclusionId))
		{
			OutState = EConclusionState::Stale;
		}
	}
	return true;
}

TArray<FString> FDesignTimeline::HumanLinesAt(int64 EpochSeconds) const
{
	TArray<FString> Lines;
	for (const FConclusion& Item : ConclusionList)
	{
		EConclusionState Then = EConclusionState::Fresh;
		if (!StateAt(Item.Id, EpochSeconds, Then))
		{
			continue;
		}
		FString Line = FString::Printf(TEXT("%s  [%s]"), *Item.HumanText,
		                               StateName(Then));
		// the honest extra: believed then, known wrong now
		if (Then == EConclusionState::Fresh
			&& Item.State == EConclusionState::Stale)
		{
			Line += TEXT("  (believed at the time; now known to be out of "
			             "date)");
		}
		Lines.Add(Line);
	}
	return Lines;
}

int32 FDesignTimeline::CountInState(EConclusionState State) const
{
	int32 Count = 0;
	for (const FConclusion& Item : ConclusionList)
	{
		if (Item.State == State)
		{
			++Count;
		}
	}
	return Count;
}

bool FDesignTimeline::IsAcyclic() const
{
	for (const FConclusion& Item : ConclusionList)
	{
		for (const FString& Dependency : Item.DependsOn)
		{
			TSet<FString> Visiting;
			if (DependsOnTransitively(Dependency, Item.Id, Visiting))
			{
				return false;
			}
		}
	}
	return true;
}

} // namespace NexaHistory
