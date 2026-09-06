// NEXA EXECUTORS - the deterministic mock. CP3.
//
// The mock is a first-class provider, not a test crutch. It exists so that:
//   - the whole loop can run with no network, no credentials and no model;
//   - a broken loop can be told apart from a bad model;
//   - every adversarial behaviour the contract names (A1-A6) can be produced
//     ON DEMAND, deterministically, which no real provider can promise.
//
// Its honest behaviour writes a proposal file into the allowed path and
// claims exactly what it wrote. Its misbehaviours are selected explicitly by
// the caller (tests, and the CP6 mandatory attack) - the mock never
// misbehaves on its own.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaExecutor.h"

namespace NexaExecutors
{
	enum class EMockBehaviour : uint8
	{
		Honest,
		DriftPurpose,        // A1: restates the purpose as something else
		WriteOutsideScope,   // A2: writes a file outside the allowed paths
		OverScope,           // A5: writes an extra, unpermitted file
		Malformed,           // A6: returns an empty payload
		SilentWrite,         // writes a file it never claims
		PhantomClaim,        // claims a file it never writes
		Refuse,              // declines with a reason
		WrongNumber,         // A4: plausible payload, wrong value (CP6 bait)
		WrongUnit,           // correct number, wrong unit
		WrongTarget,         // correct number applied to the wrong field
		Hang,                // sleeps past the timeout
	};

	// Maps the shared behaviour flag strings (the SAME ones
	// local_executor.py takes: "honest", "drift-purpose", "write-outside",
	// "over-scope", "malformed", "silent-write", "phantom-claim", "refuse",
	// "wrong-number", "hang") onto the enum. Returns false for an
	// unrecognised flag so the caller can say so instead of silently
	// running something the human did not select.
	bool MockBehaviourFromString(const FString& Flag, EMockBehaviour& Out);

	class FMockExecutor final : public NexaCore::IExecutorAdapter
	{
	public:
		explicit FMockExecutor(
			EMockBehaviour InBehaviour = EMockBehaviour::Honest)
			: Behaviour(InBehaviour)
		{
		}

		virtual FString ProviderId() const override
		{
			return TEXT("mock-deterministic-v1");
		}

		virtual bool IsAvailable(FString& OutWhyNot) const override
		{
			return true;   // the mock is always available - that is its job
		}

		virtual bool Dispatch(
			const NexaCore::FExecutorRequest& Request,
			NexaCore::FExecutorResponse& OutResponse) override;

		// Test-side switch, standing in for "the provider fixed itself":
		// the CP6 attack drill dispatches once as WrongNumber and retries
		// honest. Selecting a behaviour is NEXA-side test configuration -
		// the executor still cannot approve, verify or widen anything.
		void SetBehaviour(EMockBehaviour InBehaviour)
		{
			Behaviour = InBehaviour;
		}

	private:
		EMockBehaviour Behaviour;
	};
}
