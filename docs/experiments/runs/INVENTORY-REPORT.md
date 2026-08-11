# INVENTORY — Seven categories, three fates: problem, solution, submission, learning

> **RETRO-CHECK NOTICE, 8 August 2026 — this suite assumed retention is permanent.** Its
> regimes were binary: a category was present or absent, and if present it was accurate
> forever. The inversion suite ([INVERT-REPORT.md](INVERT-REPORT.md)) measured what happens
> when retained information is **annotation on top of geometry** rather than the source
> underneath it: at 90 % maintenance discipline, consistency falls to **0.894 after 160
> edits**; at 80 %, to **0.799**. Derived-from-source stays at 1.000 — not because it is
> maintained better, but because there is no second copy to maintain.
>
> **What changes:** the break-even here — "retention pays above a revision share of 0.2" —
> holds for **derived** retention. Annotation-based retention still pays, but later and by
> less. At 80 % maintenance and 80 % revision, annotation retention costs **12.49 against
> derived retention's 10.30** — the same seven categories, 21 % more expensive, purely
> because of where they live.
>
> **Why this was not visible here:** this suite modelled *what is retained*, never *whether
> what is retained is still true*. A static regime cannot express rot. See INVERT-REPORT
> §RETRO-CHECK.

**Date:** 8 August 2026 · **Process:** problem + 49 grid-generated assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`inventory_suite.py`](../../../experiments/inventory_suite.py) · [submission](INVENTORY-SUBMISSION.txt) · [`inventory_diagnose.py`](../../../experiments/inventory_diagnose.py) · [diagnostic](INVENTORY-DIAGNOSTIC.txt)

---

## 1. Problem statement

Seven kinds of knowledge exist in the engineer's head before any sketch. The interface accepts exactly one — geometry — so each suffers one of three fates: **destroyed** (function, priorities, confidence, provenance), **compiled down with the derivation discarded** (relationships, manufacturing intent), or **exiled to another tool** (physics).

**The central claim, and the one worth testing: the discarded categories are precisely the ones that make revision hard.**

## 2. Assumptions and solving logic

A part of 40 features, each carrying all seven categories. Six revision tasks generated dynamically, each needing a different category — *the phone got wider* (relationship), *can this be removed* (function), *shed weight* (confidence **and** priority), *switch to machining* (manufacturing), *harsher drop spec* (physics), *don't retry what already failed* (provenance) — plus a **seventh control task that needs nothing but the numbers**. Retention regimes: geometry-only, each category alone, the discarded four, the compiled two, the exiled one, all seven.

## 3. Code

[`experiments/inventory_suite.py`](../../../experiments/inventory_suite.py) · [`experiments/inventory_diagnose.py`](../../../experiments/inventory_diagnose.py)

## 4. Test cases, and why

49 grid-generated assertions. Four are controls that could have failed: **Y1** (a geometry-only task must be solved identically under every regime), **Y3** (each category must be *useless* for some task — otherwise the categories are generic helpers, not specific ones), **Y9** (provenance must eliminate re-failure exactly), **Y10b** (retention must *not* pay when there is no revision).

## 5. Result

```
TOTAL: 49 / 49 passed
SUBMISSION RESULT: ACCEPTED (all cases)
```

**F1 by task × regime:**

| task | geometry | +function | +relationship | +physics | +manufacturing | +priority | +confidence | +provenance | discarded four | all seven |
|---|---|---|---|---|---|---|---|---|---|---|
| interface changed | 0.242 | 0.242 | **1.000** | 0.242 | 0.242 | 0.242 | 0.242 | 0.242 | 0.242 | 1.000 |
| remove useless | 0.200 | **1.000** | 0.200 | 0.200 | 0.200 | 0.200 | 0.200 | 0.200 | 1.000 | 1.000 |
| shed weight | 0.249 | 0.249 | 0.249 | 0.249 | 0.249 | 0.547 | 0.559 | 0.249 | **1.000** | 1.000 |
| change process | 0.345 | 0.345 | 0.345 | 0.345 | **1.000** | 0.345 | 0.345 | 0.345 | 0.345 | 1.000 |
| load increased | 0.281 | 0.281 | 0.281 | **1.000** | 0.281 | 0.281 | 0.281 | 0.281 | 0.281 | 1.000 |
| avoid re-failure | 0.403 | 0.403 | 0.403 | 0.403 | 0.403 | 0.403 | 0.403 | **1.000** | 1.000 | 1.000 |
| *geometry only (control)* | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |

**Mean gain by fate group, revision tasks only: discarded four +0.358 · compiled two +0.235 · exiled one +0.120.**

**Re-failure:** with provenance, exactly **0.000** at every cycle count; without it, 0.025 at 3 cycles rising to **0.114 at 10**.

**Break-even:** retention costs 15 % more when nothing is ever revised (11.50 vs 10.00) and wins from a revision share of **0.2** onward, reaching 10.30 vs 19.78 at 0.8.

## 6. Audit of an accepted submission

After seven suites that each exposed a defect in my own harness, a clean pass is a reason for suspicion. I audited it, and **part of the result is construction rather than measurement**: my `solve()` returns the exact truth set whenever the needed category is retained, so every "with category" cell is 1.000 by design. The magnitudes are therefore not measurements of difficulty.

**What survives the audit** — degrading record fidelity from 1.00 to 0.50 and varying the guess rate across 15 combinations, the ordering **discarded > compiled > exiled held in 15 of 15**:

| fidelity | discarded | compiled | exiled | ordering |
|---|---|---|---|---|
| 1.00 | 0.372 | 0.258 | 0.134 | holds |
| 0.75 | 0.242 | 0.183 | 0.092 | holds |
| 0.50 | 0.132 | 0.100 | 0.052 | holds |

**Honest statement: this suite measured COVERAGE — how many revision tasks each fate group serves (4 of 6, 2 of 6, 1 of 6) — not how much harder any individual revision actually is.**

## 7. Learning for the project, with evidence

**1. The central claim holds, in the sense that can be tested.** The discarded four serve **four of six** revision tasks against two and one for the compiled and exiled groups, and the ordering survives every degradation of record quality tested. **What is *not* established is the magnitude** — that would require real engineers on real revisions. *Evidence: Y5, diagnostic robustness sweep.*

**2. Every one of the seven is load-bearing, and none is generic.** Each category rescued at least one task (gain > 0.15) **and was useless for at least one other** (gain < 0.05). That second control is what makes the inventory a specification rather than a wish list: seven specific instruments, not seven ways of saying "more metadata." *Evidence: Y2 7/7, Y3 7/7.*

**3. Some tasks need a combination, which single-category thinking misses.** "Shed weight" reached only 0.547 with priority alone and 0.559 with confidence alone, but **1.000 with both** — you must know simultaneously *which numbers have margin* and *which ones matter*. Retention cannot be planned category by category. *Evidence: Y7.*

**4. Losing provenance causes re-failure at a rate that compounds.** 0.000 with provenance at every horizon; without it, 2.5 % of decisions at 3 cycles and **11.4 % at 10**. The theory's "sometimes re-failed" is quantified: the longer a design lives, the more of its history it repeats. *Evidence: Y8, Y9 control.*

**5. Retention has a real cost and a real break-even.** It is **15 % more expensive when nothing is ever revised** and pays from a revision share of **0.2**. So the argument for carrying all seven is not "information is good" — it is a claim about how much revision the work contains. If the 80 % figure is right, the case is overwhelming; at 10 % revision it is marginal. **This makes the revision share the number the project should try to measure.** *Evidence: Y10, Y10b control.*

---

## RETRO-CHECK — what the earlier suites actually represented

**The blind spot, named: every earlier suite reduced wanting to a scalar preference over dimensions — category 5, occasionally 7. Five of the seven categories were never content of the want in any simulation.**

| Suite | What the simulated "want" actually was | Categories represented |
|---|---|---|
| judge_suite | a preference value per dimension + tendency | **priority only** |
| traj_suite | propositional / reference / scenario utility | priority (+ scenario) |
| intent_suite | (param, bound, hardness, priority) | priority + partial relationship |
| repr_suite | preference + coupling + weight | priority + partial relationship |
| proj_suite | facts, decisions, goals | priority + provenance |

**None modelled function, manufacturing intent, physics, or confidence as first-class content.**

**Consequence for earlier conclusions.** Every suite that asked "can the core model represent intent?" was answering it for a **one-to-two category** model of wanting. The INTENT suite's six-verb grammar operates on commitments that carry a bound, a hardness and a priority — it has **no verb and no slot for "this feature exists to mate with the bearing seat."** So "six verbs are reachability-complete" is complete *over a priority-only intent structure*, which is a much smaller claim than it sounded.

**The one piece of good news, and it is the important one:** the actual Stage 3 provisional design scores **7/7** on the lexical probe — assertion kinds, evidence with uncertainty, derivation links, provenance, authority and applicability between them touch all seven. The gap is not in the approved design; it is in **every simulation I built to test it**. The simulations were narrower than the thing they were testing.

Corrective notices appended to the affected reports.

## Bounded

Simulated agents, no humans, no real parts. The `solve()` model makes retained categories perfectly informative, so magnitudes are construction; the ordering and the controls are not. The break-even uses an assumed rework-cost model. The retro-check's coverage table is a **lexical probe** — a word appearing is not proof of first-class representation, so read it as an upper bound; the manual reading beneath it is the honest version. Nothing here amends any approved stage; Stage 4 remains open.
