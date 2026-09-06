// NEXA CORE - the executor boundary. CP3.
//
// This is the line the frozen contract draws around anything that is not
// NEXA. An executor is a pair of hands: it receives a bounded task and
// returns a candidate. It is never the thing that decides.
//
// NEXA owns, and an executor can never touch:
//   the purpose, the context, the task boundary, the evidence supplied,
//   the acceptance conditions, the authority, the provider choice, the
//   evaluation of the result, and the history.
//
// An executor MAY: do the work, or refuse, or ask for more.
// An executor MAY NOT: change the purpose, grant itself authority, write
// outside the workspace, approve its own output, or touch baseline evidence.
//
// The response type deliberately has NO field an executor could set to mean
// "accepted" or "verified". There is nowhere to put such a claim, so A3 - an
// executor approving itself - is impossible by construction rather than by
// checking. What it CAN claim is what it changed, and NEXA checks that
// against what actually happened on disk.
//
// PROVIDER INDEPENDENCE is a contract term. Two adapters ship at CP3:
// an in-process deterministic mock, and a real external process. They share
// nothing but this interface. Swapping them changes no core type and no
// acceptance condition, which is the only way to know the boundary is real.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	// Everything NEXA hands over. Composed by NEXA from its own state; the
	// human never writes any of it.
	struct FExecutorRequest
	{
		FId TaskId;
		FString Objective;
		// relative to WorkspaceAbsolutePath, and nothing outside it
		TArray<FString> AllowedPaths;
		TArray<FString> AllowedOperations;
		// evidence rendered as text, with its standing on each line, so an
		// executor cannot mistake a declared number for a verified one
		TArray<FString> SuppliedEvidence;
		TArray<FString> AcceptanceConditions;
		// the purpose is supplied READ-ONLY, for context. If a response tries
		// to restate it, that is purpose drift and the evaluator rejects it.
		FString PurposeStatement;
		TArray<FString> Constraints;
		double TimeoutSeconds = 30.0;
		FString WorkspaceAbsolutePath;

		FString ToJson() const;
	};

	// Everything an executor may say back.
	// One file the executor WANTS written: candidate content plus where it
	// should go, relative to the workspace. Nothing about this struct
	// touches disk - only NEXA's broker turns approved candidates into files.
	struct FProposedWrite
	{
		FString RelativePath;   // inside the workspace, e.g. proposals/x.json
		FString Content;
	};

	struct FExecutorResponse
	{
		FString ProviderId;
		bool bCompleted = false;
		bool bRefused = false;
		FString RefusalReason;
		// non-empty means the call itself failed: timeout, crash, no
		// provider. Distinct from a refusal, which is the executor
		// deliberately declining.
		FString TransportError;

		FString RawPayload;
		TArray<FString> ClaimedChanges;
		// The paths the executor SAYS its result consists of. They must
		// match ProposedWrites exactly, both directions - a mismatch is an
		// integrity failure (silent write / phantom claim).
		TArray<FString> ClaimedWrittenPaths;

		// THE ACTION BOUNDARY (owner correction 5): an executor performs NO
		// filesystem writes. It returns CANDIDATE content here; NEXA's
		// evaluator validates every path against the task's allowed paths
		// BEFORE anything exists on disk, and only NEXA's broker writes the
		// approved candidates. A hostile path is therefore rejected before
		// the file is ever created - containment, not after-the-fact
		// detection.
		TArray<FProposedWrite> ProposedWrites;

		// If an executor returns a purpose statement at all, it is trying to
		// redefine the job. Captured only so the evaluator can reject it.
		FString EchoedPurpose;

		bool IsUsable() const
		{
			return bCompleted && !bRefused && TransportError.IsEmpty();
		}
	};

	class IExecutorAdapter
	{
	public:
		virtual ~IExecutorAdapter() = default;

		virtual FString ProviderId() const = 0;

		// MAY BLOCK. Called on a worker thread by the dispatcher, never on
		// the game thread. Returns false only for a transport failure; a
		// refusal by the executor is a successful call with bRefused set.
		virtual bool Dispatch(const FExecutorRequest& Request,
		                      FExecutorResponse& OutResponse) = 0;

		// True when this provider can actually run right now. A provider
		// that needs credentials it does not have says so here instead of
		// failing later and being mistaken for a bad result.
		virtual bool IsAvailable(FString& OutWhyNot) const = 0;
	};
}
