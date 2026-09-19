# Source Qualification Matrix v1 (N7A.2) — WITHDRAWN

> **WITHDRAWN by the owner's review of 2026-09-13 evening. Do not build anything from this document.** Its
> measurements are correct and its raw responses are unchanged; its *conclusions* are not. It read existential
> statements ("a house has a door") as universal requirements, drew an invalid staircase derivation, treated BOT
> vocabulary as dwelling evidence, cited the deprecated `bot:hostsElement`, inherited a page licence onto items that
> may carry their own, and credited grounded knowledge with a failure that is partly latency. It is kept only as the
> record of what was claimed and corrected. **The current document is
> [`SOURCE-QUALIFICATION-MATRIX-v2.md`](SOURCE-QUALIFICATION-MATRIX-v2.md).**

Date 2026-09-13. Read-only study: every candidate source was asked, over its public interface, whether it states the
seven facts N7A.1 found missing. **No dataset was downloaded, nothing was ingested, and no knowledge pack was built.**
Raw responses: `builds/logs/source-study/20260913-184941/` and `20260913-184718/`; machine-readable report
`docs/results/SOURCE-QUALIFICATION-20260913-184941.json`; tool `tools/validation/source-qualification-probe.py`.
Before probing, the machine was checked for existing copies: the NEXA-3 toolchain holds llama.cpp and the two Qwen
models and nothing else - no WordNet, no ConceptNet dump, no ontology files.

The seven facts, from N7A.1:

| | Fact |
|---|---|
| F1 | a dwelling has exterior walls |
| F2 | a dwelling has an entrance door |
| F3 | a dwelling has windows |
| F4 | a multi-storey dwelling has vertical circulation |
| F5 | a door or window is hosted by a wall |
| F6 | a staircase connects two storeys |
| F7 | an upper floor's load reaches the foundation |

## 1. The matrix

| Source | Licence | Redistribution in a pack | Offline use | Versioning | F1 | F2 | F3 | F4 | F5 | F6 | F7 | Applicability scope | Known errors and limits |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **Wikidata** (SPARQL, API) | CC0 1.0 | **yes, unconditional** | yes, dated dumps | live; a probe is dated, dumps are dated | **yes** | **yes** | **yes** | **yes** (derived) | no | partial | **yes** | statements about kinds of things; part-whole and taxonomy | the house part list mixes regional items (Batalan, Hashti, Sirong, majlis) and unlabelled Q-numbers; label collisions ("House M.D."); **"home" does not resolve to the house item** - it returns a family name, a song and an album |
| **BOT** (Building Topology Ontology, W3C LBD CG) | Creative Commons Attribution (stated in the document) | **yes, with attribution** | yes, one small TTL | version IRI in the document | no | no | no | no | **yes** | no | no | schema-level topology relations for buildings | a schema, not facts: it defines `hostsElement`, `hasStorey`, `containsElement`, `adjacentElement`, and states nothing about what a dwelling has |
| **Wikipedia** (REST summary) | CC BY-SA 4.0 | yes, but **share-alike**: a pack quoting it must be licensed alike | yes, dated dumps | per-revision id, returned with each summary | - | - | - | **yes** | - | **yes** | **yes** | encyclopaedic prose | prose, not statements: a person must turn a lead sentence into a claim; pin the revision |
| **ConceptNet** | CC BY-SA 4.0 (+ per-source terms) | share-alike | yes, dumps | 5.7.0 (2019) | **not qualified** | | | | | | | commonsense edges | **the API failed on both dated attempts** (2026-09-12: 502; 2026-09-13: 0 of 5 calls). Published studies also report ~15.5% of assertions judged false or vague, and few part-whole edges |
| **OpenStreetMap** (taginfo) | ODbL 1.0 | share-alike (ODbL) | yes, planet dumps | live, snapshots dated | no | no | no | no | no | no | no | tags on real buildings (`building:levels` used 42.7 M times) | describes instances, not what a kind of thing must have; no hosting, circulation or load-path tag |
| **IFC 4.3** (buildingSMART / ISO 16739-1) | specification text **CC BY-ND 4.0** | **no - derivatives forbidden** | read only | IFC4.3 ADD2 | yes | yes | yes | yes | yes | yes | yes | the industry schema; it states every fact NEXA needs | **disqualified as a pack source by its licence**, before coverage matters. It stays a citation in evaluation truth, where NEXA quotes nothing and only cites |
| **WordNet 3.1** | WordNet 3.0 licence (permissive) | yes | needs a local copy - **not on this machine** | dated releases | likely | likely | likely | no | no | no | no | lexical meronymy | not probed: no public JSON API, and taking a local copy is a download this study may not make. It would only add F1 to F3, which Wikidata already covers under CC0 |
| **Brick Schema** | BSD 3-clause | yes | yes, small TTL | 1.3, dated | no | no | no | no | no | no | no | spaces, equipment, sensor points | no door, window, wall, stair or load path: it cannot supply any missing fact |

Measured evidence for the cells that matter:

- **F1 to F3, Wikidata**: `Q3947` (house) `P527`/`P361` returns wall, roof, door, window, floor, room, basement, attic and others.
- **F4, Wikidata (derived)**: `Q12511` (stairs) `P361` → **building**; `Q3947` (house) `P279` → **building**. So "a staircase is part of a
  building" reaches a house through the subclass. Wikidata never says a multi-storey dwelling *needs* one; the derivation
  is NEXA's, and must be recorded as `derived` provenance with both claim ids, not as a retrieved fact.
- **F5, BOT**: `bot:hostsElement` is exactly "an element hosts another element" (a wall hosts a window) - the hosting
  relation NEXA needs, under a permissive licence.
- **F6**: Wikidata's CC0 description of `Q12511` says "construction designed to bridge a large vertical distance by
  dividing it into steps" and of `Q831691` (storey) "level part of a building that could be used by people": together
  they state vertical bridging inside a building, **but not "connects two storeys" in those words**. Wikipedia's lead
  for *Stairs* (rev 1372969588) states the connection directly, under share-alike.
- **F7, Wikidata (CC0)**: the description of `Q191360` (foundation) is "lowest structural element of a building or
  construction, **transferring loads from the structure to the ground**". That is F7 stated in a CC0 source. Wikipedia's
  *Foundation (engineering)* (rev 1368412007) says the same under share-alike. (`Load_path` has no Wikipedia page: 404.)

## 2. Verdict: which sources may build a distributable local pack

| Verdict | Sources |
|---|---|
| **Usable, no conditions** | Wikidata (CC0) |
| **Usable, attribution only** | BOT (CC BY) |
| Usable only if the pack itself is share-alike | Wikipedia, ConceptNet, OpenStreetMap |
| **Disqualified for ingestion** | IFC 4.3 (no derivatives) - citation only, in evaluation truth |
| Not needed | WordNet (adds nothing Wikidata lacks, and would need a download), Brick (no relevant facts) |

**Wikidata + BOT alone cover F1, F2, F3, F5 and F7 outright, and F4 by a recorded derivation.** Only F6 - the exact
words "a staircase connects two storeys" - is unavailable from a CC0 or CC-BY source; it is stated plainly only in
share-alike prose or in the no-derivatives specification.

## 3. What N7A.3 will build from this, and the one open question

Provisional composition of `dwelling-pack v1`, by declared competence, each claim carrying source, version, hash,
licence, retrieval date, applicability and confidence:

| Claim | Source | Licence | Competence declared |
|---|---|---|---|
| dwelling (house) has part: wall, roof, door, window, floor | Wikidata Q3947 P527/P361 | CC0 | part_whole, taxonomy_only |
| house is a subclass of building | Wikidata Q3947 P279 | CC0 | taxonomy_only |
| stairs are part of a building | Wikidata Q12511 P361 | CC0 | part_whole |
| a foundation transfers loads from the structure to the ground | Wikidata Q191360 (description) | CC0 | structural |
| an element hosts another element (a wall hosts a window) | BOT `bot:hostsElement` | CC BY | structural |
| a building has storeys; storeys are ordered | BOT `bot:hasStorey` | CC BY | spatial |
| aliases: home, house, dwelling, residence | **not yet sourced** - Wikidata does not resolve "home" to the house item | - | - |

Two things are still unsettled, and both are narrow:

1. **The alias "home" → "house".** The frozen prompt says *home*; Wikidata's search for "home" returns a family name,
   a song and an album. An alias needs its own cited statement. Candidates to check in N7A.3: Wikidata `Q3947`'s own
   `also known as` list (CC0, one query), and Wiktionary (CC BY-SA). This is the difference between the pack answering
   the frozen prompt and staying silent, as it did in the N4 integration run.
2. **F6 in exact words.** Three options, in order of my preference: (a) derive it - "stairs are part of a building"
   (CC0) plus "a building has storeys" (BOT) plus NEXA's own rule "circulation between storeys is required when a
   building has two or more", recorded as `derived` with its inputs, which keeps the pack CC0/CC-BY; (b) quote
   Wikipedia and license the pack CC BY-SA; (c) leave F6 unsupported, in which case the frozen home's staircase
   criterion can never pass on knowledge alone.

Nothing here needs an owner decision to continue: N7A.3 can build the CC0 + CC-BY pack and take option (a), which is
the path that keeps the pack unencumbered. The owner is told, not asked, and may overrule.

## 4. Rules this study obeyed

- Read-only: five sources probed over public interfaces, 12 calls, every raw response kept and dated.
- No dataset downloaded, no pack built, nothing written under `assets/`.
- The machine was checked first; nothing usable was already present.
- A source is judged on its licence **before** its coverage: IFC states every fact and is still disqualified.
- Coverage was measured, not assumed; where a probe failed (ConceptNet) the row says "not qualified", not "no".
- Two overstatements in my own probe were found and corrected before this matrix was written: BOT was credited with
  facts it does not state (it supplies vocabulary), and F4/F6 were re-tested against the actual statements.
