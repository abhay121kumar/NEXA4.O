# CHECKPOINT R0 — GOVERNANCE PACKAGE FOR OWNER DECISION (v1.0)

**Date:** 2026-09-06
**Verdict at time of writing:** `HOLD — GOVERNANCE_NOT_APPROVED`
**Prepared by:** machine (Claude), read-only. `owner_approved: false`.
**Follows:** the owner's R0 text of 2026-09-05/06 word for word ("Restore truthful
governance", six required-work items, five pass conditions). That text is not edited
here.
**Builds on, does not edit:** `CHECKPOINT-R0-TRUTHFUL-GOVERNANCE-RECORD-v1.0.md`
(R0.1–R0.7 and its 2026-09-05 audit correction), `R0-R8-CORRECTED-ROADMAP-AND-STATUS-2026-09-05.md`
(and its later appendix), `CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md`,
`PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json`,
`NEXA-LOOP-CONTRACT-v1.1-DRAFT-UNAPPROVED.json`. None of those files, no frozen
manifest, no source, config, test, receipt or closure was changed.

## How this package was produced, and what that limits

Only file reads and content searches were used. **No shell command, git command,
build or launch was run.** Reason: in this harness every shell invocation writes a
task-output file under `C:\Users\Lenovo\AppData\Local\Temp\claude\…`, which is itself a
breach of the owner's no-C-drive rule (recorded as a known hazard in
`meta/memory/project-files-stay-in-project-dir-hazards.md`; permanent fix
`CLAUDE_CONFIG_DIR`, owner decision, not applied). Consequence: every identity below
that needs a hash or a git query is marked **NOT COMPUTED** rather than guessed.
Identities that could be read directly from a file are marked **VERIFIED (read)**.

---

## Required work item 1 — Preserve every failed session and superseded closure

| Artifact | Path | Status 2026-09-06 |
|---|---|---|
| R2 falsifying live session (owner's pen/"may it is seat" session) | `nexa/workspace/history/nexa-session-1788603223.jsonl` | **EXISTS** (listed) |
| R2 falsified drill replay | `…/NexaStool4D/Saved/NexaTests/logs/r2falsified-drill.log` | **EXISTS** (listed) |
| Superseded 30-Aug closures (PS2/PS5/PS6/PS7) | `stool/docs/CLOSURE-SUPERSESSION-RECORD-2026-08-31.md` | **EXISTS**; originals restored to exact bytes, corrections carried separately |
| Central append-only correction record (CP0–CP6 reopened) | `nexa/docs/CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md` | **EXISTS**; supersedes without rewriting |
| 5-Sep session block | `nexa/workspace/history/nexa-session-17886*.jsonl` | **33 files present**, 1788602177 → 1788606879 |
| 254 pruned run logs (`stool/logs`) | git HEAD `f7c60cd` | recorded recoverable 254/254 on 2026-09-05 (R0.4); **not re-verified this turn** (needs `git show`) |

**Status:** preserved as far as file existence shows. Byte-level integrity of the
failed session and drill log was **NOT RE-HASHED** this turn. The R0–R8 appendix
records source edits made *after* the falsifying session (compile fixes in `Tests/`,
reasoner conflict fix, R4 font constant, R5 interpreter fix); none of those are the
session file, but only a hash proves the session file is untouched.

## Required work item 2 — Decide whether to approve, revise, or reject contract v1.1

**OWNER DECISION. NOT MADE.**

| Fact | Value | Basis |
|---|---|---|
| Governing contract | `nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json` | frozen |
| v1.0 pin | `88BDE005408513A272ED5F4F81774BB37FDE9FF59D79E87596A0FA9911C21C68` | **VERIFIED (read)** from `NEXA-LOOP-CONTRACT-v1.0.sha256`; file hash **NOT RECOMPUTED** |
| Draft | `nexa/contract/NEXA-LOOP-CONTRACT-v1.1-DRAFT-UNAPPROVED.json` | status `DRAFT - UNAPPROVED`, unhashed by design |
| Presented | 2026-09-02 | `approval.presented_to_owner` |
| Owner decision field | `PENDING` | `approval.owner_decision` |

Draft adds: owner gates, actor integrity, purpose relevance, usable interface,
executor containment, verification independence, interpretation honesty, CP7
preconditions. Carries forward all of v1.0.

**Dependency the owner should know before deciding:** the R0–R8 continuation order
(item 3 of that record) says R4 will *propose* an append-only reconciliation record
as a contract-v1.1 addition. The draft as it stands does **not** contain that record.
So the decision has a third dimension:

- **APPROVE v1.1 as-is** → freeze, pin sha256, append approval to the central record;
  R4's reconciliation record then becomes a **v1.2 proposal**.
- **REVISE** → owner's words; re-present; hold R4 until the revised text exists.
- **REJECT** → v1.0 stays governing; R4 must be proposed against v1.0.

## Required work item 3 — Decide the proposed freeze-supersession record for changed PS8 files

**OWNER DECISION. NOT MADE.**

| Fact | Value | Basis |
|---|---|---|
| Frozen manifest | `PS8-RECLASSIFICATION-FREEZE-v1.0.json`, 83 files | left byte-for-byte untouched |
| Proposal | `PS8-FREEZE-SUPERSESSION-v1.1-PROPOSED-UNAPPROVED.json` | `owner_approved: false` |
| Recomputation (2026-09-05) | checked 83 · missing 0 · **mismatched 16** · unchanged 67 | recorded in proposal |
| Preservation | 16/16 frozen versions reproduced from `git show HEAD:<path>` on 2026-09-05 | recorded; **not re-verified this turn** |

The 16 superseded files: `DefaultEngine.ini`, `DefaultInput.ini`, `NexaStool4D.uproject`,
`NexaStool4D.Build.cs`, `NexaStoolHud.cpp/.h`, `NexaStoolPlayerController.cpp/.h`,
`NexaOccupantSubsystem.cpp/.h`, `OccupantPosture.cpp/.h`, `OverlayPalette.cpp/.h`,
`StoolStage.cpp/.h`.

**Caveat that affects the decision:** the proposal's `current_sha256` values were
computed on 2026-09-05 against a *moving working tree*. The R0–R8 appendix records
further edits later that day (at least `NexaStoolPlayerController.cpp` is in both the
16 and the R3/R5 fix set). **Those current hashes may already be stale.** Approving a
supersession whose "current" side has moved would create a second false freeze.

Recommended ordering (owner's call): do item 4 (commit) **first**, recompute the 16
current hashes against the committed tree, then approve the supersession so it points
at a reproducible identity, not at whatever the tree happened to be.

## Required work item 4 — Establish an owner-controlled source checkpoint

**OWNER ACTION. NOT DONE, AND NOT MINE TO DO** (standing instruction: only the owner
commits or pushes).

| Fact | Value | Basis |
|---|---|---|
| Branch | `updated_vision` | **VERIFIED (read)** `.git/HEAD` |
| HEAD | `f7c60cdda69f366a1b6bf989e8ebb7ab47cd860b` | **VERIFIED (read)** `.git/refs/heads/updated_vision` |
| Working tree (2026-09-05 record) | 18 modified · 254 deleted (pruned logs) · 56 untracked | R0.7; **not recounted this turn** |
| Session-start git snapshot (2026-09-06) | 16 PS8 files + `PS8-RENDER-CHECK-RECEIPT-v1.1.json` modified; `stool/logs/*` deletions (list truncated) | harness snapshot |

What the 56 untracked files are (per R0.7): `Nexa/Core`, `Nexa/Evidence`, `Nexa/UI`,
`Tests`, and the R-checkpoint records — i.e. **the substance of the NEXA work is not in
git**. Until they are committed no build is reproducible from git alone, no executable
can be tied to a source identity, and item 3's hashes cannot be stabilised.

For the owner to decide what the checkpoint contains:

1. the 56 untracked NEXA source and record files;
2. the 16 modified PS8 files (after the item-3 decision);
3. the 254 log deletions — commit them (retention policy acting) or restore them.

## Required work item 5 — Resolve or explicitly accept the measured Unreal C-drive profile-write boundary

**OWNER DECISION. NOT MADE.** Three exceptions are now explicit; none is accepted.

**Exception A — engine profile state (measured, R0.5 and appendix).** Every Unreal
launch writes **7–10 files** under `C:\Users\Lenovo\AppData\Local\UnrealEngine` (editor
preferences, trace-server log, Zen run context, analytics id) plus one Zen state file
under `ProgramData`. Not redirectable: project-config `DataPath` and a `LOCALAPPDATA`
override were both tested and both failed (engine resolves the folder via the Windows
known-folder API). Only the owner-run, machine-wide, reversible junction
`nexa-stool.cmd offload-profile` removes them. Project-generated bytes (Class 1) are
on D: via `stool/nexa-env.cmd` (**EXISTS**) and the DDC/Zen `DataPath`; EOS plugins
disabled (≈40 EOS log files eliminated).

**Exception B — build toolchain scratch (verified in this session, 2026-09-05 build
log).** UnrealBuildTool temp `C:\Users\Lenovo\AppData\Local\Temp\UnrealBuildTool\<hash>`
and Unreal Build Accelerator store `C:\ProgramData\Epic\UnrealBuildAccelerator\cas\casdb`
(created 05-09-2026 10:56:39, matching the build). Unreal defaults, not project-chosen;
Class 3 in R0.5's terms.

**Exception C — the Claude Code harness.** Session transcripts under
`C:\Users\Lenovo\.claude\projects\d--personal-project-NEXA-4\`, task outputs under
`C:\Users\Lenovo\AppData\Local\Temp\claude\…`. Documented 2026-08-08 with fix
`CLAUDE_CONFIG_DIR` → D:, "owner decision, not applied". This is why this package ran
no commands.

**The evidence consequence the owner must rule on:** the R0 record's audit correction
placed `HOLD — DRIVE_BOUNDARY_UNRESOLVED` on Unreal build/run. The later appendix
launched anyway (disclosed, with reasoning) and obtained the **112/112** run. Therefore
**the 112/112 evidence was obtained under an unaccepted exception.** Its admissibility
is exactly the item-5 decision.

Options (owner's, not mine):

- **(A) ACCEPT Exception A explicitly** as a named, bounded exception (7–10 engine
  profile files per launch; no project bytes) → the Unreal HOLD lifts; 112/112 becomes
  admissible *machine* evidence (still closes nothing per rule 5).
- **(B) AUTHORISE `offload-profile`** (machine-wide junction shared by every Unreal
  project/version on the machine) → re-run under the junction; 112/112 must be
  reproduced before it counts.
- **(C) NEITHER** → Unreal verification stays `HOLD — DRIVE_BOUNDARY_UNRESOLVED`;
  112/112 stays recorded as obtained under an unaccepted exception; R1/R2a/R2 machine
  evidence cannot be refreshed.
- **Separately (D)** apply `CLAUDE_CONFIG_DIR` → D: (or explicitly accept Exception C).
  Without this, any future machine verification step by this assistant breaches the
  rule at the harness level regardless of what the project does.

Exception B (toolchain scratch) needs the same explicit accept/resolve; it is not
covered by `offload-profile`.

## Required work item 6 — Record the current source, contract, evidence, and executable identities together

| Identity | Value | Verification this turn |
|---|---|---|
| **Source — branch** | `updated_vision` | VERIFIED (read `.git/HEAD`) |
| **Source — HEAD** | `f7c60cdda69f366a1b6bf989e8ebb7ab47cd860b` | VERIFIED (read `.git/refs`) |
| **Source — working-tree aggregate** | — | **NOT COMPUTED** (needs command); tree ≠ HEAD (see item 4) |
| **Contract — governing** | v1.0, pin `88BDE005…21C68` | pin VERIFIED (read); file hash NOT RECOMPUTED |
| **Contract — draft** | v1.1 `DRAFT - UNAPPROVED`, `PENDING` | VERIFIED (read) |
| **Freeze — CP0 manifest** | `PS8-RECLASSIFICATION-FREEZE-v1.0.json`, 83 files; aggregate self-reproduces (central record §2) | recorded; NOT RECOMPUTED |
| **Freeze — tree mismatch** | 16 (2026-09-05 proposal) | recorded; possibly stale (item 3) |
| **Evidence — R5/current suite** | `Saved/NexaTests/logs/r5-run2.log`: `Found 112 automation tests`; **112 × `Result={Success}`; 0 fail lines** | **VERIFIED (in-log count)**; run 2026-09-05 11:13–11:14; obtained under Exception A (item 5) |
| **Evidence — R0 boundary suite** | `Saved/NexaTests/logs/r0-boundary.log`: `Found 88`; **88 × `Result={Success}`; 0 fail lines** | **VERIFIED (in-log count)**; run 2026-09-05 06:09 |
| **Evidence — R2 falsification** | `nexa-session-1788603223.jsonl`; `r2falsified-drill.log` | EXIST; hashes NOT COMPUTED |
| **Evidence — file hashes** | — | **NOT COMPUTED** |
| **Executable** | `NexaStool4D/Binaries/Win64/UnrealEditor-NexaStool4D.dll` (+ `.pdb`, `UnrealEditor.modules`, `NexaStool4DEditor.target`) | EXISTS; hash and build time **NOT COMPUTED**; built from an uncommitted tree → **cannot be tied to a commit until item 4** |
| **Toolchain** | UE 5.8 at `E:\dekstop application\software\UE_5.8` | from build log and platform memory |
| **Drive-boundary file** | `stool/nexa-env.cmd` | EXISTS |
| **R8 draft** | `nexa/qualification/R8-HELD-OUT-HUMAN-PROOF-v1.0-DRAFT-UNAPPROVED.json` | referenced by the R8 record; **not opened this turn** |

**To finalise this table** the owner either runs (or authorises, with Exception C
accepted or `CLAUDE_CONFIG_DIR` applied) one command set that: hashes the executable
and the four evidence files, recomputes the 16 supersession hashes and the 83-file
aggregate with the manifest's own recipe, and records `git status --porcelain` counts.
Until then this table is honest about what it does not know.

---

## Pass condition — status against the owner's five conditions

| Owner's pass condition (verbatim) | Status |
|---|---|
| The owner approves the governance package | **NOT GIVEN** |
| Frozen and current files are not confused | **MET in records** (v1.0 manifest untouched; supersession separate; central record append-only). **Caveat:** the supersession's "current" hashes may be stale vs the tree (item 3) |
| Recoverable history remains recoverable | **RECORDED as verified 2026-09-05** (16/16 frozen files and 254/254 logs via `git show`); not re-verified this turn |
| No machine-authored record impersonates owner authority | **MET**: every machine record carries `owner_approved: false` / `PENDING` / "NOT CLOSED"; this package too |
| Drive-boundary exceptions are explicit | **NOW EXPLICIT** (A engine profile, B toolchain scratch, C harness); **none accepted or resolved** |

**Verdict:** `HOLD — GOVERNANCE_NOT_APPROVED`. R0 is prepared. R1 does not open.

## Dependency order the owner may want (why the items are not independent)

```text
5  drive decision (A/B/C + D)   ← gates whether any further build/run evidence is admissible
      ↓
4  owner commit                 ← gives source an identity; stabilises item 3; ties the executable
      ↓
3  recompute 16 hashes vs committed tree → approve/revise/reject supersession
      ↓
2  contract v1.1 (independent, but decide now whether R4's record is v1.1 or v1.2)
      ↓
6  finalise identities (hashes, counts) — one authorised command set
      ↓
owner approves package → R0 closes → R1 owner walkthrough opens
```

Item 2 can be decided at any point; the arrow only marks the R4 knock-on.

## What this package does not do

- Does not close R0, R1 or anything else.
- Does not decide items 2, 3, 4 or 5; it presents them.
- Does not edit `CHECKPOINT-R0-TRUTHFUL-GOVERNANCE-RECORD-v1.0.md`, the R0–R8 status,
  the central correction record, either contract file, either freeze file, any source,
  config, test, receipt or closure.
- Ran no command, build, test or launch; wrote nothing outside
  `D:\personal project\NEXA-4\`.
- Treats 112/112 and 88/88 as machine evidence only (rule 5); a live human failure
  outranks them.

---

## Owner decisions received 2026-09-06 (append-only)

**Owner's words (chat, 2026-09-06), quoted, not paraphrased:**

> "Project files stay on D:, but Unreal's unavoidable system/profile files on C: are
> explicitly allowed. Move Claude's configurable files to D:. And only unavoidable
> OS/tool temporary things remain exceptions."

### Effect on item 5 — DECIDED

| Exception | Owner decision | Consequence |
|---|---|---|
| A — engine profile/state files (7–10 per launch, not redirectable) | **ACCEPTED, explicitly** | Unreal `HOLD — DRIVE_BOUNDARY_UNRESOLVED` lifts |
| B — toolchain temporaries (UBT temp dir, UBA store) | **ACCEPTED** under "unavoidable OS/tool temporary things" | no further action |
| C — Claude harness store | **RESOLVED by relocation** (below) | harness no longer writes its configurable store to C: after restart |

`offload-profile` junction: **not required** by this decision; remains available.

**Evidence consequence:** `r5-run2.log` 112/112 and `r0-boundary.log` 88/88 are now
admissible machine evidence (obtained under an exception the owner has since accepted).
Rule 5 unchanged: they close nothing. Further build/run verification may proceed via
`stool/nexa-stool.cmd` / `nexa-env.cmd`.

### Exception C — executed 2026-09-06 15:40

```text
copy   : C:\Users\Lenovo\.claude  ->  D:\claude-config   (robocopy /E /COPY:DAT)
result : 1,874 files, 254.5 MB, 0 failed; settings.json and .credentials.json present
env    : CLAUDE_CONFIG_DIR = D:\claude-config   (User scope)
effect : after VS Code restart; first new session must be checked to write under D:
```

- Path is **outside the repository on purpose**: the store holds credentials and every
  other project's transcripts; none of that may enter `NEXA-4`.
- The old `C:\Users\Lenovo\.claude` is **left in place** until a new session is verified
  writing to D:; the owner may then delete it.
- Harness task-output / scratchpad under `%TEMP%\claude\…` is a tool temporary and falls
  under the owner's exception unless a `TEMP` override is later shown to work.
- **Risk noted:** D: free space at execution was **4.9 GB**. Transcripts accumulate;
  `cleanupPeriodDays` (settings.json) is the documented retention knob — owner decision.
- **Verification PENDING:** the caveat from 2026-08-08 (settings precedence may still
  read standard paths) is checked at the first post-restart session.

### Items still open after this decision

| Item | Status |
|---|---|
| 2 — contract v1.1 | **OPEN** (approve / revise / reject) |
| 3 — freeze supersession | **OPEN**; recompute the 16 hashes after item 4 |
| 4 — owner commit | **OPEN**; only the owner commits |
| 6 — hashes | **UNBLOCKED** by this decision; run after item 4 so hashes bind to a commit |

**Verdict unchanged:** `HOLD — GOVERNANCE_NOT_APPROVED` until items 2–4 are decided and
the owner approves this package.

---

## Mechanical completion, 2026-09-06 (append-only) — under the Mechanical Automation and Genuine Human-Gate Rule

**Owner instruction (verbatim, chat, 2026-09-06):** *"Follow the Mechanical Automation
and Genuine Human-Gate Rule exactly. For R0, I will make only the decisions that
genuinely require owner judgment. Do not ask me to perform or certify any
deterministic/mechanical validation such as hashes, file existence, JSON/schema checks,
path checks, counts, Git checks, or reproducibility checks. My decision on Contract
v1.1 is: APPROVE. … After the mechanical work is complete, present me with only the
remaining genuine owner decision(s), if any. If no genuine owner decision remains,
state exactly what evidence proves that and leave R0 awaiting my explicit approval."*

**Owner action received:** commit `5ed296de40fc25bd6678b893f9424ea821333a1f`
("better ui of stool but still work is pending"), parent = the frozen-source commit
`f7c60cd`. VS Code restarted; `CLAUDE_CONFIG_DIR` verified live.

**Every deterministic check was run by machine** with
`nexa/tools/r0-mechanical-verification.ps1`; the full result is
`nexa/docs/R0-MECHANICAL-VERIFICATION-2026-09-06.json`. Three defects in the checker
itself were found and fixed before the final run and are recorded in the script's
comments: (a) a wrapper function named `Git` shadowed `git.exe` and recursed; (b) the
stdin pipe to `cat-file --batch-check` prepended an encoding preamble to the first spec,
so one recoverable file was reported "missing" on two runs; replaced by per-path
`ls-tree`; (c) the receipt count included the machine's own echoes of the owner's
sentence; now counts owner-authored lines only.

### Item-by-item result (numbers from the final run)

| Item | Result | Status |
|---|---|---|
| 1 Preserve failed sessions and superseded closures | `nexa-session-1788603223.jsonl` tracked at HEAD, sha `325A1634…0865B`. `r2falsified-drill.log` exists, sha `36AAAA0F…2BE57`, **untracked** (see D2). 254 frozen-era `stool/logs` paths (239 D + 15 rename sources) → **254/254 present at `f7c60cd`**. `CLOSURE-SUPERSESSION-RECORD-2026-08-31.md` present. | **MACHINE-COMPLETE** |
| 2 Contract v1.1 | Owner **APPROVED**. Frozen as `nexa/contract/NEXA-LOOP-CONTRACT-v1.1.json`, sha256 `6AEA1775EF40B26533F6F53881B2F06BA4E1703D3DD430BDBB2AF6F27B29C2D1`, pin file written and re-read equal. Draft left unchanged (sha recorded). `added_requirements`, `carried_forward_from_v1_0`, `supersession` compared field-for-field against the draft: **identical, identical, identical**. v1.0 file still matches its pin. Receipt: owner-authored transcript line count **1** (7 total hits, 6 are machine echoes). | **DONE** (owner decided; machine executed) |
| 3 Freeze supersession | Recomputed against the committed tree: 83 checked, 0 missing, **16 mismatched, 67 unchanged**, manifest self-reproduces (`9AFC9170…CDE9C`), **16/16 frozen versions recovered from `f7c60cd` with matching sha256**. New proposal `PS8-FREEZE-SUPERSESSION-v1.2-PROPOSED-UNAPPROVED.json` bound to commit `5ed296d` / tree `HEAD^{tree}`, sha `12543182…5A5DA2`, `owner_approved: false`. v1.1 proposal left as history (its hashes were taken from a moving tree). | **PREPARED → owner decision D1** |
| 4 Source checkpoint | Owner committed `5ed296d`; 2,814 tracked files; parent is the frozen source. Working tree after this mechanical pass: 2 modified memory files + 5 untracked governance artifacts, all produced by this pass; **no source or frozen file modified**. | **DONE by owner; 7 new paths await owner commit (action, not judgment)** |
| 5 Drive boundary | Decided by owner (above). | **DONE** |
| 6 Identities together | All previously `NOT COMPUTED` values now computed in the JSON: HEAD, tree, contract hashes and pins, manifest aggregate (stored and current), evidence hashes, executable sha `91BE10FF…0A5F8` written `2026-09-05T11:12:58Z` (**predates the commit; built from the then-uncommitted tree**), R8 draft, boundary files, governance-record hashes. Test counts re-derived in-log: r5-run2 **112 found / 112 Success / 0 Fail**; r0-boundary **88 / 88 / 0**. | **DONE** |

### Pass conditions after the mechanical pass

| Condition | Status |
|---|---|
| Owner approves the governance package | **NOT GIVEN** → D3 |
| Frozen and current files are not confused | **MET**, and now bound to a commit |
| Recoverable history remains recoverable | **MEASURED**: 16/16 and 254/254 from git. **Exception:** the four run/test logs cited as evidence live under `Saved/`, which `.gitignore:48` ignores; they are hash-identified but not recoverable from git → D2 |
| No machine-authored record impersonates owner authority | **MET**: v1.1 approval carries the owner's verbatim words plus an independent transcript receipt (1 owner-authored line) |
| Drive-boundary exceptions are explicit | **MET and DECIDED** |

### Remaining GENUINE owner decisions (authority, not mechanics)

- **D1 — Freeze supersession v1.2:** APPROVE (the 16 listed CP0-frozen files are officially superseded by their versions at commit `5ed296d`; v1.0 manifest stays as history) or REJECT (revert the 16 to their frozen bytes, all recoverable). Machine cannot decide: it changes what "frozen" means.
- **D2 — Evidence custody:** the evidence logs (`r5-run2.log`, `r0-boundary.log`, `r2falsified-drill.log`) are outside git by the `Saved/` ignore rule. (a) un-ignore `Saved/NexaTests/logs/` and commit them, or (b) accept hash-only identity (recorded) with content outside git. Machine cannot decide: it is a custody policy.
- **D3 — Approve this package** → R0 closes → R1 opens.

**Owner action reserved by the owner's own rule (not a judgment):** commit the 7 new
paths listed in the porcelain output of the JSON once D1/D2 are answered, so their
approval fields can be filled first.

**Machine work queued for R1 preparation, no decision needed:** rebuild from `5ed296d`
through `stool/nexa-stool.cmd` so the executable the owner walks through is the
committed source (the present binary predates the commit).

**Verdict:** `HOLD — GOVERNANCE_NOT_APPROVED` — awaiting D1, D2, D3.

### D2 decided, 2026-09-06 (append-only)

**Owner's words (chat, verbatim):** *"yes put the log file inside the gitignore"*

**Reading:** option (b), hash-only custody. The test/drill evidence logs remain outside
git; their identity is the sha256 set recorded in
`nexa/docs/R0-MECHANICAL-VERIFICATION-2026-09-06.json` (`r5-run2.log`
`40BBFBE5…12FB2`, `r0-boundary.log` `BAE9A734…4CF2`, `r2falsified-drill.log`
`36AAAA0F…2BE57`). Content recoverability of those logs from git is **not** claimed.

**Machine execution:** an explicit line
`stool/experiments/ps8-experience/NexaStool4D/Saved/NexaTests/logs/` added to
`.gitignore` directly under the existing `Saved/` rule, with a comment naming this
decision. The rule was already in effect through `Saved/`; the new line makes it
visible on its own. Verification by `git check-ignore -v` is recorded in the
conversation of the same date.

**Remaining:** D1 (supersession v1.2) and D3 (approve this package). Then the owner
commits the new governance paths (now 8, including `.gitignore`).

### Owner correction of the D1 / D3 / commit wording, 2026-09-06 (append-only; supersedes the wording above where they differ)

The owner reviewed the machine's presentation and corrected it. Owner text adopted
verbatim as the governing wording:

> **D1 — Decide freeze supersession v1.2.** Approving D1 makes the 16 listed
> CP0-frozen files' versions at commit `5ed296de40fc25bd6678b893f9424ea821333a1f` the
> officially accepted successors to their v1.0-frozen versions. The v1.0 manifest and
> the v1.1 unapproved proposal remain unchanged as history.
> Reply `APPROVE D1`, `REJECT D1`, or state a required revision.
> `REJECT D1` rejects this supersession proposal; it does not silently rewrite history.
> Reverting the 16 files to their v1.0-frozen bytes would be a separate explicitly
> recorded implementation action. A machine cannot decide D1 because it changes the
> owner-governed freeze boundary.

> **D3 — Approve the completed R0 governance package.** D3 may be decided after D1 is
> resolved and its outcome has been entered into the supersession and governance
> records. D2 is already decided.
> Reply `APPROVE D3`, `REJECT D3`, or state a required correction.
> `APPROVE D3` supplies the remaining owner-approval condition. R0 closes only after
> the machine verifies that all five R0 pass conditions remain met against the final
> recorded D1/D2/D3 state. If that deterministic verification fails, R0 remains
> `HOLD — GOVERNANCE_NOT_APPROVED` or receives the exact new failure reason.

> **Owner-controlled source action after D1 and D3:** after the machine records D1 and
> D3 and regenerates the final mechanical receipt, review the fresh
> `git status --porcelain` output and commit the exact governance paths listed by that
> new receipt. Do not rely on the earlier count of seven or call every entry a new
> path. The machine must first verify that no product source, frozen file, unrelated
> user work, or unintended artifact has entered the commit set.

**Machine errors the owner corrected, recorded so they are not repeated:**

1. "reject means revert" fused a governance judgment with a destructive implementation
   consequence. Rejection rejects the proposal; reversion is a separate, explicit,
   recorded action.
2. "D3 is the pass condition itself; only it closes R0" overstated one of five
   conditions. Closure is a machine verification of all five against the final
   recorded state, after the owner's approval.
3. "commit the 7 new paths" cited a stale count from an earlier snapshot and
   mislabelled modified tracked files as new. Commit sets are read from a fresh
   porcelain manifest produced after the decisions are recorded, and screened by
   machine for product source, frozen files, unrelated work and unintended artifacts.

**Governing order (owner's):**

```text
D1 owner decision
→ machine records and verifies D1
→ D3 owner decision
→ machine records D3 and runs final R0 closure verification
→ fresh porcelain manifest
→ owner reviews and commits exact governance set
→ R0 closure receipt tied to that commit
→ R1 opens
```

**Machine-readable state and tooling added for this order:**
`nexa/docs/R0-OWNER-DECISIONS-2026-09-06.json` (decisions, owner words verbatim,
receipts) and `nexa/tools/r0-closure-verification.ps1` (checks the five conditions
against that record, screens the commit set, writes
`nexa/docs/R0-CLOSURE-VERIFICATION-2026-09-06.json`). Its first run, with D1 and D3
unrecorded, must return HOLD naming exactly those two; that run is its negative
control and is recorded in the output file.

**Negative control executed 2026-09-06, preserved as
`nexa/docs/R0-CLOSURE-VERIFICATION-2026-09-06-NEGATIVE-CONTROL.json`:** verdict
`HOLD — GOVERNANCE_NOT_APPROVED`; reasons exactly "D1 not recorded", "D3 not recorded",
"condition 1 … D3 is not APPROVE"; conditions 2–5 true; recoverability re-measured
16/16 frozen files and 254/254 frozen-era logs; fresh porcelain manifest 12 entries,
all classified governance, 0 screening failures. The checker fails for the intended
reasons and for no others. Later runs overwrite only the main output file.

---

## Phase 0 product reset — R0 finalised in its honest state, 2026-09-06 (append-only; terminal for the R-series)

**Owner direction (verbatim excerpt, chat, 2026-09-06):** *"claude actually we move away
from the goal so read this again now we need to work exact in this order so complete
till phase 1 then only stop. don't make any mistake."* The plan's Phase 0 reads:
*"Finish the minimum R0 record. Freeze the stool as historical research. Stop
additional stool features and governance expansion. Write the new generic 4D creation
contract. Define 'real time,' 'generic,' 'editable,' and '4D' measurably."*

**R0 state at finalisation (no decision inferred):**

| Decision | State |
|---|---|
| D1 freeze supersession v1.2 | **NOT DECIDED** by the owner. Proposal stays `owner_approved: false`. |
| D2 evidence-log custody | DECIDED: hash-only (owner words recorded). |
| D3 approve the R0 package | **NOT DECIDED** by the owner. |
| Verdict | `HOLD — GOVERNANCE_NOT_APPROVED` |

This is the minimum truthful R0 record: every mechanical item is measured and
recorded; the owner-only decisions are shown as undecided rather than assumed. The
closure verifier and its negative control remain on disk; if the owner ever answers
D1/D3, the recorded order still applies. Nothing here approves, closes, or reverts.

**Consequence of the reset:** R1–R8 are **not executed**. The stool programme (PS0–PS11,
checkpoints A–H, R0–R8, loop contracts v1.0 and v1.1) is frozen as historical research
by `stool/docs/STOOL-HISTORICAL-FREEZE-2026-09-06.md`. No further stool feature or
governance expansion. Source identity at the freeze: commit
`5ed296de40fc25bd6678b893f9424ea821333a1f`; the uncommitted governance artifacts listed
in the negative-control manifest remain for the owner to commit or discard; their
commit is not a Phase 0 requirement.

**Where work continues:** `nexa4d/` — the generic prompt-to-anything 4D creation
application, under `nexa4d/contract/NEXA-4D-CREATION-CONTRACT-v0.1-DRAFT-UNAPPROVED.json`.
