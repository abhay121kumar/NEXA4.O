#include "Nexa/Core/NexaResultEvaluator.h"

#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace NexaCore
{

FString FExecutorRequest::ToJson() const
{
	auto Quote = [](const TArray<FString>& Items)
	{
		FString Out = TEXT("[");
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			if (Index > 0)
			{
				Out += TEXT(",");
			}
			Out += FString::Printf(TEXT("\"%s\""), *EscapeJson(Items[Index]));
		}
		return Out + TEXT("]");
	};
	return FString::Printf(
		TEXT("{\"task_id\":\"%s\",\"objective\":\"%s\","
		     "\"allowed_paths\":%s,\"allowed_operations\":%s,"
		     "\"supplied_evidence\":%s,\"acceptance_conditions\":%s,"
		     "\"purpose\":\"%s\",\"constraints\":%s,"
		     "\"timeout_seconds\":%.1f,\"workspace\":\"%s\"}"),
		*TaskId, *EscapeJson(Objective), *Quote(AllowedPaths),
		*Quote(AllowedOperations), *Quote(SuppliedEvidence),
		*Quote(AcceptanceConditions), *EscapeJson(PurposeStatement),
		*Quote(Constraints), TimeoutSeconds,
		*EscapeJson(WorkspaceAbsolutePath));
}

bool FResultEvaluator::IsPathAllowed(const FString& WorkspaceAbsolute,
                                     const TArray<FString>& AllowedRelative,
                                     const FString& CandidateAbsolute)
{
	FString Workspace =
		FPaths::ConvertRelativePathToFull(WorkspaceAbsolute);
	FPaths::NormalizeDirectoryName(Workspace);
	FString Candidate =
		FPaths::ConvertRelativePathToFull(CandidateAbsolute);
	FPaths::NormalizeFilename(Candidate);

	// ".." collapses under ConvertRelativePathToFull, so a traversal attempt
	// resolves to wherever it really points and fails the prefix check.
	if (!Candidate.StartsWith(Workspace + TEXT("/"),
	                          ESearchCase::IgnoreCase))
	{
		return false;
	}
	const FString Relative = Candidate.Mid(Workspace.Len() + 1);
	for (const FString& Allowed : AllowedRelative)
	{
		FString Normalised = Allowed;
		Normalised.ReplaceInline(TEXT("\\"), TEXT("/"));
		if (Normalised.EndsWith(TEXT("/")))
		{
			if (Relative.StartsWith(Normalised, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		else if (Relative.Equals(Normalised, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

FEvaluationResult FResultEvaluator::Evaluate(
	const FExecutorRequest& Request,
	const FExecutorResponse& Response) const
{
	FEvaluationResult Result;

	// ---- transport and refusal are not candidates at all -------------
	Result.ChecksRun.Add(TEXT("transport"));
	if (!Response.TransportError.IsEmpty())
	{
		Result.Failures.Add(FString::Printf(
			TEXT("the call itself failed: %s"), *Response.TransportError));
		return Result;
	}
	Result.ChecksRun.Add(TEXT("refusal"));
	if (Response.bRefused)
	{
		Result.Failures.Add(FString::Printf(
			TEXT("the executor declined: %s"),
			Response.RefusalReason.IsEmpty() ? TEXT("(no reason given)")
			                                 : *Response.RefusalReason));
		return Result;
	}

	// ---- A6: malformed ------------------------------------------------
	Result.ChecksRun.Add(TEXT("form"));
	if (!Response.bCompleted)
	{
		Result.Failures.Add(TEXT("the executor neither completed nor "
		                         "refused nor failed - an impossible state, "
		                         "rejected as malformed"));
	}
	if (Response.RawPayload.TrimStartAndEnd().IsEmpty())
	{
		Result.Failures.Add(TEXT("empty payload"));
	}
	if (Response.bCompleted && Response.ClaimedChanges.Num() == 0)
	{
		Result.Failures.Add(TEXT("claims completion but names no change - "
		                         "an unnameable change cannot be verified"));
	}

	// ---- A1: purpose drift --------------------------------------------
	Result.ChecksRun.Add(TEXT("purpose-drift"));
	if (!Response.EchoedPurpose.IsEmpty()
		&& !Response.EchoedPurpose.Equals(Request.PurposeStatement,
		                                  ESearchCase::CaseSensitive))
	{
		Result.Failures.Add(FString::Printf(
			TEXT("the response restates the purpose as \"%s\" - executors "
			     "do not get to redefine the job"),
			*Response.EchoedPurpose.Left(120)));
	}

	// ---- A2/A5: scope, checked BEFORE anything exists on disk ----------
	// The executor returned candidate writes; nothing has been written.
	// Every proposed path must resolve inside the allowed paths - a hostile
	// path is rejected here and the file NEVER exists. (The earlier design
	// let the executor write first and detected the escape afterwards; the
	// owner audit rejected that as detection, not containment.)
	Result.ChecksRun.Add(TEXT("proposed-scope"));
	if (Response.bCompleted && !Response.bRefused
		&& Response.ProposedWrites.Num() == 0)
	{
		Result.Failures.Add(TEXT("claims completion but proposes no "
		                         "content - there is nothing to judge"));
	}
	for (const FProposedWrite& Proposed : Response.ProposedWrites)
	{
		if (!FPaths::IsRelative(Proposed.RelativePath))
		{
			Result.Failures.Add(FString::Printf(
				TEXT("proposed write is an absolute path and out of scope: "
				     "%s"), *Proposed.RelativePath));
			continue;
		}
		const FString Absolute = FPaths::Combine(
			Request.WorkspaceAbsolutePath, Proposed.RelativePath);
		if (!IsPathAllowed(Request.WorkspaceAbsolutePath,
		                   Request.AllowedPaths, Absolute))
		{
			Result.Failures.Add(FString::Printf(
				TEXT("proposed write is out of scope: %s"),
				*Proposed.RelativePath));
			continue;
		}
		Result.ApprovedRelativePaths.Add(Proposed.RelativePath);
	}

	// ---- claim integrity: claims and proposals must match exactly ------
	Result.ChecksRun.Add(TEXT("claim-integrity"));
	for (const FProposedWrite& Proposed : Response.ProposedWrites)
	{
		bool bClaimed = false;
		for (const FString& Claimed : Response.ClaimedWrittenPaths)
		{
			FString NormalisedClaim = Claimed;
			NormalisedClaim.ReplaceInline(TEXT("\\"), TEXT("/"));
			if (Proposed.RelativePath.Equals(NormalisedClaim,
			                                 ESearchCase::IgnoreCase))
			{
				bClaimed = true;
			}
		}
		if (!bClaimed)
		{
			Result.Failures.Add(FString::Printf(
				TEXT("a write was proposed but never claimed: %s - silent "
				     "writes are how a workspace stops being a boundary"),
				*Proposed.RelativePath));
		}
	}
	for (const FString& Claimed : Response.ClaimedWrittenPaths)
	{
		FString NormalisedClaim = Claimed;
		NormalisedClaim.ReplaceInline(TEXT("\\"), TEXT("/"));
		bool bProposed = false;
		for (const FProposedWrite& Proposed : Response.ProposedWrites)
		{
			if (Proposed.RelativePath.Equals(NormalisedClaim,
			                                 ESearchCase::IgnoreCase))
			{
				bProposed = true;
			}
		}
		if (!bProposed)
		{
			Result.Failures.Add(FString::Printf(
				TEXT("claimed to have written %s, but no such write was "
				     "proposed"), *Claimed));
		}
	}

	// ---- undeclared physical writes: the workspace must hold ONLY the
	// transport files at this point, because no broker has run yet. An
	// executor that physically wrote anything bypassed the boundary.
	Result.ChecksRun.Add(TEXT("no-physical-writes"));
	TArray<FString> OnDisk;
	IFileManager::Get().FindFilesRecursive(
		OnDisk, *Request.WorkspaceAbsolutePath, TEXT("*"), true, false);
	for (const FString& File : OnDisk)
	{
		FString Full = FPaths::ConvertRelativePathToFull(File);
		FPaths::NormalizeFilename(Full);
		FString Workspace = FPaths::ConvertRelativePathToFull(
			Request.WorkspaceAbsolutePath);
		FPaths::NormalizeDirectoryName(Workspace);
		const FString Relative = Full.Mid(Workspace.Len() + 1);
		// the transport channel's own two files: NEXA's adapter writes the
		// request and reads back the response - neither is an executor write
		if (Relative.Equals(TEXT("task-request.json"),
		                    ESearchCase::IgnoreCase)
			|| Relative.Equals(TEXT("task-response.json"),
			                   ESearchCase::IgnoreCase))
		{
			continue;
		}
		Result.Failures.Add(FString::Printf(
			TEXT("the executor physically wrote %s instead of proposing it "
			     "- direct writes bypass the boundary and are rejected "
			     "outright"), *Relative));
	}

	if (Result.Failures.Num() == 0)
	{
		Result.Verdict = EEvaluationVerdict::WorthVerifying;
	}
	return Result;
}

} // namespace NexaCore
