# PS6 closure — derived possibility discovery

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps6-possibility/` (+ `run-v1.0/`); freeze aggregate
`CDA43F1B690404F4714C730FB0C6C8268C0DB42EC4E5092868743730F19DB7EC`

## What the machine derived (no candidate was authored)

For the failing scenario S2 (edge lean + strong push, baseline margin
−9.851 N·m), the engine searched the PS1-declared candidate variable space by
least-change bisection, re-solving **every probe through the full frozen chain**
(PS2 article validation → PS4 mass properties → PS5 stability) on versioned
variant definitions:

| Derived possibility | Derived value | Recomputed S2 margin | Side effects (computed) |
|---|---|---|---|
| Widen base/support radius | **0.209887 m** (from 0.20) | 5.000001 N·m — SATISFIED | total mass 37.73 kg (+2.0), footprint +9.9 mm |
| Heavier column (mass scale) | **×1.541520** | 5.000001 N·m — SATISFIED | total mass 43.30 kg (+7.6), footprint unchanged |
| Lower the seat | **insufficient** | even at the 0.55 m bound the margin stays below threshold | recorded as a computed fact, not discarded |

Both candidates were bisected to the least change reaching the frozen 5 N·m
threshold (+1e-6 N·m route guard); both leave S1 satisfied. **S1 produced an
explicit NO_CHANGE row** (margin 102.834 ≥ 5 — never suppressed), the missing-µ
INFORMATION_REQUEST was carried forward verbatim, and no ranking/score/selection
exists anywhere — the output states: selection is a human act.

Promoted artifact: `run-v1.0/POSSIBILITY-STATE-v1.0.json`, SHA-256
`C5A96C9B96C264F056640CFA107DCFDC2B3D73EA7589336448F9990734055890`
(variant definitions preserved under `run-v1.0/variants/`, hash-bound).

## Independent recomputation — PASS

The verifier shares no result-producing code with the engine: it re-derives
each candidate's physics through the PS5 *verifier* route (diameter-form
volumes, compensated sums) applied to the variant files, re-checks bounds
membership, structurally diffs each variant against the baseline (only the
declared variable's fields may change), re-checks threshold and least-change,
the no-change rows, the insufficiency claims, and the carried information
requests. 0 differences.

## Verification and detection power

17/17 tests covering attacks A-PS6-01…05 (teleported route, copied answer,
unsupported ranking, constraint erasure, suppressed no-change) plus binding
hygiene. Fault injection: **6/6** faults caught by named red tests, clean-copy
control green, scratch on D:/.tmp. Honesty notes: the first verifier run
exposed a real route-difference defect — bisection converged the margin to
exactly the threshold, so the independent route's last-digit difference flipped
the verdict; fixed pre-freeze by targeting threshold + 1e-6 N·m guard. And the
threshold check itself had no uniquely-dependent test until the
under-threshold-candidate test was added (fault F5 would otherwise have gone
undetected).

## Exit

PS6 closed. Per standing rule v2, advance to PS7 (versioned proposal with
computed before/after consequences). Candidates are possibilities only — not
selections, proposals, safety claims or authorizations.
