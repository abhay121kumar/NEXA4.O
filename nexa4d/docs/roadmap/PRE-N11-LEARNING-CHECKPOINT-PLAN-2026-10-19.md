# Plan: the learning checkpoint before N11 (L1) — a numerical layout proposal learned from reviewed examples

Started 2026-10-19 22:40. **Status 23:35: steps 1-7 built and closed with evidence (record
`docs/baseline/PRE-N11-LEARNING-CHECKPOINT-RECORD-2026-10-19.md`: chain PASSED 59 of 59 / 160 files / Studio 40 of 40;
learning 32 of 32, layout learning 22 of 22; CLI evidence all checks). Verdict: mechanism implemented; independent
learning evidence pending. The owner's run and ruling are open.**

Owner's instruction of 2026-10-19 (after reading the asking work and its record):

> Before N11, implement a bounded local supervised-learning checkpoint for numerical planning. [...] Preserve the
> current ACT/ASK model as a narrow prototype; do not present it as general physical learning. Use a numerical
> layout-planning task with typed measurement inputs and a numeric candidate-layout output. The model may propose; the
> existing solver must validate; invalid proposals must be refused. [...] Do not claim the learning milestone passes
> unless held-out independent examples show the model improves a predefined useful outcome over the baseline while
> every hard solver constraint remains satisfied. If independent examples are not yet available, finish the
> capture/training/evaluation mechanism, report "mechanism implemented; independent learning evidence pending".

## 0. Status, said correctly

- The generic training mechanism exists (`backend/libs/learning`): dense layers, tanh, softmax or values, back
  propagation, momentum, local save and load. It learned a line and exclusive-or in its tests.
- The ask-or-act decider is a **narrow prototype**: 11 hand-built numbers in, ACT or ASK out, for adding a window or
  a door. 800 of its 820 examples are the answers of the hand-written rule it sits beside, and its held-out score is
  measured on rows of that same generated table. It shows the training machinery works; it does not show that NEXA
  learned a relationship from independent data. It stays as it is.
- **Useful measurement-to-outcome learning is not yet demonstrated.** This plan builds the mechanism to demonstrate it
  and says plainly whether the evidence exists.
- **Dependency, recorded explicitly:** the owner made this checkpoint a prerequisite of N11 on 2026-10-19. N11's own
  content (the packaged home) is unchanged; N11 packaging is paused until this checkpoint is defined and proven.

## 1. What is on the machine to build on (mapped before any edit)

| piece | where | what it gives |
|---|---|---|
| the learning core | `backend/libs/learning/include/nexa/learning/{network,training}.hpp` | layers, training loop, save/load. Gaps: no check of input/target widths (it truncates or reads past the end), no finite-value checks, no check of a model file's shapes, a "held-out" score that silently becomes the training score when nothing is held out, rows split at random |
| the layout planner | `backend/libs/creation/include/nexa/creation/procedural/space_layout.hpp` | a level's interior, a circulation spine on the longer axis, two bands, spaces assigned largest-first to the emptier band, each band sliced in proportion to the requested areas (`sliceProportionally`), a partition and a door per space |
| the hard validator | `backend/libs/planning/include/nexa/planning/space_programme.hpp`, `checkLayout` | containment, non-overlap, exact quantities, requested areas, exactly one door per region — independent of how the regions were produced |
| who calls it | `storey_envelope.hpp` `build()`: a programme of spaces from the plan's Space parts, `layoutSpaces(...)`, refusal when incomplete | |
| the composition roots | Studio `NexaComposition.h`, CLI `nexa_cli.cpp` `Composition`, tests: `standardRegistry()` builds the providers | the only places a provider is constructed |
| dependency contract | `qa/tools/check-dependencies.ps1` | learning: foundation only; planning: no learning; creation: planning, never learning or application; application: planning and learning, never creation |
| identity | `foundation::fnv1a64` | a 64-bit content hash, already used for world and cache identity |
| local storage | `builds/` is git-ignored | a person's examples and a locally trained model stay on the machine |

The integration path that respects the contract: the layout geometry and the baseline rule move into the planning
layer as pure functions (one rule, used by the planner and by the evaluation); creation asks an optional
**proposer interface** declared in planning; the application layer implements it with the learning core; the
composition roots hand it to the provider. Creation never includes learning; learning never includes planning.

## 2. What practice says (read before designing)

- Check back propagation against finite differences in double precision with a relative error; tanh and softmax are
  smooth, so the error should be small (1e-6 or below) ([CSC 411, Toronto](https://www.cs.toronto.edu/~mren/teach/csc411_19s/lec/lec08.pdf);
  [checking derivatives](https://www.cs.purdue.edu/homes/dgleich/cs520-2026/claude-lectures/lecture-21/page1-finite-differences.html)).
- Split by group (scenario, project, source), never by random rows of one table; fit the scaling on the training part
  only ([grouped cross-validation](https://metricgate.com/docs/grouped-cv-prediction/);
  [grouped sampling](https://codemia.io/knowledge-hub/path/grouped_sampling_in_scikit-learn)).
- Uncertainty from a small ensemble of networks trained from different starts is simple and well calibrated
  ([Lakshminarayanan et al., NeurIPS 2017](https://proceedings.neurips.cc/paper/2017/hash/9ef2ed4b7fd2c810847ffa5fa85bce38-Abstract.html)).
- Record where data came from and what a model is for and was tested on: datasheets for datasets and model cards
  ([Model Cards, Mitchell et al.](https://arxiv.org/pdf/1810.03993)).
- Learned layout methods treat constraints as soft and violate them; a hard validator must decide
  ([FloorSet](https://arxiv.org/pdf/2405.05480); [neurosymbolic layout](https://arxiv.org/pdf/2304.10320)).

## 3. The task contract (frozen before training; `layout.band-shares/v1`)

**Unit.** One band of one level: the strip on one side of the circulation spine, in the planner's own frame. The
frame (interior, spine, bands, which space goes in which band, their order) stays the planner's rule; the model
proposes the one free numeric choice: **how the band's length is shared among its spaces.**

**Inputs** (21 numbers, in this order; K = 6 slots; a band with more than 6 spaces is out of scope and the model
declines):

| # | name | unit | from |
|---|---|---|---|
| 1 | run_m | m | the band's length along the spine (level footprint less exterior walls) |
| 2 | depth_m | m | the band's depth (half the interior less half the corridor) |
| 3 | count | spaces | how many spaces the band holds (1..6) |
| 4..9 | area_1..area_6 | m² | each slot's requested minimum area; 0 when nobody said one |
| 10..15 | said_1..said_6 | 0/1 | whether that area was said |
| 16..21 | present_1..present_6 | 0/1 | whether the slot holds a space |

**Output.** Six values z; the proposal is the share of each present slot, s_i = exp(z_i) / Σ exp(z_j) over present
slots, and its width w_i = s_i × run_m. **Uncertainty**: five networks trained from different seeds; the proposal is
their mean width, and the spread is their standard deviation per slot (m).

**Label.** The accepted widths of the band's spaces (m), stored as they were accepted; trained as centred log-shares
over the present slots (absent slots weigh nothing in the error).

**Hard constraints (authoritative, unchanged):** the regions built from the proposed widths with the planner's own
geometry must pass `checkLayout` and the planner's own side rules (each space at least 1.8 m along the run, a door
fits). A proposal that fails is **refused, never adjusted**, and is scored as the model's failure.

**Baseline:** the planner's own widths for the same inputs (`sliceProportionally`: in proportion to the requested
areas, raised to the minimum side).

**Metric:** mean absolute width error (m) against the label, over the present slots, per band, averaged; and the
share of the model's proposals that pass every hard constraint.

**A useful model (fixed now, before any training):** on the frozen **independent** test set, the model's error is at
most 90 % of the baseline's AND at least 0.10 m lower, every accepted proposal passes every hard constraint, and at
most 10 % of its proposals are refused. Anything less is a mechanism demonstration, and the model stays in shadow.

## 4. Data, and what counts as evidence

| provenance | what | counts as evidence of learning? |
|---|---|---|
| `owner_confirmed` | a layout the person explicitly accepted (or rejected) with `nexa layout capture` | yes (accepted ones are labels) |
| `reference_measured` | a measured layout from a real plan, entered with its source (`nexa layout example`) | yes |
| `solver_synthetic` | the planner's own answer over a seeded grid of scenarios | **no**: mechanism tests only, scored separately |
| `weak_feedback` | a change that was not taken back, and the like | **no**: recorded, never a label |

Splits are by group (the scenario, the home, the source): a group's hash decides test (1 in 5), validation (1 in 5)
or training, so the test membership is fixed before any training and written in the manifest. The scaling is fitted on
the training part only. Every run writes a **manifest** (each example's id, hash, group, provenance, split; the data
hash) and a **report** (configuration, model id, errors of model and baseline on each split, constraint results, the
verdict), beside the model file. Nothing retrains during normal use; training is the owner's command.

## 5. The product path

`typed measurements -> feature mapper -> the local ensemble proposes widths -> the planner's geometry builds the
candidate -> checkLayout and the side rules validate -> accepted or refused`

- **Mode** (`NEXA_LAYOUT_MODEL`): `off`; `shadow` (the default when a model file exists): propose, validate, log,
  compare - the planner's own layout is built; `use`: an accepted proposal becomes the layout, a refused one leaves
  the planner's layout in place and says so. `use` is the owner's switch after the evidence, never automatic.
- **Log, per band:** the task, the model id and its data hash, the inputs, the proposed widths and their spread, the
  baseline widths, the validation result with its reasons, and whether it was used.
- **The model never writes the world**, never overrides a hard constraint, never invents a measurement it was not
  given, and holds no home words: its inputs are numbers from typed measurements.

## 6. Steps and their tests

1. **Harden the core** (`learning_tests`): width and finite checks on every input, target and weight; a model file
   with wrong shapes, missing layers or non-finite numbers is refused with a reason; per-output weights; the gradient
   matches finite differences (relative error under 1e-6, double precision); the same seed trains the same
   parameters; save then load predicts the same and has the same identity; the report never calls training accuracy
   "held out"; group splits.
2. **One rule for the layout geometry** (`space_layout_tests` unchanged and green): the band frame, the proportional
   slice and the regions-from-cuts builder become planning functions the planner calls; same output for every test.
3. **The proposer seam**: an interface in planning; the planner asks it per band, validates, records; off by default.
4. **The task adapter** (application): features, labels, the ensemble, the proposer, the dataset with provenance and
   group splits, the manifest, the evaluation against the baseline (`layout_learning_tests`).
5. **The CLI**: `nexa layout synth`, `nexa layout capture`, `nexa layout example`, `nexa learn layout`,
   `nexa layout predict`.
6. **The Studio**: the proposer in the composition, the log lines, an automation test of the path (shadow and use,
   saved and reloaded).
7. **Evidence**: the chain; a fresh case never seen in training, through the CLI and the Studio, its raw inputs,
   prediction, validation and logs kept under `docs/results/learning/`; the verdict in words.

## 7. What may be claimed at the end

- If independent examples exist and the model meets section 3: "the layout model improves the predefined outcome on
  independent examples" - and nothing more general.
- If they do not (the expected case today - the repository holds none): **"mechanism implemented; independent
  learning evidence pending"**, with the way to obtain the examples (capture and reference entry) ready to use.
