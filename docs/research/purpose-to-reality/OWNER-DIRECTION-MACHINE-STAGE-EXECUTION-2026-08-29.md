# Owner direction — machine stage execution for all remaining stages

> **SEQUENCING SECTION SUPERSEDED — 29 AUGUST 2026 (same day):** the owner
> corrected the sequencing intent. "One stage at a time" means automatic
> sequential execution with stage boundaries, NOT one stage per human-triggered
> run; the machine advances automatically after each successful closure and stops
> only on a genuine blocking condition or the programme terminal gate. See
> `OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-v2-2026-08-29.md`. Everything else in
> this record (per-stage process, prohibited human tasks, residual rule) remains
> in force.

**Status:** STANDING WORKFLOW RULE — BINDING FOR STAGES 11 ONWARD  
**Date:** 29 August 2026  
**Issued with:** the owner's Stage-10 closure decision (A)  
**Extends:** `MECHANICAL-AUTOMATION-AND-HUMAN-GATE-RULE-2026-08-29.md`

## Owner rationale (paraphrase preserved)

The Run-2 and Stage-10 process demonstrated that the previous assumption of
mandatory human semantic review was unnecessary: the semantic work was
formalizable, machine-executable, adversarially testable, and independently
verifiable. Therefore no default human Abhay/owner gate is introduced into the
remaining stages.

## The standing execution principle (owner wording preserved)

```text
DETERMINISTIC -> MACHINE
FORMALIZABLE -> MACHINE
AUTOMATABLE + TESTABLE -> MACHINE
GENUINELY NON-FORMALIZABLE / TRUE AUTHORITY DECISION -> HUMAN ONLY
```

## Required per-stage machine process (owner's 13 points)

1. Define the stage contract automatically.
2. Make the contract domain-erased where applicable.
3. Automatically validate the contract.
4. Automatically prove detection power with positive, negative and adversarial
   tests.
5. Automatically freeze the controls.
6. Automatically verify all frozen inputs/hashes before execution.
7. Execute ONLY that single stage.
8. Independently recompute/verify the result.
9. Produce the stage closure record automatically.
10. Fail closed on any contradiction, unsupported inference, missing evidence,
    tampering, or unresolved machine-checkable condition.
11. STOP after that stage.
12. Only after the stage is properly closed, prepare the next stage.
13. Do not execute the next stage in the same run.

## Prohibited human tasks (owner list, verbatim in substance)

Abhay is not asked to manually perform: filesystem checks; hashes; JSON/schema
checks; source/quote checks; scans; semantic checks representable by typed rules;
repetitive validation; or stage-by-stage ceremonial approval.

## Residual rule

If a genuinely irreducible human decision appears, no human gate is created
automatically. First prove why it cannot be formalized or automated under the
current evidence and contract boundary; then present the exact residual and wait.
Otherwise fail closed and report exactly what remains unresolved rather than
inventing a human task.

## Sequencing rule (owner wording preserved)

```text
DO NOT batch Stages 11-16.
DO NOT run downstream stages automatically in one sweep.
DO NOT skip closure boundaries.

Stage 11 -> fully machine process -> verify -> CLOSE -> STOP
Stage 12 -> fully machine process -> verify -> CLOSE -> STOP
Stage 13 -> fully machine process -> verify -> CLOSE -> STOP
... through every remaining stage.
```

One stage at a time, with a hard stop after each completed/closed stage. This rule
does not weaken any earlier boundary: the audit's sequential requirement, the
freeze-before-run discipline, append-only history, the no-new-acquisition rule,
and Stage 17's separate safety authorization all remain in force.
