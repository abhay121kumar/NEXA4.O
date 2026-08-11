# INTENT — The Manipulable Intent Structure: problem, solution, submission, learning

> **RETRO-CHECK NOTICE, 8 August 2026 — one finding narrowed.** The perceptual-learning
> suite ([PERCEPT-REPORT.md](PERCEPT-REPORT.md)) exposed a condition this suite could not
> see: **the six verbs were modelled as frictionless** — any verb applicable to any
> commitment at uniform cost. Measured, a frictionless representation teaches its user
> **nothing** about their own structure: 16× more exposure moved accuracy from 0.694 to
> 0.691, while a resistive representation reached 0.831.
>
> **What still stands:** the six verbs are *reachability-complete* (300/300 target states),
> and hardness needs a seventh verb.
> **What is narrowed:** "six verbs suffice" was shown for reachability, **not for
> learnability**. A user cannot acquire intuition for which of their commitments collide if
> tightening one never strains another. The grammar needs resistance as a property of every
> verb, not merely a set of operations.
>
> **Why this was not visible here:** this suite, like every suite before PERCEPT, modelled
> the human as a *memoryless evaluator* — a scoring function that never improves. Nothing
> in it could represent a user getting better, so a condition about learning over time had
> no way to appear. See PERCEPT-REPORT §RETRO-CHECK.

> **SECOND RETRO-CHECK NOTICE, 8 August 2026 — "six verbs are complete" is a much smaller
> claim than it sounded.** The inventory suite
> ([INVENTORY-REPORT.md](INVENTORY-REPORT.md)) enumerated seven categories of engineering
> knowledge. This suite's commitments carry **a bound, a hardness and a priority** — that
> is category 5, plus a partial category 2. There is **no verb and no slot** for *function*
> ("this face exists to mate with the bearing seat"), *manufacturing intent*, *physics*, or
> *per-number confidence*. **So reachability-completeness was established over a
> priority-only intent structure, not over the seven categories the source language must
> hold.** Whether six verbs suffice over the full inventory is untested.
> **Why this was not visible here:** every simulation in this project reduced wanting to a
> scalar preference over dimensions. The approved Stage 3 design is broader than any of the
> suites built to test it. See INVENTORY-REPORT §RETRO-CHECK.

**Date:** 8 August 2026 · **Process:** problem + 1,008 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`intent_suite.py`](../../../experiments/intent_suite.py) · [submission](INTENT-SUBMISSION.txt) · [`intent_diagnose.py`](../../../experiments/intent_diagnose.py) · [diagnostic](INTENT-DIAGNOSTIC.txt)

---

## 1. Problem statement

Humans are poor specifiers, so whatever they manipulate cannot be the model — manipulating the model is CAD however it is dressed. The claim is that the thing to manipulate is the **intent structure itself**, made first-class, addressable and grabbable. Five testable claims:

| | Claim |
|---|---|
| K1 | **The gap is real.** A prompt is intent but write-only (to edit you re-issue from memory). A feature tree is manipulable but its operations are geometry steps. Neither is both faithful and operable |
| K2 | **Six verbs suffice**: add, remove, tighten, loosen, reprioritize, point-at-example |
| K3 | **Conflict is easier in intent space** — priority ordering is native; resolving the same conflict by choosing geometry values is specification work |
| K4 | **Tacit intent** (the real difficulty) — reaction-driven growth converges toward the full latent intent |
| K5 | **Provenance coverage** — every internal decision links back to a line of the intent structure |

## 2. Assumptions and solving logic

**K1 became a survival measurement.** Model editing three ways: *prompt* — restate from memory, so unrecalled commitments are **lost**; *feature tree* — the human intends one commitment, but hits the right step only with probability = mapping knowledge; *intent structure* — grab the line directly. Measure how many original commitments survive N edits.

**K2 became a graph reachability problem** — genuinely computable rather than rhetorical. Enumerate the intent state space (present/absent × bound × hardness over three parameters = 343 states), implement the six verbs as state transitions, and BFS between 300 random state pairs. Controls: an add/remove-only verb set (must be worse) and a variant where `add` cannot set hardness (tests whether hardness is reachable at all).

**K3 reuses the earlier psychophysics:** intent-space resolution is a pairwise preference (recognition direction); geometry-space resolution is choosing values (specification direction, error growing with dimensionality).

**K4** runs a session loop: propose → the proposal exposes an unmet latent commitment with probability *visibility* → the reaction writes a new commitment. Control: reactions fix the object but are **not** recorded.

## 3. Code

[`experiments/intent_suite.py`](../../../experiments/intent_suite.py) — three edit models, six-verb state machine + BFS, conflict resolution, session convergence, provenance coverage, 1,008 assertions.
[`experiments/intent_diagnose.py`](../../../experiments/intent_diagnose.py) — diagnosis of the five failures.

## 4. Test cases, and why each exists

| Group | n | Why |
|---|---|---|
| L1 | 5 | addressable structure must lose nothing |
| L2 | 15 | write-only prompt must lose commitments once recall is imperfect |
| **L3** | 5 | **control** — perfect recall must lose nothing, proving loss comes from recall not the harness |
| L4 | 3 | prompt loss must compound with edit count |
| L5 | 5 | feature tree must misfire without mapping knowledge |
| **L6** | 5 | **control** — full mapping knowledge must behave |
| L7 | 300 | six verbs must reach every target state |
| L8 | 300 | six verbs must never cost more than add/remove alone |
| **L9** | 1 | **control** — the reduced verb set must be genuinely worse somewhere |
| L10 | 342 | is hardness changeable **in place**? (tests whether six verbs are enough) |
| L11 | 6 | intent-space conflict resolution beats geometry-space, and the gap grows with dimensionality |
| L12 | 4 | stated intent must grow over a session |
| **L13** | 5 | **control** — no growth when reactions are not recorded |
| **L14** | 1 | **control** — invisible tacit intent never surfaces |
| L15 | 3 | convergence plateaus below full latent intent |
| L16 | 8 | built-in provenance covers everything; post-hoc leaves gaps |

## 5. Result

```
TOTAL: 1,003 / 1,008 passed
SUBMISSION RESULT: REJECTED (5 failing)
```

**Commitment survival after N edits:**

| edits | intent structure | prompt r=.95 | r=.90 | r=.80 |
|---|---|---|---|---|
| 1 | 1.000 | 0.961 | 0.902 | 0.796 |
| 5 | 1.000 | 0.776 | 0.592 | 0.337 |
| 20 | **1.000** | 0.360 | 0.119 | **0.017** |

**Six verbs — reachability over 300 random state pairs:** six verbs **300/300**, add/remove only 300/300 but longer paths (mean **3.70 vs 4.43**), `add`-without-hardness only **131/300**. Hardness changeable **in place: 0 of 342 states**.

**Conflict resolution:**

| d | intent space | geometry space | advantage |
|---|---|---|---|
| 1 | 1.000 | 0.375 | +0.625 |
| 3 | 0.998 | 0.055 | +0.943 |
| 8 | 0.998 | **0.000** | **+0.998** |

**Session convergence (recording ON):** visibility 0.1 → 0.35 at start, 0.70 by round 10, 0.98 by round 40. Visibility 0.3 → 1.00 by round 20. **Control (recording OFF): 0.30 → 0.30 at every visibility.** Control (visibility 0): 0.30 → 0.30.

**Provenance coverage:** built-in 1.000 at every size; post-hoc 1.000 at one commitment, **0.194** at five, **0.064** at twenty.

### The five failures — both were mine, and they differ in kind

**L5 ×3 — HARNESS BUG.** My `edit_feature_tree()` chose the target at *random in both branches*, so mapping knowledge had no path to the metric:

| mapping knowledge | buggy harness | fixed harness |
|---|---|---|
| 1.00 | 0.896 | **1.000** |
| 0.40 | 0.889 | **0.394** |
| 0.00 | 0.889 | **0.000** |

The buggy version returns ~0.89 regardless. **The feature-tree claim was therefore UNTESTED by the shipped run, not refuted.** With the fix, on-target edit rate tracks mapping knowledge exactly.

**L15 ×2 — FALSE ASSUMPTION.** I asserted convergence plateaus below the full latent intent; it reached 1.00. Cause: I modelled visibility as *uniform and non-zero*, which gives a geometric waiting time and therefore **guaranteed** eventual convergence (200/200 runs reached 1.00, median round 12 at visibility 0.3). With heterogeneous visibility — some preferences never triggered by any reachable proposal — the plateau appears exactly:

| never-visible share | plateau |
|---|---|
| 0.0 | 1.000 |
| 0.2 | 0.854 |
| 0.5 | 0.661 |

The plateau equals 1 − (never-visible share). **My shipped model could not plateau; the theory's honest difficulty was untested by the shipped run and is quantified here.**

## 6. Learning for the project, with evidence

**1. The gap is real and the cost of write-only intent is severe.** After twenty edits at 80 % recall, **1.7 %** of the original commitments survived; the addressable structure kept **100 %** in every configuration. The control confirms the mechanism: at perfect recall the prompt loses nothing, so the loss is recall, not the harness. *Evidence: L1–L4.*

**2. Six verbs are reachability-complete — but hardness needs a seventh.** The verbs reached **300/300** target states, and never cost more than a reduced set (3.70 vs 4.43 steps). But hardness was changeable in place in **0 of 342 states**: making a commitment non-negotiable requires *remove + re-add*, which destroys the line's identity and history — and the control shows hardness must be settable at `add` time or **56 % of states become unreachable** (131/300). **Recommendation: add `harden`/`soften` as a seventh verb** so "actually this one is non-negotiable" preserves provenance. *Evidence: L7–L10, K2 controls.*

**3. The claimed inversion is confirmed and it is large.** Intent-space conflict resolution succeeded ~0.998 at every dimensionality while geometry-space fell to **0.000 at d=8** — an advantage of **+0.998**. The hardest engineering moment really does become the most natural human moment, and the margin *grows* with problem complexity. *Evidence: L11.*

**4. Growth requires that reactions be written into the structure — proven by control.** With recording on, stated intent rose from 0.30 to 0.98; with recording off it stayed at **0.30 exactly**, at every visibility. Fixing the object without recording the commitment produces *zero* learning. *Evidence: L12, L13.*

**5. The convergence ceiling is set by what no proposal can expose — and I had assumed that away.** My prediction failed because my model was too kind. Corrected, the plateau is exactly 1 − (never-visible share). **The design consequence: convergence is not automatic, it is a function of proposal diversity.** A system that proposes narrowly will converge to a confident, incomplete intent structure and give no signal that anything is missing. *Evidence: L15 + diagnostic.*

**6. Provenance must be recorded at decision time — again.** Post-hoc coverage fell to **6.4 %** at twenty commitments while built-in stayed at 1.000. This is the third independent suite to land on the same requirement. *Evidence: L16.*

**7. Methodological — two failures, two different kinds.** One was a harness bug that made a claim *untestable* while appearing to test it; the other was a false assumption that made a hard problem *look solved*. Both would have been invisible had I only reported the 99.5 % pass rate.

## Bounded

Simulated agents, no humans, no interface. Recall probabilities, mapping-knowledge levels, visibility distributions and the specification-error model are my assumptions. The state space is three parameters × three bounds × two hardness values; larger intent structures are untested. Nothing here amends any approved stage; Stage 4 remains open.
