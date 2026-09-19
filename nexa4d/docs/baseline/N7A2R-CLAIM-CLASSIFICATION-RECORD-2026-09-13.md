# N7A.2R — Claim classification, corrected inference, pinned sources, negative tests

Date 2026-09-13, evening. Ordered by the owner's review of the same evening, verbatim: *"First execute N7A.2R:
distinguish candidate facts, predicate definitions, universal requirements, provider policies and defaults; correct the
invalid staircase inference; pin BOT versions and evidence-level licences; and add negative inference tests."*

Status: **DONE.** 33 of 33 enabled native suites pass; the knowledge suite runs 33 checks with 3 detection controls red
as expected. No knowledge pack was built, nothing was downloaded, and the frozen prompt, the evaluator and the model
are unchanged.

## 1. What changed in the system

| Where | Change |
|---|---|
| `libs/knowledge/.../claims.hpp` | `ClaimClass` with nine kinds; `isExistential`, `mayRaiseRequirement`, `mayProposeCandidate`; `InferenceRecord` carrying premises, premise classes, premise licences, rule, conclusion, applicability and exceptions, with `strength()` capped at its weakest premise; `NormalizedClaim::classProblems()` enforced through `missing()`, so a bad claim is **refused at load**, not merely flagged |
| same | `normalize()` prefers `RawClaim::evidence_licence` over the source descriptor's licence — the licence belongs to the evidence item, not to the page |
| `libs/knowledge/.../claim_store.hpp` | `externalComponents()` and `externalRelations()` now require `raisesRequirement()`; new `candidateComponents()`; `asCandidates()` skips anything that may not propose; the evidence JSON gained `candidate_components` and `kept_by_class` |
| `libs/knowledge/.../adapters/wikidata_sparql.hpp` | every claim is emitted as `candidate_component`, and the declared limitation "every statement is existential or typical" is part of the descriptor |
| `libs/knowledge/.../knowledge_source.hpp` | `KnowledgeClaim` carries `claim_class` so the class survives to the seam that shows candidates to the model |
| `docs/baseline/SOURCE-QUALIFICATION-MATRIX-v2.md` | new; v1 marked WITHDRAWN in place |

## 2. The operational consequence

Before this checkpoint the Wikidata pack raised **part expectations**. The N4 house run of 2026-09-13 15:44 therefore
failed external coverage on **'room'** and **'majlis'** — a typical, regional part list read as a list of things every
dwelling must have. After this checkpoint the same pack raises **no expectation at all** and proposes the same parts as
candidates. `R6` asserts exactly that against the real fixture, and prints `kept_by_class` as its evidence.

This is deliberately a *reduction* in what the knowledge layer can assert. The home gate cannot be made to pass by a
pack. It will pass when the answer is right.

## 3. The tests, and what each forbids

All in `tests/unit/knowledge_pack_tests.cpp`.

| Test | What it forbids |
|---|---|
| `R1_an_existential_claim_proposes_a_candidate_and_never_raises_a_requirement` | a part list becoming a requirement |
| `R2_a_normative_requirement_that_does_not_say_what_makes_it_normative_is_refused` | an unattributed "must" |
| `R2_with_its_basis_named_it_is_valid_and_may_raise_a_requirement` | the rule being unusable when it *is* justified |
| `R3_a_predicate_definition_about_a_kind_of_thing_is_refused_as_evidence` | BOT vocabulary read as a fact about dwellings |
| `R3_a_subjectless_predicate_definition_is_valid_and_proposes_nothing` | vocabulary leaking into candidate lists |
| `R4_an_inference_from_an_existential_premise_can_never_be_a_universal_requirement` | **the exact staircase derivation the owner rejected**, frozen as a case the system must refuse |
| `R4_an_inference_without_premises_or_a_conclusion_is_refused_and_both_are_named` | an unshowable derivation |
| `R4_only_a_derived_inference_may_carry_an_inference_record` | dressing a retrieved claim as reasoning |
| `R4_every_premise_must_carry_its_own_licence` | a licence-laundering premise |
| `R5_an_evidence_item_keeps_its_own_licence_and_never_inherits_the_pages` | a page licence covering an item that carries its own |
| `R6_the_wikidata_pack_raises_nothing_and_every_candidate_carries_its_class` | the whole regression, end to end on the real fixture |
| control `F_a_candidate_can_never_settle_a_completeness_gate` | the detection itself going blind |

Two existing tests were **renamed and rewritten**, because their old names asserted the behaviour this checkpoint
removed. Both are recorded here rather than quietly changed:

- `W4_part_expectations_come_only_from_direct_high_confidence_claims` → `W4_an_existential_part_list_proposes_parts_and_raises_no_expectation`.
- `W7_a_present_parts_only_store_raises_the_missing_door_and_never_a_structural_gate` → `W7_a_present_existential_store_fails_no_answer_and_leaves_coverage_honestly_not_checked`.

So that the rewrite cannot hide a broken mechanism, a new test asserts the mechanism still works when the class is
right: `W7_a_universal_requirement_still_fails_an_answer_that_lacks_it`.

## 4. My own error in this checkpoint

The first run failed one check: `R4_an_inference_without_premises_a_conclusion_or_premise_licences_is_refused`. The
code was correct. **My assertion was wrong** — I asserted three problems where that record produces two, because an
empty premise list makes the licence-count check vacuously true. The test was rewritten to name the two problems it
should find, and a separate test (`R4_every_premise_must_carry_its_own_licence`) covers the licence rule with a record
that actually has premises. Recorded because an assertion quietly relaxed to match a result is the failure mode this
programme forbids.

## 5. One claim from v1 I did not carry forward

v1's successor draft said the staircase evidence published beside BOT carries separate licensing. **I did not assert
that in v2.** The file retrieved on 2026-09-13 is the BOT TTL vocabulary; it contains no example dataset, and the only
licence line in it is `dcterms:license <https://creativecommons.org/licenses/by/1.0/>`. Grepping the retrieved file for
an example dataset or a share-alike notice returns nothing. The evidence-level licence rule is implemented and tested
as a *mechanism*; whether any particular page uses it is a question for the retrieval that reads that page.

## 6. What this checkpoint did **not** do

- It did not build a knowledge pack. N7A.3 does that, and section 4 of the v2 matrix lists what it may contain.
- It did not fix the system/assembly/part representation. That is the next item in the owner's order.
- It did not touch latency. That is the separate **N7P** track.
- It did not change the frozen prompt, the evaluator or the model, and it ran no new model trial.
