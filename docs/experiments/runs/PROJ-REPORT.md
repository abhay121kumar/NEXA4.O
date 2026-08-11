# PROJ — Intention-Indexed Projection: problem, solution, submission, learning

**Date:** 8 August 2026 · **Process:** problem + 3,192 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`proj_suite.py`](../../../experiments/proj_suite.py) · [submission](PROJ-SUBMISSION.txt) · [`proj_diagnose.py`](../../../experiments/proj_diagnose.py) · [diagnostic](PROJ-DIAGNOSTIC.txt)

> Note on pre-registration: the problem statement and required properties (a)–(e) are the docstring at the top of `proj_suite.py`, written before the implementation and assertions below it. No separate spec file was created beforehand; that is the honest sequence.

---

## 1. Problem statement

Given a complete internal model **M** (facts produced by decisions), the human's **standing goals G**, and a **current intention I**, emit a projection **P ⊆ M** such that:

- **(a)** P answers I
- **(b)** P omits everything that cannot change the human's next decision
- **(c)** P is **never silent** about a fact crossing a standing goal — even when that fact is irrelevant to I
- **(d)** every element of P decomposes on demand into the decisions that produced it, in intent vocabulary
- **(e)** |P| stays bounded as |M| grows

Failure mode under test is not a wrong answer. It is **correct silence** about the thing that mattered.

## 2. Assumptions and solving logic

**The key move — make "relevance" computable instead of fuzzy.** The theory defines relevance as *"knowing it could change the human's next decision."* That is a counterfactual, so it is directly computable:

```
relevant(f) ⟺ decide(P ∪ {f}) ≠ decide(P \ {f})
```

with `decide()` a fixed rule: if any shown fact exposes a violated goal → *revise*; else if the intention's topic is present → *accept*; else → *ask_more*.

**Four strategies compared,** so the suite can discriminate rather than confirm:

| | Strategy |
|---|---|
| S0 | show everything (the CAD-viewport baseline: no intent model) |
| S1 | intent-only — answer the question asked |
| S2 | intent + standing-goal crossings (the theory's proposal) |
| S3 | counterfactual oracle |

## 3. Code

[`experiments/proj_suite.py`](../../../experiments/proj_suite.py) — model, decision rule, four strategies, 3,192 assertions.
[`experiments/proj_diagnose.py`](../../../experiments/proj_diagnose.py) — self-contained failure diagnosis.

## 4. Test cases, and why each exists

| Group | n | Tests which property, and why |
|---|---|---|
| A1 | 720 | (a) every strategy actually answers the intention |
| A2 | 3 | (c) the theory's central claim: intent-only **must** fail silently somewhere; intent+goals must never |
| A2b | 240 | (c) per-case, no silent failure for S2 |
| A3 | 480 | decision reached matches full information — the projection must not mislead |
| A4 | 240 | (b) noise suppression: projection smaller than the model |
| A5 | 360 | intent-indexing: **different intention ⇒ different projection** |
| A5b | 360 | control: show-all is *invariant* to intention (the CAD failure) — if this failed, the harness couldn't tell the strategies apart |
| A6 | 8 | (e) scale behaviour |
| A7 | 600 | attention budget: does truncation reintroduce silent failure? |
| A7b | 1 | control: topic-first truncation **must** break — proves the ordering variable is load-bearing |
| A8 | 180 | (d) drill-down decomposes in intent vocabulary |

## 5. Result

```
TOTAL: 3,028 / 3,192 passed
SUBMISSION RESULT: REJECTED (164 failing)
```

Every failure was in **A7 — attention budget**. All other groups passed.

| Measurement | Value |
|---|---|
| **Silent failures, intent-only (S1)** | **213 / 240 = 88.75 %** |
| Silent failures, intent + goals (S2) | **0 / 240** |
| Silent failures, show-all (S0) | 0 / 240 |
| **Decision agreement with full information** | **S1 = 0.196**, S2 = 1.000 |
| Mean projection size | S0 73.4 · S1 9.2 · S2 24.5 · S3 1.8 |
| Drill-down depth | mean 1.36, max 4 |

**A7 diagnosis — minimum safe budget:**

| Violated goals | goals-first ordering | round-robin (one slot per goal) |
|---|---|---|
| 1 | 1 | 1 |
| 2 | 5 | 2 |
| 3 | 15 | 3 |
| 4 | 20 | 4 |
| 6 | 29 | 6 |

Goals-first spends the budget on many facts of the *first* violated goal. Round-robin needs exactly **one slot per violated goal**.

**Self-audit of a PASSING assertion.** A6b passed, but it only demanded projection < 0.6 × model — too weak to test the theory's actual claim of a *bounded* projection:

| n_decisions | model facts | unbudgeted S2 | ratio | budgeted round-robin |
|---|---|---|---|---|
| 10 | 25 | 14 | 0.560 | 14 |
| 1,000 | 1,986 | 920 | 0.463 | 16 |
| 20,000 | 39,942 | **18,456** | 0.462 | **16** |

Model grew 1,598× and the unbudgeted projection grew 1,318× — **linear, not bounded.** The chip/Maps property is *not* delivered by "show every goal crossing"; it requires an explicit budget.

## 6. Learning for the project, with evidence

1. **The failure mode is real and it is the dominant case, not an edge case.** Answering only what was asked produced correct-but-silent output in **213 of 240 cases (88.75 %)**, and led to the *wrong next decision* **80.4 %** of the time (agreement 0.196). Adding standing-goal crossings fixed both completely (0 silent, agreement 1.000). Evidence: A2, A3.

2. **Intent must index the output, not just the input.** Different intentions produced different projections in **360/360** cases, while show-all was invariant in **360/360** — a viewport with no intent model literally cannot vary. This is the unification the theory claims, and it is confirmed mechanically.

3. **The attention budget is the real research problem — confirmed by the only failing group.** All 164 failures were budget truncation. The fix is specific and cheap: **allocate one slot per violated standing goal (round-robin), then fill with topic facts.** That reduces the minimum safe budget from 20 to 4 for four violated goals. Evidence: A7, D1, D2.

4. **Bounded projection requires an explicit budget — the goal-crossing rule alone scales linearly.** 46 % of the model at every size, 18,456 items at 20,000 decisions. With a budget it holds at 16 items from 25 facts to 39,942. Evidence: D3.

5. **Methodological: a passing assertion can still fail to test the claim.** A6b passed while the property it was meant to check was false. Passing is not the same as verified; assertion strength must be audited too.

## Bounded

Synthetic models, one decision rule, one goal type (scalar threshold), no humans, no interface. "Relevance" is exactly the counterfactual under the stated `decide()` rule — a different rule could change which facts count. Nothing here amends any approved stage; Stage 4 remains open.
