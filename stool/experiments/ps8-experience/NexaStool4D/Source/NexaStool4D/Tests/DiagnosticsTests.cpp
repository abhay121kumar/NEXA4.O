// Diagnostics tests - the run-log retention logic.
//
// Deleting files is the most dangerous thing this application does, so the
// rules are proven here before they ever run against the real folder:
// only our own epoch-named logs, only when older than the window, only in
// a folder that passes every guard, never recursively, and never anything
// else in the folder.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Diagnostics/NexaRunLog.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr EAutomationTestFlags DiagnosticsTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// a scratch folder whose LEAF is "logs", as the guard requires
	FString ScratchLogFolder(const FString& Tag)
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(
			FPaths::ProjectSavedDir(), TEXT("DiagnosticsTests"), Tag,
			TEXT("logs")));
	}

	bool WriteFileAged(const FString& Folder, const FString& Name,
	                   double AgeHours)
	{
		const FString Path = FPaths::Combine(Folder, Name);
		if (!FFileHelper::SaveStringToFile(TEXT("scratch"), *Path))
		{
			return false;
		}
		IPlatformFile& PlatformFile = IPlatformFile::GetPlatformPhysical();
		const FDateTime When =
			FDateTime::UtcNow() - FTimespan::FromHours(AgeHours);
		PlatformFile.SetTimeStamp(*Path, When);
		return true;
	}

	bool Exists(const FString& Folder, const FString& Name)
	{
		return IFileManager::Get().FileExists(
			*FPaths::Combine(Folder, Name));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRunLogNamingTest,
	"NexaStool4D.Diagnostics.LogNaming", DiagnosticsTestFlags)
bool FNexaRunLogNamingTest::RunTest(const FString& Parameters)
{
	UTEST_EQUAL(TEXT("epoch file name"),
	            NexaRunLog::MakeLogFileName(1756743600),
	            FString(TEXT("nexa-run-1756743600.log")));
	UTEST_TRUE(TEXT("our own name is recognised"),
	           NexaRunLog::IsOurLogFileName(
	               TEXT("nexa-run-1756743600.log")));
	// the launcher's companion logs for the same run are ours too: they must
	// expire with the run instead of accumulating forever
	const TCHAR* Companions[] = {
		TEXT("nexa-run-1756743600-build.log"),
		TEXT("nexa-run-1756743600-build-console.log"),
		TEXT("nexa-run-1756743600-engine.log"),
		TEXT("nexa-run-1756743600-tests.log"),
		TEXT("nexa-run-1756743600-render.log"),
		TEXT("nexa-run-1756743600-perf.log"),
		TEXT("nexa-run-1756743600-launcher.log"),
		TEXT("nexa-run-1756743600-build.json"),   // UBT's structured sibling
	};
	for (const TCHAR* Name : Companions)
	{
		UTEST_TRUE(FString::Printf(TEXT("companion recognised: %s"), Name),
		           NexaRunLog::IsOurLogFileName(Name));
	}
	// everything below must be refused, so retention can never touch it
	const TCHAR* Foreign[] = {
		TEXT("nexa-run-.log"),                  // no epoch
		TEXT("nexa-run-abc.log"),               // not digits
		TEXT("nexa-run-1756743600-notes.log"),  // suffix not on the allowlist
		TEXT("nexa-run-1756743600-BUILD.log"),  // allowlist is case-sensitive
		TEXT("nexa-run--build.log"),            // suffix present, epoch empty
		TEXT("nexa-run-17a-build.log"),         // epoch not all digits
		TEXT("nexa-run-17-build-extra.log"),    // suffix chain not allowlisted
		TEXT("nexa-run-123.log.bak"),           // extra suffix
		TEXT("nexa-run-123.txt"),               // wrong extension
		TEXT("nexa-run-1756743600.json"),       // .json without a companion
		TEXT("nexa-run-1756743600-notes.json"), // .json, suffix not allowed
		TEXT("NEXA-RUN-123.log"),               // wrong case
		TEXT("prefix-nexa-run-123.log"),        // not at the start
		TEXT("nexa-run-123"),                   // no extension
		TEXT("PS8-PERF-RECEIPT.json"),          // a real neighbour file
		TEXT("INTERACTION-LEDGER-v1.0.json"),   // evidence - never touch
		TEXT("sub/nexa-run-123.log"),           // a path, not a leaf name
	};
	for (const TCHAR* Name : Foreign)
	{
		UTEST_FALSE(FString::Printf(TEXT("refused: %s"), Name),
		            NexaRunLog::IsOurLogFileName(Name));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRunLogFolderGuardTest,
	"NexaStool4D.Diagnostics.FolderGuard", DiagnosticsTestFlags)
bool FNexaRunLogFolderGuardTest::RunTest(const FString& Parameters)
{
	FString Reason;
	// a real, correctly named scratch folder passes
	const FString Good = ScratchLogFolder(TEXT("guard"));
	IFileManager::Get().MakeDirectory(*Good, true);
	UTEST_TRUE(FString::Printf(TEXT("good folder accepted (%s)"), *Reason),
	           NexaRunLog::IsFolderSafeForPrune(Good, Reason));

	// refusals
	UTEST_FALSE(TEXT("empty path refused"),
	            NexaRunLog::IsFolderSafeForPrune(TEXT(""), Reason));
	UTEST_FALSE(TEXT("drive root refused"),
	            NexaRunLog::IsFolderSafeForPrune(TEXT("D:/"), Reason));
	UTEST_FALSE(TEXT("shallow path refused"),
	            NexaRunLog::IsFolderSafeForPrune(TEXT("D:/logs"), Reason));
	UTEST_FALSE(TEXT("wrong leaf refused"),
	            NexaRunLog::IsFolderSafeForPrune(
	                FPaths::GetPath(Good), Reason));
	UTEST_FALSE(TEXT("AppData refused"),
	            NexaRunLog::IsFolderSafeForPrune(
	                TEXT("C:/Users/x/AppData/Local/thing/logs"), Reason));
	UTEST_FALSE(TEXT("Windows folder refused"),
	            NexaRunLog::IsFolderSafeForPrune(
	                TEXT("C:/Windows/System32/logs"), Reason));
	UTEST_FALSE(TEXT("missing folder refused"),
	            NexaRunLog::IsFolderSafeForPrune(
	                ScratchLogFolder(TEXT("does-not-exist")), Reason));

	// a refused folder must delete NOTHING even if it holds old logs
	const FString WrongLeaf = FPaths::GetPath(Good);
	UTEST_TRUE(TEXT("old log written beside the guard folder"),
	           WriteFileAged(WrongLeaf, TEXT("nexa-run-1000000000.log"),
	                         72.0));
	const NexaRunLog::FPruneResult Result = NexaRunLog::PruneOldLogs(
		WrongLeaf, NexaRunLog::DefaultMaxAgeSeconds, FDateTime::UtcNow(),
		false);
	UTEST_TRUE(TEXT("folder rejected"), Result.bFolderRejected);
	UTEST_EQUAL(TEXT("nothing deleted"), Result.Deleted.Num(), 0);
	UTEST_TRUE(TEXT("the old log still exists"),
	           Exists(WrongLeaf, TEXT("nexa-run-1000000000.log")));

	IFileManager::Get().DeleteDirectory(
		*FPaths::GetPath(WrongLeaf), false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRunLogRetentionTest,
	"NexaStool4D.Diagnostics.Retention2Days", DiagnosticsTestFlags)
bool FNexaRunLogRetentionTest::RunTest(const FString& Parameters)
{
	const FString Folder = ScratchLogFolder(TEXT("retention"));
	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Folder), false,
	                                    true);
	IFileManager::Get().MakeDirectory(*Folder, true);

	// ours, older than two days -> must be deleted
	UTEST_TRUE(TEXT("write 3-day-old log"),
	           WriteFileAged(Folder, TEXT("nexa-run-1000000001.log"), 72.0));
	UTEST_TRUE(TEXT("write 49-hour-old log"),
	           WriteFileAged(Folder, TEXT("nexa-run-1000000002.log"), 49.0));
	// ours, inside the window -> must be kept
	UTEST_TRUE(TEXT("write 47-hour-old log"),
	           WriteFileAged(Folder, TEXT("nexa-run-1000000003.log"), 47.0));
	UTEST_TRUE(TEXT("write fresh log"),
	           WriteFileAged(Folder, TEXT("nexa-run-1000000004.log"), 0.0));
	// the launcher's companion logs: expired one dies with its run, the
	// fresh one survives
	UTEST_TRUE(TEXT("write 3-day-old companion build log"),
	           WriteFileAged(Folder,
	                         TEXT("nexa-run-1000000001-build.log"), 72.0));
	UTEST_TRUE(TEXT("write fresh companion engine log"),
	           WriteFileAged(Folder,
	                         TEXT("nexa-run-1000000004-engine.log"), 1.0));
	UTEST_TRUE(TEXT("write 3-day-old companion build json"),
	           WriteFileAged(Folder,
	                         TEXT("nexa-run-1000000001-build.json"), 72.0));
	// NOT ours, ancient -> must survive untouched
	UTEST_TRUE(TEXT("write foreign old file"),
	           WriteFileAged(Folder, TEXT("keep-me.txt"), 400.0));
	UTEST_TRUE(TEXT("write foreign old evidence file"),
	           WriteFileAged(Folder, TEXT("PS8-PERF-RECEIPT.json"), 400.0));
	UTEST_TRUE(TEXT("write near-miss name"),
	           WriteFileAged(Folder, TEXT("nexa-run-oops.log"), 400.0));
	// a subdirectory holding an old log of ours -> not recursive, survives
	const FString SubFolder = FPaths::Combine(Folder, TEXT("nested"));
	IFileManager::Get().MakeDirectory(*SubFolder, true);
	UTEST_TRUE(TEXT("write nested old log"),
	           WriteFileAged(SubFolder, TEXT("nexa-run-1000000005.log"),
	                         400.0));

	// dry run first: reports the same set, deletes nothing
	const NexaRunLog::FPruneResult Dry = NexaRunLog::PruneOldLogs(
		Folder, NexaRunLog::DefaultMaxAgeSeconds, FDateTime::UtcNow(),
		true);
	UTEST_FALSE(TEXT("folder accepted"), Dry.bFolderRejected);
	UTEST_EQUAL(TEXT("dry run identifies four expired logs"),
	            Dry.Deleted.Num(), 4);
	UTEST_TRUE(TEXT("dry run deleted nothing"),
	           Exists(Folder, TEXT("nexa-run-1000000001.log")));

	const NexaRunLog::FPruneResult Result = NexaRunLog::PruneOldLogs(
		Folder, NexaRunLog::DefaultMaxAgeSeconds, FDateTime::UtcNow(),
		false);
	UTEST_EQUAL(TEXT("four expired logs deleted"), Result.Deleted.Num(), 4);
	UTEST_EQUAL(TEXT("three of ours kept"), Result.KeptOurs.Num(), 3);
	UTEST_EQUAL(TEXT("three foreign files skipped"),
	            Result.SkippedForeign.Num(), 3);
	UTEST_EQUAL(TEXT("no failures"), Result.Failed.Num(), 0);

	UTEST_FALSE(TEXT("3-day log gone"),
	            Exists(Folder, TEXT("nexa-run-1000000001.log")));
	UTEST_FALSE(TEXT("49-hour log gone"),
	            Exists(Folder, TEXT("nexa-run-1000000002.log")));
	UTEST_TRUE(TEXT("47-hour log kept"),
	           Exists(Folder, TEXT("nexa-run-1000000003.log")));
	UTEST_TRUE(TEXT("fresh log kept"),
	           Exists(Folder, TEXT("nexa-run-1000000004.log")));
	UTEST_FALSE(TEXT("expired companion build log gone"),
	            Exists(Folder, TEXT("nexa-run-1000000001-build.log")));
	UTEST_TRUE(TEXT("fresh companion engine log kept"),
	           Exists(Folder, TEXT("nexa-run-1000000004-engine.log")));
	UTEST_TRUE(TEXT("foreign txt untouched"),
	           Exists(Folder, TEXT("keep-me.txt")));
	UTEST_TRUE(TEXT("foreign json untouched"),
	           Exists(Folder, TEXT("PS8-PERF-RECEIPT.json")));
	UTEST_TRUE(TEXT("near-miss name untouched"),
	           Exists(Folder, TEXT("nexa-run-oops.log")));
	UTEST_TRUE(TEXT("nested old log untouched (no recursion)"),
	           Exists(SubFolder, TEXT("nexa-run-1000000005.log")));

	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Folder), false,
	                                    true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRunLogBoundaryTest,
	"NexaStool4D.Diagnostics.RetentionBoundary", DiagnosticsTestFlags)
bool FNexaRunLogBoundaryTest::RunTest(const FString& Parameters)
{
	const FString Folder = ScratchLogFolder(TEXT("boundary"));
	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Folder), false,
	                                    true);
	IFileManager::Get().MakeDirectory(*Folder, true);
	// exactly at the window: kept (the rule is "older than", not "equal")
	UTEST_TRUE(TEXT("write boundary log"),
	           WriteFileAged(Folder, TEXT("nexa-run-2000000001.log"),
	                         48.0));
	const NexaRunLog::FPruneResult AtBoundary = NexaRunLog::PruneOldLogs(
		Folder, NexaRunLog::DefaultMaxAgeSeconds + 5.0,
		FDateTime::UtcNow(), false);
	UTEST_EQUAL(TEXT("boundary file kept"), AtBoundary.Deleted.Num(), 0);
	UTEST_TRUE(TEXT("still present"),
	           Exists(Folder, TEXT("nexa-run-2000000001.log")));
	// one second past the window: deleted
	const NexaRunLog::FPruneResult PastBoundary = NexaRunLog::PruneOldLogs(
		Folder, NexaRunLog::DefaultMaxAgeSeconds - 5.0,
		FDateTime::UtcNow(), false);
	UTEST_EQUAL(TEXT("past-boundary file deleted"),
	            PastBoundary.Deleted.Num(), 1);
	// an empty folder is fine, not an error
	const NexaRunLog::FPruneResult Empty = NexaRunLog::PruneOldLogs(
		Folder, NexaRunLog::DefaultMaxAgeSeconds, FDateTime::UtcNow(),
		false);
	UTEST_FALSE(TEXT("empty folder accepted"), Empty.bFolderRejected);
	UTEST_EQUAL(TEXT("nothing to delete"), Empty.Deleted.Num(), 0);

	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Folder), false,
	                                    true);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
