# P2R-03 — purpose-to-reality gap determination

**Proposed stage:** 10
**Status:** CLOSED — `DEMONSTRATED` — 29 August 2026, owner decision A. Closure
record `STAGE-10-GAP-CLOSURE-v1.1-2026-08-29.md`; run record
`STAGE-10-GAP-RUN-v1.1-RESULT-2026-08-29.md`. The corrected v1.1 route
(`experiments/stage10/gap/v1.1/`, freeze aggregate `D9C9D355…B709CA`) satisfied
both audit corrections: bounded non-find/undetermined → `GAP_UNDETERMINED` only,
and family identity (D2a) separated from variant/version/configuration identity
(D2b). Outcomes: D2a `PURPOSE_ALREADY_SATISFIED`; D1/D2b/D3 `GAP_UNDETERMINED`;
D4 `GAP_ESTABLISHED` against the independently accepted capability record.
Promotable artifact: `GAP-STATE-v1.1.json` (SHA-256 `C4C82FEB…6AA14`). The
23 August sweep result remains INVALIDATED history. See
`AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23.md`. Historical status preserved below.

**Superseded status line:** ELIGIBLE — Stage 9 closed `DEMONSTRATED` 2026-08-20 — NOT STARTED;
requires an approved bounded question and a separate owner instruction.
**Binding input constraint:** `STAGE-9-PROMOTION-SCOPE-v0.1.md` — the gap subject is
the approved Stage-8 human purpose; matching recorded reality for that subject is
missing, so `GAP_UNDETERMINED(MATCHING_RECORDED_REALITY_FOR_PURPOSE_SUBJECT_MISSING)`
is a valid outcome. Owner selected route B (2026-08-20) and approved the corrected
bounded question on 22 August 2026: make one append-only attempt to establish the
smallest matching public-record slice via
`RECORDED-REALITY-RUN-2-ENGINE-DOMAIN-QUESTION-v0.1.md` before this stage runs. An
underdetermined supplement is sufficient to stop; no Run 3 is automatic.
**Depends on:** approved `PURPOSE_STATE` and `RECORDED_REALITY_STATE`

## Research question

Can NEXA determine whether a meaningful gap exists between what the human wants true
and what is sufficiently established as already true?

## Required outcomes

`NO_GAP`, `PURPOSE_ALREADY_SATISFIED`, `GAP_ESTABLISHED`,
`PERCEIVED_PROBLEM_NOT_ESTABLISHED`, or `GAP_UNDETERMINED(reason)`.

## Excludes

No possibility generation, solution ranking, design assumption or intervention.

## Complete when

The gap result traces separately to purpose and reality assertions, exposes uncertainty
and passes a case where nothing needs changing.

The bounded run closes honestly as `DEMONSTRATED`, `FALSIFIED` or `UNDERDETERMINED`;
it need not resolve every possible kind of gap.
