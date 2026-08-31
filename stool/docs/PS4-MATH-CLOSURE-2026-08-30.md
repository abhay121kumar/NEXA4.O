# PS4 closure — deterministic mathematics kernel

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps4-math/` (+ `run-v1.0/`); freeze aggregate
`AA7EAF2FC444CBDE6F7B7F87CD27BEA25C105B36F77B3D440C571079F999887A`

## What was derived (from typed state only — no hand-entered conclusion)

From the frozen article definition and hash-bound PS2 state, under the PS1
formulas, each value a typed `DERIVED` quantity with formula id and operand ids:

| Component | Volume (m³) | Mass (kg) | Centroid z (m) |
|---|---|---|---|
| base (steel disc) | 2.513274e-03 | 19.7292 | 0.0100 |
| column (steel) | 1.781283e-03 | 13.9831 | 0.3350 |
| seat (plywood disc) | 2.886338e-03 | 2.0204 | 0.6650 |
| **assembly** | — | **35.7327** | **COM z = 0.17422** (x = y = 0) |

Promoted artifact: `run-v1.0/MASS-PROPERTIES-v1.0.json`, SHA-256
`9BC8F8604BD0E6A827C48FFFC7E105404F80657C329F902A825104E1B49D53A8`.

## Independent recomputation — PASS, by construction different

A separate verifier that imports no production code recomputed every promoted
value on a different arithmetic route (diameter-form volume `V=(π/4)d²h`,
compensated summation for totals and moments): **0 differences** within the
frozen tolerance (1e-9 relative). The kernel also refuses at the input: typed
conclusions smuggled into the definition (mass/verdict/answer keys), stale or
substituted definition bytes, unit changes mid-chain, and non-physical
dimensions.

## Verification and detection power

12/12 tests, covering all seven contract attacks A-PS4-01…07 (unsupported
literal / conclusion injection, density swap, unit change, sign change,
component omission, stale operand, typed-conclusion injection). Fault
injection: 5/5 kernel/verifier faults caught by named red tests, 0 crashes —
including a hollow verifier (4 named tests turned red). Honesty note: one test
initially proved only PS2's guard, not the kernel's own — corrected so both
layers are independently proven.

## Exit

PS4 closed. Per standing rule v2, advance to PS5 (bounded stability-physics
kernel). Mass is not stiffness, strength or safety; no such claim is made.
