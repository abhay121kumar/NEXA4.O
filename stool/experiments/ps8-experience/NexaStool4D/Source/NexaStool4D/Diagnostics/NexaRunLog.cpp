#include "Diagnostics/NexaRunLog.h"

#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace NexaRunLog
{

FString MakeLogFileName(int64 EpochSeconds)
{
	return FString::Printf(TEXT("%s%lld%s"), FilePrefix, EpochSeconds,
	                       FileExtension);
}

bool IsKnownCompanionSuffix(const FString& Suffix)
{
	// exactly the companion logs nexa-stool.cmd writes for one run
	static const TCHAR* Allowed[] = {
		TEXT("build"), TEXT("build-console"), TEXT("engine"),
		TEXT("tests"), TEXT("render"), TEXT("perf"), TEXT("launcher")
	};
	for (const TCHAR* Candidate : Allowed)
	{
		if (Suffix.Equals(Candidate, ESearchCase::CaseSensitive))
		{
			return true;
		}
	}
	return false;
}

bool IsOurLogFileName(const FString& FileName)
{
	// exact shape: nexa-run-<digits>.log, or nexa-run-<digits>-<allowlisted
	// suffix>.log. Nothing else, ever.
	if (FileName != FPaths::GetCleanFilename(FileName))
	{
		return false;
	}
	const FString Prefix(FilePrefix);
	if (!FileName.StartsWith(Prefix, ESearchCase::CaseSensitive))
	{
		return false;
	}
	// .log always; .json only for a companion (UnrealBuildTool writes a
	// structured sibling next to its build log). A bare
	// nexa-run-<digits>.json is NOT ours — evidence receipts are .json and
	// must stay outside the reach of anything that deletes.
	FString Extension(FileExtension);
	bool bJsonCompanion = false;
	if (!FileName.EndsWith(Extension, ESearchCase::CaseSensitive))
	{
		if (!FileName.EndsWith(CompanionJsonExtension,
		                       ESearchCase::CaseSensitive))
		{
			return false;
		}
		Extension = CompanionJsonExtension;
		bJsonCompanion = true;
	}
	const int32 StemLength =
		FileName.Len() - Prefix.Len() - Extension.Len();
	if (StemLength <= 0)
	{
		return false;
	}
	const FString Stem = FileName.Mid(Prefix.Len(), StemLength);

	// split the stem at the FIRST hyphen: digits before it, companion
	// suffix after it. An epoch never contains a hyphen, so this is
	// unambiguous.
	FString Epoch = Stem;
	FString Suffix;
	int32 HyphenIndex = INDEX_NONE;
	if (Stem.FindChar(TEXT('-'), HyphenIndex))
	{
		Epoch = Stem.Left(HyphenIndex);
		Suffix = Stem.Mid(HyphenIndex + 1);
		if (!IsKnownCompanionSuffix(Suffix))
		{
			return false;
		}
	}
	else if (bJsonCompanion)
	{
		return false;   // .json is only ever recognised with a companion
	}
	if (Epoch.IsEmpty())
	{
		return false;
	}
	for (const TCHAR Character : Epoch)
	{
		if (!FChar::IsDigit(Character))
		{
			return false;
		}
	}
	return true;
}

bool IsFolderSafeForPrune(const FString& Folder, FString& OutReason)
{
	if (Folder.IsEmpty())
	{
		OutReason = TEXT("empty folder path");
		return false;
	}
	const FString Full = FPaths::ConvertRelativePathToFull(Folder);
	if (FPaths::IsDrive(Full))
	{
		OutReason = TEXT("refusing a drive root");
		return false;
	}
	// leaf must be the expected log folder name — this module never
	// prunes an arbitrary directory
	FString Normalised = Full;
	FPaths::NormalizeDirectoryName(Normalised);
	if (FPaths::GetCleanFilename(Normalised).Compare(
			ExpectedFolderLeaf, ESearchCase::IgnoreCase) != 0)
	{
		OutReason = FString::Printf(
			TEXT("folder leaf is '%s', expected '%s'"),
			*FPaths::GetCleanFilename(Normalised), ExpectedFolderLeaf);
		return false;
	}
	// must sit several levels deep: never C:\logs or D:\logs
	TArray<FString> Parts;
	Normalised.ParseIntoArray(Parts, TEXT("/"), true);
	if (Parts.Num() < 3)
	{
		OutReason = TEXT("folder is too close to the drive root");
		return false;
	}
	// never a system or per-user application-data location
	const FString Lower = Normalised.ToLower();
	static const TCHAR* Forbidden[] = {
		TEXT("/windows/"), TEXT("/program files"), TEXT("/programdata/"),
		TEXT("/appdata/"), TEXT("/system32/")
	};
	for (const TCHAR* Needle : Forbidden)
	{
		if (Lower.Contains(Needle))
		{
			OutReason = FString::Printf(
				TEXT("folder resolves inside a protected location (%s)"),
				Needle);
			return false;
		}
	}
	if (!IFileManager::Get().DirectoryExists(*Normalised))
	{
		OutReason = TEXT("folder does not exist");
		return false;
	}
	return true;
}

namespace
{
	// non-recursive: collects FILE names only, ignoring subdirectories
	class FTopLevelFileVisitor : public IPlatformFile::FDirectoryVisitor
	{
	public:
		TArray<FString> FileNames;

		virtual bool Visit(const TCHAR* FilenameOrDirectory,
		                   bool bIsDirectory) override
		{
			if (!bIsDirectory)
			{
				FileNames.Add(
					FPaths::GetCleanFilename(FilenameOrDirectory));
			}
			return true;
		}
	};
}

FPruneResult PruneOldLogs(const FString& Folder, double MaxAgeSeconds,
                          const FDateTime& NowUtc, bool bDryRun)
{
	FPruneResult Result;
	FString Reason;
	if (!IsFolderSafeForPrune(Folder, Reason))
	{
		Result.bFolderRejected = true;
		Result.RejectReason = Reason;
		return Result;   // fail closed: nothing is examined, nothing dies
	}
	FString Normalised = FPaths::ConvertRelativePathToFull(Folder);
	FPaths::NormalizeDirectoryName(Normalised);

	FTopLevelFileVisitor Visitor;
	IPlatformFile& PlatformFile = IPlatformFile::GetPlatformPhysical();
	PlatformFile.IterateDirectory(*Normalised, Visitor);

	for (const FString& FileName : Visitor.FileNames)
	{
		if (!IsOurLogFileName(FileName))
		{
			Result.SkippedForeign.Add(FileName);
			continue;
		}
		const FString FullPath = FPaths::Combine(Normalised, FileName);
		const FDateTime Timestamp = PlatformFile.GetTimeStamp(*FullPath);
		if (Timestamp == FDateTime::MinValue())
		{
			// unreadable timestamp: keep it rather than guess
			Result.KeptOurs.Add(FileName);
			continue;
		}
		const double AgeSeconds = (NowUtc - Timestamp).GetTotalSeconds();
		if (AgeSeconds <= MaxAgeSeconds)
		{
			Result.KeptOurs.Add(FileName);
			continue;
		}
		if (bDryRun)
		{
			Result.Deleted.Add(FileName);
			continue;
		}
		if (PlatformFile.DeleteFile(*FullPath))
		{
			Result.Deleted.Add(FileName);
		}
		else
		{
			Result.Failed.Add(FileName);
		}
	}
	return Result;
}

FString DescribePrune(const FPruneResult& Result, bool bDryRun)
{
	if (Result.bFolderRejected)
	{
		return FString::Printf(
			TEXT("retention REFUSED (nothing deleted): %s"),
			*Result.RejectReason);
	}
	return FString::Printf(
		TEXT("retention %s: deleted %d, kept %d of ours, left %d foreign "
		     "files untouched, %d failures"),
		bDryRun ? TEXT("DRY RUN") : TEXT("applied"),
		Result.Deleted.Num(), Result.KeptOurs.Num(),
		Result.SkippedForeign.Num(), Result.Failed.Num());
}

} // namespace NexaRunLog
