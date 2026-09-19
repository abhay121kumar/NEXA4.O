# NEXA Vision Contract v1

Checkpoint N0, written 2026-09-13. Documentation only: no source file changed while this was written.
Source of the sentence: the owner's roadmap of 2026-09-06 (`docs/roadmap/OWNER-ROADMAP-2026-09-06.md`) and the
owner's checkpoint programme of 2026-09-13 (N0 to N13), reproduced in `docs/roadmap/` by the owner's words only.

## 1. The sentence

> NEXA is a generic real-time 4D creation system where an ordinary person describes any physical thing, sees it
> created immediately, explores every part, changes it conversationally, and observes its behaviour and state
> through time.

Not a CAD application, not a 3D generator, not a governance product.

## 2. Required truths (binding on every later checkpoint)

| # | Truth | What it forbids |
|---|---|---|
| T1 | NEXA creates persistent, editable physical worlds, not pictures. | A frame, a screenshot or a render that cannot be saved, reloaded, selected and changed is not a result. |
| T2 | "Generic" means common orchestration and representation, not one universal geometry algorithm. | Claiming one construction routine serves every category. Claiming a category switch in the core is "generic". |
| T3 | Providers may contain domain expertise. | Calling a building provider "hard-coding" merely because it knows what a storey is. What is forbidden is a category switch or an object template inside `NexaApplication`. |
| T4 | Model output is an untrusted proposal. | Treating any model-authored value (part, relation, size, capability) as a fact before validation; letting the model author implementation decisions. |
| T5 | Evaluator answers never enter runtime prompts. | Reading `tests/prompts/*` or any frozen expectation from product code; copying expected answers into a runtime knowledge pack. See `EVALUATION-SEPARATION-RULE-v1.md`. |
| T6 | `CONCEPT_ONLY` can never be shown as "built". | The current Studio text "Done - your home is built" (`apps/studio/Source/NexaStudio/NexaStudioPanel.cpp:1163`) and the acknowledgement "Your home is built" (`adapters/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp:920`) while `assessment.generation_status = CONCEPT_ONLY`. |
| T7 | Static semantic geometry is not sufficient evidence of 4D. | Passing a 4D gate with zero behaviours and a one-second timeline holding one "as understood" event, which is the state of every saved home world today. |

## 3. Definitions used by every checkpoint document

- **Understanding**: the validated `PhysicalGraph` (subject, parts with roles, relations, behaviours, sizes) plus its
  assessment and provenance, as saved by `NexaApplication::save`.
- **Concept**: an understanding with `generation_status = CONCEPT_ONLY`, whether or not a coarse world was raised from it.
- **Built**: a world raised by a construction capability whose construction gate passed for the frozen scope. Nothing
  is "built" today under this definition.
- **Assumption**: a value or element a provider added because the understanding did not say it (today: the
  8 m by 6 m footprint, 2.7 m storeys, 0.25 m walls and slabs, the assumed door, windows and roof).
- **Generated piece**: a world entity created by a provider to realise a semantic part (a wall segment, a slab, a
  roof slope). It is never itself an understood part.
- **4D**: state that changes with time through behaviours, states or construction stages, scrubbable and
  deterministic. Motion alone is not required; a changing state is.
- **Frozen**: written and hashed before the run it judges; changed only by writing a new version and keeping the old.

## 4. What the vision does not require now

- Photoreal rendering, lighting, shadows.
- Engineering certification of any structure.
- Cloud or paid model services (the shippable path is a local runtime).
- Any category beyond the home until N11 passes, and the engine until N12.

## 5. Where the vision is measured

- Outcome (what the model said): `tools/validation/evaluate-outcome.py` against `tests/prompts/CATEGORY-LADDER-FROZEN-v2.json`.
- World (what NEXA raised): `tools/validation/evaluate-world.py`.
- Product (what the person sees): a run of `run-nexa.cmd` with the engine's own screenshots, judged by a person after N11.
