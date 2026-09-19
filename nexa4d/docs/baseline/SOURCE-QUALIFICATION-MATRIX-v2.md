# Source Qualification Matrix v2 (N7A.2R)

Date 2026-09-13, evening. **This supersedes `SOURCE-QUALIFICATION-MATRIX-v1.md`, which is withdrawn.** v1 was not
withdrawn because its measurements were wrong. The measurements stand, and the raw responses are unchanged in
`builds/logs/source-study/20260913-184941/` and `20260913-184718/`. It is withdrawn because it drew the wrong kind of
conclusion from them: it read statements that say *what some things have* as statements about *what every thing must
have*, and a knowledge pack built on that reading would have failed correct answers.

No new retrieval was performed for v2. Every correction below is read off evidence already on disk.

## 1. What v1 got wrong

| # | v1 said | What the evidence actually supports |
|---|---|---|
| 1 | Wikidata "covers" F1, F2, F3 — a dwelling has walls, a door, windows | Wikidata states that *a house has* these parts. That is existential or typical. It never states that a dwelling **must** have them. It may propose parts; it may not fail an answer that lacks one |
| 2 | F4 is covered "by derivation": stairs are part of a building, a house is a building, therefore a multi-storey house requires stairs | **Logically invalid.** The same property on `Q12511` also lists **park**, **street** and **stairwell** (evidence below). "Stairs are part of a park" plainly does not mean every park requires stairs. An existential premise cannot yield a universal conclusion |
| 3 | BOT supplies F5, "a door or window is hosted by a wall" | BOT defines a **relation**. It says what `hasSubElement` means; it states nothing about dwellings. Vocabulary is not evidence about a kind of thing |
| 4 | Cited `bot:hostsElement` as the relation to use | That term is **`owl:deprecated true`** in the version retrieved. The live term is `bot:hasSubElement`, and its meaning is **not** the one v1 assumed |
| 5 | Treated the licence on a source's page as the licence of everything reachable from it | A licence attaches to the evidence item. A worked example or dataset published beside a vocabulary can carry its own, stricter terms |
| 6 | Implied grounded knowledge explains the N7 failure | It explains part of it. **Latency is a separate cause** and is now the separate **N7P** track. Knowledge work must not be credited with fixing it |

## 2. The classification this checkpoint introduces

A source is no longer asked only *does it state the fact*. It is asked **what kind of statement it makes**, because the
kind decides what the statement may do. The classes are in `libs/knowledge/include/nexa/knowledge/claims.hpp`
(`ClaimClass`) and are enforced at load, not by convention.

| Class | Example | May propose a part to the model | May fail an answer that lacks it |
|---|---|---|---|
| `lexical_alias` | "a home is a house" | yes | no |
| `taxonomy` | "a house is a building" | yes | no |
| `candidate_component` | "a house has a door" | **yes** | **no** |
| `predicate_definition` | "`hasSubElement` relates two elements" | no — it describes no thing | no |
| `observed_assertion` | "this building has three storeys" | yes | no |
| `normative_requirement` | "a usable upper level requires a circulation connection" | yes | **yes, and only this class** |
| `provider_policy` | a rule NEXA's own capability imposes, labelled as NEXA's | yes | yes, as NEXA's rule, never as external knowledge |
| `provider_default` | "fill a vertical-circulation slot with a staircase" | yes | no |
| `derived_inference` | anything NEXA concluded | yes | **no**, and never stronger than its weakest premise |

Two rules carry most of the weight, and both are tested:

- **`isExistential`**: a `candidate_component` or an `observed_assertion` can never become a requirement, and an
  inference with such a premise inherits that ceiling (`InferenceRecord::strength()`).
- **A `normative_requirement` must name its `basis`** — the standard, code or rule that makes it normative — or it is
  refused at load with that reason.

## 3. The matrix, by claim class

Coverage is no longer a tick. Each cell says **what class of claim the source can supply**, which is what decides
whether it may propose or require.

| Source | Version pinned | Licence, as the artefact states it | Ingestible | Classes it can supply | What it can never supply |
|---|---|---|---|---|---|
| **Wikidata** | live API; each probe dated | CC0 1.0 | **yes, unconditional** | `taxonomy`, `candidate_component`, some `lexical_alias` | any requirement; any relation between two parts; any dimension |
| **BOT** (Building Topology Ontology) | **0.3.2**, `owl:versionIRI <https://w3id.org/bot-0.3.2>`, modified 2020-07-31 | **CC BY 1.0**, `dcterms:license <https://creativecommons.org/licenses/by/1.0/>` | yes, with attribution | `predicate_definition` **only** | any fact about a dwelling. It is a vocabulary |
| **Wikipedia** | per-revision id | CC BY-SA 4.0 | only if the pack is share-alike | `taxonomy`, `candidate_component`; prose a person must turn into a claim | a requirement, unless the text cites a code |
| **ConceptNet** | 5.7.0 | CC BY-SA 4.0 + per-source terms | **not qualified** | — | — the API failed on both dated attempts (2026-09-12 HTTP 502; 2026-09-13 0 of 5 calls) |
| **OpenStreetMap** (taginfo) | live, dated | ODbL 1.0 | share-alike | `observed_assertion` about real buildings | anything about a kind of thing |
| **IFC 4.3** | IFC4.3 ADD2 | specification text **CC BY-ND 4.0** | **no — derivatives forbidden** | — | — it may be **cited** in evaluation truth, never ingested, never quoted into a pack |
| **WordNet 3.1** | dated releases | permissive | would need a local copy (a download, not taken) | `candidate_component` (lexical meronymy) | adds nothing Wikidata does not already give under CC0 |
| **Brick Schema** | 1.3 | BSD 3-clause | yes | `predicate_definition` for spaces and equipment | no door, window, wall, stair or load path |

### The BOT correction, from the retrieved file

`builds/logs/source-study/20260913-184941/bot-ontology.raw`, lines 44, 67, 216–220, 520–521, 1082–1089:

- `owl:versionInfo "0.3.2"`, `owl:versionIRI <https://w3id.org/bot-0.3.2>`.
- `dcterms:license <https://creativecommons.org/licenses/by/1.0/>` — CC BY 1.0, attribution required.
- `bot:hasSubElement a owl:ObjectProperty ; rdfs:domain bot:Element ; rdfs:range bot:Element ; vs:term_status "stable"`.
- Its English comment: *"Relation between two building elements, either one element hosting another (e.g. a wall hosts
  a window) **or a subcomposition** of a building element into smaller parts (e.g. an air handling unit has as a part a
  fan)."* The term therefore **conflates hosting with subcomposition**. It cannot by itself tell NEXA that a window is
  *hosted by* a wall rather than *a part of* one — which is precisely the distinction the home gate turns on.
- `bot:hostsElement a owl:ObjectProperty ; owl:deprecated true ; rdfs:seeAlso bot:hasSubElement`, with the comment
  *"This property is DEPRECATED, use bot:hasSubElement instead"*. v1 cited the deprecated term.

**Consequence:** BOT gives NEXA a vocabulary term and a citation for the idea of element-to-element hosting. It does not
give NEXA the fact that a door is hosted by a wall. That fact currently has **no qualified external source**.

### The staircase correction, from the retrieved file

`builds/logs/source-study/20260913-184941/wikidata-stairs.raw`, `Q12511` (stairs):

| Property | Value |
|---|---|
| P361 part of | **park** (Q22698) |
| P361 part of | **building** (Q41176) |
| P361 part of | **street** (Q79007) |
| P361 part of | **stairwell** (Q2451751) |

The same property that v1 used to prove "a house requires stairs" also says stairs are part of a park and part of a
street. Read as a requirement it would demand a staircase in every park. It is a list of places stairs are found. The
derivation is withdrawn, and the negative test
`R4_an_inference_from_an_existential_premise_can_never_be_a_universal_requirement` freezes this exact inference as one
the system must refuse.

**What replaces it.** The thing NEXA actually needs is not "a house has stairs". It is:

| | Statement | Class | Whose it is |
|---|---|---|---|
| Requirement | a level a person is meant to use, above the level they enter on, needs a circulation connection to it | `provider_policy` | **NEXA's own rule**, declared by the storey-stack capability and labelled as NEXA's, never presented as retrieved knowledge |
| Default | fill an unfilled vertical-circulation slot with a staircase | `provider_default` | NEXA's, and overridable by the user or by a better-provenance source |
| Candidate | stairs are a thing found in buildings | `candidate_component` | Wikidata, CC0 |

This keeps the requirement honest: NEXA states its own rule in its own name, and does not borrow authority from a
source that never made the claim.

### The alias, honestly

The frozen prompt says **home**. From `wikidata-Q3947-aliases.raw`, the CC0 English aliases of `Q3947` (house) are
exactly **`accommodation`** and **`living house`**. "home" is not among them, and
`wikidata-home-search.raw` resolves "home" to a **family name** first. So:

- The alias home → house is **not sourced**. Until it is, it is a NEXA `lexical_alias` carrying NEXA's own name as its
  origin, not Wikidata's. It may propose; it may not require.
- The candidates to source it properly (Wiktionary, CC BY-SA; or a WordNet copy) are a retrieval decision, not part of
  this checkpoint.

### Load path, separated from structural verification

`Q191360` (foundation), CC0 description: *"lowest structural element of a building or construction, transferring loads
from the structure to the ground"*. That is a **definition of what a foundation is for**. It is `taxonomy`-class. It
does **not** establish that any particular design's loads reach the ground, and it may never settle a structural check.
Verifying a load path is engineering, and belongs to the completion-level work of N7A.5, not to retrieval.

## 4. What a pack may contain after this checkpoint

| Content | Class | Source | Licence |
|---|---|---|---|
| house is a subclass of building, built structure | `taxonomy` | Wikidata Q3947 P279 | CC0 |
| a house has: wall, roof, door, window, floor, room, … | `candidate_component` | Wikidata Q3947 P527/P361 | CC0 |
| stairs are found in buildings, parks, streets, stairwells | `candidate_component` | Wikidata Q12511 P361 | CC0 |
| a foundation transfers loads from the structure to the ground | `taxonomy` | Wikidata Q191360 description | CC0 |
| `hasSubElement` relates two elements, either hosting or subcomposition | `predicate_definition` | BOT 0.3.2 | CC BY 1.0 (attribution in the pack) |
| aliases of house: accommodation, living house | `lexical_alias` | Wikidata Q3947 | CC0 |
| home → house | `lexical_alias` | **NEXA, unsourced**, declared as NEXA's | — |

**Nothing in that table can make the home construction gate pass.** Every row either proposes or defines. That is the
intended result, and it is the exit condition of N7A.2R: the pack helps the model answer, and the gate still judges the
answer. Requirements come from NEXA's declared provider policies, in NEXA's own name, or from a source that states a
norm and names its basis. None is present today.

## 5. Exit gates, and how each is met

| Gate | Met by |
|---|---|
| No existential statement becomes a universal requirement | `mayRaiseRequirement()` admits only `normative_requirement`; `EvidenceBundle::externalComponents()` filters on it; tests R1, W4, W7, control `F_a_candidate_can_never_settle_a_completeness_gate` |
| The invalid staircase inference is corrected | The derivation is withdrawn above and frozen as failing test R4; replaced by a `provider_policy` + `provider_default` pair |
| BOT vocabulary is not dwelling evidence | `predicate_definition` carrying a subject is **refused at load**; test R3 |
| BOT version and predicate semantics pinned | 0.3.2 / CC BY 1.0 / `hasSubElement` stable, `hostsElement` deprecated, hosting-vs-subcomposition conflation recorded above |
| Evidence items keep their own licence | `normalize()` prefers `RawClaim::evidence_licence` over the descriptor's; test R5 |
| Aliases have explicit sources | The two CC0 aliases are cited; home → house is marked unsourced and attributed to NEXA |
| Load-path knowledge separated from structural verification | Section 3, last subsection; the foundation description is `taxonomy` and settles no check |
| Latency removed from the knowledge story | Section 1, row 6; latency is the separate N7P track |

## 6. Rules this revision obeyed

- Nothing was re-fetched, and no evidence file was edited. Every correction is read from the responses saved on
  2026-09-13 at 18:47 and 18:49.
- No claim is made about a document that was not retrieved. In particular, v1's suggestion that example data published
  beside BOT carries separate licensing is **not asserted here**: the file retrieved is the TTL vocabulary, it contains
  no example dataset, and its own licence line is the only one read. The evidence-level licence rule is implemented and
  tested as a mechanism; applying it to any particular page needs that page retrieved first.
- No knowledge pack was built, and no source was downloaded.
- The tests were written to fail first, then the semantics changed. The one test that failed on the first run failed
  because **my assertion** was wrong, not the code; it is recorded in the N7A.2R record rather than quietly amended.
