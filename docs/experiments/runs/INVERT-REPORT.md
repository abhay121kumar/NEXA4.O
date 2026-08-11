# INVERT — Annotation on top vs source underneath: problem, solution, submission, learning

**Date:** 8 August 2026 · **Process:** problem + 122 grid-generated assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`invert_suite.py`](../../../experiments/invert_suite.py) · [submission](INVERT-SUBMISSION.txt)

---

## 1. Problem statement

Nothing in the seven-category inventory is beyond representation; five of seven have working partial precedents today. **The novelty is not representation — it is the inversion and unification:** all seven as one coherent source from which geometry is *derived*, instead of seven kinds of annotation decaying on top of hand-made geometry.

Seven claims tested: the decay mechanism, the maintenance discipline annotation would need, external referents (the 76.2 problem), unlinked tolerances as visible waste, false precision as a type error, provenance as byproduct rather than task, and the unification compounding argument.

## 2. Assumptions and solving logic

Two architectures compete: **annotation** — geometry is authoritative, categories are labels on top, and each geometry edit may leave its label stale; **derived** — categories are the source, geometry is a pure function of them, so there is no second copy to fall out of date. Decay is then a measurable quantity rather than a complaint.

**The unification claim becomes exactly computable:** seven separate stores each syncing at probability p give joint coherence p⁷; one source gives 1.

## 3. Code

[`experiments/invert_suite.py`](../../../experiments/invert_suite.py)

## 4. Test cases, and why

122 grid-generated assertions. Two controls that could have failed and are what make the result meaningful: **AA3** — with *perfect* maintenance, annotation must not decay (proving decay comes from maintenance lapse, not from my harness); **AA9** — with *perfect* documentation discipline, capture-by-documentation must equal capture-as-byproduct (proving the difference is the capture mechanism, not the storage).

## 5. Result

```
TOTAL: 122 / 122 passed
SUBMISSION RESULT: ACCEPTED (all cases)
```

**Z1 — annotation consistency after N edits** (derived is 1.000 in every cell):

| edits | p=1.00 | p=0.90 | p=0.80 | p=0.70 | p=0.50 |
|---|---|---|---|---|---|
| 10 | 1.000 | 0.974 | 0.943 | 0.916 | 0.856 |
| 40 | 1.000 | 0.925 | 0.852 | 0.776 | 0.625 |
| 160 | 1.000 | **0.894** | **0.799** | **0.703** | **0.512** |

**Z7 — joint coherence of N separate stores** (unified = 1.000):

| sync rate | n=1 | n=3 | n=5 | **n=7** |
|---|---|---|---|---|
| 0.80 | 0.812 | 0.495 | 0.328 | **0.210** |
| 0.88 | 0.880 | 0.662 | 0.510 | **0.398** |
| 0.96 | 0.963 | 0.897 | 0.807 | **0.782** |

**Z6 — provenance capture:** byproduct 1.000 everywhere. Documentation at p=0.7 with mild fatigue (−0.01/decision) falls to **0.404**; at p=0.4 with fatigue, **0.130**.

**Z3 — external referents:** stored relationship 1.000 at every dependency share; stored number 0.941 → **0.699** as the share rises to 0.5.

**Z4 — unlinked tolerances:** detection **1.000 with requirement links, 0.000 without** — not merely harder, structurally invisible.

**Z5 — refinement allocation:** intervals 1.000 vs point values **0.29** at every budget.

## 6. Learning for the project, with evidence

**1. The decay mechanism is confirmed, and the control is what makes it mean something.** With *perfect* maintenance annotation holds at 1.000 (AA3, 5/5) — so the decay is not an artefact of my model. With 90 % maintenance, which is already an unrealistically disciplined organisation, consistency falls to **0.894 after 160 edits**; at 80 % it reaches **0.799**. Derivation stays at 1.000 not because it is maintained better but because **there is no second copy to maintain**. *Evidence: AA1 30/30, AA2 25/25, AA3 control 5/5, AA4.*

**2. The unification argument is the strongest quantitative result in this suite, and it is not obvious from prose.** Even at a **96 %** per-store sync rate — better than any real organisation achieves — seven separate stores give joint coherence of **0.782**. At a realistic 88 %, it is **0.398**: *most of the time, some category is wrong and you don't know which.* This is why the seven cannot be seven bolted-on features that each work fine individually. **The compounding is the argument.** *Evidence: AA10 30/30, AA11 5/5.*

**3. Provenance is a capture problem, not a representation problem — exactly as claimed.** With perfect discipline, documentation matches byproduct capture exactly (AA9 control). Add the mildest realistic fatigue — discipline decaying 1 % per decision — and documentation starting at 100 % lands at **0.704**; starting at 70 % it lands at **0.404**. The byproduct architecture holds 1.000 not by trying harder but because the history *is* the medium. *Evidence: AA8, AA9 control.*

**4. Two failures are structural, not gradual.** Unlinked-tolerance detection is **0.000** without requirement links and 1.000 with — there is no partial credit, because nothing in the geometry distinguishes a tolerance that earns its cost from one that doesn't. Refinement allocation is **0.29 vs 1.000** — with point values the system spends its effort at chance. **False precision really does become a type error under intervals**, in the strict sense that the error is detectable by construction rather than by inspection. *Evidence: AA6, AA7.*

**5. The 76.2 problem worsens with coupling.** Stored-as-number correctness falls from 0.941 to **0.699** as the share of externally-derived dimensions rises to half. The more integrated the product, the more the compiled-away derivation costs. *Evidence: AA5.*

---

## RETRO-CHECK — the inventory suite assumed retention is permanent

**The blind spot:** the inventory suite treated a retained category as **permanently accurate** — its regimes were binary, present or absent. This theory says annotation-retained *decays*. Recomputing that break-even with decay:

| maintenance | revision share | geometry-only | annotation-retained | derived-retained |
|---|---|---|---|---|
| 1.00 | 0.5 | 17.54 | 10.75 | 10.75 |
| 0.90 | 0.5 | 17.54 | **11.41** | 10.75 |
| 0.80 | 0.5 | 17.54 | **12.12** | 10.75 |
| 0.80 | 0.8 | 22.06 | **12.49** | 10.30 |

**What changes:** the inventory suite's conclusion — "retention pays above a revision share of 0.2" — holds only for **derived** retention. Annotation-based retention still pays, but **later and by less**, and the penalty grows with both the maintenance lapse and the amount of revision. At 80 % maintenance and 80 % revision, annotation retention costs **12.49 against derived retention's 10.30** — the same information, 21 % more expensive, purely because of where it lives.

**Why this was not visible there:** the inventory suite modelled *what is retained*, never *whether what is retained is still true*. A static regime cannot express rot. This is the third structural blind spot found in this sequence, after the memoryless evaluator and the oracle-access assumption — and all three share a shape: **my simulations kept modelling a single moment when the theories were about change over time.**

Corrective notice appended to [INVENTORY-REPORT.md](INVENTORY-REPORT.md).

## Bounded

Simulated agents, no humans, no real parts or organisations. Maintenance probability, documentation fatigue and per-store sync rates are my assumptions — the *shape* of every result (multiplicative compounding, monotone decay, structural zero for unlinked tolerances) follows from the architecture rather than from those numbers, but the *magnitudes* do not. The unification result assumes store failures are independent; correlated failures would soften it. Nothing here amends any approved stage; Stage 4 remains open.
