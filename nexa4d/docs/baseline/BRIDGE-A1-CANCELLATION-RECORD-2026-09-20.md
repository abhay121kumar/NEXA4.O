# Bridge A.1 — cancellation as an application request state

Checkpoint: item A.1 of `docs/architecture/BRIDGE-ARCHITECTURE-REVIEW-2026-09-19.md`.
Status: **implemented, unit-tested, integrated. Not product-accepted** — no model acceptance run was made for this.

## 1. The demonstrated failure

Evidence: `builds/ue/logs/run-nexa-app-20260920-184832.log`, the owner's run of 2026-09-20.

Prompt (line 1618): `Create a small three-storey family home with a ground floor and a first floor and second floor.`

```
1729  13.30.35:897  LogSlate:   Window 'NexaStudio' being destroyed          <- the owner closed it
1733  13.30.36:095  LogWindows: RequestExit(0, UGameEngine::Tick.ViewportClosed)
1735  13.30.36:142  LogInit:    PreExit Game.
1704  13.30.36:265  NexaPass: 297.8s | The model runtime did not answer: no response (12030).
1705  13.30.36:266  NexaPass: 297.8s | 5 relations derived from the parts' roles and names
1706  13.30.40:359  NexaPass: 301.9s | 2 open relations asked as bounded questions: 0 answered, 2 left open
1707  13.30.40:384  NexaPass: 302.0s | Assessment: ...
```

**4.2 seconds of work after `PreExit Game`, including one new model request** (line 1706 is a question sent to a
runtime that was already being torn down).

Two things this corrects in the record:

- The `12030` is not a latency timeout. It is our own shutdown killing the runtime while a call was in flight. The
  same misreading was made on 2026-09-19 and stated to the owner as a 920 s timeout; it was 384 s and caused by the
  window closing. Both times the number and the cause were wrong.
- Killing the model process is **not** cancellation. `Deinitialize()` called `StopModel()` and then *waited* for the
  worker. The worker had no way to learn that nobody was waiting for its answer, so it went on to the next pass.

The source said as much, in a comment that had become the design:

```cpp
// A model call in flight cannot be cancelled, but the runtime it is talking to can be stopped; ...
```

## 2. What changed

| File | Change |
|---|---|
| `libs/foundation/include/nexa/foundation/cancellation.hpp` | **New.** `CancellationToken`: one-way, thread-safe, first reason wins. Lives in `foundation` because both the model seam (`intent`) and the pipeline (`application`) may depend on it and on nothing else. |
| `libs/application/.../nexa_application.hpp` | `understand(prompt, progress, cancel)`. New `askModel()` — **the only place that calls `completeJson`** (five call sites collapsed into one), which refuses to ask anything once stopped. `stopped()` checked at eight pass boundaries. `UnderstandingResult::cancelled`. |
| `libs/application/.../construction_admission.hpp` | `admitConstruction(..., cancel)` refuses a stopped request before any other check. Last line of defence: it is the one function both CLI and Studio pass through to change a world. |
| `adapters/.../NexaComposition.h` | `Understand()` takes the token and hands it to the pipeline. |
| `adapters/.../NexaProjectionSubsystem.h/.cpp` | `CancelUnderstanding(Reason)`. **`Deinitialize()` raises the stop flag first, then stops the runtime, then waits.** Previews arriving after a stop are discarded; `BuildFromUnderstanding()` refuses a stopped request; a cancelled result is reported as a stop, not a model failure. |
| `tests/unit/cancellation_tests.cpp` | **New**, 31 checks, with a controllable fake runtime. |

The ordering in `Deinitialize()` is the fix, not the `StopModel()` call that was already there:

```cpp
CancelUnderstanding(TEXT("the window was closed"));   // no new question can be asked from this instant
if (Composition) Composition->StopModel();            // a call already in flight now fails fast
UnderstandingFuture.Wait();                           // short, and nothing can start behind it
```

## 3. Debug logging added

| Line | When |
|---|---|
| `NexaCancel: stop requested - <reason> (was at stage=<n> "<note>")` | the stop is raised; names the pass abandoned |
| `NexaCancel: the worker stopped <n>s after the stop was raised` | measures the fix directly |
| `NexaCancel: a preview arrived after the stop and was discarded; the world is unchanged` | late snapshot |
| `NexaCancel: understanding stopped after <n>s at <n> parts - <reason>. Nothing was built; the world is unchanged.` | result applied |
| `NexaCancel: build refused for a stopped request (<reason>); the world is unchanged` | build path |

Verified present as UTF-16 in the built `UnrealEditor-NexaProjection.dll` (5 occurrences), not only in source.

## 4. Verification

| Check | Result |
|---|---|
| Native suites | **41/41 enabled passed**; 42 registered; `models_smoke` disabled |
| `unit_cancellation` | **31/31**, 1.82 s |
| **Regression proved** — guard neutered to `stopRequested() { return false; }` | **18 of 31 checks failed** |
| Dependency checker | **123 files, 0 violations** |
| Studio editor build | **exit 0, 0 compile errors** |
| `NexaCancel` in the shipped DLL | 5 UTF-16 occurrences |
| Processes left running | 0 |

The 18 failures under the neutered guard are the proof the test is real. One check,
`stopping_during_pass_4_asks_no_further_question`, did **not** fail — stopping during the last pass asks nothing
further either way. It is kept for symmetry but it does not discriminate; the other three pass-4 checks do.

## 5. Limits — what this does NOT establish

- **No model acceptance run.** No live 7B run was made against this change. The pipeline is proved by a fake runtime
  that answers instantly; the real race against a 5-minute pass is not measured.
- **Nothing was generated.** This changes what NEXA does when a person walks away. It does not build a home.
- **Item A.2 is still open:** synthesis is not yet staged into a candidate world. Admission-before-clear is fixed and
  a stopped request cannot publish, but rollback after an unexpected *synthesis* failure remains unproven.
- Latency stays deferred by the owner. This record must not be read as progress on it.
- `Trace.uba` was again written under `C:\Users\Lenovo\AppData\Local\UnrealBuildTool` by UnrealBuildTool. Known and
  documented in the bridge review; not fixed here.
