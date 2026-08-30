> **CURRENT STATUS — BLOCKED / INVALIDATED DOWNSTREAM 29 AUGUST 2026:** Structural
> authority controls are retained; holder and scope grants were not semantically
> grounded. See `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# P2R-08 — responsibility and authority

**Proposed stage:** 15  
**Status:** CLOSED — `DEMONSTRATED` — 29 August 2026, machine closure under standing
rule v2. Closure record `STAGE-15-AUTHORITY-CLOSURE-2026-08-29.md`. Route:
`experiments/stage15/authority/v1.0/` (freeze aggregate `317ECF10…961A`; 20/20
detection tests; 5/5 injected faults caught after one invalid injection attempt was
honestly discarded and rerun). Result: complete four-record register (owner GRANTED
scoped/time-bounded; NEXA analysis-only with external action mechanically false;
manufacturer IDENTIFIED_NOT_ESTABLISHED — identity is not authority; access-status
authority ABSENT_FROM_ADMITTED_EVIDENCE); per-possibility coverage: 11
`AUTHORITY_PRESENT_NO_DECISION_RECORDED` rows + 1
`COUNTERPART_AUTHORITY_NOT_ESTABLISHED` hold, nothing erased. Promotable artifact:
`AUTHORITY-STATE-v1.0.json` (SHA-256 `93F85036…43B5`).
**Superseded status lines:** NOT STARTED — BLOCKED BY P2R-07 (sweep invalidated);
NOT STARTED — BLOCKED BY P2R-07
**Depends on:** evidence-evaluated possibilities and consequences

## Research question

Can NEXA represent who is responsible for what and who may decide or act, with scope,
time, delegation and boundary explicit, without inventing authority from expertise,
authorship, signatures, user requests or system confidence?

## Own work

This stage researches responsibility transfer, authority grants, conflicts,
qualification, delegation, expiry and missing authority.

## Excludes

No final direction or action is selected solely by this stage.

## Complete when

Valid authority is scope/time bounded, plausible overclaims fail, and absent authority
produces a visible hold without erasing supported facts or possibilities.

The bounded run closes honestly as `DEMONSTRATED`, `FALSIFIED` or `UNDERDETERMINED`;
it does not claim to settle all legal or social authority systems.
