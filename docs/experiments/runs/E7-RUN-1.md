# E7 Run 1 — Invoke one capability, produce one independently evaluated output

> **Corrective notice:** retained as history; it inherited the invalid calculation,
> omitted an output uncertainty basis, used no real criterion change, and had a faulty
> replayability substring check. See [`E7-RUN-2.md`](E7-RUN-2.md).

**Date:** 6 Aug 2026 · **Verdict: ALL 5 PASS** · Code: [`e7_capability.py`](../../../experiments/e7_capability.py) · Output: [`E7-RUN-1-output.txt`](E7-RUN-1-output.txt) · Basis: CS-1 v1.2 + QDR-1.

| Scenario | Result | Point proven |
|---|---|---|
| U1 — full chain | PASS | description → plan → NIST authorization → execution over 364 days of pinned data → output as a *proposed* observation with calculation evidence → **independent** evaluation: cons 13,905 / gen 11,057 / balance −2,848 kWh → verdict UNDETERMINED [−2,987, +623] — **reproducing E4 run 3 through the full chain** |
| U2 — producer as evaluator | PASS | rejected by rule; the calculator cannot grade itself |
| U3 — failed execution | PASS | missing input → `failed`, **no output assertion, no verdict** — execution success ≠ outcome proof, and execution *failure* produces silence, not a fabricated result |
| U4 — criteria change | PASS | re-evaluation drift-linked; the original verdict record intact |
| U5 — replayability | PASS | pinned run labeled `replayable`; unpinned case labeled `non-replayable(reason)` |

**Bounded:** one narrow capability; no planner, no external services, no cancellation/compensation exercised. `HVAC_DehumidifierPower` was inactive in Year 1 and therefore absent from this run's HVAC set. The verdict inherits E4's witness disagreement — UNDETERMINED is the honest output of this spec, not a defect.
