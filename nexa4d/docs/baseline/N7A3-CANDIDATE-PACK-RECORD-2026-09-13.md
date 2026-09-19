# N7A.3 — The candidate knowledge pack

Date 2026-09-13, evening. Ordered by the owner: *"After that, build the candidate pack and grounded-completion
stage."* This record covers the pack. Nothing was downloaded: every byte was already on the machine, retrieved by the
read-only study of 18:47 and 18:49.

## 1. What was built

`assets/knowledge/dwelling-candidates-20260913/` — a directory of two packs, loaded together by
`NEXA_KNOWLEDGE_PACK`.

| File | Source | Version | Licence | Claims | Class |
|---|---|---|---|---|---|
| `wikidata-house-candidates.json` | Wikidata SPARQL documents saved by the coverage probe | probe `wikidata-probe-20260912`, hash `fnv1a64:ffac9a72ebf02086` | CC0 1.0 | 68 | `candidate_component` |
| `bot-vocabulary.json` | The Building Topology Ontology Turtle file | **0.3.2**, hash `fnv1a64:c6a745973f52f31e` | **CC BY 1.0** | 12 | `predicate_definition` |

Both are built by the CLI from documents on disk, so the pack can be rebuilt from the same bytes at any time:

```
nexa pack-build wikidata tests/fixtures/knowledge/wikidata-probe-20260912 <out.json> 2026-09-12T13:38:49Z
nexa pack-build bot      tests/fixtures/knowledge/bot-0.3.2               <out.json> 2026-09-13T13:19:41Z
```

The BOT vocabulary is now in the repository at `tests/fixtures/knowledge/bot-0.3.2/bot.ttl`, verbatim, with
`ATTRIBUTION.md` beside it carrying the title, version, creators, licence URL and the SHA-256 of the copy. CC BY 1.0
permits this and requires the attribution, which the pack also carries in its source descriptor.

## 2. What the pack can and cannot do

**It raises nothing.** `nexa pack-show` on the shipped directory ends with:

```
part expectations it may raise: none
structural relation expectations it may raise: 0 (a parts-only source raises none)
```

That is the N7A.2R rule working in the product: every Wikidata statement is existential, so it may propose a part and
may never fail an answer; every BOT statement is a definition of a relation, so it proposes nothing at all. The pack
makes the model better informed. **It cannot make the construction gate pass**, and a test asserts that it never
starts to.

The list it proposes is a good demonstration of why this matters. Read as requirements, the Wikidata inheritance chain
would have demanded that a house contain *intellectual property*, *collective ownership*, *a rule*, *an interaction*,
*a title* and *a quark or lepton*. As candidates they are harmless: the model ignores what does not apply.

### The BOT reader

`libs/knowledge/.../adapters/bot_ontology.hpp` reads the Turtle and **refuses to make any claim until it has read the
document's own `owl:versionInfo` and `dcterms:license`**. It ingests only `vs:term_status "stable"` object properties,
names every term it skips and why, and refuses the two deprecated terms by name:

```
note: bot:hostsElement is owl:deprecated in 0.3.2; not ingested
note: bot:aggregates is owl:deprecated in 0.3.2; not ingested
```

Every claim carries BOT's own English definition as a known limitation, including the one that matters:
`hasSubElement` covers **either** hosting **or** subcomposition, so it is not a synonym for NEXA's `opens_through`.

## 3. The alias, and the one thing in this pack that is NEXA's own

The frozen prompt says **home**. Wikidata resolves "home" to a family name, and `Q3947`'s own CC0 aliases are only
*accommodation* and *living house*. Without an alias the pack is silent on the very request it exists to help — which
is exactly what happened in the N4 integration run.

An alias is therefore a separate, recorded act (`nexa pack-alias`), and the caller must state where it comes from. The
shipped pack carries two alias statements for `house`, and the pack itself records both texts:

| Aliases | Source, as recorded in the pack |
|---|---|
| accommodation, living house | wikidata Q3947 also-known-as list, CC0 1.0, retrieved 2026-09-13, file `wikidata-Q3947-aliases.raw` |
| **home, dwelling, residence** | **NEXA own lexical mapping, NOT stated by any external source.** Added 2026-09-13 because Wikidata resolves home to a family name and Q3947 aliases are only accommodation and living house, so a request for a home reaches nothing. Replace with a cited alias when a lexical source is qualified. |

**This is the one thing in the pack that NEXA asserts on its own authority, and it is flagged here for the owner.** It
is a statement about English words, not about physics: it tells NEXA that a request for a home is a request about the
same kind of thing as a house. It adds no part, proposes no structure, and cannot fail an answer. A test asserts that
the disclaimer text is present in the pack, so it can never be mistaken for Wikidata's. If the owner would rather NEXA
carried no unsourced alias, deleting the second `pack-alias` line removes it, and a request for a "home" then retrieves
nothing until a lexical source (Wiktionary, WordNet) is qualified and fetched.

## 4. What section 4 of the v2 matrix listed and this pack does not yet contain

| Row | Why not |
|---|---|
| house is a subclass of building (`taxonomy`) | the raw response is on disk (`wikidata-house-subclass.raw`) but the adapter reads only the three part-whole document shapes; a subclass reader is extra work for no present use |
| stairs are found in buildings, parks, streets (`candidate_component`) | same shape problem; and the staircase story is now a **provider policy plus a provider default** (v2 §3), not a retrieved fact, so the pack does not need it |
| a foundation transfers loads to the ground (`taxonomy`) | it is a definition of what a foundation is for. It settles no structural check — load-path verification is engineering, not retrieval (v2 §3) — so it adds nothing the completion stage can use yet |

These are recorded as not-done rather than quietly dropped. Each needs a new document reader, and none of them changes
what the completion stage can do today.

## 5. Tests

Added to `tests/unit/knowledge_pack_tests.cpp` (the suite now runs 40+ checks with 3 detection controls):

| Test | What it holds |
|---|---|
| `B1_the_version_and_licence_are_read_out_of_the_document_itself` | BOT 0.3.2 and CC BY 1.0 come from the file, not from a comment in our code |
| `B1_every_bot_claim_is_a_subjectless_predicate_definition` | BOT can never be dwelling evidence |
| `B2_the_stable_hosting_term_is_read_and_its_conflation_with_subcomposition_is_carried` | the caveat is not smoothed away |
| `B2_the_deprecated_term_is_refused_by_name_and_never_ingested` | the v1 mistake cannot recur |
| `B3_it_proposes_nothing_about_a_house_and_requires_nothing` | vocabulary stays vocabulary |
| `B4_bot_vocabulary_given_a_subject_is_refused_at_load` | tampering is caught by the contract |
| `P1_the_shipped_pack_loads_with_both_sources_pinned_by_licence_version_and_hash` | the shipped artefact, not a fixture |
| `P2_a_request_for_a_home_reaches_the_house_claims_through_a_recorded_alias` | the N4 silence is fixed |
| `P2_and_it_still_raises_no_expectation_of_any_kind` | **the gate can never be passed by retrieval alone** |
| `P3_every_alias_is_present_and_the_unsourced_ones_are_declared_as_nexas_own` | the honesty label cannot be dropped |
| `P4_a_thing_the_shipped_pack_knows_nothing_about_says_so` | silence is still reported as silence |

## 6. Not yet done

The pack is **built and tested but not switched on**: `NEXA_KNOWLEDGE_PACK` is not set by default, so the product still
runs with no store unless a caller names it. Switching it on belongs with **N7A.4, the grounded-completion stage**,
which is what decides how a candidate becomes a part and with what provenance. Until then the pack changes nothing at
run time, and the home gate fails exactly as it did.
