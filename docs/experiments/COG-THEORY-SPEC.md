# COG — Recognition/Specification asymmetry: frozen spec and pre-registered predictions

**Status:** FROZEN before any code was written · 8 August 2026 · declared probe, not a Stage 4 experiment.

## What CANNOT be tested here — stated first, on purpose

I have **no human subjects**. Therefore this experiment **cannot** establish:

- that humans really are better recognizers than specifiers,
- that formal geometry is or is not cognitively native,
- anything about usability, learnability, or preference.

Any claim of that kind from this run would be **fabricated**. What follows tests something narrower and genuinely decidable: **given human performance parameters taken from published psychophysics, what follows structurally for an interface built on recognition versus specification, and where does that structure break?** The human model is an *assumption under test*, and its sensitivity is measured.

## Literature-grounded parameters (real sources, accessed 8 Aug 2026)

| Parameter | Value | Source |
|---|---|---|
| Picture recognition after 10,000 single 5 s exposures | **83 % correct** | Standing, *Learning 10,000 pictures*, QJEP 25(2), 1973 — [tandfonline](https://www.tandfonline.com/doi/abs/10.1080/14640747308400340) · [PDF](https://gwern.net/doc/psychology/spaced-repetition/1973-standing.pdf) |
| Mental rotation cost | **linear in angle, ≈60°/s** — serial and effortful | Shepard & Metzler, *Science* 171, 1971 — [PDF](https://facultypsy.hope.edu/psychlabs/exp/rotate/readings/ShepardMetzler_1971.pdf) |
| Weber fraction, visual length discrimination | **≈0.02–0.029 (2–2.9 %)** | Weber-fraction literature — [PubMed 10665024](https://pubmed.ncbi.nlm.nih.gov/10665024/) |
| Spatial-skill trainability | **Hedges's g = 0.47** (0.61 under age 13) over 217 studies | Uttal et al., *Psych. Bulletin* 139(2), 2013 — [PDF](https://groups.psych.northwestern.edu/uttal/vittae/documents/ContentServer.pdf) |

**Reading of these for the theory:** recognition is cheap and high-capacity (83 % over 10,000 items); imagination/rotation is *serial and costly* (60°/s), supporting "expensive in the authoring direction"; spatial skill is trainable but only moderately (g≈0.47), consistent with "trained, not native". The Weber fraction is the decisive number: **recognition has a resolution floor of about 2 %.**

## Human model (assumption, varied in sweeps)

- **Recognition channel.** 2-alternative choice with a logistic psychometric function scaled so a utility difference equal to the JND yields 75 % correct (`s = JND/ln 3`). Below the JND, choice degrades toward chance. For k>2, noisy-argmax with the same noise scale.
- **Specification channel.** Per-parameter error `sigma = base * (1 + load*(d-1)) / training` — translating intent into numbers gets harder with more parameters, easier with training.
- **`target_known`.** If the numeric target is already known (a drawing exists), specification error collapses to ~0. The honest boundary case where formal specification trivially wins.

## Pre-registered predictions

| # | Prediction |
|---|---|
| **P1** | Recognition beats specification when dimensionality is high and training is low |
| **P2** | Specification beats recognition when required tolerance is tighter than the JND |
| **P3** | **Recognition error floors at ≈JND regardless of interaction budget** |
| **P4** | Hybrid (recognition to the neighbourhood, then numeric refinement) dominates both |
| **P5** | Multi-stakeholder recognition degrades as disagreement rises |
| **P6** | Recognition interaction count grows with dimensionality |
| **P7** | When `target_known` is true, specification wins outright |

## Mandatory controls (anti-cheating)

1. **Negative control — random search** must perform *worse* than recognition. If it matches, the recognition model does nothing and the run is void.
2. **Sanity control — JND to 0 with a large budget** must converge to ~0 error. Otherwise the search is broken, not the theory.
3. **Discriminator.** Conclusions must change across the sweep; a verdict identical in every cell means the harness cannot discriminate.
4. **Sensitivity analysis.** The specification-error model is mine, not literature. Sweep `base` and `load`; report where each conclusion holds and where it flips.
5. **No literal determines any reported outcome.** Every number comes from simulation over many trials with reported spread.
