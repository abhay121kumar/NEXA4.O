# COG Suite — single-submission result

> **RETRO-CHECK NOTICE, 8 August 2026 — these numbers are a LOWER BOUND.** This suite
> modelled the human as choosing among presented candidates — selection-only agency, with
> no memory between sessions. The perceptual-learning suite
> ([PERCEPT-REPORT.md](PERCEPT-REPORT.md)) measured that an agent which *manipulates* and
> knows what it did outperforms a yoked-passive agent given **identical data**, and that the
> advantage **grows with exposure**: +0.053 at 40 interactions, **+0.144 at 640**.
>
> **So the recognition ceilings reported here (the ~2 % Weber floor, the ≤3-parameter
> envelope) apply to a first-session, selection-only user.** A user who manipulates the
> representation and practises should exceed them, and the margin widens with use — which
> this suite could not observe, being single-session by construction.
>
> **Why this was not visible here:** every suite before PERCEPT modelled a memoryless
> evaluator. Improvement over time had no representation in the model. See PERCEPT-REPORT
> §RETRO-CHECK.

> **SECOND RETRO-CHECK NOTICE, 8 August 2026 — the ceilings assumed free evaluation.** The
> loop suite ([LOOP-REPORT.md](LOOP-REPORT.md)) established that human attention is the
> binding resource: every candidate shown costs a verdict. This suite let the search score
> unlimited candidates for free, worth **+0.120 to +0.139** of satisfaction when measured.
> **Consequence: under a real attention budget fewer candidates can be shown, so the
> effective recognition ceilings are LOWER than reported here** — this notice pushes in the
> opposite direction to the PERCEPT notice above, and the two have not been measured
> jointly. **What still stands:** the ~2 % Weber floor itself, which is a property of the
> human model rather than of the architecture.

**Date:** 8 August 2026 · **Process:** suite defined first → implementation → **one submission** → this document written afterwards from the verdict table alone.
**Artifacts:** [`cog_suite.py`](../../../experiments/cog_suite.py) · [submission output](COG-SUITE-SUBMISSION.txt) · [`cog_diagnose.py`](../../../experiments/cog_diagnose.py) · [diagnostic output](COG-SUITE-DIAGNOSTIC.txt) · spec [COG-THEORY-SPEC.md](../COG-THEORY-SPEC.md)

**Supersedes** [COG-REPORT.md](COG-REPORT.md), which was produced by the interleaved process (code → doc → code → doc) and is retained only as history.

## Submission result

```
1,287 assertions defined before the implementation ran
measurements: 540 recognition cells + 216 specification cells, 12.5 s
TOTAL: 1,276 / 1,287 passed
SUBMISSION RESULT: REJECTED (11 failing)
```

| Group | Result |
|---|---|
| G1 recognition beats random | 535/540 ✗ |
| G2 jnd=0 converges | 14/18 ✗ |
| G3 error ≥ 0.3×jnd at max budget | 90/90 ✓ |
| G4 budget doubling gains <25% | 90/90 ✓ |
| G5 monotone in jnd | 90/90 ✓ |
| G6 monotone in dimensionality | 90/90 ✓ |
| G7 more candidates help | 180/180 ✓ |
| G8 spec error grows with d | 24/24 ✓ |
| G9 training reduces spec error | 72/72 ✓ |
| G10 known target → zero error | 6/6 ✓ |
| G11 recognition fails below JND | 8/9 ✗ |
| G12 purpose box helps at low budget | 14/15 ✗ |
| G13 seeding cannot break the floor | 15/15 ✓ |
| G14 biased proposer worse; budget doesn't rescue | 16/16 ✓ |
| G15 disagreement and stakeholder count worsen outcome | 15/15 ✓ |
| G16 tolerance classification | 8/8 ✓ |

No assertion was edited after the run. The failures were diagnosed, not deleted.

## The 11 failures

**G1 ×5 and G2 ×4 — pairwise comparison (k=2) is not merely slow, it stalls.** All nine failures are k=2. Diagnostic, with noise removed entirely (jnd = 0) and budget raised to 640:

| d | k=2 @160 | k=2 @640 | k=4 @160 | k=8 @160 |
|---|---|---|---|---|
| 1 | 0.00000 | 0.00000 | 0.00000 | 0.00000 |
| 2 | 0.00267 | 0.00189 | 0.00000 | 0.00000 |
| 3 | 0.03038 | **0.03683** | 0.00000 | 0.00000 |
| 8 | 0.14128 | 0.14018 | 0.02439 | 0.00010 |
| 12 | 0.21239 | 0.21723 | 0.07992 | 0.01032 |

Quadrupling the budget makes d=3 **worse** (0.0304 → 0.0368). My diagnostic first labelled this a "convergence rate" issue; **the data contradicts that label and I am correcting it here** — with zero noise and unlimited interactions, pairwise choice does not converge at d ≥ 3. A/B comparison is structurally inadequate above two dimensions, independent of any human limitation.

**G11 ×1 — the Weber floor is per-comparison, not an absolute wall.** At d=1 with tolerance 0.010 (half the JND) recognition still succeeded 61.7 % of the time; repeated comparisons average the noise down. It collapses with dimensionality:

| tolerance | d=1 | d=2 | d=3 | d=5 | d=8 |
|---|---|---|---|---|---|
| 0.005 | 0.427 | 0.173 | 0.060 | 0.000 | 0.000 |
| 0.010 | **0.617** | 0.407 | 0.243 | 0.030 | 0.000 |
| 0.020 (= JND) | 0.880 | 0.750 | 0.640 | 0.193 | **0.013** |

**At d=8, even at tolerance exactly equal to the JND, recognition succeeds 1.3 % of the time.** The binding constraint is dimensionality, not precision alone.

**G12 ×1 — my false assumption.** I asserted every purpose box helps, including width 1.0 — which spans the entire range and constrains nothing (0.0796 vs 0.0746 unseeded). Recorded as my error, not the theory's.

## Measurements

**Precision floor.** floor/JND at budget 160, d=3, k=4: 0.951, 0.989, 0.869, 0.991, 0.952 across five JND values — tightly clustered just below 1.0. Budget saturates at 40 interactions: b=40 → 0.0175, b=80 → 0.0174, b=160 → 0.0174.

**Candidate count.** d=3, jnd=0.02, budget 40: k=2 → 0.0719, k=4 → 0.0175, k=8 → 0.0117. Pairwise is **6× worse** than showing four.

**Biased proposer.** bias 0.005 → 0.0452 at budget 40 but **0.3703 at budget 160**. More interaction with a biased generator is 8× more harmful, not less.

**Purpose constraints.** At budget 10: unseeded 0.0733, tightest box 0.0156 — **4.7× better**. At budget 40: unseeded 0.0198, tightest box 0.0139 — only 1.4× better. Purpose accelerates the early search; it cannot break the floor (G13, 15/15).

**Stakeholders.** 5 people: 0.0120 at zero disagreement → 0.1596 at 0.20 — **13× worse**.

**Channels at d=8.** specification 0.2284 vs recognition 0.0686.

## What holds, and under what constraint

Recognition-driven interfaces are viable when **all** of these hold: relative tolerance above ~2 % (G16: five of eight real engineering tolerances fail this), dimensionality roughly ≤3 simultaneously varying parameters (at d=8 success is 1.3 % even at the JND), at least 4 candidates shown per round, an unbiased proposer, and either one stakeholder or explicit conflict handling.

Outside that envelope the structure fails — and two of the failure modes are silent: a biased proposer *degrades with use*, and majority voting across stakeholders hides disagreement rather than surfacing it.

## For the project

1. **Two-stage interface with a declared handoff at the precision floor** — recognition to the neighbourhood, formal specification below ~2 %.
2. **A recognition reaction must be typed `preference` or `proposal`, never `requirement`** — it carries ~2 % precision at best, and only in low dimensions.
3. **Never present pairs.** Four or more candidates per round; A/B is 6× worse and provably stalls above d=2.
4. **Proposal provenance is safety-relevant** — bias compounds with interaction.
5. **Multi-party recognition needs the discrepancy machinery, not a vote.**
6. **Constrain the simultaneous parameter count**, not just tolerance — dimensionality binds harder than precision.

## Untested

Everything about actual humans: no subjects, no interface, no usability. The specification-error model is mine and its sensitivity sweep flipped the specification-versus-recognition ranking inside a plausible range. Nothing here amends any approved stage; Stage 4 remains open.
