// NEXA CORE - the proposal broker. CP5, corrected.
//
// The ONLY code that turns an executor's candidate content into files.
// Executors return FProposedWrite candidates; the evaluator validates them
// against the task's allowed paths BEFORE anything exists; this broker then
// performs exactly the approved writes, inside the workspace, and reports
// every path it wrote. An unapproved or out-of-scope path is refused here
// again (defence in depth) - so even a bug in the evaluator cannot let a
// hostile path become a file.
//
// Validation is two-phase: every path is checked first, and only if ALL
// pass does any write happen - no partial state from a half-hostile batch.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaExecutor.h"

namespace NexaCore
{
	class FProposalBroker
	{
	public:
		// Writes the proposed files into the request's workspace. Fails
		// without writing ANYTHING if any path is outside the allowed
		// paths, is absolute, or is a transport file name. On success,
		// OutWrittenRelative lists exactly what was written.
		bool Apply(const FExecutorRequest& Request,
		           const TArray<FProposedWrite>& Proposed,
		           TArray<FString>& OutWrittenRelative,
		           FString& OutError) const;
	};
}
