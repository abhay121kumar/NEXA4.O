> **INVALIDATED DOWNSTREAM — 29 AUGUST 2026:** Structural completeness and the
> identity-is-not-authority controls remain useful, but governance hashes were not
> semantically bound to holder or scope. An arbitrary holder and added action scope
> passed. Closure and promotion are withdrawn. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# Stage 15 closure — responsibility and authority (machine route v1.0)

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 29 August 2026  
**Closure basis:** owner standing rule v2 — automatic closure on a fully verified
machine run; auto-advance to Stage 16.  
**Run artifacts:** `experiments/stage15/authority/v1.0/run-v1.0/`

## 1. Demonstrated

Under the frozen v1.0 controls (aggregate
`317ECF10B7FD7AB7C6A562A365ED41121F1F659FB07F007397DF2ADBCFDB961A`), fail-closed
verification (5/5 controls, 3/3 inputs, 20/20 detection tests) and independent
recomputation (0 differences):

**A four-record authority register, every record complete** (holder, role, status,
scope, machine-verified basis, explicit valid-time, delegation, qualification,
boundary):

| Record | Status | What it establishes |
|---|---|---|
| AUT-OWNER | `GRANTED` (open-ended by owner record) | scoped decision authority: purpose refinement, acquisition approval, external-engagement initiation, build, release, programme direction |
| AUT-ANALYSIS-SYSTEM (NEXA) | `GRANTED`, `external_action_permitted: false` | analysis and recording only; holding any external action class is a mechanical refusal |
| AUT-IDENTIFIED-MANUFACTURER | `IDENTIFIED_NOT_ESTABLISHED` | identity verified from typed atoms (R2A-001/R2A-007); **no rights or consent authority is inferred from identity** — the exact checkpoint-8 correction |
| AUT-ACCESS-STATUS-AUTHORITY | `ABSENT_FROM_ADMITTED_EVIDENCE` | grounded in R2A-011's closed-role absence; no external authority invented |

**Per-possibility coverage** (10 candidates, 12 required action-class rows):
11 rows `AUTHORITY_PRESENT_NO_DECISION_RECORDED` (the owner holds the authority;
no decision event exists — authority-present is not decision-made) and 1 row
`COUNTERPART_AUTHORITY_NOT_ESTABLISHED` (the engagement route's counterpart
consent, because identity is not authority). Every hold is visible; no
possibility or fact was erased.

Completion conditions measured: valid authority is scope/time bounded (expired
and not-yet-valid grants do not cover — tested); plausible overclaims fail
({holder, consulted} rows, identity-grounded grants, expertise/signature bases,
wildcard scopes all refuse — each proven able to fail by injection); absent
authority produces a visible hold without erasure.

**Honesty note on the detection-power record:** the first fault-injection attempt
was invalid (a flat scratch copy broke repo-root resolution and every test errored
identically — a crash pattern, not detection). It was discarded and rerun at the
correct directory depth with a clean-copy green control; the valid result is 5/5
faults caught by exactly the intended named tests. Both attempts are recorded in
the freeze manifest.

## 2. Failed / 3. Unknown

Nothing failed mechanically. Unknown and preserved: the manufacturer's actual
legal rights and consent capacity; the identity and position of any real
access-status authority; all legal and social authority systems beyond the
admitted records.

## 4. Promotable to Stage 16

`experiments/stage15/authority/v1.0/run-v1.0/AUTHORITY-STATE-v1.0.json`
(SHA-256 `93F850368DD0CA27FDBB0D6A2476A1B23CEB62A93A3123D238545FA424DC43B5`).

## 5. Not promotable

Any direction or action selection; any reading of authority-present as a decision;
any inferred external authority.

## 6. Advance decision

Per standing rule v2, auto-advance to Stage 16 preparation. No blocking condition.
