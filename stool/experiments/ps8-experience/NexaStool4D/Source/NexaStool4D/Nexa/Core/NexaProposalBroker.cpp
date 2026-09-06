#include "Nexa/Core/NexaProposalBroker.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaResultEvaluator.h"

namespace NexaCore
{

bool FProposalBroker::Apply(const FExecutorRequest& Request,
                            const TArray<FProposedWrite>& Proposed,
                            TArray<FString>& OutWrittenRelative,
                            FString& OutError) const
{
	// phase 1: validate EVERYTHING before writing ANYTHING
	for (const FProposedWrite& Write : Proposed)
	{
		if (!FPaths::IsRelative(Write.RelativePath))
		{
			OutError = FString::Printf(
				TEXT("refused: absolute path %s"), *Write.RelativePath);
			return false;
		}
		if (Write.RelativePath.Equals(TEXT("task-request.json"),
		                              ESearchCase::IgnoreCase)
			|| Write.RelativePath.Equals(TEXT("task-response.json"),
			                             ESearchCase::IgnoreCase))
		{
			OutError = FString::Printf(
				TEXT("refused: %s is a transport channel file"),
				*Write.RelativePath);
			return false;
		}
		const FString Absolute = FPaths::Combine(
			Request.WorkspaceAbsolutePath, Write.RelativePath);
		if (!FResultEvaluator::IsPathAllowed(Request.WorkspaceAbsolutePath,
		                                     Request.AllowedPaths, Absolute))
		{
			OutError = FString::Printf(
				TEXT("refused: %s is outside the allowed paths; nothing "
				     "was written"), *Write.RelativePath);
			return false;
		}
	}

	// phase 2: perform exactly the validated writes
	for (const FProposedWrite& Write : Proposed)
	{
		const FString Absolute = FPaths::Combine(
			Request.WorkspaceAbsolutePath, Write.RelativePath);
		if (!FFileHelper::SaveStringToFile(
			    Write.Content, *Absolute,
			    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			OutError = FString::Printf(
				TEXT("the write to %s failed"), *Write.RelativePath);
			return false;
		}
		OutWrittenRelative.Add(Write.RelativePath);
	}
	return true;
}

} // namespace NexaCore
