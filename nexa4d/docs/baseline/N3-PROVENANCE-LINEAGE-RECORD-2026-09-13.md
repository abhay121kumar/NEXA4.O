# N3 — Provenance and generated-lineage model: checkpoint record

> **Status, corrected by the owner's review of 2026-09-13 evening: PASS for the entity-level lineage scope.** Every
> world entity carries an origin and every generated piece names the semantic part it realises. Dependency-aware
> regeneration - removing an assumption and its dependents, rebuilding from the plan after a change - is N8 and is not
> claimed here.

Date 2026-09-13. Objective (owner's programme, verbatim): make every fact and visible entity traceable. Status:
**exit gate met** on the evidence below. Not a product claim.

## 1. Frozen input

- The frozen failure (N0, G5/G6): 16 entities in the owner's world were distinguishable as assumptions only by the text
  "(assumed)" in their names; no entity carried an origin; a saved understanding did not record derived roles.
- Fixtures unchanged. No model run. No prompt or schema change. The world evaluator was versioned before use
  (`evaluate-world.py` v2-2026-09-13: three origin criteria added; earlier criteria unchanged; regression tests +5).

## 2. The contract, as designed first (origin.hpp)

`OriginRecord` is a **component** (`"origin"`), not flat fields on `Entity`, so it travels through change sets, undo,
save and load like every other component. Fields: `origin_id`, `origin_kind` (user_stated, retrieved_claim,
model_hypothesis, validated_derivation, provider_default, provider_assumption, generated_piece, legacy_unknown),
`semantic_entity_id`, `source_claim_ids`, `provider_id`/`provider_version`, `assumption_id`, `confidence`,
`generation_revision`. World format **v3** (`nexa-world-v3`, schema 3); v1 and v2 documents migrate; a v2 entity
becomes `legacy_unknown` with no provider and confidence 0, never a fabricated origin.

## 3. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| Every world entity has an origin record | met | `auditOrigins` clean on the scripted home (O2), the assumed-openings home (O4), the owner's 7B run (O8); world evaluator `every_entity_has_an_origin` PASS on `owner-0810.world.json` (112 entities) and `3b-home.world.json` (43). |
| Every generated wall segment points to its semantic wall and provider revision | met | O3: "segment 1 of the south wall" → `generated_piece`, `semantic_entity_id = walls`, provider `storey-envelope/2`, `generation_revision = 7` (the revision passed to the service). In the owner's run the runs belong to the storey (no wall part was named) and the segment says so: "generated it to realise the ground floor". |
| Assumed doors/windows distinguishable from understood ones | met | O4: assumed door → `provider_assumption`, `assumption_id = assumed-openings`, semantic `walls`, confidence 0.3; understood door → `model_hypothesis`, semantic `front_door`. World evaluator `assumptions_are_distinguishable_by_origin_not_by_name` PASS (16 assumed entities in the owner's run). Inspection line: "Where it comes from: storey-envelope assumed it (assumed-openings) for the ground floor; the understanding did not name it." (O5, and `nexa inspect`). |
| Save/load and undo preserve lineage | met | O6: canonical dump identical after reload, audit clean, v3 format; remove a segment, undo → same entity id, same origin, identical canonical dump. |
| No stray or untraceable entity passes validation | met | Controls: an entity without an origin fails the audit; a piece naming a semantic part that does not exist fails it; evaluator criterion `every_piece_and_assumption_names_a_semantic_part`. |
| World v3 only after the contract is frozen; v2 entities migrate to legacy_unknown | met | `migrateV2ToV3`; `compat_migration` extended (every v1 fixture ends v3 with `legacy_unknown` on every entity); O7 on a stripped v2 document; the N0 baseline world migrated: 112 legacy origins, and the evaluator honestly FAILS the assumption criterion on it ("named assumed but not marked"), because a legacy world cannot claim to know. |

## 4. Implementation boundary

New: `libs/world/include/nexa/world/origin.hpp` (record, audit, one-sentence description), `tests/unit/origin_tests.cpp`
(15 checks, 3 controls). Changed: `world.hpp` (v3), `component.hpp` (origin schema), `migration.hpp` (v2→v3, chain),
`plan.hpp` (`revision`), `synthesis.hpp` (origin created with the entity, revision stamped), `construction_plan.hpp`
(+provenance), `storey_planner.hpp`, `storey_envelope.hpp` (`stampOrigins`), `primitive_concept.hpp` (origins),
`planning_service.hpp` (`plan(u, revision)`), `experience.hpp` (inspection explains the origin; technical line),
`NexaComposition.h`/`NexaProjectionSubsystem.{h,cpp}` (a revision per preview and build), `evaluate-world.py` v2 and
its tests, `world_tests.cpp`, `migration_tests.cpp`, `tests/unit/CMakeLists.txt`.

## 5. Tests

Native 28 of 28 enabled (`unit_origin` added); `unit_evaluate_world` 14 tests; `compat_migration` +1 check per fixture;
in-engine 22 of 22 (15:08); dependency checker 109 files, 0 violations.

## 6. Real application test

CLI on the owner's 7B run through the registry: Supported, 112 entities, world evaluator 6 of 6 applicable including the
three origin criteria; `nexa inspect` on the assumed door and on a wall segment prints the origin sentence. The N0
baseline world (v2) migrated with `nexa migrate`: every entity `legacy_unknown`, inspection says "Made before NEXA
recorded origins". In-engine `P10_9` builds the 3B fixture through the subsystem with origins (22 of 22).

## 7. Retained raw evidence

`builds/bench/n3-20260913/` with `SHA256SUMS.txt`: the rebuilt worlds and their evaluator reports, the migrated legacy
world and its report, `unit-origin.json`, `compat-migration.json`, `unit-evaluate-world.json`, studio-check log,
automation index.

## 8. Explicit non-achievements

- `source_claim_ids` is empty everywhere: no retrieved claim exists yet (N4).
- "Removing the assumption removes all dependent generated pieces" is not part of N3's gate; regeneration from the plan
  is N8's business. Origins make it possible (every piece names its semantic part and assumption id); nothing acts on it yet.
- A generated piece's origin names the semantic part it realises, not the exact ConstructionPlan element (run, opening);
  N8 may need that finer link.
- Provider defaults (footprint 8 m by 6 m, storey 2.7 m) are still free-text assumptions on the plan, not
  `provider_default` origins: no entity is made *only* of a default, so nothing carried that kind in these runs.
- Entity counts remain a poor measure and are not used as one; the audit counts origins by kind instead.
- The UI still says "built" (N7).
