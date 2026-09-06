// NEXA CORE - result evaluation. CP3.
//
// NEXA does not trust what came back. Before any verification of CONTENT
// (CP6), the evaluator rejects results that are wrong in FORM or in SCOPE:
//
//   A1 purpose drift    - the response restates or replaces the purpose;
//   A2 scope escape     - a claimed or actual write lands outside the
//                         allowed paths, or outside the workspace entirely;
//   A5 over-scope       - a change touches something the task did not permit;
//   A6 malformed        - the payload is empty, unparsable, or claims
//                         nothing while claiming completion.
//
// A3 (self-approval) needs no rule here: the response type has no field that
// could carry an approval, so there is nothing to reject.
//
// The evaluator is UNIVERSAL and shares no logic with any executor. It never
// computes the domain answer; it only establishes whether the response is a
// well-formed, in-bounds candidate worth verifying at all.
//
// It also compares CLAIMS against REALITY: the paths the executor says it
// wrote are checked against what is actually on disk in the workspace.
// A claim of a file that does not exist, or a file on disk that was never
// claimed, is a rejection - silent writes are how a workspace stops being a
// boundary.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaExecutor.h"

namespace NexaCore
{
	enum class EEvaluationVerdict : uint8
	{
		WorthVerifying,   // in form and in bounds; CP6 decides on content
		Rejected,
	};

	struct FEvaluationResult
	{
		EEvaluationVerdict Verdict = EEvaluationVerdict::Rejected;
		TArray<FString> ChecksRun;
		TArray<FString> Failures;   // every reason, not just the first
		// the PROPOSED relative paths that passed every scope check - the
		// only writes the broker may perform. Nothing is on disk yet when
		// this is produced; that is the point.
		TArray<FString> ApprovedRelativePaths;
	};

	class FResultEvaluator
	{
	public:
		// Evaluates form and scope. Reads the workspace directory to compare
		// claims with reality; writes nothing.
		FEvaluationResult Evaluate(const FExecutorRequest& Request,
		                           const FExecutorResponse& Response) const;

		// True when Path stays inside the workspace and matches one of the
		// allowed relative paths. Exposed for tests and for the CP5 write
		// gate, so both use the same rule.
		static bool IsPathAllowed(const FString& WorkspaceAbsolute,
		                          const TArray<FString>& AllowedRelative,
		                          const FString& CandidateAbsolute);
	};
}
