# E5 Run 1 — Change one requirement, preserve identity, update affected state

> **Corrective notice:** retained as history; [`E5-RUN-2.md`](E5-RUN-2.md) adds the
> omitted-coupling negative control and source-sample-state check.

**Date:** 6 Aug 2026 · **Verdict: ALL 5 PASS** · Code: [`e5_change_identity.py`](../../../experiments/e5_change_identity.py) · Output: [`E5-RUN-1-output.txt`](E5-RUN-1-output.txt) · Impact partitions pre-frozen in the plan (P5), including the sensible-heat coupling.

| Scenario | Result | Point proven |
|---|---|---|
| A — R1→R2 dehumidification (real fixture) | PASS | R1 intact + superseded; all six pre-written partitions reached with explainable paths, **including partition (e)** — `S-HUM-RULE → equipment-selection → S-DEHUMIDIFIER → sensible-heat-coupling → S-TEMP-CHANNELS` (the NIST-documented coupling my earlier review found missing); stale consumer (Y1 evaluation) found; blank≠zero basis used (Y1: 8,761 missing / 0 zeros; Y2: 8,671 populated + 89 missing) |
| B — C1→C2 criteria revision (real fixture) | PASS | old verdict (`satisfied` vs 15 % hard) intact; new verdict (`undetermined` vs 10 %/15 % band) drift-linked |
| C — bolt probe with a **cycle** (bolt↔nut fit) | PASS | traversal terminates (11 subjects, 3 hops, complete-over-declared-graph); a 1-hop bounded traversal honestly reports `bounded` with deep targets absent |
| D — concurrent revisions | PASS | two parties' revisions of one record coexist as proposals; the original stays accepted; no last-write-wins; standing projection stays unambiguous |
| E — stale-cause clearing | PASS | a record stale for two reasons stays stale after only one revalidation |

**Bounded:** toy graphs (≤11 subjects). Q8 scale untouched — the million-order benchmark stays a Stage 5 obligation. Completeness claims are graph-relative only, per the v0.4 rule.
