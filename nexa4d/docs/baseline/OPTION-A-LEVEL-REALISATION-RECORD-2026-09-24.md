# Option A — a level is spatial; the part that realises it owns the slab

Owner ruling 2026-09-24: **Option A.** Supersedes the level-entity-is-the-slab reading in
`WORLD-GEOMETRY-PROOF-2026-09-21.md` (kept as history; its `W5` measured the level entity's own slab, which no
longer exists).

Status: **implemented, unit-tested, integrated at the world level. Not product-accepted** — no live model run, no
Studio run, no constructed home. The provider interface (Option B) is unchanged.

## 1. The rule, as built

```
level  --realized_by-->  structural part        the part owns the slab geometry; the level owns NO solid
level  (no realiser)                             a slab is still raised, keyed "<level>/assumed slab",
                                                 attributed OriginKind::ProviderAssumption, assumption_id "assumed-slab",
                                                 and written into the plan's assumptions - never as the level
```

`realized_by` is a general predicate in the knowledge contract (`relations.hpp`: spatial region → structural assembly).
The building provider is the only thing that generates geometry for it; the concept itself names no domain.

## 2. Changes (66 insertions, 5 deletions across three tracked files, plus the proof)

| file | change |
|---|---|
| `planning/construction_plan.hpp` | `Level::realized_by` — the realiser's part id, empty when none is stated |
| `creation/procedural/storey_planner.hpp` | resolves a **stated** `realized_by` edge only (target must be a structural element; one part realises at most one level; provenance carried in the note). A realiser is consumed — never placed as a loose block |
| `creation/procedural/storey_envelope.hpp` | the level is emitted as a **container** (bounding X × Y × height at its elevation, no solid). The slab is emitted under the realiser's key when one exists, else as `<level>/assumed slab` (`understood.piece`) with the assumption listed. `stampOrigins` gives that piece `assumption_id = "assumed-slab"`. Room regions are now placed relative to the level container (the old code added the elevation twice — never observed, since no room-bearing world had ever been admitted) |
| `tests/unit/world_geometry_tests.cpp` | fixture gains `structural frame` (realises nothing) and `floors` (declared realiser of the first floor); the ground floor is left unrealised on purpose |

Preserved before the change: `builds/preserve/option-a/`.

## 3. The proof — 35/35, and it fails when realisation is ignored

New checks, all against the **built world**, not the plan:

| check | what it establishes |
|---|---|
| `A1_a_level_owns_no_solid_of_its_own` | both level entities have no geometry after refinement |
| `W5_the_designated_realiser_occupies_the_slab` | `occupancy(floors)` covers 100% of the interior at z_top = 2.700 |
| `A2_a_structural_part_that_realises_nothing_does_not_cover_the_floor` | `structural frame` covers ~0 of the interior |
| `A2_it_was_placed_as_a_loose_block_not_as_a_slab` | its bounds are < 1 m across |
| `A3_the_realisers_slab_is_the_answers_part_not_an_assumption` | origin kind ≠ `ProviderAssumption`, `semantic_entity_id = floors` |
| `A3_the_assumed_slab_is_a_provider_assumption_naming_its_level` | kind = `ProviderAssumption`, `assumption_id = assumed-slab`, entity = `level_1` |
| `A4_the_realiser_is_one_entity_not_a_slab_and_a_cube` | exactly one entity named `floors` |
| `A5_the_realisation_and_the_assumption_are_both_written_down` | both lines present in `plan.assumptions` |
| `W7` | clear height between the assumed ground slab and the realiser's slab = **2.450** |

**Mutation:** the planner's realiser resolution was replaced with `if (true) continue;` and the suite rebuilt.

| | result |
|---|---|
| realisation honoured | **35/35** |
| realisation ignored | **6/35 fail** — `W3` ×2, `W4`, `W5`, `A5`, `W7` |

A note on the mutation run itself: the first restore attempt produced a false "still failing" because `Copy-Item`
preserved the backup's timestamp (17:43) and ninja saw the header as older than the neutered binary (17:45) —
"no work to do", zero compile steps. Detected by the 11-second run time; fixed by touching the header. The final
green run shows **11 compile steps** and a results file newer than its launch.

## 4. Verification

| check | result |
|---|---|
| `unit_world_geometry` | **35/35** |
| Native suites | **45/45 enabled**, `models_smoke` disabled |
| Dependency checker | **127 files, 0 violations** |
| `TEMPORARILY NEUTERED` in source | 0 |
| Product path — real 7B fixture through the rebuilt CLI | unchanged: `capability_coverage: PASS`, still refused on the staircase and the support path; no world written |

## 5. What this does NOT establish

- No live model run, no Studio run, no screenshot, no constructed home.
- Nothing yet **produces** a `realized_by` edge for a real answer. The planner honours a stated one; the proof
  declares one in its fixture. Proposing one for an answer that lacks it is the Option B `propose()` step — undecided.
- `restsOn` remains bounding-box adjacency, not load capacity. Axis-aligned boxes only; the test asserts that.
- The real 7B fixture still fails admission on the staircase and the support path. Option A changed where a slab's
  geometry belongs; it did not, and must not, supply relations the answer never stated.
