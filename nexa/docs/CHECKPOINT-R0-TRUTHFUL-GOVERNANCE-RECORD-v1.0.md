# CHECKPOINT R0 — RESTORE TRUTHFUL GOVERNANCE — RECORD (v1.0)

Date: 2026-09-05. Opened by the owner's roadmap of 2026-09-05, which is
followed here word for word and is NOT edited by this record.

R0's own pass condition has two halves. The machine half — one current
status document that agrees with git, the manifests, the code and the
evidence — is addressed below, item by item, with the numbers recomputed
rather than quoted. The other half is **the owner's explicit approval**,
and it has not been given. Therefore:

> **R0 IS NOT CLOSED.** It is *prepared*. Anti-infinite-loop rule 9
> applies: no checkpoint closes without explicit owner approval, and
> rule 5: machine work never overrides an owner verdict.

Three items in R0 are owner decisions that no amount of machine work can
substitute for. They are listed at the end, unanswered, rather than
guessed at.

---

## R0.1 Append the current A–F2 status to the central correction record

Done. The central record
`nexa/docs/CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md` previously stopped
at the 2026-09-03 F.2 entry, so the 2026-09-04 lettered-options work
existed only in the separate F.2 record. That gap is what made the
central record stale. It is now appended, and the appendix states that
every one of A, B, C, E, F.1 and F.2 REMAINS OWNER-OPEN.

## R0.2 Record all 16 freeze mismatches

Recomputed on 2026-09-05 with the manifest's own recipe against
`PS8-RECLASSIFICATION-FREEZE-v1.0.json` (the 83-file CP0 manifest):

```text
CHECKED 83    MISSING 0    MISMATCHED 16
```

The 2026-09-02 record listed 8. The A–F2 work added 8 more, exactly as
the owner's audit says. The 16:

| # | file |
|---|---|
| 1 | NexaStool4D/Config/DefaultEngine.ini |
| 2 | NexaStool4D/Config/DefaultInput.ini |
| 3 | NexaStool4D/NexaStool4D.uproject |
| 4 | Source/NexaStool4D/Interaction/NexaStoolHud.cpp |
| 5 | Source/NexaStool4D/Interaction/NexaStoolHud.h |
| 6 | Source/NexaStool4D/Interaction/NexaStoolPlayerController.cpp |
| 7 | Source/NexaStool4D/Interaction/NexaStoolPlayerController.h |
| 8 | Source/NexaStool4D/NexaStool4D.Build.cs |
| 9 | Source/NexaStool4D/Occupant/NexaOccupantSubsystem.cpp |
| 10 | Source/NexaStool4D/Occupant/NexaOccupantSubsystem.h |
| 11 | Source/NexaStool4D/Occupant/OccupantPosture.cpp |
| 12 | Source/NexaStool4D/Occupant/OccupantPosture.h |
| 13 | Source/NexaStool4D/Projection/OverlayPalette.cpp |
| 14 | Source/NexaStool4D/Projection/OverlayPalette.h |
| 15 | Source/NexaStool4D/Projection/StoolStage.cpp |
| 16 | Source/NexaStool4D/Projection/StoolStage.h |

**Preservation, verified not assumed:** each of the 16 frozen versions was
re-fetched with `git show HEAD:<path>` (HEAD = `f7c60cd`) and every one
reproduced its v1.0 sha256 exactly. **16 of 16 recoverable. Nothing is
lost.** The working tree carries the modifications.

The freeze CLAIM was violated. This record says so plainly rather than
describing CP0 as frozen and unchanged.

## R0.3 A proposed v1.1 supersession that does not rewrite v1.0

Written:
`stool/experiments/ps8-experience/PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json`

- `PS8-RECLASSIFICATION-FREEZE-v1.0.json` is left byte-for-byte untouched.
- The new document carries, per superseded file: the frozen v1.0 hash, the
  current hash, the current byte count, and where the frozen bytes are
  recoverable from.
- 67 of 83 files still match the freeze and are listed as unchanged.
- `owner_approved: false`. It supersedes nothing until the owner says so.

## R0.4 Preserve deleted evidence, or record why each class was removed

Git shows 254 deletions. **All 254 are in `stool/logs`** — 226 `.log` and
28 `.json` run logs. Nothing else is deleted.

- **Cause, found in the code, not guessed:** the application prunes its
  own run logs older than **two days** —
  `NexaRunLog::DefaultMaxAgeSeconds = 2.0 * 24 * 60 * 60`
  (`Diagnostics/NexaRunLog.h:36`), called on startup from
  `NexaRunLogSubsystem.cpp:48`. The prune refuses to run in a folder it
  cannot prove is a log folder (`IsFolderSafeForPrune`) and keeps any file
  whose timestamp it cannot read. The launcher already tells the owner
  this: "the application deletes its own logs older than 2 days."
- **Recoverability, verified:** all **254 of 254** are recoverable from
  `git show HEAD:<path>`.
- So this class of deletion is an intended, documented retention policy
  acting on files that remain in history — not lost evidence. Nothing
  else was deleted.

## R0.5 Resolve the C-drive boundary before any new build

The owner's standing instruction is unambiguous — nothing this project
generates belongs on C:. What was NOT established before is where the
boundary actually falls, so it was measured. Three classes:

**Class 1 — everything this project generates.** Source, records,
proposals, session histories, run logs, screenshots, the derived-data
cache and every toolchain temporary file. **All on D:, verified by
measurement:** a full build plus a full headless test run put **262 MB in
663 files** into `stool/.run-tmp/DDC` and added **zero files** to the C:
locations. (`stool/.run-tmp/` is already git-ignored, so the cache never
enters the repository.)

**A REAL VIOLATION, now recorded and closed:** the boundary used to live
only inside `nexa-stool.cmd`. Every build and headless test I ran
directly on 2026-09-03 and 2026-09-04 therefore bypassed it and wrote
cache bytes into `C:\Users\Lenovo\AppData\Local\UnrealEngine\Common\`.
A policy that depends on remembering one entry point is not a boundary.
It now lives in **one** file, `stool/nexa-env.cmd`, which the launcher
calls and which every future invocation must call; plus a
`[Zen.AutoLaunch] DataPath` in the project's own `DefaultEngine.ini` so
the cache service follows the project rather than the user profile.
No claim of the form "everything stayed on D:" is made about the earlier
runs — they did not.

**Class 2 — the engine's own user state.** A build plus a full test run
rewrites about **50 small files** under
`C:\Users\Lenovo\AppData\Local\UnrealEngine`: editor preferences, the
trace server's logs, Zen's run context, an analytics id. This is not
project data, and **it is not redirectable** — both candidate mechanisms
were TESTED and both failed:

| attempt | result |
|---|---|
| project config `[Zen.AutoLaunch] DataPath` | moves cache DATA; does not move the profile folder |
| `LOCALAPPDATA` environment override | ineffective — 50 files still written; the engine resolves that folder through the Windows known-folder API, not the environment |

The only mechanism that works is junctioning the whole folder — and that
folder is shared by **every** Unreal project and engine version on this
machine (5.5 and 5.8 both live in it). So it is offered as an explicit,
reversible, **owner-run** operation, `nexa-stool.cmd offload-profile`,
and is never performed by a launch.

**A Class-2 write that WAS ours, found and stopped.** Of the ~50 files,
about 40 were Epic Online Services host logs under
`C:\ProgramData\EpicOnlineServices` — written because launching the
engine initialises the EOS SDK. This application has no online feature of
any kind: no accounts, no matchmaking, no voice, no telemetry to Epic. So
`OnlineSubsystemEOS`, `EOSShared` and `EOSVoiceChat` are now disabled in
the project file, with the reason recorded in the file itself. Measured
after the change: **10 C: files per build-plus-full-test-run, down from
about 50**, and the EOS logs are gone entirely. 101/101 tests still pass
with the plugins off. What remains is the engine's own profile state
(editor preferences, the trace server's log, Zen's run context, an
analytics id) plus one Zen state file under ProgramData.

**Class 3 — machine-wide installed components.** The engine itself (on
E:, the owner's own install choice), Zen's binaries under the user
profile, `C:\ProgramData\Epic\UnrealBuildAccelerator`'s content store, and
the Epic launcher's own service log (which writes on its own schedule,
with or without NEXA). Moving these means altering a machine-wide
installation. **Not done, and not to be done without the owner saying
so.**

The honest one-line status: **no project-generated byte lands on C:; the
installed engine still reads and writes its own state there, and only a
machine-level junction the owner must authorise would change that.**

## R0.6 Contract v1.1 — approved, corrected or rejected

**OWNER DECISION. NOT MADE.** `nexa/contract/NEXA-LOOP-CONTRACT-v1.1-DRAFT-UNAPPROVED.json`
stays a draft; `v1.0` stays the pinned, frozen contract. Nothing in the
A–F2 or R0 work has been treated as a v1.1 closure.

## R0.7 A reproducible source checkpoint after owner approval

**OWNER ACTION. NOT DONE, AND NOT MINE TO DO.** The owner's standing
instruction is that all commits and pushes are his: "don't commit
anything by yourself... i will take care so never ever make commit."
The tree therefore stays as it is — HEAD `f7c60cd`, 18 modified, 254
pruned logs, 56 untracked — and no claim of a reproducible checkpoint is
made. R0's own wording ("Create a reproducible source checkpoint **after
owner approval**") agrees with that order.

For the owner, the untracked 56 are the substance of the NEXA work
(`Nexa/Core`, `Nexa/Evidence`, `Nexa/UI`, `Tests`, the R-checkpoint
records). Until they are committed, no build is reproducible from git
alone. That is the single biggest gap in R0 and only the owner can close
it.

---

## What R0 still needs from the owner

1. Approve, correct or reject
   `PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json` (R0.3).
2. Decide contract v1.1: approved, corrected or rejected (R0.6).
3. Commit a source checkpoint, or say what should be committed (R0.7).
4. Confirm the drive boundary as resolved in R0.5 — in particular whether
   `offload-profile` should be run, given that it moves a folder shared by
   every Unreal project on the machine.

Machine state at the time of writing: **88/88 tests pass** (`r0-boundary.log`,
run with the boundary applied). Per rule 5, that does not close anything.

---

## Audit correction, 2026-09-05

The owner's instruction says not to use C: "for any purpose". This record's
narrower conclusion—"no project-generated byte lands on C:"—does not satisfy
that literal boundary, because the same measured run still wrote ten engine
profile/state files on C: and used installed Unreal/Windows components there.
The proposed machine-wide junction was not authorised and was not run.

Therefore R0 is not machine-complete under the literal owner boundary. Further
Unreal build/run verification is **HOLD — DRIVE_BOUNDARY_UNRESOLVED** until an
execution path is demonstrated that performs no C: writes, or the owner
explicitly narrows the boundary. Source and document work may continue on D:;
it may not be described as runtime-verified meanwhile.
