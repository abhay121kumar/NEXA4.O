# E4 corrective run 4

**Date:** 6 August 2026  
**Verdict:** **PASS** for the corrected, witness-informed scenarios.  
**Spec:** `../P2-CORRECTED-FROZEN-SPEC-v2.0.md`  
**Code:** `experiments/e4_reconciliation_run4.py`, SHA-256 `33952aaaa9708d9b5b35098824dcc1eabb0c6038384061fcf335bc37eb31a388`  
**Output:** `E4-RUN-4-output.txt`, SHA-256 `a16c66096c0ac0f6b4294fc0ebef7056487ea0cc0ee69b4aec2cf86fa5a4bfb1`

The corrected topology uses classified average-power channels, never mixes an aggregate
with its members, and sums the two required PV electrical legs. Observed/imputed annual
consumption is 12,820.9/12,966.6 kWh; generation is 13,536.6/13,689.5 kWh. With the
retained uncertainty and missing-sample sensitivity, the balance interval is
`[+288.1, +1150.4] kWh`, so QDR-1 v2.0 returns `SATISFIED`.

The summed observed PV value, 13,536.6 kWh, lies within the documented 1% PV bound of
the 13,523 kWh annual witness. The former 2,455 kWh generation discrepancy came from
averaging two required legs and is **retracted**. Hash-discrepancy preservation,
applicability, scope, and authority controls are executable checks rather than
hard-coded true values.

This is corrective validation informed by known component witnesses. It is not an
independent energy discovery and it does not validate the model beyond this fixture.

**Independent implementation cross-check:** a separate read-only aggregation over the
8,760 retained rows, without importing the Python calculation module, reproduced the
observed totals exactly: consumption 12,820.9 kWh, generation 13,536.6 kWh, observed
balance +715.6 kWh. This cross-check covers the selected-channel summation, not the
imputation or uncertainty rules.
