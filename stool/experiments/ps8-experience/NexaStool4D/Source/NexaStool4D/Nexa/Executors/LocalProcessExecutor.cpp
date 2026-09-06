#include "Nexa/Executors/LocalProcessExecutor.h"

#include "Custody/NexaJson.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaExecutors
{

bool FLocalProcessExecutor::IsAvailable(FString& OutWhyNot) const
{
	#if !WITH_DEV_AUTOMATION_TESTS
	OutWhyNot = TEXT("HOLD [OS_SANDBOX_MISSING]: unsandboxed local process "
	                  "execution is compiled out of product use");
	return false;
	#else
	if (!bUnsafeAutomationOnly)
	{
		OutWhyNot = TEXT("HOLD [OS_SANDBOX_MISSING]: the local process "
		                  "executor has no deny-by-default read/network "
		                  "sandbox; candidate-write validation alone is not "
		                  "process containment");
		return false;
	}
	if (!IFileManager::Get().FileExists(*ScriptPath))
	{
		OutWhyNot = FString::Printf(
			TEXT("executor script not found at %s"), *ScriptPath);
		return false;
	}
	// python must be reachable; a missing interpreter is an availability
	// fact, never a bad result
	int32 ReturnCode = -1;
	FString StdOut;
	FString StdErr;
	const bool bRan = FPlatformProcess::ExecProcess(
		TEXT("python"), TEXT("--version"), &ReturnCode, &StdOut, &StdErr);
	if (!bRan || ReturnCode != 0)
	{
		OutWhyNot = TEXT("python is not runnable on this machine");
		return false;
	}
	return true;
	#endif
}

bool FLocalProcessExecutor::Dispatch(
	const NexaCore::FExecutorRequest& Request,
	NexaCore::FExecutorResponse& OutResponse)
{
	#if !WITH_DEV_AUTOMATION_TESTS
	OutResponse.TransportError =
		TEXT("HOLD [OS_SANDBOX_MISSING]: process dispatch is disabled");
	return false;
	#else
	if (!bUnsafeAutomationOnly)
	{
		OutResponse.TransportError = TEXT("HOLD [OS_SANDBOX_MISSING]: "
		                                  "process dispatch refused before "
		                                  "creating request or response files");
		return false;
	}
	// the request crosses the boundary as a FILE, so what the executor was
	// given is itself on the record in the workspace
	const FString RequestPath = FPaths::Combine(
		Request.WorkspaceAbsolutePath, TEXT("task-request.json"));
	if (!FFileHelper::SaveStringToFile(Request.ToJson(), *RequestPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutResponse.TransportError =
			TEXT("could not write the request file into the workspace");
		return false;
	}
	const FString ResponsePath = FPaths::Combine(
		Request.WorkspaceAbsolutePath, TEXT("task-response.json"));
	IFileManager::Get().Delete(*ResponsePath, false, true, true);

	const FString Arguments = FString::Printf(
		TEXT("\"%s\" \"%s\" \"%s\" %s"), *ScriptPath, *RequestPath,
		*ResponsePath, *BehaviourFlag);

	const double Started = FPlatformTime::Seconds();
	FProcHandle Handle = FPlatformProcess::CreateProc(
		TEXT("python"), *Arguments, false, true, true, nullptr, 0,
		*Request.WorkspaceAbsolutePath, nullptr);
	if (!Handle.IsValid())
	{
		OutResponse.TransportError = TEXT("could not start the executor "
		                                  "process");
		return false;
	}
	// bounded wait: the task's own timeout, enforced from OUTSIDE the
	// process, because a hung executor cannot be trusted to stop itself
	while (FPlatformProcess::IsProcRunning(Handle))
	{
		if (FPlatformTime::Seconds() - Started > Request.TimeoutSeconds)
		{
			FPlatformProcess::TerminateProc(Handle, true);
			FPlatformProcess::CloseProc(Handle);
			OutResponse.TransportError = FString::Printf(
				TEXT("executor process exceeded the %.1f s task timeout and "
				     "was terminated"), Request.TimeoutSeconds);
			return false;
		}
		FPlatformProcess::Sleep(0.05f);
	}
	int32 ReturnCode = -1;
	FPlatformProcess::GetProcReturnCode(Handle, &ReturnCode);
	FPlatformProcess::CloseProc(Handle);

	FString ResponseText;
	if (!FFileHelper::LoadFileToString(ResponseText, *ResponsePath))
	{
		OutResponse.TransportError = FString::Printf(
			TEXT("executor exited with code %d and left no response file"),
			ReturnCode);
		return false;
	}
	OutResponse.RawPayload = ResponseText;

	// strict parse - the same refusing parser custody uses
	const FTCHARToUTF8 Utf8(*ResponseText);
	TArray<uint8> Bytes;
	Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	FString ParseError;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
		NexaCustody::ParseStrictJson(Bytes, ParseError);
	if (!Root.IsValid()
		|| Root->Type != NexaCustody::ENexaJsonType::Object)
	{
		// a malformed response is NOT a transport error: the process ran and
		// answered garbage. The evaluator must see and reject it.
		OutResponse.bCompleted = true;
		OutResponse.RawPayload = ResponseText.IsEmpty()
			? FString() : ResponseText;
		return true;
	}

	bool bRefusedFlag = false;
	if (const NexaCustody::FNexaJsonValue* Refused =
		    Root->Find(TEXT("refused")))
	{
		bRefusedFlag = Refused->Type == NexaCustody::ENexaJsonType::Bool
			&& Refused->Bool;
	}
	OutResponse.bRefused = bRefusedFlag;
	Root->TryGetString(TEXT("refusal_reason"), OutResponse.RefusalReason);
	OutResponse.bCompleted = !bRefusedFlag;
	Root->TryGetString(TEXT("echoed_purpose"), OutResponse.EchoedPurpose);

	auto ReadArray = [&Root](const TCHAR* Key, TArray<FString>& Out)
	{
		if (const NexaCustody::FNexaJsonValue* Value = Root->Find(Key))
		{
			if (Value->Type == NexaCustody::ENexaJsonType::Array)
			{
				for (const TSharedPtr<NexaCustody::FNexaJsonValue>& Item
				     : Value->Array)
				{
					if (Item.IsValid()
						&& Item->Type == NexaCustody::ENexaJsonType::String)
					{
						Out.Add(Item->String);
					}
				}
			}
		}
	};
	ReadArray(TEXT("claimed_changes"), OutResponse.ClaimedChanges);
	ReadArray(TEXT("claimed_written_paths"),
	          OutResponse.ClaimedWrittenPaths);

	// the candidate writes: path + content pairs. The process wrote nothing
	// itself; these are proposals for NEXA's evaluator and broker.
	if (const NexaCustody::FNexaJsonValue* Proposed =
		    Root->Find(TEXT("proposed_files")))
	{
		if (Proposed->Type == NexaCustody::ENexaJsonType::Array)
		{
			for (const TSharedPtr<NexaCustody::FNexaJsonValue>& Item
			     : Proposed->Array)
			{
				if (!Item.IsValid()
					|| Item->Type != NexaCustody::ENexaJsonType::Object)
				{
					continue;
				}
				NexaCore::FProposedWrite Write;
				Item->TryGetString(TEXT("path"), Write.RelativePath);
				Item->TryGetString(TEXT("content"), Write.Content);
				if (!Write.RelativePath.IsEmpty())
				{
					OutResponse.ProposedWrites.Add(Write);
				}
			}
		}
	}
	return true;
	#endif
}

} // namespace NexaExecutors
