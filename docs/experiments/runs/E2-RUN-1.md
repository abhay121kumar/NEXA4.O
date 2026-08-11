# E2 Run 1 — Conflicting constraints and infeasibility

> **Corrective notice:** this historical pass is superseded by
> [`E2-RUN-2.md`](E2-RUN-2.md). The corrected core scenarios pass, but full E2 fails
> on this historical fixture. The P1 v2 breadth rebuild is tested separately in
> [`E2-RUN-3.md`](E2-RUN-3.md).

**Date:** 6 Aug 2026 · **Verdict: ALL SCENARIOS PASS** · exit 0 · Code: [`e2_conflicts.py`](../../../experiments/e2_conflicts.py) · Output: [`E2-RUN-1-output.txt`](E2-RUN-1-output.txt) · Frozen basis: [P2-P3-P4-FROZEN-SPECS.md](../P2-P3-P4-FROZEN-SPECS.md) §P3

| Scenario | Result | The point proven |
|---|---|---|
| C1 real porch trade-off | PASS | soft tension → TRADE-OFF verdict, never "infeasible"; explanation in the parties' recorded terms incl. BSC's actual decision |
| C2 synthetic CF-1 | PASS | infeasible; minimal core exactly {CF-1, FC-SHADE}; drop-one restores satisfiability; synthetic attribution preserved |
| C3 control CF-0 (40 %) | PASS | checker does not cry infeasible at everything |
| C4 CPython memory 15–20 % vs <15 % target / 20 % hard | PASS | a real, live **governed exception**: hard limit holds, discussion band engaged — hardness can be conditional |
| C5 breadth over the 20 briefs | PASS | 5 briefs tagged with soft tensions; **0 hard conflicts found; 15 briefs honestly UNCLASSIFIED at this depth** |
| C6 sufficiency / minimality / usefulness | PASS | three separate verdicts, minimality by drop-one proof, usefulness judged per-fixture only |

**Not tested:** multi-variable constraint networks, solver-scale problems, minimality on large cores, full-text conflict mining of the briefs. Verdicts are bounded to these scenarios.
