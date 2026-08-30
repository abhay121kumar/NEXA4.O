# Owner direction v2 — automatic sequential machine execution with stage boundaries

**Status:** STANDING WORKFLOW RULE — BINDING FOR STAGES 11 ONWARD  
**Date:** 29 August 2026 (same day, sequencing correction)  
**Supersedes:** the sequencing section of
`OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-2026-08-29.md` (v1 preserved unchanged;
its per-stage machine process, prohibited-human-task list and residual rule remain
in force verbatim).

## Owner correction (substance preserved)

"One stage at a time" does NOT mean "one stage per human-triggered run." The
requirement is **AUTOMATIC SEQUENTIAL EXECUTION WITH STAGE BOUNDARIES**: the
machine continues automatically from Stage 11 through all remaining stages,
sequentially, without waiting for a human between successful stages.

## Corrected sequencing rule (owner wording preserved)

```text
Stage N -> fully machine process -> independently verify -> CLOSE
        -> automatically advance to Stage N+1
```

Per stage, in order: prepare → validate → test detection power → freeze → execute
→ independently verify → automatically close → promote only the permitted
artifact → automatically prepare the next stage.

## Boundaries that MUST remain

- A stage boundary must remain: every stage is independently versioned, frozen,
  executed, verified, closed and promoted before the next stage consumes its
  output.
- A stage closure record must be produced before the next stage consumes the
  promoted artifact.
- A human gate must NOT be automatically inserted.
- Multiple stages must never be batched into one undifferentiated sweep.

## The machine STOPS only on a genuine blocking condition

- contract validation failure;
- frozen-input/hash mismatch;
- detection-power test failure;
- independent verification mismatch;
- unsupported inference;
- contradiction;
- tampering;
- missing required evidence;
- genuinely irreducible human/authority decision;
- explicit programme terminal gate.

A successful stage closure is NOT a reason to stop.

## Architecture (owner wording preserved)

```text
Stage 11 -> AUTO CLOSE -> Stage 12 -> AUTO CLOSE -> Stage 13 -> AUTO CLOSE -> ...
        -> terminal gate / genuine blocker
```

NOT: Stage 11 -> STOP -> human -> Stage 12.
NOT: Stages 11+12+13+14+15+16 as one giant sweep.

## Preservation

All Stage-10 and earlier records, and every frozen historical artifact, remain
unmodified. This record is a new versioned standing-rule document, not an edit of
v1. The programme's terminal gates are unchanged: the final gate is an owner
decision, and Stage 17 requires its own separate safety and execution
authorization.
