# COG — Recognition vs specification: what the experiment can and cannot support

> **SUPERSEDED — retained as history of a flawed process.** This report was produced by
> interleaving code and documentation (run → write → run → write), so its narrative was
> shaped by partial results and later tests were contaminated by earlier ones. The
> authoritative result is [`COG-SUITE-REPORT.md`](COG-SUITE-REPORT.md): 1,287 assertions
> defined before implementation, one submission, **REJECTED at 1,276/1,287**. That run
> found things this one missed — most importantly that pairwise comparison *stalls* above
> two dimensions even with zero noise and unlimited budget, and that dimensionality binds
> harder than precision (at d=8, success is 1.3 % even at tolerance equal to the JND).

**Date:** 8 August 2026 · **Runs:** [COG-RUN-1](COG-RUN-1-output.txt) · [COG-RUN-2](COG-RUN-2-output.txt) · **Spec (frozen first, with predictions):** [COG-THEORY-SPEC.md](../COG-THEORY-SPEC.md) · **Code:** [`exp_cognitive_asymmetry.py`](../../../experiments/exp_cognitive_asymmetry.py) · [`exp_cognitive_boundaries.py`](../../../experiments/exp_cognitive_boundaries.py)

**Classification:** declared probe. Not a Stage 4 experiment, not an amendment to any approved stage.

## The honesty boundary, stated before any result

There were **no human subjects**. Nothing here shows that people are better recognizers than specifiers, that formal geometry is non-native, or anything about usability. Those are the theory's *empirical* claims and they remain **untested here**. What was tested: given human performance numbers taken from published psychophysics, what follows structurally for an interface, and where does that structure break.

Controls passed: recognition beat random search (0.0172 vs 0.3891); with JND→0 and budget 200 error converged to 0.00000; more than one channel won somewhere; the sensitivity sweep flipped conclusions.

## Tautology audit — run 1 supported all seven predictions, which is a warning sign

I audited each one by perturbing the model in the direction that should break it.

| Prediction | Status |
|---|---|
| **P7** target_known → specification wins | **TAUTOLOGICAL.** I set specification error to zero in that branch. It records my modelling decision, not a finding. |
| **P3** error floors at the JND | **TAUTOLOGICAL IN KIND** — the floor exists because I injected JND-scaled noise. **The coefficient is not:** the floor measured **0.80–0.96 × JND** across four JND values, and quadrupling the budget from 50 to 200 changed error by factors of **0.99–1.01**. Budget-independence is a real, quantified result. |
| **P1, P4** recognition/hybrid beat specification | **MODEL-DEPENDENT.** The sensitivity sweep flipped the ranking within a plausible parameter range (spec-error base 0.02–0.20, load 0–0.5). Conditional, not established. |
| **P6** budget grows with dimensionality | **EMERGENT.** At equal budget, d=1 gives 0.0102 and d=12 gives 0.1154. Nothing in the model forces it. |
| **P5** multi-stakeholder degradation | **EMERGENT.** With one person, disagreement is irrelevant (0.0153 → 0.0183). With two or more it dominates: 5 people go 0.0125 → 0.1507 as disagreement rises. |
| Unpredicted | **Recognition alone won 0 of 36 cells.** Hybrid won 21, specification 15. This was not predicted and is not built in. |

## The falsification tests

### B1 — purpose seeding: my prediction FAILED as stated

Seeding the search inside a purpose-derived constraint box produced **no improvement in final error** (0.0184 vs 0.0186 unseeded; one cell was 7.8 % *worse*). The theory's central move fails on that metric.

**But the same pre-written table shows why:** interactions needed to reach err ≤ 0.05 fell from **15 to 5** as the box tightened. Both channels floor at the same Weber limit, so final precision is identical — **purpose constraints buy interaction count, not precision.** That is a refinement of the theory, not a confirmation: purpose narrows *where to look*, it does not sharpen *how finely you can see*.

### B2 — a biased proposer gets worse with more interaction (counterintuitive)

| proposer bias | err @ budget 60 | err @ budget 200 |
|---|---|---|
| 0.000 | 0.0161 | 0.0160 |
| 0.005 | 0.1019 | **0.4366** |
| 0.010 | 0.1666 | **0.5178** |
| 0.020 | 0.1811 | 0.5177 |

A systematically biased generator does not merely fail to converge — **it drifts away, and more user interaction amplifies the harm.** Error grew 4× when budget grew 3×. A recognition interface is only as good as its proposer, and a subtly biased proposer is *worse than none*.

### B3 — pairwise comparison is the worst possible presentation

k=2 → 0.0722 · k=3 → 0.0284 · k=4 → 0.0159 · k=8 → 0.0128 · k=16 → 0.0092. Classic A/B choice is **8× worse** than showing sixteen options.

### B4 — the decisive engineering boundary

Weber floor = 2 % of the dimension, against real tolerances:

| Case | Relative tolerance | Recognition sufficient? |
|---|---|---|
| Bearing seat, 50 mm ±0.012 | 0.00024 | **NO** |
| H7 bore, 10 mm +0.015/−0 | 0.00150 | **NO** |
| Cabinet panel, 600 mm ±2 | 0.00333 | **NO** |
| Sheet-metal bend, 100 mm ±0.5 | 0.00500 | **NO** |
| Room layout, 4000 mm ±50 | 0.01250 | **NO** |
| Site massing, 30 m ±1000 mm | 0.03333 | **YES** |

**Five of six real engineering tolerances sit below the recognition floor — by up to 80×.** The boundary falls squarely inside the working range, not outside it.

## Where the theory applies, and under what constraint

**Applies:** early/coarse work where relative tolerance exceeds ~2 % (massing, layout, arrangement, proportion, selection among alternatives); high-dimensional problems where stating all parameters is burdensome; any stage where the target is not yet a number.

**Does not apply:** anything requiring tolerance below the Weber limit — which is most manufacturing and much construction detailing; cases where the number is already known (a drawing exists — specification wins trivially); genuinely novel targets a biased proposer cannot reach.

**Required conditions when it does apply:** an unbiased proposer with demonstrated coverage (B2), many candidates per round rather than pairs (B3), and either a single stakeholder or explicit conflict handling (P5).

## What this changes for the project

1. **The interface must be explicitly two-stage with a declared handoff at the precision floor.** Recognition to the neighbourhood, formal specification for the last mile. This is not a preference — B4 shows five of six real tolerances demand it.
2. **A recognition reaction must not be typed as a `requirement`.** It carries roughly 2 % precision. Typing it as a hard requirement over-claims by up to 80×. The correct kinds are `preference` or `proposal`, with an evidence class recording that it came from visual judgment. The v0.4 design already has both kinds — this run gives the *rule* for choosing between them, which E6 lacked.
3. **Proposal provenance becomes safety-relevant.** B2 shows a biased generator degrades with use. The generator cannot be treated as neutral infrastructure; its bias and coverage need to be recorded and checkable, like any other capability.
4. **Multi-party recognition needs the discrepancy machinery, not a vote.** Disagreement dominates from two stakeholders upward; a majority pick silently buries it.
5. **Present many alternatives, never pairs.**

## What remains untested

Everything about actual humans. Whether real people show this asymmetry, whether they can react reliably to machine proposals, whether the interaction counts here bear any relation to real sessions, and whether the specification-error model resembles anything real — the sensitivity sweep showed the headline ranking flips inside a plausible parameter range, so that quantity matters and **this experiment cannot supply it.** It requires human subjects.
