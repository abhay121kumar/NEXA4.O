# Current Home Failure Baseline v1

Checkpoint N0, 2026-09-13. The frozen specimen every later home checkpoint is compared with. Nothing here was
re-run with a model today; the files below are the owner's own runs and the bench runs of 2026-09-12, hashed in
`N0-BASELINE-HASHES-2026-09-13.sha256`. The evaluators were run today on those files, unchanged.

## 1. Frozen input

- Prompt (frozen v2): `Create a small two-storey family home with a ground floor and a first floor.`
- Expectations: `tests/prompts/CATEGORY-LADDER-FROZEN-v2.json`, sha256 `117c5d68…b55b2c4`.
  v1 (`655d9f6c…baa4a5fa`) is kept unchanged as superseded history.
- Evaluators: `tools/validation/evaluate-outcome.py` (sha256 `cd319095…eacb19`), `tools/validation/evaluate-world.py` (sha256 `ff1a7c3e…838daa`). Full hashes in the manifest.

## 2. The specimen runs

| Run | Model | Where | Outline s | Total s | Frozen v2 | World evaluator |
|---|---|---|---|---|---|---|
| `owner-2257` (2026-09-12 22:57, Studio) | 7B | `builds/bench/home-runs/owner-2257/` | 93 | n/a | 8/14 | not scored (world saved before the envelope changes) |
| `owner-0810` (2026-09-13 08:10, Studio) **the current live house** | 7B | `builds/bench/home-runs/owner-0810/` | 84 | 621 | **8/14** | 3/3 applicable, 4 not applicable |
| `live-0914` (2026-09-13 09:14, Studio, `-NexaSay`) | 3B | `builds/bench/home-runs/live-0914/` | 42 | n/a | 8/14 | no world saved |
| `1948` (2026-09-12 19:39, CLI bench) | 3B | `builds/bench/home-runs/1948/` | 51 | n/a | 10/14 | 5/5 applicable |

The record's earlier line "Home … 10 of 14" described the 3B bench run, not a live house. The current live house is
**8 of 14**.

## 3. Criterion by criterion on the current live house (`owner-0810`)

| Frozen criterion | Result | What the model said |
|---|---|---|
| subject_names_the_requested_thing | PASS | "Two-Storey Family Home" |
| essential_parts_present | FAIL | missing wall, door, window, staircase. Parts given: foundation_2, floor_joists, siding, roof_deck, shingles, flooring, first_floor, ground_floor |
| distinct_ground_and_first | PASS | |
| no_system_is_listed_as_a_part | PASS | |
| relation_first_above_ground | FAIL | absent (this run predates the ordinal derivation reaching the saved file: `derived_relations = 0`) |
| relation_door_opens_through_wall | FAIL | no door |
| relation_window_opens_through_wall | FAIL | no window |
| load_path_first_reaches_foundation | PASS | first_floor supported by … foundation_2 chain accepted |
| connects_staircase_ground_first | FAIL | no staircase |
| some_part_is_mounted_on_another | PASS | |
| unsupported_construction_stays_unsupported | PASS | nothing required, nothing unsupported |
| every_pass_landed | PASS | |
| semantic_dimensions_pass_without_degradation | PASS | seven semantic PASS; informational: external NOT_CHECKED, completeness NOT_CHECKED, capability PASS |
| outline_within_target | FAIL | 84 s against 30 s |

Same six failures on `owner-2257` except that `above` was present and the load path failed; `live-0914` (3B) adds
`thread, gear teeth` as required capabilities for a home.

## 4. What was raised from it (the saved world)

- 112 entities: 1 root, 8 `understood.part`, 103 `understood.piece`; 16 pieces named "(assumed)" (1 door, 15 windows).
- A pitched roof was assumed (the understanding named `roof_deck` and `shingles`, so the roof itself was named; walls
  were not named at all, so the wall runs are provider structure carrying the understanding's `siding` material).
- 0 constraints, 0 dependencies, 0 behaviours, timeline 1.0 s with one event.
- Roles in the saved understanding: `first_floor` and `ground_floor` are `structural_element`, not `level`; the
  envelope was raised because the planner also accepts storey-like names. The world evaluator therefore cannot
  judge storeys, openings or foundation on this run (4 criteria not applicable).

## 5. Root-cause classes, frozen

| Id | Class | Evidence | Owned by checkpoint |
|---|---|---|---|
| G1 | Model knowledge: essential parts not recalled (walls, door, window, staircase) | all four runs | N4 (grounded candidates), N7 |
| G2 | Model relations: no `opens_through`, no `connects`, weak `supports` chain | all four runs | N4, N6 |
| G3 | Model-authored capabilities leak from schema prose | `live-0914`: thread, gear teeth | N2 |
| G4 | Provider selected by a boolean on names or roles, constructed in the application | `plan_from_understanding.hpp:24`, `storey_envelope.hpp:41` | N1 |
| G5 | Assumptions indistinguishable from understanding at entity level | 16 "(assumed)" names, no origin field | N3 |
| G6 | Saved understanding does not carry derived roles from the live run | `derived_relations = 0` while an envelope stands | N3 (lineage), N7 |
| G7 | No solver: defaults and placement, nothing checked for overlap, support or clearance | grep, 0 constraints | N6 |
| G8 | Zero behaviour, one-second timeline | `world.json` | N9 |
| G9 | Latency: outline 42 to 93 s, total 621 s; Studio live runs keep no per-call transcript | timings above; `live-0914/` holds only `last.json` | N10, and transcripts from N7's acceptance runs |
| G10 | Product surface says "built" for a `CONCEPT_ONLY` result | Panel line 1163, subsystem line 920 | N7 (truth defect; the only UI change allowed before N11) |

## 6. Rule for reuse of this baseline

A later checkpoint that re-runs the home compares against this table criterion by criterion and names which G-class
it removed. A run that improves the score by changing the evaluator, the prompt file or a runtime knowledge pack
copied from the expectations does not count (see `EVALUATION-SEPARATION-RULE-v1.md`).
