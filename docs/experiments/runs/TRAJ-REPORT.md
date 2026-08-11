# TRAJ — Intent as Trajectory, not Contract: problem, solution, submission, learning

> **RETRO-CHECK NOTICE, 8 August 2026 — the crossover is measured against an unnecessarily
> weak trajectory arm.** The loop suite ([LOOP-REPORT.md](LOOP-REPORT.md)) established that
> preference inference and constrained search are separate machines and that the steering
> between them is worth up to **+0.073** at a 64-verdict budget. This suite's `trajectory`
> process was a **single conflated hill-climber with oracle access** — it scored candidates
> by calling the true latent utility directly, unlimited and free, and never built a model.
> Measured, oracle access inflates satisfaction by **+0.120 to +0.139**, and the conflated
> architecture is the weakest of the four tested.
>
> **Consequence:** the headline crossover — contract winning wherever the statable share
> exceeds roughly two thirds — was computed with the trajectory arm handicapped in
> architecture and flattered in evaluation access. A separated-and-steered trajectory arm
> should move that crossover in trajectory's favour; by how much is untested.
> **What still stands:** the *direction* of the finding, that the contract shortfall grows
> with the non-propositional share, does not depend on the search architecture.
>
> **Why this was not visible here:** every suite in this project gave the machine free
> oracle evaluation. With no attention budget and no inferred model, the distinction between
> "searching" and "learning what to search for" could not appear. See LOOP-REPORT
> §RETRO-CHECK.

**Date:** 8 August 2026 · **Process:** problem + 92 assertions written before the implementation ran → one submission → this document written afterwards from the verdict alone.
**Artifacts:** [`traj_suite.py`](../../../experiments/traj_suite.py) · [submission](TRAJ-SUBMISSION.txt) · [`traj_diagnose.py`](../../../experiments/traj_diagnose.py) · [diagnostic](TRAJ-DIAGNOSTIC.txt)

---

## 1. Problem statement

The propositional ("contract") model assumes intent is a list of stateable clauses existing in the head, waiting to be extracted. Four structures deny it — exemplar space, scenario, selection-without-representation, formation-not-transmission — and the theory supplies its own **decisive test**:

> Contract model: a person who states requirements **perfectly on day one** should get a perfect object.
> Trajectory model: the stated-requirements object is **always wrong** in ways the person could not foresee.

Claims tested: **M1** the decisive test; **M2** exemplars vs propositions (Rosch); **M3** scenarios generate requirements late; **M4** selection's three self-predicted costs; **M5** the synthesis beats any single structure; **M6** path dependence (my addition, not claimed by the theory).

Grounding: Slovic, *The Construction of Preference*, American Psychologist 50, 364–371 (1995) — people build preferences on the spot rather than revealing a stored ordering.

## 2. Assumptions and solving logic

The latent human's satisfaction has three components: a **propositional** part (statable day one), a **reference-dependent** part (undefined until alternatives are seen), and a **scenario-activated** part (contributes nothing until the situation is played). The contract model is given **perfect** propositional information — no recall loss, no statement error — and satisfies it **exactly**. Then everything is judged by the *full* want. If the contract model still falls short, the theory is right; and the shortfall must scale with the non-propositional share.

**The critical control (N2):** when the want is *purely* propositional, the contract model must not be beaten. If it lost even there, my harness would be rigged against it.

## 3. Code

[`experiments/traj_suite.py`](../../../experiments/traj_suite.py) — latent human, five processes, region representations, selection costs, path dependence, 92 assertions.
[`experiments/traj_diagnose.py`](../../../experiments/traj_diagnose.py) — diagnosis of the 28 failures.

## 4. Test cases, and why each exists

| Group | n | Why |
|---|---|---|
| N1 | 16 | **the decisive test** — perfect day-one contract vs trajectory |
| **N2** | 4 | **control** — purely propositional want: contract must not lose |
| N3 | 4 | the shortfall must grow with the non-propositional share |
| N4 | 8 | exemplars must beat clauses off-axis |
| **N5** | 4 | **control** — clauses must stay competitive on an axis-aligned region |
| N6 | 4 | scenario requirements surface only when played; nothing before |
| N7 | 4 | selection converges worse as dimensionality rises |
| N8 | 8 | selection cannot hold a non-negotiable constraint; representing it must fix that |
| N9 | 16 | the synthesis must beat every single structure |
| N10 | 24 | path dependence exists and grows with the non-propositional share |

## 5. Result

```
TOTAL: 64 / 92 passed
SUBMISSION RESULT: REJECTED (28 failing)
```

**Final satisfaction at d=5, by want-mix (w_prop, w_ref, w_scen):**

| mix | contract | trajectory | selection | exemplar | synthesis |
|---|---|---|---|---|---|
| (1.00, 0, 0) | **1.000** | 0.916 | 0.916 | 0.964 | 0.961 |
| (0.70, 0.20, 0.10) | **0.847** | 0.753 | 0.759 | 0.803 | 0.804 |
| (0.50, 0.30, 0.20) | **0.752** | 0.656 | 0.595 | 0.643 | 0.695 |
| (0.34, 0.33, 0.33) | **0.678** | 0.636 | 0.535 | 0.565 | 0.657 |
| (0.20, 0.40, 0.40) | 0.597 | 0.619 | 0.512 | 0.536 | **0.632** |

**N1 — THE DECISIVE TEST FAILED (12 of 16 cases).** The perfect day-one contract *won* at most want-mixes.

**Diagnostic — was it my weak optimiser?** No. Trajectory's propositional score plateaued at **0.690** and did not improve from a 12×4 budget to a **400×64** budget (0.686 → 0.689), while contract holds 1.000 by construction. Raising optimisation power changed nothing. The crossover is real:

| w_prop | trajectory FULL | contract FULL | trajectory wins? |
|---|---|---|---|
| 1.00 | 1.000 | 1.000 | no |
| 0.80 | 0.902 | 0.899 | **yes** |
| 0.60 | 0.799 | 0.790 | **yes** |
| 0.50 | 0.705 | 0.741 | no |
| 0.30 | 0.657 | 0.660 | no |
| 0.20 | 0.643 | 0.601 | **yes** |
| 0.10 | 0.649 | 0.565 | **yes** |

Non-monotonic, and the contract model wins across a broad middle band.

**N4 — exemplars lost off-axis (6 of 8). My harness was unfair:** I implemented propositions as *multiple slabs per axis*, far stronger than the clause list the theory describes. Against an honest four-clause box:

| region | clause list | exemplars needed to beat it |
|---|---|---|
| axis box | 0.999 | **>128** |
| rotated box | 0.883 | **32** |
| annulus | 0.677 | **8** |

**N9 — synthesis lost to contract (10 of 16)**, same root cause as N1; it did beat every *other* structure.

**What passed:** N2 control (contract unbeaten on purely propositional wants, 4/4). N3 (shortfall grows with non-propositional share; gap +0.007 at d=2 → **+0.039** at d=8). N5 control (clauses ≥0.99 on axis-aligned, 4/4). N6 (scenario satisfaction **0.000 → 0.495** on first play). N7 (selection 0.999 at d=2 vs **0.906** at d=8). **N8 — pure selection held the non-negotiable constraint in 0 of 150 runs at every dimensionality (hold rate 0.00); representing it gave 0.66–0.70.** N10 — path dependence non-zero everywhere and rising: **0.0146** (d=2, purely propositional) to **0.2299** (d=8, mostly non-propositional), a 16× range.

## 6. Learning for the project, with evidence

**1. The theory's decisive test is not decisive — and this is the most important result.** Given perfect day-one requirements, the contract model **won** wherever the statable share exceeded roughly two thirds, and the diagnostic proved it was not my optimiser (400×64 budget changed trajectory's propositional score by 0.003). The claim "the stated-requirements object is *always* wrong" is too strong. What survives is conditional: **the contract model fails when, and only when, a large share of the want is non-propositional — and nobody has measured that share.** That quantity is now the pivotal empirical question for this project, and no simulation can answer it. *Evidence: N1, N3, diagnostic crossover table.*

**2. Pure selection cannot hold a non-negotiable constraint — absolutely, not marginally.** 0 of 150 runs at every dimensionality, because selection only ever sees overall preference and trades the constraint away. Representing it recovered 0.66–0.70. The theory predicted this cost; it is confirmed at the strongest possible strength. **Design consequence: any selection-driven loop must carry hard constraints as represented objects, outside the preference channel.** *Evidence: N8.*

**3. Scenarios really do generate requirements late.** Satisfaction from scenario-derived requirements was **exactly 0.000** before any situation was played and 0.495 after the first. The requirements did not exist to be listed. *Evidence: N6.*

**4. Exemplars are not free — they need volume, and the crossover depends on region shape.** Against an honest clause list: 8 exemplars beat clauses on an annulus, 32 on a rotated box, and **more than 128** on an axis-aligned box. **Design consequence: "point at examples" is the right channel for irregular wants and the wrong one for box-shaped wants** — the reverse of what a uniform commitment to exemplars would assume. *Evidence: N4 + diagnostic.*

**5. Path dependence is real, large, and nobody claimed it.** The same latent person down six different proposal sequences ended up **0.23 apart** (d=8, mostly non-propositional) — 16× the purely propositional case. If wanting forms through the process, **the machine's proposal sequence partly determines what the human ends up wanting.** That is simultaneously the strongest evidence for "formation, not transmission" and a serious warning: the system is not a neutral participant, and two users with identical latent preferences will be steered to different objects. This needs recording and disclosure, not just acceptance. *Evidence: N10.*

**6. Methodological — two of my three failure groups were my own unfairness, in opposite directions.** N4 failed because I made propositions *too strong*; N1/N9 failed because I assumed contract would be *too weak*. Fairness to the model you are trying to refute is a testable property of a harness, and mine failed it twice.

## Bounded

Simulated agents, no humans, no interface. The three-component decomposition of wanting, the weights, the reference-dependence geometry and the scenario mechanism are all my assumptions — and finding 1 shows the conclusion hinges on exactly the weight nobody has measured. Nothing here amends any approved stage; Stage 4 remains open.
