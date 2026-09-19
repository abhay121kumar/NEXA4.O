# Current Capability Truth Matrix v1

Checkpoint N0, measured 2026-09-13 on git `ba5ead6c8723bc690a6a16ccd53f61be4be77597` with 4 uncommitted
working-tree changes (see `git status`). Every claim made about NEXA in the record, the design documents of
2026-09-13 and the owner's review is classified here as **proven**, **partial**, **absent** or **contradicted**, with
the evidence that decides it. Hashes of every evidence file are in `N0-BASELINE-HASHES-2026-09-13.sha256`.

Measurements taken for this matrix (all on this machine, this day):

| Measurement | Result |
|---|---|
| Native ctest, `builds/windows-x64/release` | 26 of 26 passed; 1 disabled (`models_smoke`, needs a local model) |
| Dependency contract, `tools/validation/check-dependencies.ps1` | 103 files, 0 violations |
| In-engine automation, `builds/ue/automation/index.json` (09:23 local) | 22 succeeded, 0 failed |
| Frozen v2 home evaluator on the owner's live runs | 8 of 14 on all three: `owner-2257` (7B), `owner-0810` (7B), `live-0914` (3B) |
| Frozen v2 home evaluator on the 3B bench run of 2026-09-12 19:39 (`1948/3b-home.json`) | 10 of 14 |
| World evaluator on `owner-0810/world.json` | 3 of 3 applicable pass; 4 criteria NOT APPLICABLE (see row 24) |
| Saved world `owner-0810/world.json` | 112 entities: 1 root, 8 `understood.part`, 103 `understood.piece` (16 named "(assumed)"); 100 geometry components; 11 relations; 0 constraints; 0 dependencies; 0 behaviours; timeline 1.0 s, one event |
| Time, `owner-0810` (7B) | first response 15.4 s, outline 83.9 s, total 621.0 s |
| Grep for a subject-name switch in `libs/` (`subject == "…"`, `== "home"`, `== "house"`, `== "engine"`) | none |
| Grep for overlap, collision, clearance or solve in the mapping and envelope code | none |

## The matrix

| # | Claim | Verdict | Evidence |
|---|---|---|---|
| 1 | Prompt processing is separated from world creation. | proven | Dependency table forbids `creation` from including `knowledge`; checker 0 violations on 103 files. |
| 2 | A typed `PhysicalGraph` exists (roles, 16 relation types, provenance per part and relation). | proven | `libs/knowledge/include/nexa/knowledge/graph.hpp:37-43`; saved runs carry `provenance` on parts and relationships. |
| 3 | Model responses use bounded JSON-schema contracts. | proven | `libs/knowledge/include/nexa/knowledge/contracts.hpp`; `schemas/intent/*.json` byte-identical to the embedded copies (tested in `unit_knowledge`). |
| 4 | Validation is ten independent dimensions. | partial | Seven semantic dimensions are computed. `physical_system_completeness` and `external_knowledge_coverage` are always `NOT_CHECKED` (`validator.hpp:452-455`); `capability_coverage` compares model-authored strings with a fixed list (row 27). |
| 5 | Field-level repair by family, keeping the valid portion. | proven | `repair.hpp`; `field_repairs` recorded in every saved run; K tests in `unit_knowledge`. |
| 6 | Provenance exists on every fact and every visible entity. | partial | Graph parts and relations: yes (`user_stated`, `retrieved_reference`, `model_inferred`, `derived`, `estimated`, `unknown`). World entities: no. `libs/world/include/nexa/world/entity.hpp` has `id, name, category, parent, children, local, components, state, tags` and nothing about origin; assumed pieces are recognisable only by the text "(assumed)" in their name (`storey_envelope.hpp:149-152`). |
| 7 | A transactional persistent world exists; undo works. | proven | `runtime/kernel.hpp` single write path; `unit_transactions`, `compat_migration`; in-engine `P10_8`. |
| 8 | Local llama.cpp integration exists. | proven | `model_identity` in `owner-0810/last.json`: `qwen2.5-7b-instruct-q4_k_m.gguf`, fingerprint `fnv1a64:a3392d785f213867`, Apache-2.0. |
| 9 | Unreal projects world entities into actors. | proven | In-engine `P3_2`, `P3_7`, `P3_8` (3015 entities, max tick 27.5 ms). |
| 10 | Save/load, selection and basic undo work. | proven | `P11_1`, `P3_6`, `P10_8`; `owner-0810/world.json` reloads. |
| 11 | A construction plan and a storeyed-envelope provider exist. | proven, reclassified | `planning/construction_plan.hpp`, `creation/procedural/storey_envelope.hpp`. Classification from N0 on: **experimental storeyed-building-envelope capability**, never "generic synthesis". |
| 12 | No `if subject == "home"` switch exists in the core. | proven | Grep above: none. Category words in `libs/application` occur only in comments and in the operate-word list of `request_anchor.hpp:67-68` ("engine", "motor", "pump" as behaviour cues, not routing). |
| 13 | Native tests pass. | proven | 26 of 26 today. These prove mechanics on prepared inputs, never the product (`framework-tests-are-not-product-proof`). |
| 14 | The dependency checker reports zero violations. | proven, with a caveat | 0 violations, but the contract's table *permits* `application` to include `creation`, so the coupling in row 15 is declared, not detected. |
| 15 | Application code constructs no concrete provider. | contradicted | `libs/application/include/nexa/application/mapping/plan_from_understanding.hpp:15,24` includes and constructs `StoreyEnvelopeProvider`. |
| 16 | Provider selection is deterministic and explainable. | absent | `StoreyEnvelopeProvider::suitability` returns 1.0 when `cp.hasEnvelope()` else 0.0 (`storey_envelope.hpp:41`); `hasEnvelope` is "any level and a footprint" (`construction_plan.hpp:86`). No explanation object exists. |
| 17 | The model is never the only source of truth. | contradicted | `NullKnowledgeSource` is in use; `knowledge_claims` is empty in every saved run; derivations rest on the model's own roles and names. |
| 18 | Every part on screen traces back to an understood part. | partial | 8 parts trace by name; 103 pieces trace only through the parent chain; 16 are provider assumptions distinguishable only by name text. The world evaluator's `every_entity_traces_to_a_part` passes, but it tests parenting, not origin. |
| 19 | Geometry is derived by generic construction rules. | contradicted | Two paths: `planFromGraph` (one primitive per part) and the storeyed envelope, which knows floors, walls, openings, stairs, roofs, joists and cladding. |
| 20 | The spatial planner is complete and running. | contradicted | Running as an envelope planner only. Absent: rooms, circulation, structural grid, load path, services, accessibility, adjacency, doors between spaces, site-derived foundations, construction sequence. |
| 21 | A solver produces the geometry. | contradicted | Geometry comes from `SpatialDefaults` (8 m by 6 m, 2.7 m storeys, 0.25 m walls and slabs; `spatial_planner.hpp:38-44`) and placement rules. No collision, overlap, clearance or support satisfaction is computed (grep above); saved world has 0 constraints. |
| 22 | Retrieval is the main missing piece. | contradicted | Also missing: provider selection (16), capability derivation (27), entity lineage (6), universal plan, dependency-aware modification (30), behaviour (23), latency (28). |
| 23 | The home is a 4D world. | contradicted | 0 behaviours; timeline 1.0 s with one event `as understood`. It is a semantic 3D concept. |
| 24 | The built home passes the world acceptance evaluator 6 of 6. | partial | 5 of 5 applicable on the 3B bench run `1948`. On the owner's 7B run `owner-0810` only 3 of 3 applicable: storeys, openings and foundation criteria are NOT APPLICABLE because the saved understanding carries no `level` role and `derived_relations = 0`, while the world nevertheless holds a full envelope (103 pieces). The planner selected by storey names; the saved understanding does not record it. |
| 25 | The current live house scores 10 of 14. | contradicted | 8 of 14 on every live run (`owner-2257`, `owner-0810`, `live-0914`). 10 of 14 was the 3B bench run of 2026-09-12 19:39 (`1948/3b-home.json`), not a live run. The record's status line is corrected in this checkpoint. |
| 26 | The UI reports the result according to its actual status. | contradicted | Studio says "Done - your home is built"; saved assessment says `generation_status = CONCEPT_ONLY`, `capability_coverage = FAIL` (3B) or `PASS` (7B), `physical_system_completeness = NOT_CHECKED`. |
| 27 | Capability requirements are derived from the graph. | contradicted | `required_capabilities` is model-authored (`contracts.hpp:135-139`, with the examples "revolve", "thread", "gear teeth" in the schema prose). The 3B live run lists `thread, gear teeth` for a home (`live-0914/last.json`). |
| 28 | Understanding arrives in interactive time. | contradicted | Outline 42 s (3B) to 93 s (7B) against the frozen 30 s target; total 562 to 644 s on the 7B. Targets of N10 (200 ms acknowledgement, 10 s coarse proposal) are absent. |
| 29 | A packaged application exists. | absent | Removed on 2026-09-12 at the owner's instruction; `run-nexa.cmd` rebuilds and runs from editor binaries. |
| 30 | A second sentence changes the thing with dependents updated. | partial | Changing one geometry component works (`P10_8`; `evaluate-world.py --modified`). Dependency propagation is absent: saved world has 0 `dependencies`; generated pieces have no link to a semantic part to regenerate from. |
| 31 | The engine or any other category is done. | absent | Best engine result 12 of 15 (7B, 2026-09-11); none re-run on the current implementation. |
| 32 | Frozen home expectations are hashed. | proven from N0 | v1 kept unchanged (superseded), v2 the only frozen home; both hashed in the manifest. |
| 33 | Raw model requests and responses are preserved. | proven | `NEXA_MODEL_TRANSCRIPT`; `builds/bench/home-runs/1948/transcripts/`. Live Studio runs keep the saved understanding but not per-call transcripts (see failure baseline, gap G9). |

## Summary count

| Verdict | Rows |
|---|---|
| proven | 1, 2, 3, 5, 7, 8, 9, 10, 11, 12, 13, 14, 32, 33 (14) |
| partial | 4, 6, 18, 24, 30 (5) |
| absent | 16, 29, 31 (3) |
| contradicted | 15, 17, 19, 20, 21, 22, 23, 25, 26, 27, 28 (11) |

The fourteen proven rows are infrastructure. Every row about physical intelligence, construction truth, lineage,
behaviour or time is partial, absent or contradicted. This is the baseline N1 to N13 are measured against.
