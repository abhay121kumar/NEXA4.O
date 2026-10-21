# Record: the learning checkpoint before N11 (L1) — built 2026-10-19, for the owner's ruling

Plan and frozen task contract: `docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md`.

**Verdict, in the contract's words: mechanism implemented; independent learning evidence pending.** The repository and
this machine hold no independent example (no layout reviewed by a person, no measured plan entered), so no claim is
made that NEXA has learned a useful relationship. What is claimed is that the mechanism to learn one, to test it
honestly, and to keep it from doing harm is built and proven on the product path.

## 1. What was wrong (the owner's review of 2026-10-19), and what changed

| the review said | now |
|---|---|
| the record called the asking work "BUILT OUT" as if NEXA learned relationships | corrected in the asking record, its plan, `ROADMAP-SIMPLE.md`: the ask-or-act decider is a narrow prototype trained mostly on its own rule's answers |
| N11 should not be silently redefined | the prerequisite is recorded beside N11 in `NEXA-PROGRAMME-PLAN-2026-09-29.md`, `OWNER-CHECKPOINT-PROGRAMME-2026-09-13.md` and `ROADMAP-SIMPLE.md`; what N11 is did not change |
| the core truncated a short input and read past a short target | every input, target, weight and parameter file is checked; refused, with the reason, never silent |
| "100 % held out" on rows of one generated table | splits by group (a scenario, a home, a source), fixed before training; the report says plainly when nothing is held out |
| 11 hand-built flags, no measurements | the layout task takes typed measurements (m, m²) and outputs widths in metres |
| synthetic labels presented as learning | every example carries its provenance; the planner's own answers are `solver_synthetic`, trained on only when asked, scored apart, never evidence |
| no proof on the product path | the CLI and the Studio run the proposer on a home it never saw, log what it received, proposed and how sure it was, let the hard checks decide, and give the same result after save and reload |

## 2. How it is built (one rule each; nothing names a kind of room)

- **The core** (`backend/libs/learning`): width and finite-value checks (`checkInput`, `checkTarget`), a validated parameter
  reader (`Network::parse`: format, sizes, layer shapes, scaling, finite numbers), back propagation as its own function
  (`gradients`) used by `learn`, per-output weights, an identity hash, a small ensemble (mean and spread), examples with
  group and provenance, `checkExamples`, splits by group (`splitOfGroup`), scaling fitted on the training part only.
- **One rule for the layout** (`planning/band_layout.hpp`): the level frame and the split of spaces between bands
  (`levelBands`), the planner's slice (`sliceProportionally`), the regions built from cuts (`buildBand`) and the hard
  checks (`validateBandWidths`: one finite positive width per space filling the band, the minimum side, then
  `checkLayout`). The planner (`creation/space_layout.hpp`) now calls these; its output is unchanged (its suites pass).
- **The seam** (`planning/layout_proposer.hpp`): a proposer may offer widths for a band; `proposeBand` validates them and
  records the outcome; shadow records only, use builds an accepted proposal, a refused one is never adjusted.
- **The task adapter** (`application/layout_learning.hpp`): `layout.band-shares/v1` exactly as frozen (21 inputs, 6
  log-share outputs, softmax over the present slots times the run), the example record (`nexa.layout.example/v1`) with
  provenance and group, the synthetic generator, scoring against the planner, `trainLayout` (an ensemble of five,
  splits by group, manifest with every example's id, case id, group, provenance and split), the proposer, and the
  run's proposer from `NEXA_LAYOUT_MODEL` (off | shadow | use; shadow when a model file exists) and the model file.
- **The roots**: the CLI and the Studio compositions hand the same run proposer to the planner and log which model and
  mode; the CLI gains `nexa layout synth | capture | example | predict` and `nexa learn layout`.

## 3. Evidence

| what | where | result |
|---|---|---|
| the core: refused widths and non-finite numbers, gradient against central finite differences (values, classes, weighted; double precision), same seed same parameters, save and load identical, seven kinds of malformed file refused, a bad example refuses training, group splits disjoint and fixed, no invented held-out score, a zero-weighted output not learned, the ensemble | `qa/tests/unit/learning_tests.cpp` L7-L16 | 32 of 32 |
| the adapter: the contract's inputs, label and proposal round trip, the hard checks refuse four kinds of bad share, the record (and a byte-order mark), synthetic examples labelled, valid and reproducible, the planner has zero error on its own answers, training refused with nothing independent, synthetic training gives "evidence pending", save and load, a model of another task refused, **the verdict goes both ways** on independent fixtures (useful when the data holds a pattern the planner lacks; not when the data is the planner's), the proposer inside the real planner in shadow, use, refused and observed, the run proposer off, absent, refused or loaded | `qa/tests/unit/layout_learning_tests.cpp` T1-T10 | 22 of 22 |
| the planner after the refactor | unit_space_layout, unit_creation, unit_construction, unit_planning | passed |
| the CLI path | `qa/tools/learning-l1-evidence.ps1` -> `docs/results/learning/l1-20261019-230733` | all checks pass (below) |
| the Studio path | `NexaExperienceTests.cpp` P10_27 | passed (section 4) |

The CLI evidence, in short:

- 891 synthetic bands from 600 scenarios; training on them refused unless asked for; asked for: an ensemble of five
  trained on 584 bands of the training groups; **on the held-out synthetic groups the model's widths are 0.037 m from
  the planner's, and 27 of its 180 proposals (15 %) are refused by the hard checks** - exactly what imitating the
  planner can give, and the reason the hard checks decide; the planner's own error on its own answers is 0, so these
  data can never show usefulness. Independent test examples: 0. Verdict: "mechanism implemented; independent learning
  evidence pending". Model `60b49332312ac4c3`, data `746c5899ce23d0a6`.
- A fresh home (a frozen answer with a kitchen of 4 m by 3 m, a living room, a bathroom, three bedrooms and a bathroom
  added by talking): 4 of 4 bands are cases the model never saw; each logged with its 21 inputs, its widths and their
  spread; every proposal passes every hard check; in use they are built; saved and read back, the same plan and the
  same proposals; the home is admitted.
- Capture writes one line per band in the record's format; exercised on a scratch file and deleted, so no example
  claiming a person's review was written by the agent.

## 4. The full chain and the Studio

`logs/build/friday-chain-20261019-232746.md`: **PASSED** - native 59 of 59 suites, dependency contract 160 files and 0
violations, Studio build exit 0 and automation 40 of 40, P10_27 among them. It ran with the synthetic-trained model
installed on this machine (`builds/learning/layout-model.json`, model `60b49332312ac4c3`, shadow), so it also shows that
a model in shadow changes no other test: P10_25, P10_26 and every older test pass; the frozen asking script gives 72 of
72 and the owner-run script 126 of 126 with the model present (`docs/results/asking/cli-asking-20261019-233024`,
`docs/results/asking/cli-owner-run-1851-20261019-233029`).

P10_27 in the Studio: a model trained in the test from the planner's own answers; a frozen home, a kitchen and two
bedrooms added by talking; in shadow every band has a proposal with its 21 inputs, widths, spread and model identity
and none is built; in use every valid proposal is built and every refused one is not; saved and read back, the same
proposals; with no model nothing is proposed, and the world built in shadow is exactly the world the planner builds
alone (the same content hash from a fresh world).

The first chain of this checkpoint (`friday-chain-20261019-230801`) failed that last comparison: the two worlds were
built in one subsystem, whose build revision kept counting, and each piece records the revision that built it. The
comparison was unfair, not the layout; each case now runs in a fresh world.

The Studio's own log, from the chain: `Layout model : layout model 60b49332312ac4c3 (data 746c5899ce23d0a6, mechanism
implemented; independent learning evidence pending) in shadow mode`, and per band `Layout proposal : level L band B
[shadow] model ... inputs [...]; widths [...] m, spread [...] m, planner [...] m; passes every hard check; not built`
(kept in `docs/results/learning/l1-20261019-230733/studio-log-lines.txt`).

## 5. What is not done, and how the evidence can come

- **Independent examples do not exist yet.** Two ways are ready: `nexa layout capture <saved home> accept|reject|correct`
  (the person reviews a layout NEXA built; the Studio saves the home to `Saved/understandings/last.json`), and
  `nexa layout example --run --depth --areas --widths --source` (a measured layout from a real plan). Then
  `nexa learn layout` trains on them, holds whole homes and sources out, and gives the verdict by the frozen rule.
- The model stays in shadow until the owner switches it (`NEXA_LAYOUT_MODEL=use`); nothing retrains by itself. The
  model on this machine was trained only on the planner's own answers; `NEXA_LAYOUT_MODEL=off`, or deleting
  `builds/learning/layout-model.json`, turns it off.
- The task is one band's widths; which room goes in which band, and room shapes other than slices, stay the planner's.
- Seen on the way, not changed (outside this checkpoint): the change words call three bedrooms "the bedrooms 1", and a
  second bathroom on a floor "the bathroom on the First Floor on the First Floor".
