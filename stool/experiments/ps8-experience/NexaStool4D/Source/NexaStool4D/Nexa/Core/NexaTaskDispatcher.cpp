#include "Nexa/Core/NexaTaskDispatcher.h"

#include "Async/Async.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"

namespace NexaCore
{

FTaskDispatcher::~FTaskDispatcher()
{
	// The worker captures `this` to reach the completion queue, so this
	// object must outlive it. Wait for the in-flight worker to finish:
	// bBusy is its LAST write, after which it touches only its own copies.
	// A hanging provider makes shutdown wait out its sleep - a blocked exit
	// is recoverable, a use-after-free is not.
	while (bBusy)
	{
		FPlatformProcess::Sleep(0.01f);
	}
}

bool FTaskDispatcher::Dispatch(const FExecutorRequest& Request,
                               const TSharedPtr<IExecutorAdapter>& Adapter,
                               FString& OutError)
{
	if (bBusy)
	{
		OutError = FString::Printf(
			TEXT("task %s is still in flight; one task at a time"),
			*InFlightTaskId);
		return false;
	}
	if (!Adapter.IsValid())
	{
		OutError = TEXT("no executor adapter was supplied");
		return false;
	}
	FString WhyNot;
	if (!Adapter->IsAvailable(WhyNot))
	{
		OutError = FString::Printf(TEXT("provider '%s' is not available: %s"),
		                           *Adapter->ProviderId(), *WhyNot);
		return false;
	}

	bBusy = true;
	InFlightTaskId = Request.TaskId;
	DispatchedAt = FPlatformTime::Seconds();
	TimeoutSeconds = Request.TimeoutSeconds;

	// The worker gets COPIES of the request and a shared ref to the adapter.
	// It may not touch the accountable state, the dispatcher's members, or
	// anything on the game thread; its one output is the queued completion.
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,
	          [this, Request, Adapter]()
	{
		const double Started = FPlatformTime::Seconds();
		FExecutorResponse Response;
		const bool bTransportOk = Adapter->Dispatch(Request, Response);
		Response.ProviderId = Adapter->ProviderId();
		if (!bTransportOk && Response.TransportError.IsEmpty())
		{
			Response.TransportError =
				TEXT("the adapter reported failure without a reason");
		}
		const double Elapsed = FPlatformTime::Seconds() - Started;
		// The timeout is NEXA's rule from the task contract, enforced here
		// so a slow provider cannot stretch its own deadline.
		if (Request.TimeoutSeconds > 0.0
			&& Elapsed > Request.TimeoutSeconds
			&& Response.TransportError.IsEmpty())
		{
			Response.TransportError = FString::Printf(
				TEXT("exceeded the task timeout of %.1f s (took %.1f s); "
				     "the result is discarded unread"),
				Request.TimeoutSeconds, Elapsed);
			Response.bCompleted = false;
		}

		FCompletedDispatch Done;
		Done.TaskId = Request.TaskId;
		Done.Response = Response;
		Done.ElapsedSeconds = Elapsed;
		{
			FScopeLock Lock(&QueueLock);
			Completed.Add(MoveTemp(Done));
		}
		bBusy = false;
	});
	return true;
}

TArray<FCompletedDispatch> FTaskDispatcher::DrainCompleted()
{
	FScopeLock Lock(&QueueLock);
	TArray<FCompletedDispatch> Out = MoveTemp(Completed);
	Completed.Reset();
	return Out;
}

} // namespace NexaCore
