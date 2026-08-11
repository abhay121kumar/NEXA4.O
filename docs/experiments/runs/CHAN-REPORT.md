# CHAN — Native Channels + Backward Translation: problem, solution, submission, learning

**Date:** 8 August 2026 · **Process:** problem + 1,039 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`chan_suite.py`](../../../experiments/chan_suite.py) · [submission](CHAN-SUBMISSION.txt) · [`chan_diagnose.py`](../../../experiments/chan_diagnose.py) · [diagnostic](CHAN-DIAGNOSTIC.txt)

---

## 1. Problem statement

"Intuitive" is not a property added to a display. It is what remains when translation effort reaches zero: assign each kind of information to a channel the human already runs natively. Six claims made testable:

| | Claim |
|---|---|
| C1 | **Backward translation** (load-bearing). Explanation re-expresses internal state in the human's stated purposes; the theory says this needs a causal chain built in during compilation and cannot be bolted on afterwards |
| C2 | **Channel fidelity.** Some properties (heft, balance, texture) have no faithful screen encoding |
| C3 | **Comparison beats absolute** under a discrimination limit |
| C4 | **Question vocabulary.** Model-vocabulary questions re-conscript the human; consequence-vocabulary questions are answerable by anyone who knows what they want |
| C5 | **Attention discipline.** Pre-poured detail spends the budget needed for what matters |
| C6 | **The compact test.** If the interface demands only purpose, reaction and preference, an observer cannot tell a trained user from an untrained one |

## 2. Assumptions and solving logic

**C1 is turned into a measurable contrast.** Compile a design where every decision *serves* a stated purpose but also has side effects. Then explain each decision two ways: (i) **with provenance** — read the recorded link; (ii) **post-hoc** — infer the purpose from the final state using best-match, which is exactly what "bolt explanation on later" means. Vary the number of purposes and the *overlap* (probability that a decision's largest effect lands on a param belonging to a different purpose — shared machinery). Measure how often the post-hoc story is **false**.

**C3 reuses the psychophysics from the earlier probe:** absolute judgment carries noise proportional to the whole range; delta judgment carries noise proportional to the gap to the anchor.

**C6 is turned into a classifier problem:** simulate trained and untrained users, take their interaction traces, and try to classify. Separability 0.5 = indistinguishable. Expertise is allowed to leak through *reaction consistency*, not vocabulary — so the test can genuinely fail.

## 3. Code

[`experiments/chan_suite.py`](../../../experiments/chan_suite.py) — compiler with/without provenance, channel-fidelity matrix, absolute vs delta judgment, question answerability, attention window, separability classifier, 1,039 assertions.
[`experiments/chan_diagnose.py`](../../../experiments/chan_diagnose.py) — diagnosis of the single failure.

## 4. Test cases, and why each exists

| Group | n | Why |
|---|---|---|
| B1 | 500 | built-in provenance must explain exactly, across every configuration |
| B2 | 240 | post-hoc must be **inexact** once purposes share machinery — the theory's claim |
| B3 | 100 | post-hoc accuracy must fall as purposes multiply |
| B4 | 80 | post-hoc accuracy must fall as shared machinery rises |
| **B5** | 40 | **control** — post-hoc must *work* with a single purpose; if it failed everywhere, the test wouldn't be measuring overlap |
| B6 | 10 | theory's channel assignment carries every property fully |
| B7 | 3 | screen-only assignment must lose haptic properties |
| B8 | 20 | delta beats absolute |
| B9 | 15 | the delta advantage grows as the anchor nears |
| B10 | 3 | question vocabulary: untrained can answer consequence questions, not model questions |
| B11 | 20 | pre-poured detail reduces the critical-item hit rate |
| **B12** | 5 | **control** — with zero pre-pour the critical item is always seen |
| B13 | 3 | the compact test: separable under specification, not under purpose/reaction |

## 5. Result

```
TOTAL: 1,038 / 1,039 passed
SUBMISSION RESULT: REJECTED (1 failing)
```

The single failure is **B13-0003 — the theory's own headline claim.**

**C1 — post-hoc explanation accuracy (fraction of causal stories that are TRUE):**

| purposes | overlap 0.00 | 0.10 | 0.25 | 0.50 | 0.75 |
|---|---|---|---|---|---|
| 1 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000 |
| 2 | 0.990 | 0.972 | 0.928 | 0.862 | 0.834 |
| 3 | 0.979 | 0.943 | 0.881 | 0.782 | 0.672 |
| 4 | 0.972 | 0.914 | 0.818 | 0.665 | 0.554 |
| **6** | 0.946 | 0.859 | 0.733 | 0.488 | **0.249** |

Built-in provenance: **1.000 in every one of the 500 configurations.**

**C2 — carried fraction.** Theory assignment: purpose 1.00, shape 1.00, heft 1.00, texture 1.00. Screen-only: purpose 1.00, shape 1.00, **heft 0.10, texture 0.10**.

**C3 — mean error, absolute vs delta:**

| range | gap 1 | gap 20 | gap 100 |
|---|---|---|---|
| 10 | 0.134 vs 0.014 (**9.3×**) | 1.9× | 1.9× |
| 100 | 1.494 vs 0.014 (**106.6×**) | 6.0× | 1.9× |
| 1000 | 14.756 vs 0.015 (**1005.3×**) | 49.4× | 11.0× |

**C4 — answerability:** model-vocabulary questions **0/4** answerable by an untrained respondent; consequence-vocabulary **4/4**.

**C5 — critical-item hit rate** (rows = attention budget, cols = pre-poured items 0/2/5/10/20):

```
budget= 1 : 1.00  0.00  0.00  0.00  0.00
budget= 4 : 1.00  1.00  0.00  0.00  0.00
budget=16 : 1.00  1.00  1.00  1.00  0.00
```

**C6 — separability:** specification interface **1.000**, purpose/reaction interface **0.652** (asserted ≤0.60 → FAIL).

**Diagnosis of the failure — separability vs how long the observer watches:**

| interactions | specification | purpose/reaction |
|---|---|---|
| 1 | 0.500 | 0.500 |
| 3 | **0.965** | 0.600 |
| 12 | 1.000 | 0.657 |
| 50 | 1.000 | 0.816 |
| 200 | 1.000 | **0.958** |

Separability also tracks the consistency gap directly: gap 0.10 → 0.657, gap 0.03 → 0.531, gap 0.00 → 0.525 (chance).

## 6. Learning for the project, with evidence

**1. The causal chain must be built in from the first line — quantified.** With six purposes and heavy shared machinery, post-hoc reconstruction produced a **true** explanation only **24.9 %** of the time: three of four explanations would be confident, fluent, and **false**. Recorded provenance was exact in 500/500. The theory's single load-bearing internal invention is confirmed, and the cost of skipping it is now a number, not an intuition. *Evidence: B1–B4, C1 table.*

**2. Post-hoc explanation is fine only in the trivial case — which is why the mistake is easy to make.** With one purpose it scores 1.000 (B5 control, 40/40). A prototype with a single goal will appear to explain itself perfectly and give no warning that the approach collapses at four purposes (0.554) and six (0.249). *Evidence: B5 vs B2.*

**3. Haptic properties are unrecoverable on screen.** Screen-only routing carries **10 %** of heft and texture versus 100 % through a physical draft. "Verifies beautifully, disappoints in the hand" is a channel-assignment error, not a rendering-quality problem. *Evidence: B6, B7.*

**4. Never present absolutes — the advantage is up to three orders of magnitude.** At range 1000 with a near anchor, delta judgment was **1005× more accurate**. The advantage shrinks as the anchor recedes (11× at gap 100), so anchor *choice* is part of the design, not decoration. *Evidence: B8, B9.*

**5. Question phrasing decides who can participate at all.** Model-vocabulary questions were answerable by **0 of 4** untrained respondents; consequence-vocabulary by **4 of 4**. A question in model vocabulary silently re-conscripts the human. *Evidence: B10.*

**6. Pre-poured detail is not merely noisy — it is catastrophic at small budgets.** Two unrequested items with a budget of two dropped the critical-item hit rate from **1.00 to 0.00**. Twenty pre-poured items defeated *every* budget tested up to 16. *Evidence: B11, B12.*

**7. The compact test is FALSIFIED as literally stated, and survives in weaker form.** "At no point could an observer tell whether the person is trained" is **not supported**: separability was 0.652, and rose to **0.958 after 200 interactions**. Expertise leaks through reaction *consistency*, not vocabulary — so removing formal vocabulary does not remove the signal. What *is* supported is the comparative claim: separability collapses from **1.000 to 0.652**, and the specification interface betrays training in **three interactions** (0.965) while the purpose interface needs ~40 to reach 0.81. **Corrected statement: purpose/reaction interfaces make training irrelevant to *participation*, not invisible to *observation*.**

## Bounded

Simulated agents, no humans, no interface. The channel-fidelity matrix and the consistency-gap magnitude are my assumptions; C1's overlap parameter is a model of shared machinery, not a measurement of real design practice. Nothing here amends any approved stage; Stage 4 remains open.
