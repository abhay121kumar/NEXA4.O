# N7R.0 — The current truth, frozen

Date 2026-09-17 21:25. Everything below is recorded mechanically in `builds/bench/n7r0-20260917/` and hashed in its
`MANIFEST.sha256` (25 entries). This page is a reading guide. **Nothing in it is needed to reproduce the state**; the
folder is.

## 1. What the folder holds

| File | What it is |
|---|---|
| `01-head.txt` | `ba5ead6c8723bc690a6a16ccd53f61be4be77597`, unchanged since the work began. No commit has been made |
| `01-git-status-porcelain.txt`, `01-tracked.diff`, `01-tracked-diff-stat.txt` | the dirty tree as git sees it |
| `01-untracked-manifest.sha256` | **90** untracked files, each with SHA-256 and byte size |
| `01-modified-tracked.sha256` | **36** modified tracked files, each hashed as it is now |
| `02-ctest-inventory.txt`, `.json` | **36 registered suites**: 35 enabled, `models_smoke` disabled (needs a local model) |
| `02-test-binaries.sha256` | every `*_tests.exe` and `nexa.exe` in the release tree |
| `02-last-build-and-test.log` | the verification run of 21:02 on this date: `ninja=0 ctest=0`, 100% of 35 |
| `03-dependency-check.txt` | `files=118 violations=0` |
| `04-protocol-files.sha256` | hashes of the contract, graph, validator, repair, application, completion and evaluator sources and the frozen prompt file |
| `04-pass-instructions.json` | the six pass instructions the model is given, extracted as literal text and hashed one by one |
| `05-*` | the diagnostic outcome (10/14) and the three N7 baseline outcomes (8/14 each), with the SHA256SUMS of both evidence folders |
| `06-*` | the knowledge pack: two files, their hashes, sources, licences, claim counts by class, aliases with their recorded sources, and `pack-show home` |
| `07-c-drive-leakage*` | **98 files, 123,086 bytes** under `C:\Users\Lenovo\AppData\Local\Temp\claude\d--personal-project-NEXA-4`, listed and hashed, read-only, nothing deleted |
| `08-tool-versions.txt` | GCC 16.1.0, ninja 1.13.2, CMake 4.1.1, Python 3.13.7, git, OS |

## 2. Four different things that were being called "N7 fails"

They are separate, they have separate evidence, and fixing one does not move another.

| | Judged by | Current state | Evidence |
|---|---|---|---|
| **Construction-gate failures** | NEXA's own `CompletenessGate` on the plan, at build time | **1 unmet** on the diagnostic: *every opening hosted by a wall*. The gate ignores `provider_default` parts | `05-diagnostic-*`, `nexa build` output in `n7a-diag-20260913/n7a-diagnostic.log` |
| **Frozen evaluator failures** | `tools/validation/evaluate-outcome.py`, untouched since 2026-09-13 14:33, on the model's raw answer | **10/14**. Failing: `relation_door_opens_through_wall`, `relation_window_opens_through_wall`, `load_path_first_reaches_foundation`, `outline_within_target` | `05-diagnostic-outcome-v2.json` |
| **Runtime latency** | wall clock, per pass | outline **165 s** against a 30 s target; 75 s before the pack was on. Caused by 20 parts instead of 8 | bench JSON in `n7a-diag-20260913/`, transcripts numbered 001–006 |
| **Visual verification** | the engine's own screenshot of the saved run | **none taken**. No visual claim is made anywhere | — |

The first two overlap on one fact and disagree on another. Both say the openings are not stated to open through the
wall. The gate says the load path is present (it accepts the chain foundation → frame → floors); the evaluator says it
is absent (it walks `supports` upward from `first_floor` and finds nothing supporting `first_floor`). That is not a
bug in either. It is the same answer read with two different questions, and it is exactly what N7R.1 is for.

## 3. What the frozen answer actually says about relations

From the raw B2 transcript of the diagnostic (`n7a-diag-20260913/diag-transcripts/005-response.json`), verbatim:

| The model wrote | What the product needs it to mean | Gap |
|---|---|---|
| `windows intersects walls_2`, `doors intersects walls_2` | hosted_by(opening, wall) | wording: `intersects` is symmetric and says nothing about hosting |
| `entrance attached_to walls_2` | hosted_by(opening, wall) | wording: `attached_to` is not hosting; the old derivation rewrote it silently |
| `foundation_2 supports structural_frame_2`, `structural_frame_2 supports floors_2` | a chain that reaches `first_floor` | the chain stops at the *Floors* surface; nothing supports the level `first_floor` |
| `stairs connects ground_floor`, `stairs connects first_floor` | connects(circulation, a, b) | none: this passed |

The three N7 baseline runs show the same shape (`n7-20260913/run*-transcripts/006-response.json`): the 7B always
puts the supporter first, its chain from `first_floor` always dead-ends one hop down (`floor_joists`), and in four runs
it never once wrote `opens_through`.

## 4. Exit gate

*Another person can reproduce the exact current state without relying on prose.* The folder gives them the commit,
every dirty file with its hash, every binary with its hash, every test's name and state, every model instruction as
literal text, the pack with its licences, the evaluator scores, and the tool versions. **Met.**
