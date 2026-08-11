# REPR — An invented representation of the judge: problem, solution, submission, learning

> **RETRO-CHECK NOTICE, 8 August 2026 — finding 2 extended, and a safety claim withdrawn.**
> This report concluded that the prediction-validity test "works but validates something
> narrower than it appears." Measured again under the perceptual-learning suite
> ([PERCEPT-REPORT.md](PERCEPT-REPORT.md)), it is narrower still: a representation that
> **lies about structure** while leaving preferences untouched keeps verdict-prediction
> error at **exactly 0.0451** — identical to an honest representation to four decimals —
> while structural accuracy degrades from 0.865 to 0.727.
>
> **Therefore: verdict prediction polices the PREFERENCE channel only. Structural
> faithfulness is unpoliced and requires its own separate check.** Any inherited claim that
> "a representation which keeps predicting your verdicts correctly is one your intuition can
> safely grow around" is **withdrawn** — it is false as stated.
>
> **Why this was not visible here:** this suite measured a representation's *accuracy*, not
> what a *user learns from it over time*. With no learner in the model, a lie that is
> invisible to verdict prediction but corrupting to intuition had no way to show up. See
> PERCEPT-REPORT §RETRO-CHECK.

**Date:** 8 August 2026 · **Process:** problem + 292 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`repr_suite.py`](../../../experiments/repr_suite.py) · [submission](REPR-SUBMISSION.txt) · [`repr_diagnose.py`](../../../experiments/repr_diagnose.py) · [diagnostic](REPR-DIAGNOSTIC.txt)

---

## 1. Problem statement

The judge is unobservable but not unknowable. Physics never inspected an electron; it built **instruments** that force the unobservable to leave marks, plus **invented representations** that organise those marks into a predictive model. Judge = the entity; probes = scattering experiments; verdicts = detector clicks; the missing fourth element = **a representation of the wanting**.

| | Lesson, made testable |
|---|---|
| R1 | representations don't resemble their objects — they are chosen for the **operations they make cheap**: (1) detect conflict, (2) compare priorities, (3) predict an unprobed verdict, (4) spot where the judge is unwritten, (5) point at the same feature |
| R2 | the validity test is **prediction, never resemblance** |
| R3 | **multiple true representations coexist** — no canonical picture |

## 2. Assumptions and solving logic

Five representations are built from the same verdict log: the **raw log** (no representation), a **linear surrogate**, an **attractor landscape**, a **tension graph** (conflict-oriented), an **exemplar constellation**. Each answers all five operations, and each answer is scored for **accuracy** and charged a **cost** in steps. R3 is then decidable: does any single representation win all five?

**For R2 I split the measurement in a way the theory does not**, because it collides with the previous postulate: if the judge is *partially unwritten*, there may be nothing there to predict. So: **verdict prediction** (what will the person say?) measured separately from **preference recovery** (what do they want?), on dimensions never probed. The control that makes it decisive: more probing must not help recover a value that does not yet exist.

## 3. Code

[`experiments/repr_suite.py`](../../../experiments/repr_suite.py) — judge with couplings and weights, five representations, five operations with accuracy and cost, prediction-validity split, 292 assertions.
[`experiments/repr_diagnose.py`](../../../experiments/repr_diagnose.py) — diagnosis of the 18 failures.

## 4. Test cases, and why each exists

| Group | n | Why |
|---|---|---|
| Q1 | 225 | every representation must answer every operation |
| **Q2** | 9 | **R3** — no single representation may win all five |
| Q3 | 9 | the purpose-built representation should win its own operation |
| Q4 | 27 | the most *faithful* representation (raw log) must not be the cheapest |
| Q5 | 8 | **R2** — verdict prediction must improve with probes |
| **Q6** | 5 | **the interaction** — a preference that does not exist cannot be recovered |
| **Q7** | 4 | **control** — more probing must *not* help on never-probed dimensions |
| **Q8** | 5 | **control** — a fully written judge must be easier to predict |

## 5. Result

```
TOTAL: 274 / 292 passed
SUBMISSION RESULT: REJECTED (18 failing)
```

**R3 — winner per operation (d=6, 2 dimensions unwritten):**

| operation | winner | value |
|---|---|---|
| conflict | linear_surrogate | 0.686 |
| priority | raw_log | 0.694 |
| prediction error | linear_surrogate | 0.049 |
| unexplored | tension_graph | 0.342 |
| feature stability | tension_graph | 1.000 |

**Three different winners across five operations — Q2 passed 9/9.**

**R2 — the split that matters:**

| probes | verdict-prediction error | preference-recovery error (never-probed dims) |
|---|---|---|
| 10 | 0.0656 | 0.2667 |
| 50 | 0.0507 | 0.2542 |
| 200 | **0.0418** | **0.2524** |

Verdict prediction improved **36 %** as probes went 10 → 200. Preference recovery improved **5 %** across the same twenty-fold increase in data — i.e. not at all.

### The 18 failures — both groups were defects in *my measurement*

**Q3 ×9 — metric flaw.** The tension graph lost conflict detection to the linear surrogate, whose `conflict()` returns `False` **unconditionally**. The generator produces conflicts in **34.8 %** of dimension pairs, so a constant "no conflict" answer scores **0.651** by doing nothing — and the linear surrogate scored 0.686. Re-scored with a metric a constant cannot game:

| representation | accuracy | balanced acc | **recall (conflict)** | precision |
|---|---|---|---|---|
| linear_surrogate | 0.655 | 0.500 | **0.000** | 0.000 |
| tension_graph | 0.459 | 0.493 | **0.603** | 0.340 |
| raw_log | 0.533 | 0.485 | 0.331 | 0.327 |

The purpose-built representation is the **only one that detects conflicts at all**; plain accuracy had hidden that completely.

**Q4 ×9 — cost-model bug.** I charged the raw log's nearest-neighbour lookup **1 step** instead of O(n). Corrected, the raw log is the *most* expensive predictor at every log size above 6 — the entire useful range.

## 6. Learning for the project, with evidence

**1. Multiple representations genuinely coexist — no canonical picture of wanting.** Five operations produced **three different winners**, in 9/9 configurations. Conflict and prediction went to the surrogate, priority to the raw log, unexplored-region detection and stable naming to the tension graph. **Design consequence: the machine should hold one inferred judge-model and project the representation suited to the current question** — exactly the projection function from earlier, now with measured justification rather than analogy. *Evidence: Q2, winner table.*

**2. THE KEY RESULT — the validity test works, but it validates something narrower than it appears.** Verdict prediction converged (0.0656 → 0.0418, a 36 % improvement) while preference recovery on never-probed dimensions **did not move at all** (0.2667 → 0.2524 across a 20× increase in data), and the control confirms it: more probing does not help. **So a representation of the judge can predict what a person will say, and cannot recover what they want on dimensions they have never been shown — because there is nothing there to recover.** The two theories are compatible, but only under this split. The internal accuracy score the theory proposes is real and usable; it must not be read as "the model knows your preferences." *Evidence: Q5, Q6, Q7, Q8.*

**3. Faithfulness and usefulness are genuinely different axes — but I only proved it after fixing my own cost model.** With the correct O(n) charge, the raw log — the most faithful record, the marks themselves — is the most expensive representation for prediction at every realistic size, and it lost 4 of 5 operations. The representation that helps is not the one that resembles. *Evidence: Q4 + diagnostic.*

**4. Purpose-built representations work, and a naïve metric will hide that.** Under plain accuracy the tension graph looked *worst* at conflict detection (0.431). Under recall it is the only representation that finds conflicts at all (**0.603 vs 0.000**). A do-nothing representation beat a working one by exploiting a 1:2 class imbalance. **Design consequence: any internal score for a judge-representation must be imbalance-proof**, or the system will select representations that say nothing and score well. *Evidence: Q3 + diagnostic.*

**5. Methodological — both failure groups were mine, and both were *measurement* defects rather than logic errors.** A metric that a constant could game, and a cost model that charged O(n) as O(1). Neither would have been visible from the 94 % pass rate; both inverted a headline conclusion once fixed.

## Bounded

Simulated agents, no humans, no interface. The five representations are my constructions and are deliberately simple; a better surrogate could change every ranking. The conflict base rate, coupling distribution and cost accounting are my assumptions. What is *not* an assumption is finding 2: the preference-recovery ceiling follows from the writing rule itself. Nothing here amends any approved stage; Stage 4 remains open.
