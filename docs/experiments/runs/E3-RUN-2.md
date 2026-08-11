# E3 Run 2 — Extended epistemic scenarios

> **Corrective notice:** the bitemporal scenario here filtered assertion revisions;
> it did not test a late-arriving lifecycle event. The corrected lifecycle test is in
> [`E3-RUN-3.md`](E3-RUN-3.md).

**Date:** 6 Aug 2026 · **Verdict: ALL 5 PASS** · Code: [`e3x_extended.py`](../../../experiments/e3x_extended.py) · Output: [`E3-RUN-2-output.txt`](E3-RUN-2-output.txt) · (Run 1: [E3-RUN-1.md](E3-RUN-1.md), 6/6 pass)

| Scenario | Result | Point proven |
|---|---|---|
| X1 dispute of **evidence** | PASS | a challenge can target the support, leaving the assertion undisputed |
| X2 superseded + disputed at once | PASS | two dimensions coexist on one record; nothing collapses |
| X3 "proven" relative to premises | PASS | a formal proof with a disputed **assumption** surfaces the premise dispute via `derives-from` without falsely disputing the proof itself — the H4 "proven" overstatement is handled |
| X4 accepted → withdrawn | PASS | full lifecycle history retained (`recorded, accepted, withdrawn`) |
| X5 bitemporal correction | PASS | "believed on 5 Aug" returns the old value; "believed now" the corrected one; the wrong value is preserved, not erased |

**Bounded:** toy records; no concurrency; no scale. Combined with run 1: the five-dimension status model has survived 11 scenarios, including the fixture that falsifies Charter H4's single field by construction.
