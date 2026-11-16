# NEXA: generic reading, knowledge and design - architecture (revision 2, 2026-11-16)

**Status.** The owner approved the direction and the separation of the three problems (Requirement 10), and did not
approve implementation of problems 2 and 3. This revision answers the owner's seven points. Nothing in sections 3 to
6 exists. Nothing here changes building-generation code or runtime behaviour. Requirements 9 and 10 are in
`docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md`.

**How facts are marked in this document**

| Mark | Means |
|---|---|
| **[S doc p]** | source-backed: the words are on that page of a document on this machine (document ids as in `machine-learning/knowledge/sources-manifest.json`) |
| **[C]** | calculated: the calculation is shown beside it, from [S] or [A] inputs |
| **[A]** | an illustrative assumption made by the agent for this document; not knowledge |
| **[U]** | unknown: not read, or not on the machine |
| **[G]** | a knowledge gap: no source on the machine covers it |

Revision 1 of this document presented a conflict in scenario S7 as a fact without a calculation. Section 7 shows the
calculation; it does not support that conflict (mistake 272).

## 0. The three problems

| Problem | Input | Output | Tested by |
|---|---|---|---|
| 1. Reading | a page | claims, each tied to the exact words it rests on | pages whose right answers are written before the run |
| 2. Representation | accepted claims | records that any building can query | queries whose right results are written first |
| 3. Design and decision | a request + the records | a proposal with alternatives, assumptions, approvals, a validation status | briefs of materially different buildings, answers written first |

## 1. Where things stand

### 1.1 Implemented and tested

| What | Test evidence | Limits |
|---|---|---|
| 54 documents with records (issuer, address, date) | resources tool check: 395 files, 395 records, 0 problems (2026-11-16, run for this document) | a record says where a file came from, not whether it is right |
| Text from PDF pages, scanned pages (recognition with page picture and confidence) and web pages: 7,851 passages | extraction ran on all 54; six scanned digests at mean confidence 87 to 94 | recognition accuracy not measured against the pictures |
| Source standing, country, region, year, and the source's own words on its standing | in the manifest, read from each document's pages where read | several say "not read from this document" |
| Model-free checks of the reading tool | 18 hand-made statements and 8 order-of-authority cases sorted as expected | written by the author of the checks: development examples only |

### 1.2 Implemented, tested on too little

| What | State |
|---|---|
| Reading tool with NEXA's 7B model (`machine-learning/knowledge/tools/read_statements.py`) | test set 1 (24 cases) running since 14:35; it is a development set (mistake 266). Its automatic judge only catches the wrong statements its cases list; every other accepted statement must be read by a person |
| 558 definitions from 7 documents (`builds/knowledge/component-list-from-documents.md`) | found by written form; not checked statement by statement |

### 1.3 NEXA's design today (code read 2026-11-16 morning, not re-read)

A gate of 9 fixed checks with word lists (`storey_envelope.hpp`); a failed check makes a question
(`open_questions.hpp`); parts added from 72 Wikidata names (`completion.hpp`); adoption all or nothing
(`planning_service.hpp`). No alternatives, no classification of assumptions, 71 statements loaded whole.

### 1.4 Unproven

Everything in sections 2 to 7.

## 2. Problem 1: reading

### 2.1 Claims tied to their own words

1. The exact passage is kept with its page, the opening of its list or clause, the qualifying sentences that follow
   (Note, Provided, However), table titles, starred notes, references, and for scans the page picture and confidence.
2. A statement is a set of **claims**. Claim shapes: *property* (subject, property, bound, value, unit); *relation*
   (subject, relation, object); *definition* (term, meaning); *method* (action, way); *existence or count*. Each claim
   carries polarity (affirmed or negated), nature (requirement, prohibition, recommendation, permission, fact,
   definition, principle, method, example, usual practice, opinion), condition, exceptions, and the exact words it
   cites.
3. Each claim is checked against its own cited words without a model wherever the words allow: present on the page;
   number, unit and bound present and agreeing; polarity agreeing with the negation words; nature agreeing with the
   force words; subject and property named in the words or their clause, list or table heading; a condition that is
   not the source's exception; low-confidence recognised numbers held uncertain.
4. Paraphrase only through a recorded mapping (3.2): a normalized term is allowed when the concept vocabulary links it
   to the source's word with a cited definition or synonym.
5. The model judges each claim against its cited words; it can make a claim uncertain or rejected; it can never
   accept one alone.
6. The tool writes the normalized statement from the accepted claims. The model's free sentence is never knowledge.

### 2.2 Independent test: frozen tool, thresholds set first, precision and recall by category

**Order of work.**
1. The claim-level change above is built and run on test set 1 (development set) only.
2. **Freeze**: the sha256 of `read_statements.py`, `reading-policy.json`, `extract_text.py`, `build_passages.py`,
   `passages.jsonl`, the manifest and the model file are written into a freeze record. Any later change of any of
   them voids the independent result.
3. Candidate pages are listed per cell of the coverage matrix by a script with a fixed seed, from features it detects,
   excluding every page used or opened during development; cases are drawn.
4. The right answers (every claim a careful reader finds about the case's subject, and what must never be accepted)
   are written from whole pages before the run, and their checksum is added to the freeze record.
5. The run; then a person reads every accepted claim against its page.

**Coverage matrix** (each value at least two cases; about 45 cases; about 4 hours of the model)

| Dimension | Values |
|---|---|
| Nature | requirement, prohibition, recommendation, permission, definition, fact or measurement, principle, method, example, usual practice, opinion, page with nothing on the subject |
| Source structure | prose clause; numbered list with lettered items; definitions list; table; diagram labels or caption; question-and-answer guidance; textbook lesson; glossary; cost table; scan; web page |
| Domain | each of the 16 domains at least once |
| Building type in the text | dwelling, group housing, educational, institutional, mercantile, industrial or storage, any building |
| Authority | law of two places, model code, government guidance, technical publication, textbook, worked examples, foreign official guidance, historical (asked for) |
| Difficulty | a condition; two or more exceptions; a cross-reference; a derived value; feet and inches; a range; a negation; differing sources; an outdated edition; a low-confidence recognised number |

**Measures** (claims, not statements)
- Precision = accepted claims that a person confirms correct / all accepted claims.
- Recall = right-answer claims present among accepted claims / all right-answer claims.
- Also reported: recall counting the uncertain pile; claims rejected that were right; time per case.
- Each measure overall and for every value of every dimension of the matrix.

**Pass thresholds, fixed now, before any independent page is read** (proposed by the agent; the owner may change them
before the run, never after):
- Precision 100 percent: not one wrong claim accepted, overall or in any category.
- Recall at least 50 percent overall.
- Recall at least 30 percent in every category value that has 5 or more right claims; values with fewer are reported
  and not judged.
- A category value below its threshold is a failure of that category, reported as such, even when the overall passes.

## 3. Problem 2: the knowledge representation

### 3.1 Relations kept apart

| Relation | Between | Meaning | Inherited? | Example |
|---|---|---|---|---|
| **is a kind of** | concept, concept | every X is a Y; whatever holds for Y holds for X unless a more specific record says otherwise | yes, downward | kitchen is a kind of room; window is a kind of opening; parapet is a kind of wall [S in-dl-ubbl-2016 p13: "Parapet: A low wall or railing ..."] |
| **is part of** | concept, concept, through a **composition record** | an X contains Ys, with a count and the conditions under which it does; it is knowledge with a source and a nature, not a bare edge | the composition of a whole applies to its kinds | "dwelling unit means an independent housing unit with facilities for living, cooking and sanitary requirements" [S in-od-pbs-2020 p6] |
| **depends on** | variable or record, variable or record | to know the value or applicability of X one needs Y; computed from the expressions and conditions of records | no | the kitchen's opening area depends on the kitchen's floor area [S in-dl-ubbl-2016 p55]; the permitted floor area depends on the plot area band [S in-dl-ubbl-2016 p153] |
| **connects to** (and adjacent to, opens into, above, rests on, serves) | element, element, in a design | a spatial or functional relation between instances of a design; constraints require or forbid it; options create it | no | habitable rooms open to the external air or an open verandah [S in-dl-ubbl-2016 p67] |
| **is made of** | element concept, material concept | composition by material | no | "Masonry: An assemblage of masonry units properly bound together by mortar" [S in-mbbl p27] |
| **is realised by** | concept, option record | a way of providing the concept | no | a building's structure is realised by load-bearing walls or an RCC frame [S Odisha plinth-area rates, two structure columns] |

### 3.2 Data structures (JSON; every field name here is generic)

**Concept**
```json
{"id": "parapet", "kind_of": ["wall"], "names": [{"word": "parapet", "source": "in-dl-ubbl-2016 p13"}],
 "definitions": [{"text": "A low wall or railing built along the edge of a roof or a floor.", "source": "in-dl-ubbl-2016 p13"}],
 "maps_from": [{"word": "parapet wall", "source": "in-mbbl p73"}],
 "professional_check": false}
```

**Source** (exists today in the manifest, fields named as there)
```json
{"id": "in-dl-ubbl-2016", "standing": "law", "country": "India", "region": "Delhi", "year": 2016,
 "status": "amendments to 12 February 2020; later ones not checked",
 "standing_in_its_own_words": "page 6: made under Section 57 of the Delhi Development Act 1957"}
```

**Composition record**
```json
{"id": "comp-001", "kind": "composition", "whole": "dwelling unit", "part": "space for cooking",
 "count": {"min": 1, "max": null}, "applies_when": "TRUE", "except_when": [],
 "nature": "definition", "evidence": [{"source": "in-od-pbs-2020", "page": 6, "words": "\"dwelling unit\" means an independent housing unit with facilities for living, cooking and sanitary requirements"}],
 "uncertainty": []}
```

**Constraint record** (the expression language is in 4.3)
```json
{"id": "con-017", "kind": "constraint", "subject": {"concept": "opening", "of": {"concept": "room", "where": "use = 'cooking'"}},
 "constrains": "sum(area(openings opening directly to an open space))",
 "bound": ">=", "value": "max(1.0 m2, 0.1 * floor_area(of))",
 "applies_when": "place.region = 'Delhi'",
 "except_when": [{"when": "of.ventilation = 'mechanical'", "effect": "lift the part 'not into a shaft'"}],
 "also": [{"constrains": "opens_into(opening, shaft)", "bound": "=", "value": "false"}],
 "nature": "requirement", "evidence": [{"source": "in-dl-ubbl-2016", "page": 55, "words": "c. At least a window not less than 1.0 sq.m or one tenth of the floor area whichever is more ..."}],
 "uncertainty": []}
```

**Table record** (real table: Delhi plotted housing [S in-dl-ubbl-2016 p153])
```json
{"id": "tab-dl-plotted", "inputs": [{"name": "plot_area", "unit": "m2"}],
 "rows": [{"plot_area": "(-inf, 32)", "coverage_pct": 90, "far": 350, "dwelling_units": 3},
          {"plot_area": "(32, 50]",   "coverage_pct": 90, "far": 350, "dwelling_units": 3},
          {"plot_area": "(50, 100]",  "coverage_pct": 90, "far": 350, "dwelling_units": 4},
          {"plot_area": "(100, 250]", "coverage_pct": 75, "far": 300, "dwelling_units": 4},
          {"plot_area": "(250, 750]", "coverage_pct": 75, "far": 225, "dwelling_units": 6}],
 "row_notes": [{"marks": "*", "text": "100% ground coverage ... for regularization of construction, already existing as on 22.09.06", "applies_when": "existing construction before 2006-09-22"}],
 "boundary_rule": "as printed: 'Above a to b' read as (a, b]", "evidence": [{"source": "in-dl-ubbl-2016", "page": 153}],
 "uncertainty": ["the boundary reading '(a, b]' is the agent's [A]"]}
```

**Option record**
```json
{"id": "opt-structure-lbw", "kind": "option", "realises": "building structure", "name": "load-bearing walls",
 "applies_when": "TRUE",
 "prerequisites": [{"needs": "storeys <= 2 when the bricks' strength is not good", "nature": "recommendation",
                    "evidence": "in-hbd-05 p4: \"It is advisable to construct load bearing walls for upto two storeys only if the strength of the bricks is not good (say less than 70 Kg/cm2)\"",
                    "uncertainty": "the page is a scan; \"Kg/cm2\" was read with confidence 34: held uncertain until the picture is checked"},
                   {"needs": "a horizontal band at lintel level where earthquake design applies", "nature": "principle", "evidence": "in-eq-tips-2015 p35"}],
 "incompatible_with": [{"choice": "a ground floor carrying three storeys, when costed from the Odisha 2024 table", "why": "the table gives no load-bearing rate for it [S Odisha plinth-area rates p4, as recorded in the price book]"}],
 "brings_parts": [{"part": "horizontal band", "when": "seismic_zone in ['III','IV','V']"}],
 "trade_offs": [{"criterion": "cost per m2, one storey, residential, Odisha 2024", "value": 15182, "unit": "INR/m2", "evidence": "Odisha plinth-area rates p4"},
                {"criterion": "cost per m2, one storey, residential, Odisha 2024, RCC frame (for comparison)", "value": 16613, "unit": "INR/m2", "evidence": "same table"}],
 "uncertainty": ["the zone mapping of bands is a reading of the principle, not a code clause [A]"]}
```
- **Prerequisites** are conditions that must hold for the option to be feasible (become constraints when it is
  chosen). **Incompatibilities** are combinations with other choices that are infeasible (become "nogoods" for the
  search). **Parts it brings** join the design only when the option is chosen. **Trade-offs** are criterion values
  with their sources; they are compared, never added up as rules.

**Case record** (real: Pahal [S in-pahal p23])
```json
{"id": "case-pahal-as-b-01", "kind": "case", "context": {"region": "Assam", "zone": "B", "type": "rural house"},
 "facts": [{"what": "cost of the house", "value": 137472, "unit": "INR"}, {"what": "cost of the open platform", "value": 4168, "unit": "INR"},
           {"what": "window frame section", "value": "4 x 3", "unit": "inch"}],
 "evidence": [{"source": "in-pahal", "page": 23}], "year": "not printed on the page read [U]"}
```

**How a worked example never becomes a rule**
1. By type: a statement whose nature is "example" can only be written as a case record. A case record has no bound,
   no `applies_when` and no `except_when`, so the evaluator cannot evaluate it; the constraint index never holds it.
2. By use: a case is used only (a) for a default value, labelled "from example case-pahal-as-b-01", always a
   provisional assumption; (b) to compare a proposal with like buildings (cost per m2 range); (c) as a starting
   alternative. Never in validation.
3. By count: many cases agreeing never create a constraint. At most they give a statistic labelled "usual in N cases"
   with nature "usual practice", which is advice.

### 3.3 Force is decided at use

force(record, project) from three separate facts:
- the statement's nature (requirement, recommendation, ...);
- the source's standing (law, model code, government guidance, technical publication, textbook, worked examples, historical);
- whether the source is in force at the project's place and date (region match; adoption, e.g. "NBC 2016 binds only
  where a local body adopts it" [S in-ndma-eq-guidelines p26]; status and edition).

| Nature × standing | in force at the place | not in force at the place |
|---|---|---|
| requirement or prohibition × law | **binding** | advice from elsewhere |
| requirement × model code or national standard | binding only where adopted; otherwise advice | advice |
| recommendation, usual practice, principle × any | advice (weight by standing) | advice from elsewhere |
| fact, principle × technical, scientific | general knowledge, unless a source of the place says otherwise | same |
| example | never force; case only | case only |

## 4. Problem 3: the design and decision mechanism

### 4.1 Data structures of a project

```text
RequirementModel
  facts:  [ {property or concept, value, origin: stated | inferred | unknown, words: the customer's words} ]
  wants:  [ {concept, count, size, priority: stated | inferred} ]          e.g. 4 x bedroom, car parking
  limits: [ {what, bound, value} ]                                           e.g. budget <= 20 lakh
Context
  values for context properties (place, plot area, seismic zone ...), each with origin: stated | derived | assumed | unknown
DesignGraph
  instances: [ {id, concept, part_of, because: record id, conditional_on: condition or null, origin} ]
  variables: [ {id, of: instance, property or choice, domain: interval | set | options, because: [record ids], class} ]
  edges:     depends_on (variable -> variable), conditional (instance -> variable condition)
Candidate
  assignment of every variable; geometry (when laid out); evaluation: per record {result: true | false | unknown, margin, trace}
```

### 4.2 Discovering components, spaces, relations and decisions

There is no list of components or decisions in code. They come from the request and from composition, constraint and
option records, whose subjects are concepts and whose conditions are data.

```text
discover(request):
  context  <- context values stated or derived from the request
  pending  <- one instance for each building type in the request, and one for each part the customer named
              (a word the vocabulary does not know becomes "unrecognised: <words>", kept as stated, reported as a gap)
  while pending is not empty and the graph is below its size limit:
    i <- pending.pop()
    for each composition record r whose whole is i.concept or a concept i.concept is a kind of:
        a <- applies(r.applies_when, context, graph)            # true | false | unknown (three-valued)
        if a = false: continue
        n <- count variable for (i, r.part) with domain r.count (fixed when min = max)
        add min(n) instances of r.part, part_of i, because r, conditional_on (a = unknown ? r.applies_when : null)
        push them to pending
        for each context property the condition mentions whose value is unknown: add a context variable, because r
    for each constraint record r whose subject is i.concept or a concept it is a kind of:
        add a variable (i, the property or relation r constrains), because r
        for each property r's value or condition refers to: add a depends_on edge
        for each unknown context property in r's conditions and exceptions: add a context variable
    let O <- option records that realise i.concept or a concept it is a kind of, and do not apply false
    if O is not empty:
        add a choice variable (i, realisation) with domain O
        for each o in O, for each part o brings: add it conditional_on (choice = o), push it
  re-run whenever a variable is decided, because a decision can make conditions true or false
  return graph
```

Guards: an instance of a concept is not created inside an instance of the same concept unless a record's count asks
for it (stops endless nesting); a size limit stops a runaway graph and reports it.

**The same procedure on two different buildings**, using records of section 3.2 and 3.5 (the records are illustrative
[A]; their evidence is [S]):

| Step | Dwelling in Delhi | School block, Himalayan town |
|---|---|---|
| seed | dwelling unit (stated) | educational building (stated) [S in-dl-ubbl-2016 p12 defines "educational buildings"; for a non-Delhi place it is a definition only] |
| compositions found | living, cooking, sanitary spaces [S in-od-pbs-2020 p6] | none on the machine [G]: only the parts the customer named (4 classrooms, toilets) |
| constraints found | room sizes (Table 7.1) [S p54], kitchen opening [S p55], light and ventilation [S p67], coverage and floor area ratio [S p153] - applies_when place = Delhi | earthquake principles [S in-eq-tips-2015 p35]; NBC-derived room minimums reported by NDMA for dwellings only [S in-ndma-eq-guidelines p56]: not applicable (type) |
| context variables | storeys (stair records apply only when storeys > 1) | seismic zone (stated "high" by the customer; no zone map [G]) |
| options | structure: load-bearing walls, RCC frame | the same structure options, with the earthquake prerequisites |
| decisions that do not arise | vertical access, unless storeys > 1 is chosen | vertical access (one storey stated) |

The procedure is one; the differences come from the request and the records. Where the records are missing (school
composition), the graph has fewer variables and the gap is reported.

### 4.3 The constraint evaluator

**Generic capabilities (code, written once; know nothing about buildings)**

| Operation | What it does | Example |
|---|---|---|
| Value types | number with unit, interval, boolean, concept reference, set, and **unknown** | 1.0 m2; [1.0 m, 1.2 m]; "unknown" when the plot area is not stated |
| Three-valued logic | and, or, not, implies over true / false / unknown (Kleene) | applies_when with an unknown place gives unknown, never false |
| Comparisons and ranges | =, ≠, <, ≤, >, ≥, within, in set, is a kind of | height within [1.0 m, 1.2 m] |
| Arithmetic and functions | + − × ÷, min, max, round, ceil, piecewise if-then-else, sum and count over instances related to a subject | max(1.0 m2, 0.1 × floor_area(kitchen)) |
| Units | dimension check (length, area, volume, mass, pressure, angle, ratio, money, time); conversion by factors; refuse to compare unlike dimensions; keep the source's unit for display | 20 ft × 30 ft → 6.096 m × 9.144 m = 55.74 m2 |
| Table lookup | select the row whose input conditions hold (with the table's boundary rule), return its output columns; no row → unknown and a gap | plot 55.74 m2 → row (50, 100] → coverage 90 %, FAR 350 |
| Conditional applicability and exceptions | evaluate applies_when, then each except_when and apply its effect (lift, replace value, relax bound) | kitchen opening: the "not into a shaft" part lifted when ventilation is mechanical |
| Dependencies | build the graph of references; evaluate in topological order; detect cycles and report them; on a change, re-evaluate only what depends on it | change of plot area → coverage → footprint → room fit |
| Geometry | from a laid-out design: area, width (least dimension), length, height and clear height, distance between elements, the greatest distance of any point of a space from a set of openings, adjacency (shared wall length), contains, opens into, above and below, reachable (path through doors and stairs), orientation of a wall or opening, slope, setback (least distance of the footprint to each plot edge), coverage (footprint / plot), floor area ratio (sum of floor areas / plot) | "no portion of a room ... more than 7.50 m from the opening" [S in-dl-ubbl-2016 p67] = greatest distance of the room's points from its openings ≤ 7.50 m |
| Conflict detection | for constraints on one quantity: intersect their allowed intervals; empty means conflict. For any set: a minimal conflicting subset by deletion (remove a record; if the rest is satisfiable it belongs to the conflict) | parapet: Delhi 1.0–1.5 m and model bye-laws 1.0–1.2 m intersect at 1.0–1.2 m: no conflict if both are applied |
| Force and conflict resolution | first satisfy all applicable records if their intersection is not empty; otherwise keep the one of higher force at the place, then the more specific; otherwise both are reported and the decision goes to approval | for a Delhi project the model bye-laws are not in force [S in-mbbl p5 "for the guidance of the State Governments"]: Delhi's range governs |
| Trace | every result carries its inputs, records, conversions and table rows | shown in the validation report |

**Knowledge data (never code)**: concepts and their relations; composition, constraint, option, case and rate records;
tables; the words that map to a property ("width", "least dimension"); unit names and factors ("sq.m", "sqm",
"sq. m", "m2", "sq.ft", "ft", "cft", "Kg/cm2"); the order of force between standings; the settings that define a
"large" effect (4.6); which concepts need a professional's check.

A new geometric measure that cannot be written as an expression over the existing ones needs one new generic function
in code. It is named for the measure (for example "least clear width"), never for a building part.

### 4.4 Generating, reducing, evaluating and comparing alternatives

**Kinds of variables**: discrete choices (options, counts, storeys), continuous values (sizes), and layout (where each
space goes). They are never all combined.

```text
alternatives(graph):
  1. PROPAGATE      bounds through numeric constraints (interval propagation) and arc consistency for discrete ones.
                    An empty domain is a conflict: go to RELAX.
  2. RANK           for each variable with more than one value: impact = how far the other domains and the lower
                    bound of cost move when the variable takes each of its values (measured by propagation only, cheap).
                    Strategic variables = those with impact above a setting, at most K (a setting).
  3. SEARCH         depth-first over the strategic variables in order of impact; after each assignment propagate
                    (forward checking). An empty domain prunes the branch and stores the smallest failing part of the
                    assignment as a nogood, so it is never tried again. A branch whose best possible criteria are
                    dominated by an alternative already found is pruned (branch and bound).
                    If the number of complete evaluations would pass a cap (a setting), the search becomes a beam
                    search of width B over the same order.
  4. INNER SOLVE    for each complete strategic assignment: sizes by linear programming (room minimums and maximums,
                    total per floor within the buildable area, the customer's size wishes as objectives); layout by a
                    layout sub-solver given spaces, sizes and relation constraints. A layout failure returns the
                    relations it could not meet; they become a nogood for step 3.
  5. EVALUATE       the evaluator on the whole candidate: every applicable record with result and margin; a criteria
                    vector: cost (quantities x rates), budget fit, each stated wish kept or changed, smallest margin
                    to a binding limit, structural suitability for the hazard (from option trade-offs), daylight and
                    ventilation measures, unknowns count.
  6. REDUCE         keep only candidates that no other candidate beats on every criterion (Pareto set).
  7. CHOOSE         recommended = highest weighted sum of normalised criteria; weights are data; a priority the
                    customer states raises its criterion's weight by a set rule.
  8. DIVERSIFY      start from the recommended; add the Pareto candidate farthest from those chosen, where distance
                    = sum of impact weights of the strategic variables on which two candidates differ, divided by the
                    total; stop at k candidates (a setting) or when the farthest is nearer than d_min (a setting).
                    Candidates that differ only in low-impact variables are never shown as alternatives.
  9. EXPLAIN        for each shown alternative: what differs, how each criterion changes against the recommended,
                    which stated wishes change.
  RELAX (no feasible candidate):
                    find minimal conflicting sets of records and wishes; relaxable members are wishes and advice, never
                    binding law; each smallest set of members that removes all conflicts (a hitting set) is one
                    relaxation; order them by force given up, then stated wishes changed, then cost; each becomes an
                    alternative "if you accept giving up X". This goes to approval.
```

**Why the combinations stay small**: only strategic variables are enumerated (usually storeys, structure, a few
placement and provision choices); sizes are solved, not enumerated; propagation and nogoods remove infeasible
combinations before they are evaluated; the cap and beam search bound the worst case.

**Worked computation on S7** (a 20 × 30 ft plot in Delhi, 4 bedrooms and a car park, Rs 20 lakh)

Inputs:
- plot = 20 ft × 30 ft = 6.096 m × 9.144 m = 55.74 m2 [C]
- Delhi plotted housing, row (50, 100]: coverage 90 %, FAR 350, 4 dwelling units [S in-dl-ubbl-2016 p153]
- setbacks for plots below 100 m2: 0 on all sides [S p154]
- a 2 m × 2 m open courtyard for plots of 50 to 100 m2 [S p154]
- height up to 15 m, or 17.5 m with stilt parking; a stilt under 2.4 m used for parking is not counted in FAR [S p153-154]
- the parking norm starts at plots of 250 m2; nothing is stated for smaller plots [S p154]: the car park is the customer's wish, not a rule
- room minimums for a dwelling unit above 50 m2: habitable 9.5 m2 (a second room 7.5 m2), kitchen 4.5 m2, combined bath and WC 2.8 m2; a garage 14.5 m2 [S p54-55]
- reading of the minimums for 5 habitable rooms (4 bedrooms and a living room): 9.5 + 4 × 7.5 [A]; 2 bath-WC [A]; walls and circulation +20 % [A]; a stair 6 m2 per floor [A]; floor-to-floor 3.0 m [A]
- rates: no Delhi plinth-area rate is on the machine [G]; Odisha 2024 RCC residential and load-bearing rates are used only to illustrate [A, values S Odisha plinth-area rates p4]; GST, services and centages are not included [U]

Calculations [C]:
- greatest footprint = 0.90 × 55.74 = 50.17 m2; the open 5.57 m2 can hold the 4 m2 courtyard
- greatest total floor area = 3.5 × 55.74 = 195.1 m2
- net need = 9.5 + 30.0 + 4.5 + 5.6 = 49.6 m2; with +20 % = 59.5 m2
- strategic variables: storeys {1, 2, 3, 4} (4 × 3.0 = 12 m ≤ 15 m), parking {inside the ground floor, stilt, none}, structure {load-bearing, RCC} → 24 raw combinations
- propagation: 1 storey gives at most 50.17 − 6 = 44.2 m2 < 59.5 → all 1-storey combinations pruned (6)
- 2 storeys with the garage inside: 50.17 − 14.5 − 6 + 50.17 − 6 = 73.8 m2 ≥ 59.5 → feasible
- light: plot depth 9.144 m; with openings on the front and rear walls, no point is farther than 4.57 m from them ≤ 7.50 m [S p67 limit; rear openings are [A]]

Three of the feasible candidates, costed with the illustrative rates [C from A]:

| Candidate | Storeys | Parking | Structure | Area costed | Rate (INR/m2) | Cost before GST and services |
|---|---|---|---|---|---|---|
| a | ground + 1 | inside ground floor | RCC | 2 × 50.17 | 18,045 + 15,559 | 16.9 lakh |
| c | ground + 1 | inside ground floor | load-bearing | 2 × 50.17 | 16,162 + 14,644 | 15.5 lakh |
| b | stilt + 2 | stilt | RCC | 3 × 50.17 | 19,443 + 15,559 + 18,045 | 26.6 lakh |

Reduce: b is dominated on cost and keeps no wish better than a; a and c differ in structure, and their order depends
on structural suitability for Delhi's earthquake zone, which is not on the machine [G]. Diversify: a and c differ only
in structure; b differs in storeys and parking. The result shown would be one recommended plus b as the materially
different alternative, with the structure choice listed as an approval and a professional check. **This is a
computation with illustrative rates and assumed allowances, not a proof that the house fits the budget**: GST,
services, a Delhi rate and a professional's structural check are missing.

### 4.5 Missing information and uncertainty: five distinct states

| State | Defined as | What the system does | Example |
|---|---|---|---|
| **Missing knowledge** | a variable, or an applicability question, for which no record exists | records the gap with what was searched (concepts, domains, places); if a case or usual practice exists, uses it as a provisional assumption; otherwise the variable is "unresolved" | school composition [G]; Delhi plinth-area rate [G] |
| **Missing project information** | a context fact unknown (place, soil, seismic zone, plot size) | assumes a value with its reason (origin "assumed") and marks every record whose force or applicability depended on it | place of S6 |
| **Provisional assumption** | a value chosen or defaulted with a small effect (4.6) | shown in the proposal's assumption list; changeable | finishes, door types |
| **Needs the customer's approval** | a value chosen or defaulted with a large effect, or that changes a stated wish, or cannot be undone after building, or depends on a fact only the customer can know, or a conflict between sources the place does not settle | the proposal is still complete (first prompt never asks); the item is listed with its alternatives and their effects | S7 structure choice; S6 place |
| **Needs a professional's check** | the decision or check concerns a concept marked for professional checking (structure, foundation, fire, electrical, gas, lifts), or a binding requirement needs a calculation NEXA does not perform | always listed, whatever its other state | member sizes, soil bearing |

**When a design may not be presented as validated.** The status is computed:
- **Validated within NEXA's knowledge** only if: every applicable binding record evaluates true (none false, none
  unknown); no binding record rests on an uncertain claim (low recognition confidence, unresolved reference,
  uncertain verification, outdated edition); the place is known; no conflict between binding sources is unresolved;
  no knowledge gap in a professional-check domain. Even then it reads "pending professional checks: ..." when any
  exist.
- **Validated with open items** if no binding record is false but some are unknown or rest on uncertain claims, or
  the place is assumed; each open item is listed.
- **Not validated** if any applicable binding record is false.

### 4.6 The classification rule

For each decision, computed:
- origin ∈ {stated, forced, chosen, defaulted};
- Δcost = cost change, as a share of the budget, when the next-best value replaces it (re-running 4.4 steps 1, 4, 5);
- Δwish = stated wishes that change;
- reversible = from the concept's data (finishes yes; structure, foundation, storeys, footprint no);
- depends_on_customer_fact = the decision or its records' applicability depends on a context fact of origin "unknown" or "assumed" that only the customer can supply.

```text
class(decision):
  if origin in {stated, forced}:                          decided
  elif Δwish not empty or not reversible
       or Δcost > large_cost_share or depends_on_customer_fact
       or an unresolved conflict decided it:               needs the customer's approval
  else:                                                    provisional assumption
  and, independently: needs a professional's check if its concept or its records say so
```

`large_cost_share` and the list of what counts as "only the customer can know" are settings the owner decides.

### 4.7 Today's nine checks

They become records: universal principles (an opening is hosted by a wall or a roof; a load has a path to the
ground; floors above the ground are reached by vertical access, applying only when there is more than one floor) and
composition records of building types, each with a source, evaluated by the one evaluator. None remains as code.

## 5. Validation

The evaluator runs every applicable record on the chosen candidate, in force order; then the principles; then budget
and every stated wish; the status of 4.5 is computed from the results; the report lists each record with result,
margin and trace, the open items and the professional checks.

## 6. What remains unproven and how it would be proven

| Claim | Proven when |
|---|---|
| Reading is accurate across domains and structures | the frozen tool meets the thresholds of 2.2 on the independent set, per category |
| The representation serves any building | records of every kind, written for a sample of every domain, return the right records for contexts unlike their own, and not the wrong ones |
| Decisions are found dynamically | 4.2 on briefs of different building types gives the expected variables, including those that must not arise |
| Alternatives and classification are right | 4.4 to 4.6 on the seven scenarios and held-out briefs match answers written first |
| The whole is generic | all of the above on held-out briefs unlike these seven, not seen while building |

## 7. The seven scenarios, with every fact marked

Each scenario lists only what the marks allow. A conclusion without [S] or [C] behind it is not drawn.

**S1. One-storey rural house, Assam, flood-prone, about Rs 3 lakh, family of 5.**
- Type and decisions: dwelling [stated]; plinth height above flood level, wall and roof system, rooms, verandah [via 4.2, records illustrative A].
- Facts: Pahal's Assam zone B design 01 costs Rs 1,37,472 for the house and Rs 4,168 for the open platform [S in-pahal p23]; its year is not printed on that page [U].
- Gaps: flood levels by place [G]; bamboo design rules [G]; binding rules for Assam [G].
- Calculation: none can be drawn about the budget without a dated rate for Assam [U].
- Approval: plinth height (not reversible) [by 4.6]. Professional check: foundation [4.6].

**S2. Row house, 15 × 50 ft, Delhi, shared side walls, 6 people.**
- Plot = 4.572 × 15.240 = 69.68 m2 [C]; row (50, 100]: coverage 90 %, FAR 350 [S in-dl-ubbl-2016 p153]; setbacks 0 below 100 m2 [S p154] - so no setback decision arises because of the rule, not because of the shared walls (revision 1 gave the wrong reason).
- Greatest footprint 62.7 m2; greatest total floor area 243.9 m2 [C].
- Light: depth 15.24 m; with openings only on the front and rear walls, the middle of the plot is 7.62 m from both, more than the 7.50 m limit [S p67, C]. So light must also come from inside: a courtyard. Two records apply: a 2 m × 2 m courtyard for plots of 50 to 100 m2 [S p154], and, where light and ventilation come through an internal courtyard, at least 3.0 m × 3.0 m below 15 m height [S p67]. Both hold, so 3.0 × 3.0 m governs [C].
- Parking: Delhi's parking norm starts at plots of 250 m2; nothing is stated for smaller plots [S p154]; a car park is a wish if the customer states it.
- Unknown: Delhi's stair riser and tread limits (not read) [U].

**S3. Three generations, one person in a wheelchair, 40 × 60 ft, Odisha town.**
- Plot = 12.19 × 18.29 = 223.0 m2 [C]; Odisha low-risk setbacks for plots above 170 to 225 m2: front 1.0 m, front and rear together 2.0 m, sides together 1.5 m [S in-od-pbs-2020 p39].
- Greatest footprint by setbacks alone = (18.29 − 2.0) × (12.19 − 1.5) = 174.1 m2 [C]; Odisha's coverage limit for this case not read [U].
- Wheelchair: Delhi's accessible-entrance clause is written for buildings used by the public [S in-dl-ubbl-2016 p105] and Delhi is not the place: not binding here [C by 3.3]. Ramp slopes on the machine are for vehicles (1:10, curved 1:12) [S in-dl-ubbl-2016 p77]; wheelchair ramp slopes are not on the machine [G] (the 2021 accessibility guidelines were found and not downloaded).
- Approval: where the elder's room goes (a stated need; layout alternatives differ); lift or not (cost, not reversible).

**S4. Shop below, one flat above, corner plot, Odisha.**
- "Dwelling unit" is defined [S in-od-pbs-2020 p6]; whether this building is "low risk" in Odisha's classes is not read [U].
- A corner boundary wall limited to 0.75 m for 10 m from the intersection appears in the model bye-laws [S in-mbbl p73]: a model code, binding in Odisha only if adopted [S in-mbbl p5; C by 3.3]; Odisha's own rule not read [U].
- Fire separation between the shop and the flat: chapters exist in Delhi and the model bye-laws, not read [U]; Odisha [U].
- Approval: which classes of rules apply to the shop part, until read [4.6: an unresolved applicability].

**S5. One-storey school block, 4 classrooms, Himalayan town, high earthquake zone (stated).**
- "Educational buildings" are defined in Delhi's bye-laws [S in-dl-ubbl-2016 p12]; Delhi is not the place [C by 3.3].
- Odisha requires a 3.00 m setback around institutional buildings [S in-od-pbs-2020 p40]; whether a school is "institutional" in Odisha's classes, and Odisha is not the place either [U].
- Earthquake: walls, roof and foundation tied together; a horizontal band at lintel level [S in-eq-tips-2015 p35]; NDMA simplified guidelines for buildings [S in-ndma-eq-guidelines].
- Gaps: school space standards [G]; seismic zone map [G]; rules of the town's state [G].
- No stair decision arises (one storey stated) [4.2]. Professional check: the whole structure [4.6].

**S6. "A small house for 4 people", nothing else.**
- Place unknown [U]: no binding record can be selected; every requirement-natured record is "advice from elsewhere" [C by 3.3].
- Room minimums of NBC 2016 as reported by NDMA: 9.5 m2 and 7.5 m2 [S in-ndma-eq-guidelines p56], binding only where adopted [S p26].
- Status: at best "validated with open items: place unknown" [4.5]. Approval: the place and the budget [4.6].

**S7. 4 bedrooms and a car park, 20 × 30 ft, Delhi, Rs 20 lakh.**
- The full computation is in 4.4. By the rules read, the plot can hold the rooms and a garage on two floors [C];
  the budget fit is shown only with illustrative rates [A], without GST and services [U].
- **Revision 1 said the request could not all be met. That is not supported** (mistake 272).

## 8. For the owner's review

1. Relations (3.1), data structures (3.2), force at use (3.3).
2. Discovery (4.2), evaluator split (4.3), alternatives (4.4), the five states (4.5), classification (4.6).
3. The independent test order, freeze and thresholds (2.2): precision 100 %, recall at least 50 % overall and at
   least 30 % per category value with 5 or more right claims.
4. Settings that are the owner's to fix: `large_cost_share`, the number of alternatives shown (k), the cap on
   evaluations, and which facts only the customer can know.
