---
name: cognitive-asymmetry-probe
description: Recognition-vs-specification probe 2026-08-08 — Weber 2% floor means 5 of 6 real engineering tolerances need formal spec; a biased proposer worsens with use; purpose buys interactions not precision; human claims untested
metadata:
  type: project
---

COG PROBE — 8 August 2026. Nandha supplied a cognitive-science theory (humans are
extraordinary shape *recognizers* and terrible shape *specifiers*; formal geometry is a
historical conscription; design the bridge to purpose-in / recognition-out) and asked for
a real experiment on where it applies and under what constraint.

**Declared probe.** Not a Stage 4 experiment, not an amendment to any approved stage.
Spec frozen with predictions BEFORE code: `docs/experiments/COG-THEORY-SPEC.md`.
Report: `docs/experiments/runs/COG-REPORT.md`.

**HONESTY BOUNDARY: no human subjects.** The theory's empirical claims about people
remain UNTESTED. What was tested is what follows structurally from published
psychophysics — Standing 1973 (83% recognition over 10,000 pictures), Shepard & Metzler
1971 (rotation linear, ~60 deg/s), Weber fraction ~2% for visual length, Uttal 2013
(spatial training g=0.47).

**Tautology audit (run 1 supported all 7 predictions — a warning sign):** P7 is entirely
tautological (I set spec error to zero); P3's floor is tautological in kind but its
COEFFICIENT is not (floor = 0.80-0.96 x JND; budget x4 changed error by 0.99-1.01);
P1/P4 are model-dependent and the sensitivity sweep FLIPPED them; P6 and P5 are emergent.
Unpredicted and not built in: **recognition alone won 0 of 36 cells** (hybrid 21, spec 15).

**Key findings:**
- **B4 decisive:** Weber floor = 2% of dimension. Of six real tolerances, FIVE need formal
  specification (bearing seat 0.024%, H7 bore 0.15%, panel 0.33%, bend 0.5%, room 1.25%);
  only site massing (3.3%) is coarse enough. The boundary sits INSIDE the engineering range.
- **B1 my prediction FAILED as stated:** purpose seeding gave no final-error improvement
  (both floor at the same limit) but cut interactions 15 -> 5. Purpose buys INTERACTION
  COUNT, not precision.
- **B2 counterintuitive:** a systematically biased proposer gets WORSE with more
  interaction (err 0.10 -> 0.44 as budget 60 -> 200). A biased generator is worse than none.
- **B3:** pairwise A/B is the worst presentation; k=16 is 8x better than k=2.
- **P5:** disagreement is irrelevant with one stakeholder, dominates from two upward.

**Design consequences (owner decision, not applied):** two-stage interface with a declared
handoff at the precision floor; a recognition reaction must be typed `preference` or
`proposal`, NEVER `requirement` (over-claims precision by up to 80x) — this supplies the
kind-selection rule E6 lacked; proposal provenance/bias becomes safety-relevant; multi-party
recognition needs the discrepancy machinery, not a majority vote; show many candidates.

**RE-RUN UNDER THE CORRECT PROCESS (same day).** Nandha corrected the *process*: define the
full suite first, implement, submit once, document afterwards — never interleave code and
.md. Redone as `experiments/cog_suite.py`: **1,287 assertions written before the
implementation ran; single submission; REJECTED at 1,276/1,287.** Authoritative report is
`docs/experiments/runs/COG-SUITE-REPORT.md`; the earlier COG-REPORT.md is marked superseded.

The clean run found what the interleaved one missed:
- **Pairwise (k=2) comparison STALLS above d=2** — with zero noise and budget 640, d=3 got
  *worse* (0.0304 -> 0.0368). A/B is structurally inadequate, not merely slow. All 9 of the
  G1/G2 failures were k=2.
- **Dimensionality binds harder than precision**: at d=8, success is **1.3%** even at
  tolerance exactly equal to the JND. Envelope is roughly <=3 simultaneous parameters.
- **The Weber floor is per-comparison, not absolute**: at d=1, tolerance 0.010 (half the
  JND) still succeeded 61.7% — repeated comparisons average noise down.
- Purpose constraints help 4.7x at budget 10 but only 1.4x at budget 40 — they accelerate
  the early search and cannot break the floor.
- One failure was MY false assumption: I asserted a purpose box of width 1.0 would help,
  but it constrains nothing.

Related: [[test-before-you-assert]] · [[experiment-process-order]] ·
[[intent-driven-operating-environment-stage-4-open]]
