// Diagnostics — the run log: one epoch-named file per launch, in a
// dedicated logs folder on the project drive, with a real-time telemetry
// trace and automatic 2-day retention.
//
// THREADING CONTRACT (deliberate, because several engine values it reads
// are produced by other threads):
//
//   * Write()/Event() take a critical section and may be called from ANY
//     thread; the archive is only ever touched while that lock is held,
//     and every line is flushed so a crash still leaves a readable file.
//   * Tick() runs on the GAME thread (FTickableGameObject). All telemetry
//     sampling happens there.
//   * GPU timings come from GRHIGPUFrameTimeHistory, which is the engine's
//     own thread-safe pipe from the RHI/end-of-pipe threads to the game
//     thread. Our FState cursor is touched only in Tick(), so it needs no
//     lock of its own.
//   * Game/render/RHI thread millisecond counters (GGameThreadTime and
//     friends) are single uint32 values published by their own threads.
//     Reading them is a lock-free sample — the same thing `stat unit`
//     does. They can be one frame stale; that is acceptable for a trace
//     and is stated in the file header rather than hidden.
//   * The network probe is an async HTTP request; its completion callback
//     runs on the game thread and logs through the same lock.
//
// Nothing here participates in custody, physics, verdicts or evidence. It
// observes and records only.

#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "RHI.h"
#include "GPUProfiler.h"
#include "Interfaces/IHttpRequest.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"

#include "NexaRunLogSubsystem.generated.h"

class FArchive;

UCLASS()
class UNexaRunLogSubsystem : public UGameInstanceSubsystem,
                             public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return bActive; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual bool IsTickableInEditor() const override { return false; }

	// thread-safe structured line: [category] message
	void Event(const FString& Category, const FString& Message);

	const FString& GetLogFilePath() const { return LogFilePath; }
	const FString& GetLogFolder() const { return LogFolder; }
	bool IsActive() const { return bActive; }

private:
	FString ResolveLogFolder() const;
	void OpenLogFile(int64 EpochSeconds);
	void WriteHeader(const FString& PruneSummary);
	void WriteLine(const FString& Line);   // takes the lock
	void SampleTelemetry(float DeltaTime);
	void MaybeProbeNetwork();
	void StartLatencyProbe();
	void StartThroughputProbe();

	mutable FCriticalSection WriteLock;
	FArchive* LogArchive = nullptr;        // guarded by WriteLock
	FString LogFolder;
	FString LogFilePath;
	bool bActive = false;

	double UptimeSeconds = 0.0;
	double SecondsSinceTelemetry = 0.0;
	int32 FramesSinceTelemetry = 0;
	double WorstFrameMsSinceTelemetry = 0.0;

	// GPU frame-time cursor: game-thread only (see threading contract)
	FRHIGPUFrameTimeHistory::FState GpuHistoryState;
	double LastGpuMs = 0.0;

	// network probe state (game thread only)
	bool bNetworkProbeEnabled = true;
	bool bThroughputProbeEnabled = true;
	double SecondsSinceLatencyProbe = 1000.0;    // probe promptly at start
	double SecondsSinceThroughputProbe = 1000.0;
	FString ResolveLatencyProbeUrl() const;

	bool bLatencyProbeInFlight = false;
	bool bThroughputProbeInFlight = false;
	// LIFETIME: an HTTP probe outlives nothing quietly. The completion
	// delegate captures a weak pointer, never a raw this, and Deinitialize
	// cancels whatever is still in flight — otherwise a probe that finishes
	// after the game instance is torn down writes through a dead object.
	TWeakPtr<IHttpRequest, ESPMode::ThreadSafe> LatencyRequest;
	TWeakPtr<IHttpRequest, ESPMode::ThreadSafe> ThroughputRequest;
	double LastLatencyMs = -1.0;
	double LastThroughputKbps = -1.0;
	FString LastNetworkStatus = TEXT("not probed yet");
};
