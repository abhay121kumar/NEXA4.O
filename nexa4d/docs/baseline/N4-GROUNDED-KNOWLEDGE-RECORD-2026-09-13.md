# N4 — Grounded knowledge subsystem: checkpoint record

> **Status, corrected by the owner's review of 2026-09-13 evening: INFRASTRUCTURE PASS / OPERATIONAL CAPABILITY
> ABSENT.** N4 proved that NEXA *can* consume grounded knowledge - the claim contract, the local store, the adapter,
> the applicability filter, the conflict detector, the evidence bundle, the declared-competence gates and the
> separation rule all hold and are tested. It did **not** give NEXA operational grounded knowledge: the product still
> runs with no knowledge pack, so nothing external reaches an understanding. Recording N4 as simply "met" hid the exact
> capability N7 needs. The missing part is taken up by N7A - source qualification, then a general dwelling pack, then a
> grounded completion stage - as engineering, not as an owner choosing from an unresearched list.

Date 2026-09-13. Objective (owner's programme, verbatim): provide candidate physical knowledge without pretending
retrieved facts are automatically true. Status: **exit gate met** on the evidence below. Not a product claim; no
runtime knowledge pack is configured for the product (see §7).

## 1. Frozen input

- The frozen failure (N0 row 17): `NullKnowledgeSource` in use; `knowledge_claims` empty in every run; the model the
  only source; `external_knowledge_coverage` never checked.
- The read-only probe of 2026-09-12 (`docs/results/KNOWLEDGE-COVERAGE-PROBE-20260912-190849.json`): Wikidata CC0 lists
  6 of 7 home parts and 0 of 4 relations; ConceptNet 502. Its raw responses were already on disk and are now fixtures
  (`tests/fixtures/knowledge/wikidata-probe-20260912/`). **Nothing was downloaded in N4.**
- Frozen prompt, schemas, evaluators unchanged.

## 2. The claim contract, frozen first (claims.hpp)

`NormalizedClaim`: claim_id, subject, predicate, object/value, scope, applicability conditions, source, source URL,
source version, source hash, licence, retrieved date, confidence, known limitations, and the source's declared
capabilities (taxonomy_only, part_whole, spatial, functional, structural, dimensional, behavioural). A claim missing
any of source, URL, version, hash, licence or retrieved date is invalid and never enters a store.

Pipeline as the owner wrote it: `SourceAdapter → RawClaim → NormalizedClaim → LocalClaimStore → Retriever →
ApplicabilityFilter → ConflictDetector → EvidenceBundle` (`claims.hpp`, `claim_store.hpp`,
`adapters/wikidata_sparql.hpp`). The bundle feeds the model **candidates** (never answers; what the model keeps is
stamped `retrieved_reference` with the claim id) and the validator **expectations** (parts from any source fit for
part-whole knowledge; structural relations only from a source fit for structure).

## 3. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| Retrieval is local and free | met | `LocalClaimStore` reads packs from disk; no network anywhere under `libs/`; the adapter reads saved documents (W1, W3). |
| Every retrieved claim has source and licence metadata | met | `NormalizedClaim::valid()`; W2 (all 68 claims complete); W3 refuses by name a claim lacking its licence; `pack-build` refuses to write a pack when the retrieval instant is unknown. |
| Parts-only sources cannot satisfy structural-relation gates | met | Wikidata declared `taxonomy_only, part_whole`; `externalRelations()` is empty for it (W4); the validator raises `EXTERNAL_RELATION_MISSING` only from a source fit for structure (W7); `physical_system_completeness` stays NOT_CHECKED (W7). |
| Contradictions produce uncertainty | met | W6: one source affirms "house has_part door", another denies; the conflict becomes an uncertainty ("NEXA takes neither as fact") and neither claim is kept. |
| Runtime knowledge and frozen evaluation truth remain physically separate | met | `tests/reference_truth/HOME-REFERENCE-TRUTH-v1.json` (11 cited facts) is read by nothing under `libs/`, `adapters/`, `apps/`; `check-separation.py` runs under ctest (`unit_separation`: 97 product sources, 0 offenders; reference truth complete and external; the built pack cites no evaluation truth); a pack citing `tests/` or `reference_truth` is refused as circular (W3). |
| Removing the knowledge store causes an honest coverage failure | met | A configured store that is missing → `external_knowledge_coverage FAIL` with `NO_KNOWLEDGE_STORE` and the reason (W7, A18, and the evidence record says so). Nothing ever configured → NOT_CHECKED, as N0 recorded. |
| Pivot rule: no expected answers copied into runtime knowledge | held | The only pack built is from Wikidata's own P527 rows; it knows "house", not "home", and says so; the frozen prompt's run retrieved nothing (§5 run 1). |

## 4. Implementation boundary

New: `libs/knowledge/include/nexa/knowledge/claims.hpp`, `claim_store.hpp`, `adapters/wikidata_sparql.hpp`;
`tests/reference_truth/HOME-REFERENCE-TRUTH-v1.json`; `tests/fixtures/knowledge/wikidata-probe-20260912/`;
`tools/validation/check-separation.py`; `tests/unit/knowledge_pack_tests.cpp` (21 checks, 2 controls); CLI
`nexa pack-build wikidata <dir> <out> [retrieved-utc]` and `nexa pack-show <pack> [head]`.
Changed: `knowledge_source.hpp` (the seam learns configured/available/capabilities/expectations/conflicts/evidence;
claim ids on candidates), `graph.hpp` (claim ids on parts, relations, behaviours; saved and loaded), `validator.hpp`
(`external_relations`, `external_source_available`, `NO_KNOWLEDGE_STORE`, `EXTERNAL_RELATION_MISSING`),
`nexa_application.hpp` (expectations from the source, conflicts as uncertainties, the evidence record, the person's
words stamped before any source, reload keeps the settled coverage), `physical_system_plan.hpp` / `planning_service.hpp`
/ `construction_plan.hpp` / `storey_planner.hpp` / `storey_envelope.hpp` / `primitive_concept.hpp` (claim ids reach
`source_claim_ids` in every origin record), `NexaComposition.h` and the CLI (`NEXA_KNOWLEDGE_PACK`).

## 5. Real application test (focused integration, 3B, research licence; not an acceptance run)

`builds/bench/n4-20260913/n4-3b-integration.log`, transcripts under `transcripts-3b-home/` and `transcripts-3b-house/`.
The pack `wikidata-house-probe.pack.json` (68 claims, CC0, hash `fnv1a64:ffac9a72ebf02086`) was configured **for
this test only** through `NEXA_KNOWLEDGE_PACK`.

- Run 1, the frozen HOME prompt: the store knows "house", not "home"; 0 candidates; coverage NOT_CHECKED with the
  reason "the store knows nothing about 'home'"; evaluator v2: 10 of 14 (the same four failures as before). Honest silence.
- Run 2, a HOUSE prompt (integration only, not frozen): 68 candidates offered as candidates; the 3B kept 8 parts from
  them (wall, roof, floor, ceiling, window, door, basement, attic), each stamped `retrieved_reference` with its claim
  id; the source listed `room` and `majlis`, the answer had neither → `EXTERNAL_PART_MISSING` ×2 →
  `external_knowledge_coverage FAIL`. The world built from it carries 8 `retrieved_claim` origins with their claim ids
  (`3b-house-with-pack.after-fix.world.json`).
- **Three defects caught and fixed under the anti-loop rule** (tests frozen first: A19 ×3, W9): a user-stated storey
  had been stamped with the source's "floor" claim (the person's words are now stamped first and never overwritten);
  claim ids did not survive save and load (now read back on parts, relations, behaviours); a reloaded understanding
  had dropped the coverage its source settled (now kept as history with its diagnostics).

## 6. Tests

Native 30 of 30 enabled (`unit_knowledge_pack`, `unit_separation` added); `unit_application` +3 (A18, A19);
in-engine 22 of 22 (15:33 and, after the fixes, 15:55); dependency checker 112 files, 0 violations.

## 7. Retained raw evidence

`builds/bench/n4-20260913/` with `SHA256SUMS.txt`: the pack, both understandings, all transcripts, evaluator reports,
worlds before and after the fixes with selection files, unit result files, studio-check logs and automation indexes.

## 8. Explicit non-achievements

- **No runtime knowledge pack is configured for the product.** Building one from the saved Wikidata rows is mechanical
  (`nexa pack-build`); configuring it is the owner's decision, and this record does not make it.
- Wikidata's P527 for "house" lists `room, basement, attic, majlis` beside `wall, roof, door, window, floor`: a pack
  from it raises part expectations a two-storey home answer will often miss. The source's known limitations record
  this; no threshold hides it.
- The store knows "house" and not "home": subject aliases in a pack need their own cited source; none was invented.
- No structural source exists: `physical_system_completeness` stays NOT_CHECKED and the four home relations cannot be
  externally checked until a source fit for structure is chosen (the reference truth cites IFC4.3 concepts; it is
  evaluation-only by rule).
- Coverage is a fact about what a source listed, not about correctness; the run-2 answer also failed
  `structural_self_consistency` (two empty systems) and had the door and window floating - model quality, out of N4's scope.
- The UI still says "built" (N7).
