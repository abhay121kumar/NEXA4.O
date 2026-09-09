# Phase 2 — Real-time 4D world kernel — record v1.0

**Date:** 2026-09-06
**Status:** PHASE 2 IMPLEMENTED; suites pass; gate `PHASE2-VERIFICATION-20260906-183311.json` = PHASE 2 PASS
(9/9 checkpoints). Written from the saved verdicts only.
**Hardware profile (measured by the gate):** 13th Gen Intel Core i7-1355U, 15.7 GB, matches the contract's
`minimum` profile. No rendering exists yet; RT-1/RT-2 frame-time targets are measured from Phase 3.

## What the roadmap required (verbatim)

> Build the engine that owns active world state. Components: World storage. Incremental dirty-region
> calculation. Job scheduler. Timeline clock. Event dispatcher. Background creation jobs. Asset streaming.
> Snapshot publication. Transaction application. Save/load lifecycle.
> Checkpoint: Runtime remains responsive during background generation. Thousands of entities update
> incrementally. Consumers cannot corrupt authoritative state. Performance is measured using fixed
> hardware profiles.

## What was built

| Component | Where | Notes |
|---|---|---|
| World storage + transaction application | `libs/runtime/kernel.hpp` (`WorldKernel`) over `libs/world`, `libs/transactions` | the ONLY write path is `submit(WorldChangeSet)` on the kernel thread |
| Incremental dirty regions | `WorldKernel::deltaSince(generation)` | per-generation Added/Changed/Removed entity entries; bounded history (10,000 generations) with an explicit `complete=false` resync signal |
| Job scheduler | `libs/runtime/scheduler.hpp` | worker threads run jobs that RETURN change sets; exceptions become structured `JOB_FAILED` results |
| Timeline clock | `libs/runtime/clock.hpp` | play/pause/rate/seek, clamped to the world's duration |
| Event dispatcher | `libs/runtime/dispatcher.hpp` | thread-safe enqueue; delivery only on the thread that calls `tick()` |
| Background creation jobs | `WorldKernel::scheduleJob` + `tick(budget_ms)` | completed change sets integrated within the frame budget; the rest wait for the next tick |
| Asset streaming | `WorldKernel::requestAsset` | file read on a worker; completion enters the world as a change set on `asset_ref`; missing asset = structured failure, world unchanged |
| Snapshot publication | `snapshot()` → `shared_ptr<const World>`; `view()` → `const World&` | immutable copies; consumers have no write access |
| Save/load lifecycle | `save()` (temp file + rename), `load()` | load resets history and forces consumer resync |
| Dynamic state | `behaviour::dynamicStateAt(t)` | only time-driven variables, O(behaviours + keyframes) |

**Transaction log rewritten (O(touched), not O(world)).** Phase 1A recorded 2,586 ms per local edit on
50,000 entities because every transaction copied and canonically serialised the whole world. The log now
applies in place, captures only the records it touches as before/after fragments (Command pattern), rolls
back from the fragment on failure, and undoes/redoes by fragment upsert plus id-counter restore. The
frozen Phase 1A suites (`unit_transactions` 19/19, `unit_world` 24/24, `perf_large_world` 7/7,
`compat_migration` 26/26) pass unchanged on the new log, which is the compatibility proof.

## Runs

**Run 1** (`PHASE2-RUN1-ctest.log`): 7 of 9 programs passed; two named checks failed, both in test code,
neither in the kernel. Preserved as `PHASE2-RUN1-unit-runtime-FAILED.json` and
`PHASE2-RUN1-perf-kernel-FAILED.json`.

1. `kernel.ticks_sampled` — 96 ticks in a fixed 3 s window; the sampling loop assumed sub-millisecond sleep
   granularity, Windows timers tick at ~15.6 ms. Change: the loop runs until ≥ 120 samples, the window has
   elapsed, and no job is pending. RT-3 and the p95 criteria were unchanged and had already passed.
2. `perf.world_intact_after_undo` — the perf fixture built an invalid world (`p - 2` assumed ids advance by
   two per part; with relations allocated they advance by three → 49,700 dangling relations at 50,000
   entities). A standalone diagnostic (`tools/profiling/diag_undo_subtree.cpp`) showed identical problem
   counts before and after undo and an identical content hash, so the kernel restored exactly what it was
   given. Change: fixture tracks the previous part id explicitly. The check that caught it is unchanged.

**Run 2** (`PHASE2-RUN2-ctest.log`): 9 of 9 programs pass. Gate run (rebuild + ctest): PHASE 2 PASS,
0 compiler warnings, dependency direction clean.

| Suite | Checks | Pass | Controls red |
|---|---|---|---|
| unit_runtime | 25 | 25 | 3 / 3 |
| perf_kernel (50,000 entities) | 9 | 9 | — |
| Phase 1 + Phase 1A suites (unchanged) | 162 | 162 | 16 / 16 |

## Checkpoint evidence (numbers from `unit-runtime.json`, `perf-kernel.json`)

| Checkpoint | Evidence |
|---|---|
| Runtime remains responsive during background generation | 50 background jobs generate a T3 world (5,000 parts) while the main thread ticks at 60 Hz with an 8 ms budget: tick **p95 0.018 ms, max 8.18 ms** (RT-3 ≤ 100 ms met); all 5,000 parts integrated; ≥ 120 ticks sampled. Control: a 60 ms handler makes the stall detector report `over_budget` |
| Thousands of entities update incrementally | a consumer mirror rebuilt ONLY from `deltaSince` over 50 chunks + one removal equals the authoritative per-entity canonical for all 5,000 entities, with ≤ 5,061 record pulls (no rescans). Control: a consumer that ignores deltas is stale |
| Consumers cannot corrupt authoritative state | `view()` is `const World&`; `snapshot()` is `shared_ptr<const World>`; a reader thread hashing a snapshot during 100 writes saw 0 changes; invalid or constraint-violating change sets leave content untouched (1A suite) |
| Performance measured on a fixed hardware profile | gate records the CPU and matches it to the contract's minimum profile. On 50,000 entities: local edit **0.10 ms**, undo **0.03 ms**, redo **0.01 ms**, add 100 entities **0.62 ms**, remove a 500-part subtree **15.6 ms**, undo it **6.8 ms**, snapshot copy **34.8 ms**, dynamic state with no behaviours **0.008 ms** |
| Components present | generation counter and deltas; clock seek/play/rate/clamp; jobs integrated on tick with events delivered on the tick thread; atomic save with no temp file left; load forces resync; missing file → `FILE_NOT_FOUND`; asset load → `loaded/bytes/content_hash`; missing asset → `ASSET_NOT_FOUND`, world unchanged; undo/redo emit correct deltas |

Contract requirements exercised: RT-3 (main-thread stall), 4D-1/-2/-5/-7 (state at t, events, timeline
navigation, deterministic playback), ED-1..ED-4 through the unchanged 1A suites.

## Known limits carried forward

- `snapshot()` copies the world (34.8 ms at 50,000 entities). Adequate for publication on demand; a
  persistent/structural-sharing snapshot is deferred until a consumer needs many per second.
- Change-set integration is serial on the kernel thread; a single huge change set can exceed a frame
  budget. The generation pipeline (Phase 6) must chunk its output, as the responsiveness test does.
- Windows sleep granularity (~15.6 ms) bounds the cadence of any test loop; frame pacing in Phase 3 uses
  the renderer's own clock.
- `perf_large_world` (frozen 1A suite) still reports its own timings through the same log; both suites
  now measure the O(touched) log.

## Process honesty

- Tests were authored before the kernel and the rewritten log; two compile-fix passes preceded run 1.
- Run 1 failed two checks; both failures were in test code and are preserved; the retries name the check
  and the change; no assertion or threshold was edited. One cosmetic test edit (unused variable) was made
  to reach 0 warnings.
- The diagnostic program printed ~60 KB to the console, which the harness persisted under
  `D:\claude-config\...\tool-results` (D:, not C:).
- `nexa4d/` remains uncommitted; the sequence claims cannot be independently proven from git until the
  owner commits.

## Next

Phase 3 — first interactive projection through an Unreal adapter. The core has no Unreal dependency
(dependency checker: 0 violations).
