# Stage 4 — Results Summary (superseded by corrective audit)

> Current review packet: [`STAGE-4-FINAL-OWNER-REVIEW.md`](STAGE-4-FINAL-OWNER-REVIEW.md).

> **DO NOT USE THIS HISTORICAL SUMMARY AS THE CURRENT VERDICT.** Independent review
> found material errors in E1, E2, E3, E4, E6, and E7. The authoritative current
> result is [`STAGE-4-CORRECTIVE-AUDIT.md`](STAGE-4-CORRECTIVE-AUDIT.md): after the
> P1 fixture rebuild, E1 run 3 and E2 run 3 join the corrected E3–E7 bounded passes.
> All seven valid verdicts are ready for owner review; Stage 4 remains open until that
> approval. An additional aircraft-engine stress sample and full regression rerun are
> recorded in [`runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md`](runs/AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2.md);
> they do not replace the authoritative corrective audit or close Stage 4. The historical text below is retained to show exactly what was once
> claimed; its H4 headline, E4 interval, PV discrepancy, completion claim, and Stage 5
> handoff are retracted.
>
> A later eleven-suite cognitive/interface simulation sequence is also **not** Stage 4
> verification. Its independent disposition is recorded in
> [`runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`](runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md):
> the old behavioral percentages were constructed or conditional, human claims remain
> untested, and the successful corrective run validates only its analytic counterexamples
> and source-defect checks. Stage 4 remains open.
>
> The later corrective supplemental v1 run is also **not clean** despite its authored
> `99/99` count. The frozen
> [`SUPP-RUN-1-INDEPENDENT-REVIEW.md`](runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md)
> exposed ten apparatus/runner defects and corrected five reporting/bookkeeping claims.
> Its v1 code and output remain historical evidence; they do not support Stage 4 closure.

---

## Superseded historical summary

**Status:** ALL SEVEN EXPERIMENTS EXECUTED · 6 August 2026 · **FOR OWNER REVIEW — Stage 4 closes only when Nandha reviews these results** (roadmap standing rule). No verdict below converts any hypothesis into a fact.

**Method actually followed:** conditions frozen before each run (plan + P1–P4 specs, amendments appended never overwritten) · every run's raw output retained · failures diagnosed, specs amended with evidence, re-run · every verdict is **scenario-bounded**: it holds for the named fixtures and scenarios only, and is not globally accepted, because everything else has not been tested.

## Per-experiment verdicts — tested with which scenarios, and what is NOT claimed

| E | Scenarios run | Result | What is explicitly NOT established |
|---|---|---|---|
| **E1** | 2 anchors + 20 real briefs (9 physical, 11 software/governance), 96 assertions; kind-coverage both families; mechanical firewall; honest-absence | **PASS** at principal-assertion depth, 20/20 briefs, 8/8 kinds, 0 envelope violations | full-text encoding; universality; `proposal`/`assumption` thin in the brief set |
| **E2** | real porch trade-off; synthetic CF-1 + control CF-0; CPython governed exception (15–20 % memory vs <15 %/20 % rails); breadth tagging | **PASS** — trade-off never mislabeled infeasible; minimal core proven by drop-one; 0 hard conflicts, 15/20 briefs unclassified (declared) | solver-scale problems; large-core minimality; full-text conflict mining |
| **E3** | run 1: five fixtures incl. the real 5–6 % vs 11–15 % dispute; run 2: evidence-dispute, superseded+disputed, proven-relative-to-premises, withdrawal, bitemporal | **PASS ×11 scenarios** — flattening to one status field demonstrably loses 4 facts in 3 distinct ways: **Charter H4's single-field wording is falsified by construction on real material** | concurrency; scale; any claim that 8 kinds are complete |
| **E4** | run 1 **false pass** → run 2 **correct fail** → run 3 pass; real Year-1 balance under frozen CS-1 v1.2; hash mismatch; 3-witness generation; defrost model-vs-measured; scope gates; authority-gated resolution | **PASS with the balance verdict honestly UNDETERMINED** [−3,081, +678] kWh — and a **new real discrepancy discovered**: panel-side generation 11,057 kWh vs NIST-implied 13,523 (gap 2,455 kWh; diagnosis deferred as its own evaluation) | which witness is right; NIST's published +484 is neither confirmed nor overturned; instrument uncertainty was an assumed 1 % |
| **E5** | R1→R2 with six pre-frozen partitions incl. the sensible-heat coupling; C1→C2 drift; bolt probe **with a cycle**; concurrent revisions; multi-cause staleness | **PASS ×5** — identity, history, explainable paths, graph-relative completeness, no last-write-wins | Q8 scale (million-order benchmark remains a Stage 5 obligation); real-world dependency discovery |
| **E6** | ST-1 wrong-default correction end-to-end; ST-2 confirmation policy; EX-1 real expression through the same chain; ST-3 authority gate; stale-on-correction | **PASS ×5** on a **declared synthetic apparatus** | **H7 for real workspaces** — no real UI, no real user; usability untested |
| **E7** | full capability chain over 364 days of pinned data; producer≠evaluator; failed-execution silence; drift; replayability labels | **PASS ×5** — independently reproduces E4 run 3 (cons 13,905 / gen 11,057 / bal −2,848 → UNDETERMINED) | planners; external services; cancellation/compensation |

## The three findings that matter most

1. **H4 is now falsified by run evidence, not argument.** One real assertion needed `measured`+`disputed`+`accepted`-context simultaneously; a requirement had *no legal value at all* in the charter's enum. The five-dimension model stored everything across 11 scenarios. The H4 contested-marker remains the owner's decision.
2. **The honesty machinery caught its own authors twice.** E4 run 1 was a false pass produced by weak acceptance checks; run 2's outlier guard was itself wrong (real summer PV days and intermittent appliances flagged as anomalies). Both distortions were exposed by the machinery the design mandates — strengthened acceptance conditions, witness bands, physical caps — and the full correction chain is preserved on disk. This is the strongest practical evidence yet for P5/H6.
3. **A genuine unresolved discrepancy came out of the real data:** three custodial witnesses of one physical quantity (panel 11,057 / inverter-net 10,013 / documented 13,523 kWh) disagree beyond any assumed uncertainty. The record holds all three without collapsing them. Diagnosis is honest future work — not an error to hide.

## Standing limits (unchanged by any pass)

Toy stores, single session, no concurrency, no storage technology, no scale (Q8), no real users (H7), no exchange (S6→Stage 7). The ~20 briefs were represented at principal-assertion depth with sourcing depth labeled per brief. Novelty (H8) untouched. Every "PASS" above means: *these scenarios, these fixtures, this day* — nothing more.

## Inputs to Stage 5 (per roadmap)

Failed-assumptions list so far: H4 single-field (falsified) · CS-1 v1.0 presence rule and v1.1 median guard (both wrong, corrected with evidence) · "sum both PV legs" reading of the metadata note (wrong — legs duplicate) · E4 run-1 acceptance checks (too weak). Confirmed-useful: five-dimension status; witness bands; graph-relative completeness; authority gates; producer/evaluator separation; append-only spec amendments.
