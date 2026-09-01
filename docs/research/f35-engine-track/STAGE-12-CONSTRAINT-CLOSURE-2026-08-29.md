> **INVALIDATED DOWNSTREAM — 29 AUGUST 2026:** Stage 11 is invalid, and this stage
> also accepted arbitrary constraint meaning when the cited governance-document hash
> remained unchanged. The quantitative typed-atom custody sub-result is retained;
> the six-constraint semantic closure is withdrawn. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# Stage 12 closure — standing constraints, mathematics and physics (machine route v1.0)

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 29 August 2026  
**Closure basis:** owner standing rule v2 — automatic closure on a fully verified
machine run; auto-advance to Stage 13.  
**Run artifacts:** `experiments/stage12/constraint/v1.0/run-v1.0/`

## 1. Demonstrated

Under the frozen v1.0 controls (aggregate `D8AD9297AA8DD279C295BC8099080DDA97907F1D4BAC07AB5E5591D5551EE331`,
freeze file `83E755B6…444D`), with fail-closed verification (5/5 controls, 3/3
inputs, 21/21 detection tests) and independent recomputation (0 differences):

**Six standing constraints, each with machine-verified provenance**, applied to all
10 candidate possibilities of the promoted register (`17785931…F317`):

| Constraint | Provenance (verified at run time) | Applies to |
|---|---|---|
| CON-EVIDENCE-BOUNDARY | R2A-009 verdict `UNDETERMINED_SEMANTIC_PRESENCE` | 3 possibilities |
| CON-LEGAL-STATUS-UNDETERMINED | R2A-011 verdict `LEGAL_ACCESS_STATUS_UNDETERMINED` | 5 |
| CON-EXISTENCE-UNDETERMINED | R2A-010 verdict `UNDETERMINED_SEMANTIC_PRESENCE` | 5 |
| CON-NO-NEW-ACQUISITION | hash-bound owner approval record (`9919F544…8279`) | 5 |
| CON-CAPABILITY-BOUNDARY | accepted capability grades P5-A/B/C/E `DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED` | 1 |
| CON-PURPOSE-REMAINS-OWNER | hash-bound standing-rule record (`8F0CBEFE…DDA5`) | 3 |

**One quantitative relation under full formula custody** —
`QR-THRUST-MAGNITUDE-CONSISTENCY`: `CONSISTENT` (43,000 lbf ≥ 40,000 lbf). Both
values were extracted at run time from typed source atoms (R2A-003 role `value`,
unit `pounds`; R2A-008 role `value`, unit `lbs.`), normalized through the declared
unit map to `lbf`; literal operands are structurally refused by the engine. The
custody record binds dimension, assumptions (the right side is a stated lower
bound), and applicability (`MAGNITUDE_CONSISTENCY_OF_TWO_SOURCE_CLAIMS_ONLY`,
different scopes, `NOT_A_PHYSICS_EVALUATION_DERIVATION_OR_SIMULATION`).

Completion conditions measured: constraints survive a later preference (any
preference input is refused — tested and fault-injected); invalid relations fail
visibly (literal operands, unit mixing, comparator swap, non-numeric atoms all
refuse); applicability/uncertainty stay attached to the quantitative result.

Audit checkpoint 5 corrected: the `999999 >= 1` defect class is structurally
impossible (operands are atom references only), and its guard was proven able to
fail (fault F1: 2 named red tests).

## 2. Failed / 3. Unknown

Nothing failed mechanically. Unknown and preserved: all physics, simulation and
derivation questions (none performed or claimed); everything the three undetermined
Run-2 states leave open; any constraint outside the frozen provenance sources.

## 4. Promotable to Stage 13

`experiments/stage12/constraint/v1.0/run-v1.0/CONSTRAINT-STATE-v1.0.json`
(SHA-256 `59A6824E934ED14D9C8C618A852F5D7224EF13628F9F5A3A11E7F308C9B71042`).

## 5. Not promotable

Any physics conclusion; any reading of the consistency check as validation of
engine performance; any weakening of a constraint by preference or ranking.

## 6. Advance decision

Per standing rule v2, auto-advance to Stage 13 preparation. No blocking condition.
