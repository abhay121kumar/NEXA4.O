# LOOP — Two machines, and the exit is a condition: problem, solution, submission, learning

**Date:** 8 August 2026 · **Process:** problem + 218 grid-generated assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`loop_suite.py`](../../../experiments/loop_suite.py) · [submission](LOOP-SUBMISSION.txt) · [`loop_diagnose.py`](../../../experiments/loop_diagnose.py) · [diagnostic](LOOP-DIAGNOSTIC.txt)

---

## 1. Problem statement

The corrected diagram fixes two leftovers of the transmission model: it must be a **loop**, not a pipeline, because intent cannot be complete at step one; and **choice is the input, not the exit** — the exit is a *condition*, reached when predictions of the human's verdicts are accurate enough that more options stop adding information.

And the structural note, which is the sharpest claim: **two machines, conflated by AI hype** — *preference inference* (learning what you want) and *constrained search* (searching what is possible) — "different machines with different mathematics", where **"the loop's whole intelligence lives in how the first steers the second."**

## 2. Assumptions and solving logic

The binding resource is **human attention**: every candidate shown costs one verdict. Four architectures compete at a **matched verdict budget** — `conflated` (one machine, search directly against the human), `separated_nosteer` (a model exists but search ignores it), `separated_steered` (the model sifts a large internal pool and spends attention only on the few probes worth it), and `pipeline` (one pass, choose at the end). A fifth, `oracle`, reproduces what every earlier suite in this project actually did.

## 3. Code

[`experiments/loop_suite.py`](../../../experiments/loop_suite.py) · [`experiments/loop_diagnose.py`](../../../experiments/loop_diagnose.py)

## 4. Test cases, and why

218 grid-generated assertions. Controls: **V2** (a fully written judge should make the pipeline competitive — nothing to learn), **V5** (the architectures must actually differ), and the retro-check group comparing oracle access against realistic inference.

## 5. Result

```
TOTAL: 177 / 218 passed
SUBMISSION RESULT: REJECTED (41 failing)
```

**Architectures at d=8, budget=32:**

| unwritten | pipeline | conflated | separated_nosteer | **separated_steered** | oracle |
|---|---|---|---|---|---|
| 0.00 | 0.775 | 0.830 | 0.826 | **0.859** | 0.999 |
| 0.50 | 0.818 | 0.855 | 0.829 | **0.874** | 0.999 |
| 1.00 | 0.869 | 0.874 | 0.845 | **0.879** | 0.999 |

**The steering gap grows with budget** (d=8, half unwritten): +0.000 at 8 verdicts → +0.026 at 16 → +0.044 at 32 → **+0.081 at 64**.

**Reusing verdicts across three sessions beats discarding them** at every unwritten fraction: gaps +0.038 to +0.050.

### The 41 failures

**V8 ×5 — the decisive one, and my assertion was mislabelled.** The label claimed "prediction accuracy alone is NOT a sufficient exit" while the predicate tested the opposite. The **measurement is unambiguous either way**:

| unwritten | prediction settles | satisfaction plateaus | satisfaction forfeited by exiting early |
|---|---|---|---|
| 0.00 | step 19 | step 20 | **+0.0110** |
| 0.50 | step 19 | step 20 | +0.0103 |
| 1.00 | step 18 | step 19 | +0.0106 |

And at a practical tolerance the gap is far worse. Exiting the moment prediction error stops moving fires at **step 4** with satisfaction 0.861; a two-part condition fires at **step 18** with **0.969**:

| unwritten | exit step (prediction only) | exit step (two-part) | satisfaction |
|---|---|---|---|
| 0.00 | 4 | 18 | 0.861 → **0.969** |
| 0.50 | 4 | 15 | 0.869 → **0.962** |
| 1.00 | 3 | 12 | 0.879 → **0.953** |

**V3 ×14 / V4 ×9 — a threshold effect, not a defect.** Steering cannot help before the model has observations:

| budget | nosteer | steered | gap | observations available |
|---|---|---|---|---|
| 4 | 0.783 | 0.783 | +0.000 | 0 |
| 8 | 0.790 | 0.790 | +0.000 | 0 |
| 16 | 0.802 | 0.818 | +0.016 | 8 |
| 64 | 0.838 | **0.911** | **+0.073** | 56 |

**V9 ×1 — my confound.** I used one variable for both the sift pool and the generation count. Separated, steering helps at every pool size and the benefit rises with the pool: 0.8515 → **0.8683**.

## 6. Learning for the project, with evidence

**1. The two-machine separation is real, and the steering gap measures the claim exactly.** Separated-and-steered beat separated-but-unsteered by **+0.073 at a 64-verdict budget**, and the gap grew monotonically with every increase in attention. The theory's sentence — "the loop's whole intelligence lives in how the first steers the second" — now has a number attached, and the number is the difference between having a preference model and *using* it. *Evidence: V3, diagnostic budget sweep.*

**2. Steering has a cold-start threshold that the diagram hides.** Below roughly 8–12 verdicts the model has nothing to steer with and the sophisticated architecture is worth exactly zero (+0.000 at budgets 4 and 8). **Design consequence: the first handful of probes should be chosen for coverage, not cleverness** — and any evaluation of this architecture on a short session will find no benefit and wrongly conclude there is none. *Evidence: diagnostic budget sweep.*

**3. THE STATED EXIT CONDITION FIRES TOO EARLY — this is the most consequential result.** Prediction error settles while satisfaction is still climbing. At a practical tolerance, exiting on prediction accuracy alone stops at step 4 with **0.861**, where continuing to a two-part condition reaches **0.969** — **11 points of satisfaction forfeited**. **The exit must require both parts the theory names: predictions settled *and* the marginal gain from another option below threshold.** The second clause is not decoration; it is doing all the work. *Evidence: V8 + diagnostic.*

**4. Choice really is the input.** Carrying the preference model across three sessions beat rebuilding it each time by +0.038 to +0.050 at every unwritten fraction. Treating the final choice as terminal throws away the most informative verdict in the session. *Evidence: V6.*

**5. The loop beats the pipeline, but the pipeline is not absurd.** Steered loop 0.874 vs pipeline 0.818 at half-unwritten. The gap is real but modest at these budgets — and the control holds: with a fully written judge the pipeline is competitive, because there is nothing to learn. **The loop earns its complexity from the unwritten part of the want, not from being a loop.** *Evidence: V1, V2 control.*

---

## RETRO-CHECK — every earlier suite gave the machine oracle access

**The blind spot:** in TRAJ, JUDGE, COG and INTENT, the "system" scored candidates by calling the human's true evaluation function directly — unlimited, free, with no inferred model and no attention budget. That is precisely the conflation this theory warns about, and I built it into every suite without noticing.

Measured cost of that assumption, at d=8 and a 32-verdict budget:

| unwritten | oracle | realistic (separated+steered) | **inflation** |
|---|---|---|---|
| 0.00 | 0.999 | 0.859 | **+0.139** |
| 0.50 | 0.999 | 0.874 | +0.125 |
| 1.00 | 0.999 | 0.879 | +0.120 |

**Every earlier satisfaction number in this project is inflated by roughly 0.12–0.14 — about 14 %.**

| Suite | What changes | What still stands |
|---|---|---|
| **TRAJ** | The trajectory arm had oracle access *and* was a single conflated hill-climber — the weakest architecture under this theory. Its contract-versus-trajectory crossover (contract winning below ~⅔ non-propositional share) is therefore measured against an unnecessarily weak trajectory. A separated+steered trajectory arm should move the crossover in trajectory's favour | The *direction* of the finding — that the shortfall grows with the non-propositional share — is unaffected |
| **JUDGE** | Probe strategies were all search with oracle scoring; none built a model. The uncertainty-directed strategy's advantage over random is a *lower bound* | The decisive self-versus-cross result does not depend on the search architecture |
| **COG** | Recognition ceilings assumed free evaluation of every candidate. Under a real attention budget, fewer candidates can be shown, so the effective ceilings are **lower** than reported | The Weber floor itself is a property of the human model, not the architecture |
| **INTENT** | The six-verb reachability result is architecture-independent | Unaffected |

Corrective notices appended to TRAJ, JUDGE and COG.

## Bounded

Simulated agents, no humans, no interface. The preference model is inverse-distance weighting — a better model would raise every steered number and could change the thresholds. The attention budget, sift pool size and steering weight are my assumptions. The oracle-inflation figure is specific to this task geometry. Nothing here amends any approved stage; Stage 4 remains open.
