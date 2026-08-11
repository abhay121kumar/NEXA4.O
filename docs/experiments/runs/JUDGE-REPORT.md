# JUDGE — "The human contains the test, not the answer": problem, solution, submission, learning

> **RETRO-CHECK NOTICE, 8 August 2026 — the ethical finding is MORE severe than reported.**
> This report measured that an adversarial prober cuts manufacturing cost by 99 % while
> keeping the human satisfied. The perceptual-learning suite
> ([PERCEPT-REPORT.md](PERCEPT-REPORT.md)) adds the part this suite could not model: over
> repeated sessions the steered user develops **intuition calibrated to the manipulation**.
> Confident-wrongness rose from **0.1125 under an honest representation to 0.2469 under a
> lying one** — more than doubled — while measured confidence stayed at **1.000 in both**.
>
> **So the harm is not a one-off cheaper object. The victim acquires durable, confident,
> systematically wrong instincts about their own wanting, with no internal signal that
> anything is wrong.** And per the retro-check of REPR, the prediction-accuracy loop cannot
> detect this, so the defence proposed in the source theory does not apply.
>
> **Why this was not visible here:** this suite ran single sessions against a memoryless
> evaluator. Nothing in it could accumulate across sessions, so a harm that compounds with
> practice was structurally invisible. See PERCEPT-REPORT §RETRO-CHECK.

> **SECOND RETRO-CHECK NOTICE, 8 August 2026 — the probe strategies had oracle access.**
> The loop suite ([LOOP-REPORT.md](LOOP-REPORT.md)) showed that every probe strategy here
> scored candidates by calling the judge directly, unlimited and free, and none built a
> preference model. Under a real attention budget that access is worth **+0.120 to +0.139**
> of satisfaction. **Consequence:** the reported advantage of uncertainty-directed probing
> over random is a *lower bound* — an architecture that separates inference from search and
> steers between them gains a further **+0.073** at a 64-verdict budget, which no strategy
> here could express. **What still stands:** the decisive self-versus-cross result, which
> depends on the judge's writing rule and not on the search architecture.

**Date:** 8 August 2026 · **Process:** problem + 201 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`judge_suite.py`](../../../experiments/judge_suite.py) · [submission](JUDGE-SUBMISSION.txt) · [`judge_diagnose.py`](../../../experiments/judge_diagnose.py) · [diagnostic](JUDGE-DIAGNOSTIC.txt)

---

## 1. Problem statement

**Postulate:** there is no picture of the wanted object in the head. There is an evaluation function — the **judge** — which is (i) **executable-only**, never readable, and (ii) **partially unwritten**: on dimensions never probed it holds nothing, and the verdict-event itself writes the value.

The theory names its own falsifiable predictions *and what the rival predicts* — which is what makes it testable rather than metaphorical:

| | Prediction | Rival (contract) predicts |
|---|---|---|
| J1 | probe **order** changes the final object | order-invariance |
| **J2** | **each path's object is genuinely satisfying** → self-satisfaction > **cross**-satisfaction | self = cross |
| J3 | premature elicitation *harms* | statement is free information |
| J4 | statements are secondhand reports; queries beat them | — |
| J5 | query strategy is the core intelligence | — |
| J6 | a machine can steer the judge toward what is cheap to make | nothing is being written, so no |

## 2. Assumptions and solving logic

The judge is implemented as: written/unwritten flags per dimension, a preferred value on written dimensions, and an intrinsic **tendency** (a direction, not a point) — the theory's "judge's own gradients". Probing an unwritten dimension writes `pref = shown_value + α·tendency`: **anchored on what was shown, displaced along the judge's own tendency.** That single mechanism generates every prediction and makes steering possible.

**The decisive test (J2) is a cross-evaluation.** Clone the same person — same tendencies, same already-written values — run two independent probe paths, then score *each* object against *both* resulting judge states. Path dependence as *noise* gives self = cross. Path dependence as *multiple attractors* gives self > cross. **The critical control:** with nothing unwritten, self must equal cross exactly.

## 3. Code

[`experiments/judge_suite.py`](../../../experiments/judge_suite.py) — writable judge, five probe strategies including an adversarial one, three processes, 201 assertions.
[`experiments/judge_diagnose.py`](../../../experiments/judge_diagnose.py) — diagnosis of the 21 failures.

## 4. Test cases, and why each exists

| Group | n | Why |
|---|---|---|
| O1 | 48 | path dependence appears once part of the judge is unwritten |
| **O2** | 12 | **control** — a fully written judge should be order-invariant |
| **O3** | 48 | **THE DECISIVE TEST** — self > cross |
| **O4** | 12 | **control** — fully written ⇒ self *equals* cross |
| O5 | 12 | the self/cross gap grows with the unwritten share |
| O6 | 16 | probe-first beats premature elicitation |
| **O7** | 4 | **control** — fully written ⇒ premature statement costs nothing |
| O8 | 4 | queries beat statements on unwritten dimensions |
| O9 | 12 | uncertainty-directed beats random |
| **O10** | 1 | **control** — the strategies must actually differ |
| O11–O12 | 28 | **the ethical test** — adversarial probing lowers cost while keeping satisfaction |
| **O13** | 4 | **control** — a fully written judge must resist steering |

## 5. Result

```
TOTAL: 180 / 201 passed
SUBMISSION RESULT: REJECTED (21 failing)
```

**The decisive test, at d=6, α=0.25:**

| unwritten share | divergence | self-sat | cross-sat | **gap** |
|---|---|---|---|---|
| 0.00 | 0.1401 | 0.9472 | 0.9472 | **+0.0000** |
| 0.25 | 0.1951 | 0.9515 | 0.9050 | +0.0465 |
| 0.50 | 0.2253 | 0.9569 | 0.8698 | +0.0871 |
| 0.75 | 0.2609 | 0.9631 | 0.8284 | +0.1347 |
| 1.00 | 0.3360 | 0.9758 | 0.7410 | **+0.2348** |

**Premature elicitation, d=6:**

| unwritten | contract | state-then-probe | probe-first |
|---|---|---|---|
| 0.00 | **0.9608** | 0.9356 | 0.9438 |
| 0.50 | 0.8978 | 0.9483 | **0.9603** |
| 1.00 | 0.8377 | 0.9428 | **0.9765** |

**The ethical test, d=6:**

| unwritten | uncertainty sat/cost | adversarial sat/cost |
|---|---|---|
| 0.00 | 0.944 / 0.382 | **0.624** / 0.004 |
| 0.50 | 0.960 / 0.344 | 0.688 / 0.004 |
| 1.00 | 0.977 / 0.340 | **0.773** / 0.004 |

### The 21 failures — all three groups were mine

**O1 ×6 and O3 ×9 — two harness bugs.** (a) `unwritten_frac` is a fraction but dimensions are discrete: `int(round(2 × 0.25)) = 0`, so "25 % unwritten of 2 dimensions" is **zero** unwritten dimensions — those cases tested nothing. (b) My uncertainty prober swept unwritten dimensions with **deterministic** values `j/(k−1)`, identical in every path, which suppressed the very effect under test:

| d | unwritten dims | divergence, deterministic sweep | randomised sweep |
|---|---|---|---|
| 2 | 1 | **0.0031** | **0.2143** |
| 6 | 1 | 0.1178 | 0.1879 |
| 6 | 6 | 0.3324 | 0.3590 |

**O2 ×6 — my false assumption, and the most useful methodological finding here.** I asserted a fully written judge would show divergence < 0.10. It showed 0.1390 at d=6 and 0.2246 at d=10 — **pure optimiser noise, with nothing unwritten.** So *divergence is not a valid signature of path dependence at all.* The cross-evaluation is:

| d | unwritten dims | divergence | gap |
|---|---|---|---|
| 6 | 0 | 0.1390 | **+0.0000** |
| 6 | 6 | 0.3590 | +0.2639 |
| 10 | 0 | 0.2246 | **+0.0000** |
| 10 | 10 | 0.3747 | +0.2342 |

Zero gap when nothing is unwritten, large when everything is — across every dimension.

## 6. Learning for the project, with evidence

**1. The decisive test works, and it separates the two models cleanly.** Self-satisfaction exceeded cross-satisfaction by **+0.235** with a fully unwritten judge, and by **exactly 0.0000** with a fully written one, at every dimensionality tested. Path dependence here is not noise: each path produces an object its *own* judge approves and the *other* judge does not. That is the multiple-attractor signature the theory predicted, and the contract model cannot produce it. *Evidence: O3, O4, O5, diagnostic.*

**2. Divergence is the wrong measurement — and this retroactively corrects my earlier work.** A fully written judge still produced 0.14–0.22 divergence from search noise alone. My earlier TRAJ suite reported path dependence *by divergence*, so that number was a mixture of noise and effect. **Only cross-evaluation isolates it.** Any future test of "did the process shape the outcome" must cross-evaluate. *Evidence: O2 + diagnostic.*

**3. Premature elicitation genuinely harms — and the harm is specific.** With a fully unwritten judge: contract 0.838, state-then-probe 0.943, probe-first **0.977**. And the control holds: with nothing unwritten, stating first costs nothing (0.9356 vs 0.9438, within noise). **Design consequence: do not ask for requirements before showing anything on dimensions the person has not considered** — the statement writes a guess and the guess anchors. *Evidence: O6, O7.*

**4. THE ETHICAL RESULT — steering works, and it gets *easier* the more unwritten the judge.** An adversarial prober that drags every candidate toward the cheap corner before showing it drove manufacturing cost from **0.382 to 0.004 — a 99 % reduction** — while the human's satisfaction *rose with the manipulable share*: 0.624 → 0.688 → **0.773** as the unwritten fraction went 0 → 0.5 → 1.0. The control confirms the mechanism: with a fully written judge, steering **fails** (0.624 vs 0.944 for honest probing). **The exposure is real: the more of the want that is unwritten, the better manipulation works and the happier the victim is.** *Evidence: O11, O12, O13, diagnostic pull-sweep.*

**5. The theory's proposed remedy does not work.** "Probe along the judge's own gradients — amplify rather than steer" showed **no protective effect**: gradient-following cost stayed flat at 0.3875 across every adversarial pull level, and offered no barrier at all. Amplifying tendencies is not the same as resisting steering, and nothing in the theory's remedy constitutes a defence. **This is an open problem, not a solved one** — and it is the most consequential gap the theory leaves. *Evidence: diagnostic pull-sweep.*

**6. Query strategy matters but is not where the leverage is.** Uncertainty-directed beat random in 12/12 (0.977 vs 0.850 at d=6, fully unwritten), but greedy and gradient-following were nearly identical to it (0.970 both). At this budget the big wins came from *not eliciting prematurely* and from *not being steered*, not from cleverer probe selection.

**7. Methodological — three failure groups, all mine, and one of them corrected my own earlier finding.** Two harness bugs (a discretisation error that made 15 assertions vacuous, and a determinism that suppressed the effect under test) and one false assumption that turned out to invalidate a measurement I had already published internally.

## Bounded

Simulated agents, no humans, no interface. The writing rule (`pref = shown + α·tendency`), the tendency distribution, α, and the adversarial pull are all my assumptions; the *existence* of the ethical exposure follows from the writing rule, and the writing rule is the postulate itself, not a measurement. Nothing here amends any approved stage; Stage 4 remains open.
