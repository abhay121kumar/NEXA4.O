# E4 — Reconcile intended state with observed reality (runs 1–3)

> **Corrective notice:** the generation total, undetermined balance, and claimed
> 2,455 kWh discrepancy in this historical run are invalid and retracted. The PV legs
> must be summed, not averaged. See [`E4-RUN-4.md`](E4-RUN-4.md).

**Date:** 6 Aug 2026 · **Final: RUN 3 ALL SCENARIOS PASS** · Code: [`e4_reconciliation.py`](../../../experiments/e4_reconciliation.py) · Outputs: runs [1](E4-RUN-1-output.txt) · [2](E4-RUN-2-output.txt) · [3](E4-RUN-3-output.txt) · Basis: CS-1 v1.0→v1.2 + QDR-1 ([frozen specs](../P2-P3-P4-FROZEN-SPECS.md), amendments appended with evidence)

## The diagnose-fix-rerun chain (kept, not hidden)

| Run | What happened | Diagnosis |
|---|---|---|
| 1 | **FALSE PASS** — checks too weak: EXCLUDE mode had 0 days, generation 22,137 kWh (64 % high), B2 "passed" on 0-vs-0 | presence rule met a never-active channel (`HVAC_DehumidifierPower`, unused in Y1); PV legs double-counted; acceptance conditions couldn't catch garbage |
| 2 | **CORRECT FAIL** — strengthened acceptance caught generation 53 % above plausible; median outlier guard also mangled legitimate intermittent loads; my "95 kWh/day implausible" claim was itself wrong (peak summer day from 10.2 kW is possible) | hourly leg ratio 0.998 → the two panel channels **duplicate** one measurement; inverter lifetime counters reset 12× with glitch jumps |
| 3 | **PASS** under CS-1 v1.2: generation = mean of duplicate legs; physical-cap guard only; witness-band verdict | — |

## Run 3 results

**A — the real balance.** Consumption 13,905–13,943 kWh (NIST's documented 13,039: within 7 %). Generation: panel-side 11,057–11,068 kWh vs NIST-implied 13,523 — **a genuine witness disagreement, recorded as a discrepancy (gap 2,455 kWh), diagnosis deferred to a separate evaluation** (candidates: channel coverage, leg semantics, counter fault, processing difference — the mismatch does not auto-blame a side). Decision interval across witnesses ±1 % assumed instrument uncertainty: **[−3,081, +678] kWh → verdict UNDETERMINED.** That is the honest verdict for this bounded recomputation; it does not overturn NIST's published +484 kWh and does not confirm it. 364 complete days; 1 excluded (2013-09-28); 4 PV leg-days over the physical cap flagged.

**B — record vs record (live):** published hash 9,543,259/`d1b449…` vs served 12,743,335/`3ada5e…` → integrity/version discrepancy, unresolved, both records intact. **B2 — three custodial witnesses of one physical quantity** (panel 11,057 / inverter-net 10,013 / documented 13,523) preserved side by side; none deleted. **C** — model-vs-measured defrost (0 vs 423 kWh) compares only through an ApplicabilityDeclaration; without it → undetermined. **D** — 2023-vs-2025 scope-incompatible comparison forced to undetermined. **E** — scope-compatible 3.14 overhead [1 %, 8 %] vs <10 % → satisfied. **F** — resolution is authority-gated.

## Scenario-bounded statement

Tested with these fixtures, this frozen spec (v1.2), and an **assumed** 1 % instrument uncertainty. The UNDETERMINED balance verdict and the 2,455 kWh generation discrepancy are results **about this specification**, not about NIST's competence, and not globally accepted facts. What this run does establish: the reconciliation machinery survives real, messy, multi-witness data without manufacturing false confidence — every distortion found in runs 1–2 was caught by the machinery's own honesty rules after strengthening, and the full correction chain is preserved.
