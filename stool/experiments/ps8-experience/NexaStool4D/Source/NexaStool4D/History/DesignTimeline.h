// L8 History - the design's own timeline, and what each change invalidated.
//
// This is the layer that makes "4D" mean something. The load ramp is
// animation; THIS is time. A senior engineer's day goes on one question that
// CAD answers worst: "I changed that - what is now out of date?" Getting it
// wrong is how a stale number reaches a shipped report.
//
// Model:
//   * a CONCLUSION is anything the application has said, and it declares
//     what it depends on;
//   * a CHANGE marks every conclusion that depends on the changed thing
//     STALE, transitively;
//   * scrubbing to a past moment shows the conclusions AS THEY STOOD then,
//     including ones now known to be wrong;
//   * the dependency graph is checked ACYCLIC - a cycle would let a
//     conclusion support itself, which is the forgery this project has
//     refused from the beginning.

#pragma once

#include "CoreMinimal.h"

namespace NexaHistory
{
	enum class EConclusionState : uint8
	{
		Fresh,      // computed from current inputs
		Stale,      // an input changed after this was computed
		Superseded, // recomputed; a newer conclusion replaces it
	};

	const TCHAR* StateName(EConclusionState State);

	struct FConclusion
	{
		FString Id;
		FString HumanText;        // what was concluded, in words
		TArray<FString> DependsOn;  // input ids and other conclusion ids
		int64 ComputedAtEpoch = 0;
		EConclusionState State = EConclusionState::Fresh;
	};

	enum class EEventKind : uint8
	{
		InputDeclared,
		InputChanged,
		Concluded,
		Recomputed,
	};

	const TCHAR* EventKindName(EEventKind Kind);

	struct FDesignEvent
	{
		int64 EpochSeconds = 0;
		EEventKind Kind = EEventKind::InputDeclared;
		FString SubjectId;        // the input or conclusion involved
		FString HumanText;
		// filled in for a change: what it knocked over
		TArray<FString> Invalidated;
	};

	// The whole history. Append-only: nothing already recorded is ever
	// edited, which is the same discipline the closure records follow.
	class FDesignTimeline
	{
	public:
		// Returns false with a reason when the declaration would create a
		// dependency cycle - the conclusion is then NOT recorded.
		bool DeclareInput(const FString& InputId, const FString& HumanText,
		                  int64 EpochSeconds);

		bool AddConclusion(const FString& Id, const FString& HumanText,
		                   const TArray<FString>& DependsOn,
		                   int64 EpochSeconds, FString& OutError);

		// The change that matters. Marks every dependent conclusion stale,
		// transitively, and records exactly which ones.
		int32 ChangeInput(const FString& InputId, const FString& HumanText,
		                  int64 EpochSeconds);

		// state of one conclusion as it stood at a past moment
		bool StateAt(const FString& ConclusionId, int64 EpochSeconds,
		             EConclusionState& OutState) const;

		// every conclusion that was believed at that moment, with the state
		// it had THEN and a note when it is now known to be stale
		TArray<FString> HumanLinesAt(int64 EpochSeconds) const;

		const TArray<FDesignEvent>& Events() const { return EventLog; }
		const TArray<FConclusion>& Conclusions() const
		{
			return ConclusionList;
		}

		int32 CountInState(EConclusionState State) const;

		// true when no conclusion transitively depends on itself
		bool IsAcyclic() const;

	private:
		TArray<FDesignEvent> EventLog;
		TArray<FConclusion> ConclusionList;
		TSet<FString> DeclaredInputs;

		const FConclusion* Find(const FString& Id) const;
		FConclusion* FindMutable(const FString& Id);
		// does Candidate transitively depend on Target?
		bool DependsOnTransitively(const FString& CandidateId,
		                           const FString& TargetId,
		                           TSet<FString>& Visiting) const;
		void CollectDependents(const FString& SubjectId,
		                       TSet<FString>& OutDependents) const;
	};
}
