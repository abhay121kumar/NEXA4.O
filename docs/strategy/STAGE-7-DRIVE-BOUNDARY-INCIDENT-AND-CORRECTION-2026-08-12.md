# Stage 7 drive-boundary incident and correction — 12 August 2026

**Status:** RECORDED; ROOT C-DRIVE ACCESS PROHIBITED GOING FORWARD

## Owner boundary

NEXA public project files, caches, environments, temporary artifacts, logs and saved
or retrieved project context belong inside `D:\personal project\NEXA-4`.

The only approved external project storage is held-out custody at
`D:\nexa4-heldout`, accessible to EC-01/TA-01 only. Public/root and implementation
contexts must not enumerate, search, open or write that custody tree.

No NEXA project/context work may read from or write to `C:\`, including assistant
memory/context paths.

## Incident

During Stage 7 coordination, root read
`C:\Users\Lenovo\.codex\memories\MEMORY.md` for context checks. No NEXA artifact was
saved there, but the reads violated the owner's location boundary. The owner stopped
the turn and reconfirmed the rule.

## Correction

- Root will not use memory lookup or any other C-drive project/context path again in
  this project.
- All root shell work uses working directory `D:\personal project\NEXA-4` and only
  explicit D-drive project paths.
- No remediation copy, deletion or inspection on C was attempted; doing so would
  create another prohibited access.
- Existing C4/C9 gates remain unchanged. This incident does not change evidence,
  truth, scoring or evaluated results.
- At each bounded handoff, root checks for background jobs/processes without
  terminating pre-existing user processes.

## Current process observation

At continuation, no PowerShell background job was active. A pre-existing
`q1_session.exe` under the NEXA-4 D-drive testing tree was observed. Root did not
start, inspect internally or terminate that user process.
