# PS8 — Run logging, live telemetry, and log retention (v1.0)

Date: 2026-09-01 (local) / 2026-08-31 UTC
Owner request: an epoch-named log file written when the production command
runs, a debug log carrying real-time CPU / memory / GPU / network figures, a
**separate log folder**, and logic **inside the application** that deletes
only its own log files older than two days on every run — touching nothing
else. Plus: nothing written to the C: drive. Plus: check every dependency,
thread and synchronisation before changing code, and self-test.

This document records the design, the hazards that were found and fixed, and
the evidence from the self-tests. It is a working record, not a closure
record.

---

## 1. Where the files live

| What | Path |
|---|---|
| Log folder | `stool/logs` (on the project's own drive) |
| Application run log | `stool/logs/nexa-run-<epoch>.log` |
| Launcher companions | `stool/logs/nexa-run-<epoch>-{build,build-console,engine,tests,render,perf,launcher}.log` (+ UBT's `-build.json`) |
| Scratch / DDC | `stool/.run-tmp` |

The folder is resolved as: `-NexaLogDir=<path>` if the launcher passed one,
otherwise `ProjectDir/../../../logs`, which resolves to `stool/logs`. The
default is derived from the project's own location, so the log folder is
always on the same drive as the project — never C: — even when the
application is started by hand without the launcher.

`<epoch>` is UTC seconds. The launcher computes it with
`[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()`, **not** `Get-Date -UFormat %s`
— see defect 3 below.

---

## 2. Retention: the dangerous part, isolated and proven

Deleting files is the most destructive thing this application does, so the
rules live in `Diagnostics/NexaRunLog.{h,cpp}` as plain C++ with no UObject
and no engine subsystem, which lets the automation tests drive them
headlessly against real folders.

**A file is deleted only if every one of these holds:**

1. the folder passes `IsFolderSafeForPrune`: absolute, exists, not a drive
   root, leaf name is exactly `logs`, at least three path components deep,
   and does not resolve inside `/windows/`, `/program files`, `/programdata/`,
   `/appdata/` or `/system32/`. If the folder fails, **nothing is examined
   and nothing is deleted** — it fails closed;
2. the file name matches `nexa-run-<digits>.log`, or
   `nexa-run-<digits>-<suffix>.log|.json` where `<suffix>` is on a fixed,
   case-sensitive allowlist. `.json` is recognised **only** with a companion
   suffix, so an evidence receipt like `PS8-PERF-RECEIPT.json` can never
   match;
3. the file sits directly in that folder — the scan is non-recursive, so a
   log inside a subfolder is never touched;
4. its timestamp is readable (unreadable → kept, never guessed) and its age
   is **strictly greater** than 48 hours.

Everything else in the folder is recorded as `SkippedForeign` and left alone.
Retention runs **before** this run's own log file is created, so the new file
can never be a candidate for its own prune. `-NexaLogRetentionDryRun` reports
what a real run would delete without deleting anything.

---

## 3. Telemetry, and the threading contract behind it

`Diagnostics/NexaRunLogSubsystem` is a `UGameInstanceSubsystem` and a
`FTickableGameObject`. One telemetry line per second:

```
fps_avg fps_worst frame_ms game_ms render_ms rhi_ms gpu_ms
cpu_process_pct mem_used_mb mem_avail_mb net_latency_ms net_kbps
```

Synchronisation, stated rather than assumed:

- **`Write()` / `Event()` — any thread.** Guarded by a `FCriticalSection`,
  with a `Flush()` after every line so a crash still leaves the log on disk.
- **`Tick()` — game thread only.** All sampling happens there.
- **GPU time** comes from `GRHIGPUFrameTimeHistory`, the engine's own
  thread-safe pipe, with a cursor kept in game-thread-only state.
- **`GGameThreadTime` / `GRenderThreadTime` / `GRHIThreadTime`** are lock-free
  counters published by their own threads. They can be one frame stale. The
  log header says so instead of implying they are synchronised samples.
- **`cpu_process_pct`** is this process, not the machine. The header says so.
- **HTTP probe completion — game thread**, via a weak pointer (defect 4).

Probes: reachability against `https://www.google.com/generate_204` every
30 s, throughput against `https://speed.cloudflare.com/__down?bytes=100000`
every 120 s. Both are single samples, labelled as such — this is not a speed
test. Opt-outs: `-NexaNoNetProbe`, `-NexaNoNetSpeed`. The endpoint can be
redirected with `-NexaLatencyProbeUrl=<url>` for restricted networks.

Logging is never required for the experience to run: every call site guards
for a missing subsystem.

---

## 4. Defects found while building this, and their fixes

1. **Launcher companion logs would have accumulated forever.** The first
   naming rule accepted only `nexa-run-<digits>.log`, so the build, test,
   render and perf logs the launcher writes for the same run were classified
   as foreign and never expired. Fixed with the allowlisted-suffix rule, and
   covered by tests that also prove near-miss names are still refused.
2. **UnrealBuildTool writes a `-build.json` sibling** beside its build log,
   which the `.log`-only rule would also have left forever. `.json` is now
   accepted, but only together with a companion suffix.
3. **The launcher's epoch was wrong by the timezone offset.** In Windows
   PowerShell 5.1, `Get-Date -UFormat %s` counts from local time. The
   launcher stamped `1788234949` while the application, using true UTC,
   stamped `1788215210` — the same moment, 5 h 30 m apart, so the two sets of
   logs for one run did not line up. Now `[DateTimeOffset]::UtcNow`.
4. **The network probes captured a raw `this`.** If the game instance were
   torn down with a probe in flight, the completion delegate would write
   through a freed subsystem. Fixed: the delegate captures a
   `TWeakObjectPtr` and returns early if the subsystem is gone or closed, and
   `Deinitialize()` cancels both in-flight requests before closing the file.
5. **The log was UTF-8 without a BOM**, so Notepad and PowerShell 5's
   `Get-Content` rendered em dashes as mojibake. A BOM is now written when
   the file is created.

---

## 5. Self-test evidence

**Automation suite:** 26 tests, 26 successes, 0 failures — the 22 existing
tests plus `Diagnostics.LogNaming`, `Diagnostics.FolderGuard`,
`Diagnostics.Retention2Days`, `Diagnostics.RetentionBoundary`.

**Real-folder retention run** (the application, against `stool/logs`, with
deliberately aged files and decoys):

- deleted: 9 expired files of ours — three `nexa-run-<epoch>.log`, and the
  six launcher companions including `nexa-run-<epoch>-build.json`;
- kept: `nexa-run-1700000003.log` at 47 h, inside the window;
- untouched and byte-identical afterwards (SHA-256 compared before and
  after): `keep-me.txt`, `PS8-PERF-RECEIPT.json`, `nexa-run-oops.log`,
  `some-other.log`;
- untouched: `nested/nexa-run-1700000009.log`, aged 10 days — proving the
  scan does not recurse.

**Live log contents** (`nexa-run-1788215416.log`): header with engine
5.8.2, CPU model and core counts, GPU, RHI, physical memory, the retention
summary, the full command line; then 1 Hz telemetry lines with real values
(e.g. `fps_avg 84.34 gpu_ms 8.58 cpu_process_pct 30.4 mem_used_mb 2408.0`);
then network lines (`107.9 ms`, `5712.4 kbps`); then every custody, scene and
interaction event; then the closing line.

**Shutdown with a probe still open:** run with
`-NexaLatencyProbeUrl=https://10.255.255.1/hang`, so the probe was unfinished
when the session ended. Exit code 0, no crash, and no latency line in the log
— the cancelled callback correctly declined to write.

**Full production verify** (`nexa-stool.cmd verify`, epoch 1788215644):
build ok; automation 26/26; render check `PASSED: True`; perf
`avg_fps 94.24`, `min_frame_fps 58.82`, `budget_met: true` against the frozen
30 fps minimum rule.

---

## 6. The C: drive: what was fixed, and what could not be

Fixed: the log folder, all launcher logs, and the derived-data cache now
resolve to this drive.

Not fixed, and reported honestly: **UnrealBuildTool writes its own trace to
`%LOCALAPPDATA%\UnrealBuildTool\Trace.uba` on every build.** Tested directly:

- `-NoUBA` does not stop it;
- redirecting `LOCALAPPDATA` for the build process does not stop it;
- `-Session=` **does** stop it (verified: the C: file was untouched), but the
  build then fails with *"UBA executor is not expected to be invoked from a
  recursive UBT call"* — UE 5.8 always routes through the build accelerator,
  which requires that global trace.

So it cannot be switched off in UE 5.8 without breaking the build. What is
available is `nexa-stool.cmd offload-c`: a one-time, reversible move of that
folder onto this drive with a directory junction left behind, so the bytes
land here. It is a separate, explicit subcommand — it is not run silently as
part of a normal build, because it modifies a location outside this project.

---

## 7. Files changed

| File | Change |
|---|---|
| `Diagnostics/NexaRunLog.{h,cpp}` | new — epoch naming, companion allowlist, folder guard, non-recursive prune |
| `Diagnostics/NexaRunLogSubsystem.{h,cpp}` | new — log file lifetime, header, 1 Hz telemetry, network probes, documented threading contract |
| `Tests/DiagnosticsTests.cpp` | new — 4 tests over naming, folder guard, retention and its boundary |
| `NexaStool4D.Build.cs` | added `RHI`, `RenderCore`, `HTTP` |
| `Interaction/NexaStoolPlayerController.{h,cpp}` | mirrors custody, scene, interaction and DISAGREEMENT events into the run log |
| `nexa-stool.cmd` | creates `logs` and `.run-tmp`, UTC epoch, epoch-named companion logs, passes `-NexaLogDir`, new `logs` and `offload-c` subcommands |
