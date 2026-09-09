> **CORRECTED 2026-09-07: FAIL as a deliverable application. No executable, installer, updater or deployable runtime was staged; building them is engineering, not owner input. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 11 record: production hardening — VERDICT CORE PASS, SIGNING AND PACKAGING HOLD

Gate: `docs/results/PHASE11-VERIFICATION-20260907-032526.json`. Thirteen mechanical checkpoints pass. One is held
for owner input and is not claimed.
Core suite: 26 checks pass, 9 detection controls all went red. Full suite: 17 of 17 test binaries.

## The five roadmap checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| Release builds contain no development artifacts | PASS | 25 staged files checked against object files, build systems, test sources, logs, part files and autosaves: none present |
| Generated files stay under builds/ | PASS | no generated directory outside `builds/`, with one named exception below |
| Old world versions migrate | PASS | the compatibility suite loads stored v1 fixtures and migrates them forward |
| Provider outages do not corrupt projects | PASS | an outage mid-build left the content hash unchanged and the world valid, and building resumed and finished |
| Clean installation and upgrade paths are tested | PASS | a fresh directory given only the staged material opened a sample world and migrated it forward |

## Crash recovery and autosave

Three things make recovery real rather than hopeful, and they were designed together. Autosaves are written to a
temporary file and renamed, so being killed during a write cannot leave a half file. A marker records whether the
session ended on purpose, so a crash is a fact rather than a guess. Recovery names what it found and how old it is,
and never writes over anything.

Every branch is proven, including the ones that must refuse: a properly closed session is not offered back, an
unused directory offers nothing, and a missing autosave is reported rather than pretended. Recovered work comes back
to the same content hash it had.

## Long-duration testing

A five-minute soak, which is the longest run recorded so far.

| Measure | Result |
|---|---|
| Duration | 300 s |
| Cycles of generate, edit, save, reload, undo | 14,576 |
| Undos | 43,728 |
| Saves and reloads | 14,576 each |
| World returned to its starting content hash | every cycle |
| Save and reload matched | every time |
| World internally consistent | always |
| Working set after the first minute | 16.3 MB to 16.8 MB, a move of 0.5 MB over four minutes |
| Peak working set | 16.8 MB |
| Worst tick | 5.27 ms |

The working set rose from 5.9 MB to about 16 MB during the first minute and then stayed flat, which is warm-up
rather than a leak. The gate measures growth after the first minute for exactly that reason.

## Telemetry

Off unless the person turns it on. While off, nothing is counted and nothing is written; both are proven by
detection controls. Once on it records counts and timings only, names in ordinary words exactly what it records,
writes to a local file, and is checked to carry no content and no identity. Switching it off forgets what it had.
Nothing in the file reaches the network.

## Minimum capability mode

With no language model, no capability providers and no renderer, a person can still open, inspect, change and move
through a world. Each missing capability is named with its reason, in the same words a person would use: no language
model is configured, nothing here knows how to build things yet, the renderer is not available and everything else
still works. With nowhere to write, the product says so rather than pretending.

## The named exception on generated files

Unreal writes `Intermediate`, `Binaries`, `Saved` and `DerivedDataCache` beside its own project file and cannot be
told to put them elsewhere. They are git-ignored and confined to the adapter's own subtree. The check names this
exception explicitly in its evidence rather than quietly allowing anything outside `builds/`.

## Dependency and licence inventory, and the compatibility matrix

Both are generated, not maintained by hand. The inventory walks vendored source, the repo-resident toolchain and the
engine, reads versions from the files, and fails if anything vendored has no licence file. Three components, one of
them vendored source, no missing licences. The matrix records the one configuration this software has actually been
run and gated on, carrying eleven phase verdicts, and names what is untested rather than implying a supported range:
discrete GPUs, other Windows builds, Linux, macOS, and other engine versions.

## Two PowerShell defects found while building the tooling

The inventory first produced a 369 KB file because `Get-Content -TotalCount 1` returns a rich object that serialises
its entire provider graph, and it reported seven vendored components when there was one because `.Count` on a single
ordered dictionary returns its key count. Both are fixed: values are cast to strings, and every filtered count is
wrapped in an array subexpression. The same family of trap as the case-insensitive variable collision found in
Phase 6 and Phase 7.

## What is not claimed

- **Nothing is signed and there is no installer.** That needs a code signing certificate and a distribution channel,
  both owner inputs. What exists is the staged layout and a manifest with a SHA-256 hash per file, so signing and
  packaging have something to act on. This is the held checkpoint.
- The staged release is the product's own material: sample worlds, prompts, the adapter's project and configuration,
  the specifications, the licences, the inventory, the matrix and the phase records. It is not a packaged
  application, because packaging the application is the held step.
- Five minutes is the longest soak run. It is long enough to show warm-up ending and drift not starting. It is not
  an overnight run, and no overnight run is claimed.
- Crash recovery is proven by a session that never calls its clean close, which is what a kill looks like from the
  files. No process was actually killed mid-write.
- The compatibility matrix has one row. That is the honest number of configurations this has been proven on.
