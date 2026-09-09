# Stool programme — frozen as historical research

**Date:** 2026-09-06
**Status:** FROZEN — HISTORICAL RESEARCH. No further features, tests, governance
checkpoints, contracts or closures are added to the stool programme.
**Authority:** owner direction of 2026-09-06 (Phase 0 of the new plan), quoted verbatim:

> "claude actually we move away from the goal so read this again now we need to work
> exact in this order so complete till phase 1 then only stop. don't make any mistake."

> Phase 0 — Product reset: "Finish the minimum R0 record. Freeze the stool as
> historical research. Stop additional stool features and governance expansion. Write
> the new generic 4D creation contract. Define 'real time,' 'generic,' 'editable,' and
> '4D' measurably."

## What is frozen

| Body of work | Where | State at freeze |
|---|---|---|
| Bounded product slice PS0–PS11 | `stool/docs/PS*-*.md`, `stool/experiments/ps*/` | closures as recorded 30–31 Aug 2026, with the 31 Aug closure-supersession record |
| PS8 evidence/projection prototype (Unreal, C++) | `stool/experiments/ps8-experience/NexaStool4D/` | source at commit `5ed296de40fc25bd6678b893f9424ea821333a1f`; classified PS8 EVIDENCE / PROJECTION PROTOTYPE, NOT a NEXA proof of concept |
| CP0 freeze v1.0 and its supersession proposals | `PS8-RECLASSIFICATION-FREEZE-v1.0.json`, `PS8-FREEZE-SUPERSESSION-v1.1/-v1.2-PROPOSED-UNAPPROVED.json` | v1.0 manifest byte-unchanged; 16 of 83 files differ at `5ed296d`; both proposals **unapproved** |
| Loop contracts | `nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json` (frozen, pinned), `-v1.1.json` (owner-approved 2026-09-06, pinned) | history; they govern nothing new |
| Corrective checkpoints A–H | `nexa/docs/CHECKPOINT-*-EXPECTED-v1.0.md`, records | machine-side done for A, B, C, E, F.1, F.2; all OWNER-OPEN; D, G, H not started |
| R-series R0–R8 | `nexa/docs/CHECKPOINT-R*`, `R0-R8-CORRECTED-ROADMAP-AND-STATUS-2026-09-05.md` | R0 `HOLD — GOVERNANCE_NOT_APPROVED` (D1, D3 undecided; D2 decided); R1/R2a machine evidence only; R2 repaired, owner rerun never done; R3–R5 partial; R6 safe hold; R7 interface only; R8 prepared, not run |
| Central correction record | `nexa/docs/CP-STATUS-CORRECTION-AND-REOPENING-v1.0.md` | terminal appendix added 2026-09-06 |
| Machine evidence | `Saved/NexaTests/logs/*.log` (git-ignored; hash-only custody per D2), `nexa/docs/R0-MECHANICAL-VERIFICATION-2026-09-06.json` | 112/112 (r5-run2) and 88/88 (r0-boundary) are narrow machine proofs; they closed nothing |

## What this freeze does and does not say

- It **does not** close any checkpoint, approve any proposal, or convert any machine
  result into a human or product claim. Every OPEN / HOLD / UNAPPROVED state above
  stays exactly as written.
- It **does not** rewrite, delete or move any stool file. Frozen bytes stay
  recoverable from git (`f7c60cd` for the CP0 versions, `5ed296d` for the current).
- It **does** end further work on this code base and its governance chain.

## What may be taken forward, and how

- The stool remains one of the eight Phase 7 breadth categories of the new plan. It
  will be recreated **by the new generic core from a prompt**, never by reusing or
  extending `NexaStool4D`.
- Lessons carried into `nexa4d/` as process rules, not code: test before you assert;
  freeze expected behaviour before implementation; machine does every deterministic
  check; owner makes only authority decisions; a failed live run stays failed; no
  domain words in the universal core (source-scan enforced); projection is never the
  verifier.
- Recorded-reality evidence about the stool (anthropometry data, declared context,
  measured physics) may be cited as historical evidence with its custody hashes; it is
  not a dependency of the new core.

## Boundary

Frozen under the owner's Phase 0 direction. Any future change to this body of work
requires a new owner instruction naming the file and the reason.
