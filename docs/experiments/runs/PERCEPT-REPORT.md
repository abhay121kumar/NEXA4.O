# PERCEPT — Intuition through sensorimotor contingency, and a retro-check of every earlier suite

**Date:** 8 August 2026 · **Process:** problem + 86 grid-generated assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`percept_suite.py`](../../../experiments/percept_suite.py) · [submission](PERCEPT-SUBMISSION.txt) · [`percept_diagnose.py`](../../../experiments/percept_diagnose.py) · [diagnostic](PERCEPT-DIAGNOSTIC.txt)

---

## 1. Problem statement

The brain does not care whether a signal comes from a retina or an instrument panel. If a signal is **lawful**, changes when you **act**, and carries honest **consequences**, the perceptual machinery is recruited and the signal becomes felt rather than read — Bach-y-Rita's sensory substitution, sonographers, instrument flight, car width in the body schema. Four hard conditions (**lawfulness, action, closure, resistance**), one cost (**slow, so the interface must be layered**), and one danger: **intuition calibrates to the representation, not the truth**, with the theory claiming the prediction-accuracy loop enforces faithfulness.

## 2. Assumptions and solving logic

A **Structure** (hidden: hardness, conflicts, preferences), a **Representation** mapping structure → felt cues, and — the thing every earlier suite lacked — a **Learner** that accumulates a model across interactions. Intuition is measured as accuracy in recovering which dimensions are stiff.

Case grids are **generated programmatically** from parameter spaces, and the stiffness threshold is **derived from a measured reference condition**, not typed in.

## 3. Code

[`experiments/percept_suite.py`](../../../experiments/percept_suite.py) · [`experiments/percept_diagnose.py`](../../../experiments/percept_diagnose.py)

## 4. Test cases, and why

86 assertions in 11 groups plus 8 retro-checks. Controls: **U4** (frequent reshuffle must collapse learning), **U6** (passive must not exceed active), **U9** (a frictionless representation must not improve with exposure).

## 5. Result

```
TOTAL: 65 / 86 passed
SUBMISSION RESULT: REJECTED (21 failing)
```

**T4 — resistance (the condition the theory says people miss):**

| exposure | resistive | frictionless | gap |
|---|---|---|---|
| 40 | 0.766 | 0.694 | +0.072 |
| 640 | **0.831** | **0.691** | **+0.141** |

Sixteen times more exposure through a frictionless representation moved accuracy from 0.694 to **0.691** — nothing at all.

**T2 — action vs yoked-passive at identical data volume (d=8):** gap grows from +0.053 at 40 steps to **+0.144** at 640.

**T6 — the danger:** at 640 steps, a lying representation gave structure accuracy **0.691 vs 0.831** honest, while confidence stayed at **1.000 in both**. Confident and wrong.

### The 21 failures — all three groups were my harness, and one hid a real finding

**U3 ×8 / U4 ×1 — the mapping change never reached the learner.** I permuted `rep.perm` while the learner indexed by the *true* dimension. Fixed so the learner observes the **channel** (what a user actually sees):

| exposure | no reshuffle | rs=10 | rs=25 | rs=60 |
|---|---|---|---|---|
| 40 | 0.854 | 0.677 | 0.688 | 0.779 |
| 640 | **0.883** | **0.650** | **0.629** | 0.650 |

Lawfulness confirmed: an inconsistent mapping holds intuition near chance no matter how long you practise.

**U5 ×5 / U6 ×1 — one threshold derived at d=8 and reused everywhere.** At d=12 the passive learner's down-scaled estimates all fell below it, so it scored by class imbalance — the same offence I caught in the REPR suite. With a per-dimensionality threshold:

| d | threshold | active | passive | gap |
|---|---|---|---|---|
| 4 | 0.7588 | 0.933 | 0.675 | **+0.258** |
| 8 | 1.1243 | 0.835 | 0.675 | +0.160 |
| 16 | 1.8050 | 0.717 | 0.692 | +0.025 |

**U11 ×5 — a self-comparison that hid the most important result.** My formula compared an expression with itself, so error was 0 by construction. Tested properly:

| exposure | verdict error, honest | verdict error, lying | structure accuracy honest | lying |
|---|---|---|---|---|
| 40 | 0.0602 | **0.0602** | 0.840 | 0.652 |
| 640 | 0.0451 | **0.0451** | 0.865 | 0.727 |

**Verdict-prediction error is identical to four decimal places under both representations, while structure accuracy diverges by 0.14.**

## 6. Learning for the project, with evidence

**1. Resistance is not optional — it is the entire information channel for structure.** A frictionless representation gained **nothing** from a 16× increase in exposure (0.694 → 0.691), while a resistive one climbed to 0.831. **Design consequence: the judge-representation must transmit conflict as strain and hardness as anchoring. Removing friction removes the content.** *Evidence: U8 5/5, U9 control 4/4.*

**2. Lawfulness is a hard constraint, confirmed once the test was fixed.** Reshuffling the mapping every 25 interactions held accuracy at 0.629 after 640 steps, against 0.883 for a stable mapping. **The mapping from wanting to cue can never be A/B-tested underneath a user.** *Evidence: diagnostic Fix 1.*

**3. Agency beats observation at matched data, and the advantage compounds.** The gap grew with exposure (+0.053 → +0.144), which is the signature of a *causal* map being built rather than a correlational one: the passive learner cannot assign credit for a change it did not cause. *Evidence: U5, diagnostic Fix 2.*

**4. THE THEORY'S CLAIMED SAFETY PROPERTY DOES NOT HOLD.** The theory states the prediction-accuracy loop is what enforces faithfulness — "a representation that keeps predicting your verdicts correctly is one your intuition can safely grow around." **It is not.** A representation that lies about *structure* while leaving *preferences* untouched keeps verdict error at exactly 0.0451 while structural intuition degrades to 0.727. **Verdict prediction polices the preference channel only; structural faithfulness is unpoliced and needs its own separate check.** This is the most consequential result in the suite, and it was hidden behind my own tautological assertion. *Evidence: diagnostic Fix 3.*

**5. Confidence does not fall when the representation lies.** At every exposure level confidence reached 1.000 under both honest and lying representations, while accuracy diverged. That is precisely the mode-confusion failure the theory warns about, reproduced: the user has no internal signal that anything is wrong. *Evidence: U10, U10b.*

---

## RETRO-CHECK of the earlier suites

**The structural blind spot, named:** every suite up to REPR modelled the human as a **memoryless evaluator** — a scoring function that never improves. None had a learner accumulating skill across interactions. That is why none could have detected any of the conditions above: they were single-session by construction. When a whole family of experiments shares an assumption, it is invisible from inside any one of them, and only a theory about *change over time* could expose it.

| Suite | Retro-check | Result | Update required |
|---|---|---|---|
| **INTENT** | The six verbs were **frictionless** — any verb applicable to any commitment at uniform cost. Can a user learn the structure of their own intent that way? | **NO.** Frictionless 0.691 vs resistive 0.831 after equal exposure | The six-verb grammar needs **resistance as a seventh property**: tightening a commitment that conflicts with another must visibly strain. The earlier finding that six verbs are reachability-complete stands; the finding that they are *sufficient* does not — reachability is not learnability |
| **REPR** | Does the prediction loop catch a representation that lies about structure? | **NO.** Verdict error identical (0.0451 both) while structure accuracy diverges 0.865 → 0.727 | REPR's finding 2 ("the validity test works but validates something narrower than it appears") is **strengthened and extended**: it validates the preference channel only, and is blind to structural lies. The safety claim inherited from the previous theory must be withdrawn |
| **COG** | The recognition results assumed a passive reactor choosing among presented options. | Active exceeds yoked-passive at every exposure, gap widening to +0.144 | COG's recognition numbers are a **lower bound**: they measured selection-only agency. Manipulation-based interaction should do better, and the gap grows with practice — which COG could not see, being single-session |
| **JUDGE** | Does intuition make adversarial steering better or worse for the victim? | **Worse.** Confident-wrongness rose from 0.1125 to **0.2469** — more than doubled | JUDGE's ethical finding is **more severe than reported**: a steered user does not merely accept a cheaper object, they develop *confident intuition calibrated to the manipulation*, and their confidence gives no warning |

Corrective notices have been appended to each of those four reports.

## Bounded

Simulated agents, no humans, no interface, no real perceptual system. The learner is a running-average estimator, not a model of cortical plasticity; "months to train a sonographer" is not represented — exposure here is abstract interaction count. The resistance function, conflict rate and hardness rate are my assumptions. What is *not* an assumption is finding 4: the invisibility of a structure lie to verdict prediction follows from the channels being independent, which is a property of the construction, not of the numbers. Nothing here amends any approved stage; Stage 4 remains open.
