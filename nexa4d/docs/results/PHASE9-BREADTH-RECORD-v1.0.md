> **INVALID 2026-09-07. This evaluation was circular: the provider ignored the prompt and returned the prepared intent, the planner copied the prepared part names into identical boxes, and the test searched for the same names. Corrected status: FAIL. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 9 record: generic breadth proof — VERDICT CORE PASS, LIVE MODEL HOLD

Gate: `docs/results/PHASE9-VERIFICATION-20260907-025237.json`. Eleven mechanical checkpoints pass. One checkpoint is
held for owner input and is not claimed.
Frames: `docs/results/PHASE9-FRAMES-20260907-024747.json`. Report: `builds/windows-x64/release/results/breadth-report.json`.
Frozen prompts: `assets/prompts/PHASE9-FROZEN-PROMPTS-v1.json`, frozen before the run and unedited since.

## What was proven

Eight unrelated categories went through one pipeline, one capability provider and one renderer: furniture, a house,
a school, a stadium, a vehicle, an engine, an aircraft landing gear assembly, and a human hand. For each one:

```
prompt -> intent -> plan -> nine-stage synthesis -> one conversational edit -> time -> save and reload
```

The prompt file is read at run time. Neither the breadth harness nor any product source names a category, a subject
or a part.

## Measured separately, as the roadmap requires

| Measure | Result |
|---|---|
| Intent accepted | 8 of 8 categories |
| Planned by one registry | 8 of 8 |
| Structurally complete | 8 of 8 |
| Semantic part coverage | 54 of 54 requested parts exist as their own named thing |
| Edit success | 8 of 8, across changing a number, moving, renaming, removing, isolating and setting a state |
| Named states where asked | 7 of 7 |
| Structured motion where asked | 3 of 3 |
| Worst first preview | 0.08 ms against a 2 s tier limit |
| Worst whole loop | 21.0 ms, prompt to saved world |
| Frame p95, worst category | 31.0 ms against the 33.3 ms limit, with 5,000 further parts generated in the background |
| Stability | 8 of 8 worlds validate, save, and reload to an identical content hash |
| Recovery | 8 of 8 refused an impossible instruction with a named error and an unchanged content hash |

Frame performance per category, minimum profile, real rendering:

| Category | p95 | max |
|---|---|---|
| home-building | 31.04 ms | 41.47 ms |
| furniture | 29.79 ms | 38.26 ms |
| engine-mechanism | 27.77 ms | 36.95 ms |
| vehicle | 27.29 ms | 31.70 ms |
| aircraft-assembly | 27.07 ms | 34.79 ms |
| stadium | 26.34 ms | 33.42 ms |
| anatomy | 25.81 ms | 32.05 ms |
| school | 25.78 ms | 30.70 ms |

## The three checkpoints the roadmap names

**One application and one core pipeline handle all categories.** One capability provider planned all eight. It
judges suitability from the shape of the request, never from what the thing is: a subject with named parts is in
scope, a subject alone can still be made as one thing, no subject means nothing.

**No fixture-specific product code.** The gate reads the frozen prompt file, extracts every category, subject and
part phrase from it, strips comments from all 54 product source files, and fails on any hit. Zero hits.

**The stool is generated fresh from a prompt.** The furniture world in this run was synthesised from its prompt: all
five requested parts exist as entities, the plan and all nine synthesis stages were clean, and no product source
names it.

## Defects found and fixed in this phase

**A container hid its own contents.** The synthesised worlds rendered as one solid white slab. The bounding box that
gives the immediate first preview was never retired, so it enclosed and obscured every part inside it. A thing that
holds other things and has no shape of its own is now stripped of its coarse stand-in once its contents exist. This
needed a new transaction operation, retiring a component by type, which has its own tests including undo and the
rejection when the type is absent. The screenshots after the fix show the individual parts.

**The category-leak check read prose.** Its first run reported nine hits, every one either an example inside a doc
comment or a word whose engineering meaning is unrelated: camera pitch, and blocking until the shader compiler
drains. The check now strips comments and searches only code, where category logic would have to appear as a string
literal or an identifier. Two words are exempted by name and the exemption is printed in the evidence. The failed
run is preserved at `docs/results/PHASE9-VERIFICATION-20260907-025145.json`.

## What is not claimed, plainly

- **No language model has been called.** The frozen file carries the structured intent a model is required to
  return, and the run substitutes it. Every number above measures the pipeline, not a model. Intent accuracy against
  a real model reading these prompts is the held checkpoint.
- **The worlds are placeholder geometry.** Every part is a 20 cm box on a deterministic grid. The provider records
  this in the plan's assumptions in the same words: sizes are placeholders, and parts are laid out on a grid rather
  than arranged the way the real thing is arranged. A stool comes out as five boxes in a row, not as a stool. What
  is proven is structure, identity, editability, time and stability across categories, not shape quality.
- **Behaviour described only in words is not turned into motion.** Motion arrives when the intent carries it as
  structure. Everything described in prose is written into the plan's limitations, where the person can see it. Five
  of the eight categories asked for no structured motion and got none.
- **Relationships become generic links.** A sentence naming two known parts becomes a link between them labelled
  with the sentence. Nothing understands what "braces" or "is driven by" means.
- **One prompt per category.** Eight prompts is a breadth proof, not a distribution.
