// NEXA CORE - the task dispatcher. CP3.
//
// PRODUCER / CONSUMER, and the shape is dictated by two facts:
//
//   1. An executor call is slow - a process spawn or a network round trip -
//      and must never block the game thread that owns the accountable state.
//   2. The accountable state is game-thread-only BY DESIGN (no locks to get
//      wrong), so a worker may never touch it.
//
// So: the game thread PRODUCES a dispatch (request + adapter), a worker runs
// the adapter's blocking call, and the completed response is queued. The
// game thread CONSUMES completed responses on its own tick and only then
// writes records. The queue passes immutable copies; nothing is shared.
//
// One task in flight at a time. The frozen contract's proof is one loop, and
// a second concurrent task would only add ways to be wrong.
//
// THREADING CONTRACT, stated:
//   Dispatch()        game thread only
//   worker            runs IExecutorAdapter::Dispatch, touches nothing else
//   DrainCompleted()  game thread only
//   the response queue is the only shared structure, and it is locked.

#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "Nexa/Core/NexaExecutor.h"

namespace NexaCore
{
	struct FCompletedDispatch
	{
		FId TaskId;
		FExecutorResponse Response;
		double ElapsedSeconds = 0.0;
	};

	class FTaskDispatcher
	{
	public:
		~FTaskDispatcher();

		// False if a task is already in flight or the adapter is missing or
		// unavailable; OutError says which. On success the worker starts and
		// the caller returns to its frame.
		bool Dispatch(const FExecutorRequest& Request,
		              const TSharedPtr<IExecutorAdapter>& Adapter,
		              FString& OutError);

		bool IsBusy() const { return bBusy; }

		// Game thread. Returns every completed response, oldest first, and
		// clears the queue. Timeouts arrive here as transport errors - the
		// dispatcher enforces the task's TimeoutSeconds even if the adapter
		// itself never returns in time.
		TArray<FCompletedDispatch> DrainCompleted();

	private:
		FCriticalSection QueueLock;
		TArray<FCompletedDispatch> Completed;
		TAtomic<bool> bBusy { false };
		double DispatchedAt = 0.0;
		double TimeoutSeconds = 0.0;
		FId InFlightTaskId;
	};
}
