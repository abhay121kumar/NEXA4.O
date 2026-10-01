# Week 0 baseline — protocol v4, knowledge pack on (board cells W0-ML, W0-QA)

Status: **rules frozen 2026-10-01 before the three runs below were started.** Results are filled in after each run and
never re-scored under a different rule.

## 1. What is run

| item | value |
|---|---|
| prompt | the frozen v2 home prompt, byte for byte: `Create a small two-storey family home with a ground floor and a first floor.` |
| expectations | `qa/tests/prompts/CATEGORY-LADDER-FROZEN-v2.json`, case `home` (unchanged) |
| evaluator | `qa/tools/evaluate-outcome.py` (`EVALUATOR_VERSION = v2-2026-09-13`, unchanged) |
| model | qwen2.5-7b-instruct-q4_k_m via llama.cpp, CPU only (unchanged) |
| protocol | `v4-split-b3` (unchanged) |
| knowledge | the shipped pack `backend/assets/knowledge/dwelling-candidates-20260913`, loaded by the shared rule of W0-BE |
| application | the real Studio (`-game`, off-screen), the sentence typed by `-NexaSay`, no picture before 1080 s |
| harness | `third_party/ai_agent_debugging/harness/verify-live-rooms.ps1 -DelaySeconds 1080 -Sentence "<the prompt>"` |

A run is **clean** when every pass landed, the application exited by itself after its pictures, and nothing else heavy
ran on the machine during it. A run that is not clean is kept and reported, never silently replaced.

## 2. How a run is read (frozen before the runs)

1. **The frozen score.** The evaluator is run, unchanged, on the understanding the Studio saved at the end of the run
   (`frontend/studio/Saved/understandings/last.json`, copied here as `<run>/understanding.json`). That file is saved
   after grounded completion, so it holds the parts NEXA added as well as the model's.
2. **Provenance of every credited part.** The evaluator does not read provenance. So every part it credits is listed
   with the provenance NEXA recorded: `model_inferred`, `user_stated` (taken from the request), `retrieved_reference`
   (from the knowledge pack), `provider_default` (an assumption of the construction provider). Per the vision contract,
   an assumption is not understanding: a criterion that passes only because of a `provider_default` part is reported
   as **credited by an assumption**. The frozen score is not changed; the note stands beside it.
3. **The final admission.** The `NexaRefused:` line (or the build lines) after the last pass, which is what the screen
   shows. Earlier admission lines in the same run are previews and are not the result.
4. **Seconds per pass.** From the run's own log (`logs/runs/<stamp>/nexa-run.txt`): every model request line with its
   duration, labelled by the pass or repair that preceded it.

## 3. Results

Filled in after each run.

### Run 1 — 2026-10-01 00:54, clean

Details: `run1-20261001-0054/summary.md` (evaluator output, provenance table, final admission, seconds per call).

| reading | result |
|---|---|
| frozen evaluator, as saved | **11 / 14**; fails: first floor above ground (present but inverted), staircase connects ground and first, outline within 30 s (72 s) |
| credited by an assumption | `essential_parts_present` counts the staircase, which is `provider_default`; door and window are `retrieved_reference` (added by completion from the pack, not named by the model) |
| the model's own parts | foundation, structural frame (model); roof, walls, floors (model, matched to pack candidates); ground floor, first floor (from the request) |
| final admission | refused, 2 reasons: the staircase is not said to connect two storeys; the staircase is connected to nothing |
| time | outline 72 s; total 727.9 s; sizes (B3a) alone 263.9 s |

### Run 2 — 2026-10-01 01:13, clean

Details: `run2-20261001-0113/summary.md`.

| reading | result |
|---|---|
| frozen evaluator, as saved | **11 / 14**; the same three fails as run 1 (first above ground inverted, staircase connects, outline 69 s) |
| credited by an assumption | the staircase (`provider_default`); door and window from the pack by completion |
| the model's own parts | the same seven as run 1 |
| final admission | refused, the same 2 reasons as run 1 |
| time | outline 69 s; total 563.2 s; sizes 143.8 s, materials 139.1 s |

### Run 3 — 2026-10-01 01:34, clean

Details: `run3-20261001-0134/summary.md`.

| reading | result |
|---|---|
| frozen evaluator, as saved | **12 / 14**; fails: staircase connects ground and first, outline within 30 s (66 s). First above ground came out the right way this time |
| credited by an assumption | the staircase (`provider_default`); door and window from the pack by completion |
| final admission | refused, the same 2 reasons as runs 1 and 2 |
| time | outline 66 s; total 624.7 s; the sizes answer was cut off and asked again (175.2 s + 101.0 s) |

## 4. Summary of the three runs (and the owner's run of 30 Sep 23:28, same conditions)

| run | frozen score | staircase | final admission reasons | outline s | total s |
|---|---|---|---|---|---|
| owner 30 Sep 23:28 | 11 / 14 | provider assumption | 2 (staircase) | 69 | 563.7 |
| run 1 | 11 / 14 | provider assumption | 2 (staircase) | 72 | 727.9 |
| run 2 | 11 / 14 | provider assumption | 2 (staircase) | 69 | 563.2 |
| run 3 | 12 / 14 | provider assumption | 2 (staircase) | 66 | 624.7 |

What the baseline says:

- **Stable across runs.** The model names the same seven parts every time and never names a door, a window or a
  staircase. Completion adds door and windows from the knowledge pack; the provider assumes a staircase.
- **The one thing between the frozen prompt and a standing coarse home is the staircase**: nothing says it connects the
  two storeys. That is exactly what Cycle 1 lets the person settle with one sentence (cells C1-W1-BE to C1-W3-BE).
- **The frozen score overstates understanding by one criterion**: `essential_parts_present` is credited by the assumed
  staircase in every run.
- **Criterion 14 (outline within 30 s) fails in every run at 66-72 s**; by decision D1 it is owned by N10.
- **Seconds per step** (longest of the four runs, used for the Studio stopwatch since 2026-10-01): naming 35 with a warm
  model load, listing 60, nesting 140, connecting 100, sizes and materials 425. A whole run is 9.4 to 12.1 minutes of
  model time.
