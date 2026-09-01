// Diagnostics — run-log naming and retention.
//
// Deliberately plain C++ (no UObject, no engine subsystem) so the
// DELETION logic can be exercised headlessly by automation tests. Deleting
// files is the most dangerous thing this application does, so it is
// isolated here behind explicit, testable guards:
//
//   * only files whose name matches EXACTLY  nexa-run-<digits>.log  or
//     nexa-run-<digits>-<suffix>.log with <suffix> drawn from a fixed
//     allowlist (the launcher's build/engine/test logs for the same run)
//     are ever considered — anything else in the folder is reported as
//     skipped and is never touched;
//   * only the named folder is scanned, never recursively;
//   * the folder itself must pass IsFolderSafeForPrune (absolute, exists,
//     ends with the expected leaf name, not a drive root, not a system or
//     AppData path) or nothing is deleted at all;
//   * a dry run reports exactly what a real run would delete.
//
// Retention window is a parameter, not a constant, so tests can drive it.

#pragma once

#include "CoreMinimal.h"

namespace NexaRunLog
{
	// the only file shape this module will ever delete
	inline const TCHAR* FilePrefix = TEXT("nexa-run-");
	inline const TCHAR* FileExtension = TEXT(".log");
	// UnrealBuildTool writes a structured sibling beside its build log;
	// recognised ONLY together with a companion suffix, never on its own
	inline const TCHAR* CompanionJsonExtension = TEXT(".json");
	// the folder leaf the application logs into; the prune guard requires it
	inline const TCHAR* ExpectedFolderLeaf = TEXT("logs");
	// two days, as the owner specified
	inline constexpr double DefaultMaxAgeSeconds = 2.0 * 24.0 * 60.0 * 60.0;

	// nexa-run-<epochSeconds>.log
	FString MakeLogFileName(int64 EpochSeconds);

	// The launcher writes companion logs for the same run under the same
	// epoch (nexa-run-<epoch>-build.log and friends). They belong to us and
	// must expire with the run, so retention recognises exactly these
	// suffixes and no others. Adding a name here widens what can be
	// DELETED, so the list is fixed in code and covered by tests.
	bool IsKnownCompanionSuffix(const FString& Suffix);

	// strict: prefix, all-digit epoch, optional allowlisted companion
	// suffix, exact extension, nothing else
	bool IsOurLogFileName(const FString& FileName);

	struct FPruneResult
	{
		bool bFolderRejected = false;
		FString RejectReason;
		TArray<FString> Deleted;         // ours and older than the window
		TArray<FString> KeptOurs;        // ours but still inside the window
		TArray<FString> SkippedForeign;  // not ours — never touched
		TArray<FString> Failed;          // ours, old, but delete failed
	};

	// Fails CLOSED: if the folder does not pass every guard, nothing is
	// deleted and OutReason explains why.
	bool IsFolderSafeForPrune(const FString& Folder, FString& OutReason);

	FPruneResult PruneOldLogs(const FString& Folder, double MaxAgeSeconds,
	                          const FDateTime& NowUtc, bool bDryRun);

	// one-line human summary for the log header
	FString DescribePrune(const FPruneResult& Result, bool bDryRun);
}
