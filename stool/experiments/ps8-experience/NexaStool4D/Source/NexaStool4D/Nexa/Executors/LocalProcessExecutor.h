// NEXA EXECUTORS - a real external process as the second provider. CP3.
//
// Provider independence cannot be proved with one provider, and the mock is
// in-process. This adapter is genuinely OUTSIDE: it writes the request to a
// file in the workspace, spawns a separate interpreter process running
// nexa/executors/local_executor.py, waits bounded, and reads the response
// file back. Real process boundary, real serialization, real failure modes -
// no shared memory, no shared code, no shared fate.
//
// What it deliberately is NOT: a network model. A remote provider (Codex,
// Claude or another) would be a third adapter behind this same interface and
// requires credentials only the owner can supply; absent those it must
// report unavailable rather than pretend. Nothing in the core would change.
//
// The honesty this adapter enforces on itself: if python is not on this
// machine, IsAvailable says so and WHY, and the dispatcher refuses the task
// up front - a missing interpreter must never masquerade as a bad result.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaExecutor.h"

namespace NexaExecutors
{
	class FLocalProcessExecutor final : public NexaCore::IExecutorAdapter
	{
	public:
		// ScriptPath: absolute path to local_executor.py. Behaviour flag is
		// passed through to the script so the SAME adversarial set (A1-A6)
		// can be produced across a real process boundary.
		explicit FLocalProcessExecutor(const FString& InScriptPath,
		                               const FString& InBehaviour
			                               = TEXT("honest"),
		                               bool bInUnsafeAutomationOnly = false)
			: ScriptPath(InScriptPath)
			, BehaviourFlag(InBehaviour)
			, bUnsafeAutomationOnly(bInUnsafeAutomationOnly)
		{
		}

		virtual FString ProviderId() const override
		{
			return TEXT("local-process-python-v1");
		}

		virtual bool IsAvailable(FString& OutWhyNot) const override;

		virtual bool Dispatch(
			const NexaCore::FExecutorRequest& Request,
			NexaCore::FExecutorResponse& OutResponse) override;

	private:
		FString ScriptPath;
		FString BehaviourFlag;
		// R6: true only in the existing attack/transport fixtures. This is
		// not an attestation and must never be enabled by the product UI.
		bool bUnsafeAutomationOnly = false;
	};
}
