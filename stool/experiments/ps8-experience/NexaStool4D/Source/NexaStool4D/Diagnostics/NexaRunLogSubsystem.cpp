#include "Diagnostics/NexaRunLogSubsystem.h"

#include "Diagnostics/NexaRunLog.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/EngineVersion.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"

namespace
{
	constexpr double TelemetryPeriodSeconds = 1.0;
	constexpr double LatencyProbePeriodSeconds = 30.0;
	constexpr double ThroughputProbePeriodSeconds = 120.0;
	// tiny, purpose-built connectivity endpoint (204, no payload)
	const TCHAR* LatencyProbeUrl =
		TEXT("https://www.google.com/generate_204");
	// ~100 kB download used to sample real throughput
	const TCHAR* ThroughputProbeUrl =
		TEXT("https://speed.cloudflare.com/__down?bytes=100000");
	constexpr float ProbeTimeoutSeconds = 8.0f;
}

void UNexaRunLogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	bNetworkProbeEnabled =
		!FParse::Param(FCommandLine::Get(), TEXT("NexaNoNetProbe"));
	bThroughputProbeEnabled = bNetworkProbeEnabled
		&& !FParse::Param(FCommandLine::Get(), TEXT("NexaNoNetSpeed"));

	LogFolder = ResolveLogFolder();
	IFileManager::Get().MakeDirectory(*LogFolder, true);

	// retention FIRST, before this run's own file exists, so the new file
	// can never be a candidate for its own prune
	const bool bDryRun = FParse::Param(FCommandLine::Get(),
	                                   TEXT("NexaLogRetentionDryRun"));
	const NexaRunLog::FPruneResult Prune = NexaRunLog::PruneOldLogs(
		LogFolder, NexaRunLog::DefaultMaxAgeSeconds, FDateTime::UtcNow(),
		bDryRun);

	OpenLogFile(FDateTime::UtcNow().ToUnixTimestamp());
	if (!bActive)
	{
		return;
	}
	WriteHeader(NexaRunLog::DescribePrune(Prune, bDryRun));
	for (const FString& Name : Prune.Deleted)
	{
		Event(TEXT("retention"),
		      FString::Printf(TEXT("deleted expired log %s"), *Name));
	}
	for (const FString& Name : Prune.Failed)
	{
		Event(TEXT("retention"),
		      FString::Printf(TEXT("FAILED to delete %s"), *Name));
	}
	for (const FString& Name : Prune.SkippedForeign)
	{
		Event(TEXT("retention"),
		      FString::Printf(TEXT("left untouched (not our log): %s"),
		                      *Name));
	}
}

void UNexaRunLogSubsystem::Deinitialize()
{
	// stop the probes before anything else: a request still in flight would
	// otherwise complete against a subsystem that no longer exists. Cancel
	// fires the delegate with bSucceeded=false, which the weak-pointer guard
	// inside it handles.
	if (const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Pending =
		    LatencyRequest.Pin())
	{
		Pending->CancelRequest();
	}
	if (const TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Pending =
		    ThroughputRequest.Pin())
	{
		Pending->CancelRequest();
	}
	LatencyRequest.Reset();
	ThroughputRequest.Reset();

	if (bActive)
	{
		Event(TEXT("session"),
		      FString::Printf(TEXT("run log closing after %.1f s"),
		                      UptimeSeconds));
		FScopeLock Lock(&WriteLock);
		if (LogArchive)
		{
			LogArchive->Flush();
			LogArchive->Close();
			delete LogArchive;
			LogArchive = nullptr;
		}
		bActive = false;
	}
	Super::Deinitialize();
}

FString UNexaRunLogSubsystem::ResolveLogFolder() const
{
	// explicit wins: the launcher passes the folder it created
	FString FromCommandLine;
	if (FParse::Value(FCommandLine::Get(), TEXT("NexaLogDir="),
	                  FromCommandLine) && !FromCommandLine.IsEmpty())
	{
		return FPaths::ConvertRelativePathToFull(FromCommandLine);
	}
	// otherwise: <repo>/stool/logs, derived from the project location, so
	// logs always land on the project's own drive and never on C:
	// ProjectDir = .../stool/experiments/ps8-experience/NexaStool4D/
	return FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT("../../../logs")));
}

void UNexaRunLogSubsystem::OpenLogFile(int64 EpochSeconds)
{
	LogFilePath = FPaths::Combine(
		LogFolder, NexaRunLog::MakeLogFileName(EpochSeconds));
	FScopeLock Lock(&WriteLock);
	const bool bExisted = IFileManager::Get().FileExists(*LogFilePath);
	LogArchive = IFileManager::Get().CreateFileWriter(
		*LogFilePath, FILEWRITE_Append | FILEWRITE_AllowRead);
	bActive = (LogArchive != nullptr);
	if (bActive && !bExisted)
	{
		// Lines are UTF-8 (engine strings can carry em dashes and the like).
		// Windows text tools — Notepad, PowerShell 5's Get-Content — assume
		// the ANSI code page unless a BOM says otherwise, and then render
		// the log as mojibake. One BOM on a new file keeps a debug log
		// readable in whatever the person debugging happens to open.
		const uint8 Bom[] = { 0xEF, 0xBB, 0xBF };
		LogArchive->Serialize(const_cast<uint8*>(Bom), 3);
	}
}

void UNexaRunLogSubsystem::WriteLine(const FString& Line)
{
	FScopeLock Lock(&WriteLock);
	if (!LogArchive)
	{
		return;
	}
	FTCHARToUTF8 Utf8(*Line);
	LogArchive->Serialize(const_cast<ANSICHAR*>(Utf8.Get()), Utf8.Length());
	const ANSICHAR NewLine[] = "\r\n";
	LogArchive->Serialize(const_cast<ANSICHAR*>(NewLine), 2);
	LogArchive->Flush();   // survive a crash
}

void UNexaRunLogSubsystem::Event(const FString& Category,
                                 const FString& Message)
{
	WriteLine(FString::Printf(
		TEXT("%s | %11.3f | %-11s | %s"),
		*FDateTime::UtcNow().ToString(TEXT("%Y-%m-%dT%H:%M:%S.%sZ")),
		UptimeSeconds, *Category, *Message));
}

void UNexaRunLogSubsystem::WriteHeader(const FString& PruneSummary)
{
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
	const FPlatformMemoryConstants& MemoryConstants =
		FPlatformMemory::GetConstants();
	WriteLine(TEXT("================================================="));
	WriteLine(TEXT("NEXA PS-001 run log"));
	WriteLine(FString::Printf(TEXT("  file            : %s"),
	                          *LogFilePath));
	WriteLine(FString::Printf(TEXT("  folder          : %s"), *LogFolder));
	WriteLine(FString::Printf(TEXT("  epoch (UTC)     : %lld"),
	                          FDateTime::UtcNow().ToUnixTimestamp()));
	WriteLine(FString::Printf(TEXT("  local time      : %s"),
	                          *FDateTime::Now().ToString()));
	WriteLine(FString::Printf(TEXT("  engine          : %s"),
	                          *FEngineVersion::Current().ToString()));
	WriteLine(FString::Printf(TEXT("  project dir     : %s"),
	                          *FPaths::ConvertRelativePathToFull(
		                          FPaths::ProjectDir())));
	WriteLine(FString::Printf(TEXT("  saved dir       : %s"),
	                          *FPaths::ConvertRelativePathToFull(
		                          FPaths::ProjectSavedDir())));
	WriteLine(FString::Printf(TEXT("  os              : %s"),
	                          *FPlatformMisc::GetOSVersion()));
	WriteLine(FString::Printf(TEXT("  cpu             : %s (%d cores, %d "
	                               "logical)"),
	                          *FPlatformMisc::GetCPUBrand(),
	                          FPlatformMisc::NumberOfCores(),
	                          FPlatformMisc::NumberOfCoresIncludingHyperthreads()));
	WriteLine(FString::Printf(TEXT("  gpu             : %s"),
	                          *FPlatformMisc::GetPrimaryGPUBrand()));
	WriteLine(FString::Printf(TEXT("  rhi             : %s"),
	                          GDynamicRHI ? GDynamicRHI->GetName()
	                                      : TEXT("none")));
	WriteLine(FString::Printf(TEXT("  physical memory : %.1f GB total"),
	                          double(MemoryConstants.TotalPhysical)
	                          / (1024.0 * 1024.0 * 1024.0)));
	WriteLine(FString::Printf(TEXT("  retention       : %s (window %.0f h)"),
	                          *PruneSummary,
	                          NexaRunLog::DefaultMaxAgeSeconds / 3600.0));
	WriteLine(FString::Printf(TEXT("  network probe   : latency %s, "
	                               "throughput %s"),
	                          bNetworkProbeEnabled ? TEXT("on") : TEXT("off"),
	                          bThroughputProbeEnabled ? TEXT("on")
	                                                  : TEXT("off")));
	WriteLine(FString::Printf(TEXT("  command line    : %s"),
	                          FCommandLine::Get()));
	WriteLine(TEXT("-------------------------------------------------"));
	WriteLine(TEXT("telemetry columns: fps_avg fps_worst frame_ms "
	               "game_ms render_ms rhi_ms gpu_ms cpu_process_pct "
	               "mem_used_mb mem_avail_mb net_latency_ms net_kbps"));
	WriteLine(TEXT("note: thread/GPU millisecond counters are lock-free "
	               "samples published by their own threads and may be one "
	               "frame stale; cpu_process_pct is THIS PROCESS, not the "
	               "whole machine; net_* come from explicit probes, not "
	               "from a continuous speed measurement"));
	WriteLine(TEXT("================================================="));
}

void UNexaRunLogSubsystem::Tick(float DeltaTime)
{
	if (!bActive)
	{
		return;
	}
	UptimeSeconds += double(DeltaTime);
	SecondsSinceTelemetry += double(DeltaTime);
	++FramesSinceTelemetry;
	WorstFrameMsSinceTelemetry =
		FMath::Max(WorstFrameMsSinceTelemetry, double(DeltaTime) * 1000.0);

	// drain the engine's GPU frame-time pipe every tick (it is a small
	// ring buffer; keeping the newest value is what stat unit does)
	uint64 GpuCycles = 0;
	while (GpuHistoryState.PopFrameCycles(GpuCycles)
	       != FRHIGPUFrameTimeHistory::EResult::Empty)
	{
		LastGpuMs = FPlatformTime::ToMilliseconds64(GpuCycles);
	}

	if (SecondsSinceTelemetry >= TelemetryPeriodSeconds)
	{
		SampleTelemetry(DeltaTime);
	}
	MaybeProbeNetwork();
}

void UNexaRunLogSubsystem::SampleTelemetry(float DeltaTime)
{
	const double Window = SecondsSinceTelemetry;
	const double AverageFps =
		Window > 0.0 ? double(FramesSinceTelemetry) / Window : 0.0;
	const double WorstFps = WorstFrameMsSinceTelemetry > 0.0
		? 1000.0 / WorstFrameMsSinceTelemetry : 0.0;

	// process CPU: update then read (the engine also updates this per
	// frame; calling it again is cheap and makes the sample explicit)
	FPlatformTime::UpdateCPUTime(DeltaTime);
	const FCPUTime CpuTime = FPlatformTime::GetCPUTime();
	const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();

	const double GameMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
	const double RenderMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
	const double RhiMs = FPlatformTime::ToMilliseconds(GRHIThreadTime);

	WriteLine(FString::Printf(
		TEXT("%s | %11.3f | %-11s | fps_avg=%6.2f fps_worst=%6.2f "
		     "frame_ms=%6.2f game_ms=%6.2f render_ms=%6.2f rhi_ms=%6.2f "
		     "gpu_ms=%6.2f cpu_process_pct=%5.1f mem_used_mb=%7.1f "
		     "mem_avail_mb=%8.1f net_latency_ms=%7.1f net_kbps=%9.1f"),
		*FDateTime::UtcNow().ToString(TEXT("%Y-%m-%dT%H:%M:%S.%sZ")),
		UptimeSeconds, TEXT("telemetry"),
		AverageFps, WorstFps,
		Window > 0.0 ? (Window * 1000.0 / FMath::Max(1, FramesSinceTelemetry))
		             : 0.0,
		GameMs, RenderMs, RhiMs, LastGpuMs,
		CpuTime.CPUTimePct,
		double(Memory.UsedPhysical) / (1024.0 * 1024.0),
		double(Memory.AvailablePhysical) / (1024.0 * 1024.0),
		LastLatencyMs, LastThroughputKbps));

	SecondsSinceTelemetry = 0.0;
	FramesSinceTelemetry = 0;
	WorstFrameMsSinceTelemetry = 0.0;
}

void UNexaRunLogSubsystem::MaybeProbeNetwork()
{
	if (!bNetworkProbeEnabled)
	{
		return;
	}
	const double Delta = FApp::GetDeltaTime();
	SecondsSinceLatencyProbe += Delta;
	SecondsSinceThroughputProbe += Delta;
	if (!bLatencyProbeInFlight
		&& SecondsSinceLatencyProbe >= LatencyProbePeriodSeconds)
	{
		SecondsSinceLatencyProbe = 0.0;
		StartLatencyProbe();
	}
	if (bThroughputProbeEnabled && !bThroughputProbeInFlight
		&& SecondsSinceThroughputProbe >= ThroughputProbePeriodSeconds)
	{
		SecondsSinceThroughputProbe = 0.0;
		StartThroughputProbe();
	}
}

FString UNexaRunLogSubsystem::ResolveLatencyProbeUrl() const
{
	// -NexaLatencyProbeUrl=<url> replaces the reachability endpoint. Useful
	// behind a proxy that blocks the default, and it is how the shutdown
	// path is exercised: point it at an unroutable address and the probe is
	// still in flight when the session ends.
	FString Override;
	if (FParse::Value(FCommandLine::Get(), TEXT("NexaLatencyProbeUrl="),
	                  Override) && !Override.IsEmpty())
	{
		return Override;
	}
	return LatencyProbeUrl;
}

void UNexaRunLogSubsystem::StartLatencyProbe()
{
	bLatencyProbeInFlight = true;
	const double StartedAt = FPlatformTime::Seconds();
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
		FHttpModule::Get().CreateRequest();
	Request->SetURL(ResolveLatencyProbeUrl());
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(ProbeTimeoutSeconds);
	LatencyRequest = Request;
	TWeakObjectPtr<UNexaRunLogSubsystem> WeakThis(this);
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis, StartedAt](FHttpRequestPtr, FHttpResponsePtr Response,
		                      bool bSucceeded)
		{
			// completion runs on the game thread; the subsystem may already
			// be gone (shutdown cancels in-flight probes)
			UNexaRunLogSubsystem* const Self = WeakThis.Get();
			if (!Self || !Self->bActive)
			{
				return;
			}
			Self->bLatencyProbeInFlight = false;
			const double ElapsedMs =
				(FPlatformTime::Seconds() - StartedAt) * 1000.0;
			if (bSucceeded && Response.IsValid())
			{
				Self->LastLatencyMs = ElapsedMs;
				Self->LastNetworkStatus = FString::Printf(
					TEXT("reachable (HTTP %d)"), Response->GetResponseCode());
			}
			else
			{
				Self->LastLatencyMs = -1.0;
				Self->LastNetworkStatus = TEXT("unreachable");
			}
			Self->Event(TEXT("network"),
			            FString::Printf(
				            TEXT("latency probe %s: %s, %.1f ms"),
				            *Self->ResolveLatencyProbeUrl(),
				            *Self->LastNetworkStatus, ElapsedMs));
		});
	if (!Request->ProcessRequest())
	{
		bLatencyProbeInFlight = false;
		LastNetworkStatus = TEXT("probe could not start");
		Event(TEXT("network"), TEXT("latency probe could not start"));
	}
}

void UNexaRunLogSubsystem::StartThroughputProbe()
{
	bThroughputProbeInFlight = true;
	const double StartedAt = FPlatformTime::Seconds();
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
		FHttpModule::Get().CreateRequest();
	Request->SetURL(ThroughputProbeUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(ProbeTimeoutSeconds);
	ThroughputRequest = Request;
	TWeakObjectPtr<UNexaRunLogSubsystem> WeakThis(this);
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis, StartedAt](FHttpRequestPtr, FHttpResponsePtr Response,
		                      bool bSucceeded)
		{
			UNexaRunLogSubsystem* const Self = WeakThis.Get();
			if (!Self || !Self->bActive)
			{
				return;
			}
			Self->bThroughputProbeInFlight = false;
			const double Elapsed = FPlatformTime::Seconds() - StartedAt;
			if (bSucceeded && Response.IsValid() && Elapsed > 0.0)
			{
				const int64 Bytes = Response->GetContentLength() > 0
					? Response->GetContentLength()
					: int64(Response->GetContent().Num());
				Self->LastThroughputKbps =
					(double(Bytes) * 8.0 / 1000.0) / Elapsed;
				Self->Event(TEXT("network"),
				            FString::Printf(
					            TEXT("throughput probe: %lld bytes in %.3f s "
					                 "= %.1f kbps (single-stream HTTP sample, "
					                 "not a full speed test)"),
					            Bytes, Elapsed, Self->LastThroughputKbps));
			}
			else
			{
				Self->LastThroughputKbps = -1.0;
				Self->Event(TEXT("network"),
				            TEXT("throughput probe failed or was blocked"));
			}
		});
	if (!Request->ProcessRequest())
	{
		bThroughputProbeInFlight = false;
		Event(TEXT("network"), TEXT("throughput probe could not start"));
	}
}

TStatId UNexaRunLogSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UNexaRunLogSubsystem, STATGROUP_Tickables);
}
