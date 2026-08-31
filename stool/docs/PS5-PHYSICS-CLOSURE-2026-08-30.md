# PS5 closure — bounded stability-physics kernel

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps5-physics/` (+ `run-v1.0/`); freeze aggregate
`28F90D599AC2590E35D643591AB66BE0886A0D765205C4904D6E5FD61F767440`

## The computed physics (nothing authored — the math decided)

For the frozen benchmark and its two frozen scenarios, combining the PS4 mass
properties (hash-bound) with the person proxy, about the tipping edge of the
declared support boundary:

| Scenario | Stability margin | Verdict |
|---|---|---|
| S1 — centred, light reach (offset 0.10 m, 60 N) | **+102.834 N·m** | `BOUNDED_SCENARIO_SATISFIED` |
| S2 — edge lean, strong push (offset 0.17 m, 150 N) | **−9.851 N·m** | `BOUNDED_SCENARIO_NOT_SATISFIED` |

So the benchmark honestly contains both answers: the everyday scenario is fine,
and the extreme lean genuinely tips — a real gap for PS6 to work on, discovered
by computation, not written by anyone.

**The honest missing value worked exactly as designed:** friction µ is typed
`MISSING`, so the sliding sub-question returned one aggregated
`INFORMATION_REQUEST(user_load_proxy.friction_coefficient_mu)` affecting both
scenarios, and every tipping verdict is explicitly conditional on the declared
no-sliding assumption. **Sensitivities are derived quantities** (margin gains
~1,088 N·m per metre of added support radius; loses 0.68 N·m per newton of
push at seat height) so the proposal stage can reason from computed slopes.

Promoted artifact: `run-v1.0/STABILITY-STATE-v1.0.json`, SHA-256
`F367A4A3769860746883C190BE9862433364CAE25C7EAFA99BA0B94671702819`.

## Independent recomputation — PASS

A separate verifier (no production imports; re-derives masses from the
definition itself; compensated torque sums) matched every restoring moment,
overturning moment, margin, verdict and sliding disposition: 0 differences.
The result records `verdict_source`: the deterministic kernel + verifier —
never a visual layer; a `visual_confirmation` input field is refused.

## Verification and detection power

13/13 tests covering contract attacks A-PS5-01…06 (direction reversal,
moment-arm substitution, occupant omission, support-radius substitution, false
contact, friction-assumption promotion) plus verdict-flip, UNDERDETERMINED-band,
stale-input and conclusion-injection checks. Fault injection: **6/6** faults
caught by named red tests, 0 crashes. Honesty notes: fault F2 (threshold
ignored) initially went undetected — a real suite gap, closed with the
UNDERDETERMINED-band test and retested red; and the suite surfaced a design
defect pre-freeze (duplicate information requests for one missing value),
fixed to aggregate per missing name.

## Exit

PS5 closed. Per standing rule v2, advance to PS6 (derived possibility discovery
and comparison). No dynamics, strength, fatigue, comfort or safety claim exists.
