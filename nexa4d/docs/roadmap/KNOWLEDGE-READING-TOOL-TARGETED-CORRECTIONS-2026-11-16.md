# Reading tool: targeted corrections after the 24-case development test (proposal, 2026-11-16)

**Status: a proposal for the owner's review (Requirement 12). Nothing is changed**: no code, configuration, test case
or runtime behaviour. The existing reading architecture is kept; each correction closes one failure seen in the run.

**Evidence used**: the run `builds/knowledge/statements/test-set-1.json` (24 cases, 34 statements, 4,366 s), the
agent's judgement of every statement
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/test-set-1-judgements.json`), the evidence per statement
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/test-set-1-statements-for-judging.txt`), and a read-only
probe of table recovery made for this proposal
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/probe_tables.py`). A case is named by its id; a statement
by `case#n`.

**What is kept throughout**: the source records with standing, place and year; text, scan and web extraction; the
claim kept with its exact source words, page and context; deterministic checks (numbers, units, bounds, force words,
recognition confidence, editions); the model as reader, never sole judge; force decided at use from nature and
authority kept apart; the three piles; the reports and the test harness.

## 0. One shared foundation: the document structure and its units

Areas 1, 2, 3 and 5 rest on one new deterministic step, so it is described once.

**Today** the tool sees a page as a run of sentences (`sentence_spans`) plus a few guessed context pieces
(`context_of`: a list opening, sentences that follow, a clause opening, a table title). Two of its faults showed in
the run: a unit letter was taken for a list letter ("2.4 m." split before "m. In case of ...", T12#2), and the
previous clause was taken as context before it was fixed.

**Proposed**: a **document structure tree** per page (continued across the page break), built from the document's own
marks, with no model:

```json
{"id": "in-dl-ubbl-2016:p55:u14", "type": "item", "label": "c.", "parent": "in-dl-ubbl-2016:p55:u11",
 "span": [1840, 2077], "text": "At least a window not less than 1.0 sq.m or one tenth of the floor area whichever is more, ..."}
```

| Node type | Recognised by (data in the reading policy) |
|---|---|
| heading / clause | numbered clause marks ("7.2.1 Kitchen:"), definitions-list entries ("1.4.128 Window:", "(xv) \"balcony\" means") |
| lead-in | the sentence before a run of items ("Every room to be used as a kitchen shall have") |
| item | lettered, roman or numbered items, accepted only as a sequence (a, b, c ... / i, ii ... ): a single "m." is never an item |
| proviso | "Provided that", "Provided further that" |
| note | "Note:", "Notes:" and their numbered items |
| footnote | a mark ("*", "**") and the text it explains |
| sentence | inside any of the above |
| sentence segment | the parts of a sentence cut at qualifier cues and coordinators ("except", "unless", "but not", "so as to", "such as", "whichever is", "and", "or") |
| table | area 4 |

Every unit has an id and a span. Claims point at units and spans; they no longer carry copied text. This removes the
fuzzy matching of copies (T7 was matched at likeness 0.90, exactly the threshold).

---

## 1. Evidence attachment

**Failures it addresses**

| Statement | What happened |
|---|---|
| T7#1 (accepted) | "but not into a shaft" - a second restriction of the same requirement - was filed as an exception; as an exception it reverses its meaning |
| T5+T6#1 | the exception "This does not apply if there are alternative escape routes" belongs to item c; it was attached to item e |
| A1#1 | a proviso of the previous clause (road width for a crèche) was attached to the setbacks rule |
| A8#1 | the next paragraph's humidity criterion (B3) was attached as an exception of B2 |
| T8#1 (accepted) | the courtyard rule (a separate sentence) was attached as an exception |
| T14#1, A4-Odisha#1 | parts of a definition ("not used as a means of egress", "having a minimum height") were filed as exceptions |
| T4#1 | a purpose ("so as not to overlook the library window") was filed as an exception |
| A4-Delhi#1 (right, held) | the check demanded the next sentence's "However" (a separate rule about screens) as an exception |
| T14#1 (right, held) | "other than a door" inside the definition was taken for an exception |

Today's check asks only whether the words exist on the page; it is satisfied by words from any clause.

**Mechanism**

1. **Scope.** For a claim anchored at a unit, its attachment scope is computed from the tree: the anchor's own
   segments; its ancestors' heading and lead-in; and the units that the document's own grammar binds to it - a
   proviso, a note or a "However" sentence that follows it **before any new clause, item or heading starts**, and a
   footnote whose mark appears in the anchor. Nothing else.
2. **Roles.** Each qualifier gets one role: *condition* (when it applies), *exception* (where it does not apply or is
   changed), *restriction* (a further part of the same rule, e.g. "but not into a shaft"), *reason* ("so as to"),
   *definitional limit* ("other than" in a definition), *separate claim*, or *unrelated*. Each cue word has the roles
   it can take (data):

   | Cue | Roles it can take |
   |---|---|
   | except, unless, shall not apply, not mandatory, provided that | exception |
   | but not, and not | restriction |
   | so as to, so that, in order to | reason |
   | other than, not used as (inside a definition node) | definitional limit |
   | if, where, when, in case of, for (a class of building) | condition |
   | however (a sentence) | exception or separate claim |

3. **Three rules, all deterministic**:
   - *in scope*: every qualifier attached to a claim lies in the claim's scope; otherwise the attachment is refused
     and the claim is uncertain (T5, A1, A8, T8);
   - *role fits the cue*: the role is one its cue can take; otherwise uncertain (T7 "but not" → restriction, never
     exception; T4 "so as" → reason; T14 "other than" in a definition → definitional limit);
   - *accounted for*: every qualifier unit in scope is given a role by the model, "separate claim" and "unrelated"
     included; an unaccounted one leaves the claim uncertain. This replaces "every exception word must be carried",
     which over-demanded (A4-Delhi) and under-checked.
4. **Data**: a claim's qualifiers become pointers.

   ```json
   "qualifiers": [{"unit": "in-dl-ubbl-2016:p55:u14", "span": [2010, 2033], "role": "restriction", "words": "but not into a shaft"},
                  {"unit": "in-dl-ubbl-2016:p55:u14", "span": [2034, 2063], "role": "exception", "of": "the restriction", "words": "unless mechanically ventilated"}],
   "scope": ["...:u11 lead-in", "...:u14 own segments"], "accounted": {"...:u15": "separate claim"}
   ```

**Why it is logically correct.** In regulatory text, which clause a qualifier belongs to is expressed by the
document's structure (numbering, items, provisos, notes, marks). A qualifier outside that structure cannot belong to
the clause, so being in scope is a **necessary** condition, and checking it refuses every wrong attachment the run
showed. Role compatibility is a necessary condition from grammar. Neither is **sufficient**: when a clause has two
items and two provisos in scope, which proviso limits which item is a judgement of meaning, so the model's assignment
stays subject to the second reading (area 2), and a doubt there is not cleared by these rules. Cross-references
("as provided in clause 8.4.3", "Table 7.4", "subject to approval of Fire Department") are dependencies, not
qualifiers; they stay as today's "rests on text not read here".

**Kept**: `sentence_spans` (made structure-aware), `context_of` (becomes the scope computation), the exception words
and openers in the policy, the check "the condition is not the source's exception" (becomes role compatibility).

**Now**: the structure tree for text PDFs and web pages (clauses, definitions lists, items as sequences, provisos,
notes, footnote marks, "However" sentences, sentence segments); scope; roles; the three rules; pointer qualifiers;
the unit-letter fix. **Later**: structure from fonts and indentation (PyMuPDF gives them); clauses running over more
than one page; structure for scanned pages.

**Test**: model-free first (the rule of mistake 265: each check with right AND wrong examples), with the model's
answer written by hand:
- for each failure above, the wrong attachment (must be refused) and the right one (must pass): T7, T5, A1, A8, T8,
  T14, A4-Delhi, A4-Odisha, T4, and T12's "m." split;
- ten more from pages outside both test sets, other domains and structures: a proviso chain (Odisha), lettered
  boundary-wall items (model bye-laws p73), a parking clause with "provided that" (Delhi p154), a glossary, a
  standard-style clause (compendium).

Then the development set again; then the independent set (2.2 of the architecture).

---

## 2. Semantic preservation

**Failures it addresses**
- **T8#1 (accepted, wrong).** The source says "All habitable rooms shall have ... one or more apertures, such as
  window, glazed door and fan lights, opening directly to the external air or into an open verandah not more than
  2.40 m in width". The statement became "All habitable rooms shall have windows". Two meaning changes: the object
  was narrowed (aperture → window), and the clause "opening directly to the external air ..." was dropped. NEXA's
  model said "supported: part of it; force: stronger". My order-of-authority rule overruled it because every word was
  found in the source. That is the error the owner names.
- Valid statements held instead: T10#5 ("requiring" not matched - a bug: the check removes "required" from the
  source's words as a no-content word), A4-Odisha#1 ("defined" for "means"), A1#1 ("specified"). A6#3 added
  "usually" to a plain statement; T7#1 kept "one tenth of the floor area" only in its free text.

**Mechanism**

1. **The knowledge text is written from the claims**, not taken from the model's sentence. A claim can say only what
   its parts say. The model's free sentence, which caused A6#3, is gone.
2. **Every term of a claim is aligned to a span of its evidence**, and the relation is recorded: *identical* (same
   word or word form), *equivalent* (a recorded synonym), *broader*, *narrower*, *different*, or *unknown*. Relations
   other than identical come only from recorded mappings: the concept vocabulary's "is a kind of" edges and synonyms,
   each with its source. Delhi's own definition "Window: An opening to the outside ..." [S in-dl-ubbl-2016 p16] gives
   window → narrower than opening.
3. **Whether a substitution keeps the meaning depends on where the term stands** (the monotonicity rule of natural
   logic). The positions of each claim shape are data:

   | Claim shape | Subject position | Object or value position |
   |---|---|---|
   | requirement "every S shall have O" | narrower allowed | broader allowed, **narrower changes the meaning** |
   | prohibition "S shall not use O" | narrower allowed | narrower allowed, **broader changes the meaning** |
   | permission "S may use O" | narrower allowed | narrower allowed |
   | definition "T means D" | identical only | identical or equivalent only |
   | fact "S is / has O" | narrower allowed | broader allowed |
   | example, usual practice | identical only | identical only |

   T8: "apertures" stands in the object of a requirement; "window" is narrower; narrowing there changes the meaning.
   The claim is refused **without the model**.
4. **"Such as" lists and expressions are parsed, not paraphrased** (patterns are data): "X such as A, B and C" makes X
   the object and A, B, C examples of it. "A or B whichever is more" becomes max(A, B). T8's object becomes
   "aperture"; T7 keeps "max(1.0 sq.m, 0.1 × floor area)" as a value, not only as words.
5. **The whole anchor clause is accounted for.** Its segments (cut at coordinators and qualifier cues) are each
   either inside a claim or given a role by the model. T8's dropped segment "opening directly to the external air or
   into an open verandah ..." would be unaccounted, so the claim stays uncertain.
6. **A doubt is cleared only by evidence that answers that doubt.** This is the rule the owner set: a word check
   never clears a semantic doubt.

   | Doubt from the second reading | Cleared only when |
   |---|---|
   | supported: part of it / none of it | every term is aligned with a meaning-keeping relation (3) **and** the clause is fully accounted for (5) |
   | force: stronger / weaker | the nature was read from the source's own force word (area 3) and equals the claim's, **and** every bound was checked exactly |
   | force: the opposite | never automatically: always uncertain |
   | something left out | every qualifier in scope is accounted for (area 1) |
   | not the same thing | the subject is identical or equivalent, and named in the anchor or its lead-in |

   Every doubt raised is recorded with what cleared it, or why it was not cleared.
7. **Where no mapping exists, the model is asked one closed question**: does the source's word mean the same as, more
   than, or less than the claim's word? Its answer can make a claim uncertain or rejected. **It can never make one
   accepted**: acceptance needs identity or a recorded, sourced mapping.

**Why it is logically correct.** What we need is that the source entails the claim. Word presence is neither
necessary (synonyms) nor sufficient (T8: every word present, meaning changed). For the small set of claim shapes
used, the monotonicity rule gives an exact condition for when replacing a term keeps entailment. Exact numbers and
bounds, nature read from the source's own words, and complete accounting of the clause cover the other ways a
meaning changes. Writing the knowledge text from verified claims means nothing unverified can be said. The doubt
table makes the owner's rule mechanical: every doubt has exactly one kind of evidence that can answer it.

**Kept**: the second reading (now targeted, area 5), the exact number, unit and bound checks, the idea that exact
checks decide what they can (corrected so a check decides only the doubt it answers), and the piles.

**Now**: claim-written text; alignment by identity, word form and recorded mappings; the position table (data);
"such as" and expression patterns; clause accounting; the doubt table; the closed question; the no-content-word fix.
**Later**: mappings for many more terms from the 558 definitions, once problem 2's concept vocabulary is built; more
claim shapes (quantities over sets, comparatives).

**Test**: model-free with made-up second readings (as `check_reader_authority_order.py` does today):
- T8 refused; T7 accepted with the restriction and its exception in the right places; T10#5 and A4-Odisha#1 accepted;
- for every claim shape, pairs of substitutions in both directions (narrower and broader, subject and object),
  written from sentences of different domains (structure, services, fire, materials, planning);
- every row of the doubt table both ways (cleared and not cleared).

Then the development set; then the independent set.

---

## 3. Knowledge classification

**Failures it addresses.** In every case below the model wrote the nature; the source's own words would have decided
it.

| Statements | Source said | Model wrote | Caught by checks? |
|---|---|---|---|
| T1+T2#1, T5+T6#1, T12#2, T12#4, T12#5, A6#4, A7#1 | should | requirement | yes, all 7 |
| T10#2, T10#4 | typically / usually | fact | held for other reasons |
| T16#1 | (a cost-table line) | permission | yes |
| T4#1 | (one plan's arrangement) | usual practice | yes |
| A6#3 | (a plain statement) | usual practice, adding "usually" | yes |
| T10#1 | (a classification) | definition | yes |
| T13#1, A2#1 | a table headed "Min. Requirement" | fact | held |
| T7#1 | but not (a restriction) | filed as an exception | **no: accepted** |
| T1 "you may use 4mm glass"; A2 "may be adopted" | permission | never extracted | - |

Document conventions matter. England's Approved Documents say of themselves that they give guidance with "no
obligation to adopt" [S uk-adk p3]. Delhi's bye-laws are law, yet clause 7.22 uses "should" for the parapet
[S in-dl-ubbl-2016 p67].

**Mechanism - the nature is read from the source, not asked of the model**

1. **Structure decides first.** A definitions-list entry or "X means Y" is a *definition*. A worked-design or cost
   table, "for example", "e.g." and "such as" illustrations are *examples*. A table inherits the nature of its lead-in
   sentence ("shall be as mentioned in Table No. 5") or of its header ("Min. Requirement").
2. **Then the force words of the anchor and its lead-in**, read through the source's **convention table** (data per
   document):
   - shall / must / required → requirement;
   - shall not / must not / not permitted → prohibition;
   - should / recommended / preferably → recommendation (with polarity for "should not");
   - may / permitted / not mandatory / need not → permission;
   - usually / typically / normally / generally → usual practice;
   - first person and evaluative words ("we value", "good effect") → opinion.

   Precedence is data: prohibition, then requirement, then recommendation, then permission, then usual practice; a
   lower cue present with a higher one is kept as a qualifier ("Normally ... should" → recommendation, qualified
   "normally").
3. **No cue, no force.** When the anchor has no force word, the model may choose only among *fact, principle,
   opinion, example*. It can never give a requirement, recommendation, permission or prohibition that the words do
   not mark. A force nature cannot be invented.
4. **Restrictions inside a rule are claims of their own.** "but not into a shaft" becomes a prohibition claim tied to
   the same subject, carrying its own exception "unless mechanically ventilated".
5. **Document conventions.** Each source has a convention entry:
   - where the document states how it uses these words, its own words are recorded with their page;
   - where it does not, the default set above is applied and marked "the document states no convention; default
     applied".

   For a law that uses "should" (Delhi 7.22) the nature stays a recommendation, as the words say, with the
   uncertainty "a law's 'should' may be intended as mandatory; legal reading not determined". At design time this
   becomes an item needing professional or legal reading, never a silent rule either way.
6. **The model's role** shrinks to the subject and object of a claim and the choice among the four natures in step 3.
   The blind second reading of nature is asked only where step 3 applied.

**Why it is logically correct.** Whether a sentence obliges, advises, permits or describes is marked in its words
and in the conventions of its document. Reading it from those marks reproduces what the source says; a reader cannot
lawfully add force the words do not carry. The run shows the source's words were right where the model was wrong:
of the 13 nature errors, the existing word check caught 11 (all 7 "should" made requirements among them). It missed
the 2 "usually" / "typically" labelled facts (T10#2, T10#4), because it does not look for usual-practice words when a
statement is labelled a fact; they were held only for other reasons. Deciding nature from the words makes all 13
correct by construction, and turns caught errors (lost claims) into correctly classified claims (found claims)
without loosening anything. Structural types follow
the document's own form.

**Kept**: the cue lists, nature families and "phrases that are not cues" in `reading-policy.json`; the check "not
stronger than the source" (it becomes a consistency check); force at use, with nature and authority kept apart.

**Now**: the deterministic classifier (structure, cues, precedence, negations, the no-cue restriction); the per-source
convention table with the default and its flag; restrictions as separate claims. **Later**: reading each document's
own convention clause automatically, and a sourced default (the ISO/IEC Directives Part 2 define shall, should, may
and can, and are free; to be obtained through the resources tool if the owner agrees).

**Test**: model-free classification of every anchor of the development set against its right nature: the 7
"should" statements, 2 usual practices, 2 examples, 2 permissions (T1 "4mm", A2 "900mm"), 2 definitions, 1
restriction (T7), 1 opinion (T3, Downing), 2 facts (A6#3, A8). Plus about 20 sentences from documents and domains
outside both test sets (a standard-style "shall", textbook advice, a question-and-answer guide, Odisha rules, a cost
table, a historical opinion). Accuracy is reported per nature.

---

## 4. Tables

**Failures it addresses**

| Case | Table | What happened |
|---|---|---|
| T13#1 | Delhi Table 7.1 (p54) | the two columns (dwelling up to 50 / above 50 sq.m) flattened: values given without the column's condition; nature "fact" |
| A2#1 | Delhi Table 7.1 continued (p55) | "Width 0.9m \| Width 1.0* m" read as at least 0.9 and at most 1.0; the footnote "*" ignored |
| T15#1 | Delhi Table 7.4 (p67) | areas in sq.m written as m; the band label "Upton 9.0" (a misprint of "Up to") read as the bound "upto" |
| A1#1 | Odisha Table No. 5 (p39) | only "setbacks are as in Table No. 5" written; no value with its row |
| T16#1 | Pahal cost table (p23) | a cost line labelled a permission |

**What the PDF library already on this machine recovers** (read-only probe, `probe_tables.py`, PyMuPDF 1.28.2
`page.find_tables()`):

| Table | Recovered |
|---|---|
| Delhi Table 7.4 (p67) | exactly: 3 columns, header with units ("in sq.m", "in m"), 2 rows |
| Delhi plotted housing (p153) | exactly: 5 columns, 11 rows, footnote marks kept on the cells ("90*", "75**") |
| Delhi Table 7.1 (p54) | columns and headers right; each cell holds several measures ("Area 7.5sq.m Width 2.1 m Height 2.75 m"), and the footnote text sits inside a cell |
| Delhi Table 7.1 continued (p55) | rows and columns right; its header is on p54, so the first data row was taken as the header |
| Odisha Table No. 5 (p39) | rows right, but split into 15 columns (most empty); the header spread over 5 rows |
| Pahal (p23) | broken into 9 pieces (two cost tables side by side): not usable as it is |

**Mechanism**

1. **Find**: text PDFs with `find_tables()`; web pages from their own table markup; scanned pages later, from the
   word positions recognition already produces.
2. **Normalise (generic, deterministic)**:
   - drop columns empty in every data row, and merge columns never filled in the same row (Odisha p39);
   - header rows are the rows above the first data row, merged into a header path per column;
   - a table at the top of a page with the same column count as one at the foot of the previous page, and no
     caption between, continues it and inherits its header (p55);
   - a cell holding several "label number unit" pairs is split by measure words of the property vocabulary
     (p54: area / width / height);
   - footnote marks (*, **) are tied to the cells that carry them, and to the note with the same mark, found in the
     table or below it;
   - band labels ("Below 32", "Above 32 to 50", "Upto 115 Sq.m", "Above 9.0 and below 15m") become intervals with
     their boundary rule. A label that only resembles a band word ("Upton") is read as one **and flagged**;
   - units come from the column header or the cell, and must agree down a column.
3. **Data**: one table record, also used by the evaluator (architecture 3.2).

   ```json
   {"id": "in-dl-ubbl-2016:p67:t1", "caption": "Table 7.4 Size of Ventilation Shaft", "lead_in": "...:u22",
    "columns": [{"id": "c1", "header": ["Height of Building in m"], "unit": "m", "role": "key"},
                {"id": "c2", "header": ["Size of ventilation shaft in sq.m"], "unit": "m2", "role": "value"},
                {"id": "c3", "header": ["Minimum size of shaft in m"], "unit": "m", "role": "value"}],
    "rows": [{"id": "r1", "key": {"interval": "(0, 9.0]", "words": "Upton 9.0", "flag": "read as 'Up to'"},
              "cells": {"c2": {"value": 1.5, "bbox": [0, 0, 0, 0]}, "c3": {"value": 1.0, "bbox": [0, 0, 0, 0]}}},
             {"id": "r2", "key": {"interval": "(9.0, 15)", "words": "Above 9.0 and below 15m"},
              "cells": {"c2": {"value": 3.0}, "c3": {"value": 1.2}}}],
    "footnotes": [], "checks": {"units_agree": true, "bands_contiguous": true}}
   ```

4. **Claims are generated from the table by the tool, not written by the model.** Each value cell gives one property
   claim:
   - subject from the row label (and the caption);
   - property from the column header or the in-cell label;
   - value and unit from the cell;
   - bound from the header or caption words ("Min.", "Minimum", "Maximum");
   - conditions from the key band and the column's own condition ("for a dwelling unit up to 50 sq.m area");
   - qualifiers from the footnotes by mark;
   - nature from the lead-in or header (area 3);
   - evidence: the cell and header boxes, the caption and the footnote.

   These are the same claim records as prose. A2's "1.0* m" becomes a minimum of 1.0 m in the "above 50 sq.m" column,
   qualified by its footnote; it can never become a maximum.
5. **Structural checks decide confidence.** If units disagree down a column, bands overlap or leave gaps, a mark has
   no note, or rows have unequal cells, the table is "structure uncertain" and every claim from it is uncertain
   (Pahal p23 today).
6. **The model's role**: only mapping a row or column label to a concept when the vocabulary lacks it - a closed
   question that can hold or refuse, never accept (area 2, item 7). No value comes from the model.

**Why it is logically correct.** A cell's meaning is a function of its row key, column header, unit and marks. Those
are exactly the relations the record keeps and the flattened text loses (T13, A2, T15). Claims generated
mechanically from a validated structure cannot move a value to the wrong row, column or unit. A wrong structure is
detected by invariants every well-formed table satisfies, and is then held uncertain instead of read.

**Kept**: page text extraction, recognition and its confidence, number and unit parsing, nature classification,
authority, the claim and evidence representation, the piles.

**Now**: text-PDF tables (find, normalise, continue across pages, split in-cell measures, marks, bands, units), web
tables, generated claims, structural checks. **Later**: scanned tables (`extract_text.py` must keep the recognised
words' positions, which it discards today); tables side by side (Pahal); tables without ruling lines; rotated tables.

**Test**: the six probed tables get a hand-written ground truth from their page images (every cell: row, column,
header path, value, unit, marks). The tool's output is compared cell by cell: cell precision and recall, header
assignment and footnote attachment. Then tables outside both test sets: Odisha Table 6 (p40), Delhi's setbacks by
plot size (p154), the model bye-laws, the compendium, and a web-page table. Their claims then go through the normal
piles in the development and independent runs.

---

## 5. Extraction coverage and performance

**Failures it addresses**
- **Coverage:** 19 of 31 right claims were never written.
  - The two permissions were never extracted (T1, A2).
  - "Says nothing about the subject" was wrongly given for T3-asked.
  - T8's second and third rules (one tenth of floor area; 7.50 m from the opening) were never written.
  - In T12 the model wrote sentence halves into the "thing" field (5 fragments).
  - A3 produced nothing after 379 s. Its answer stops mid-text at character 5,708, about the 1,400-token limit
    (inferred: token counts were not saved).
  - The door case (T11) wrote about windows, and the window case (T10) wrote about doors.
- **Time:** 72.8 min for 23 pages.
  - Extraction by the model: 3,377 s (77%), 147 s a call.
  - Second readings: 977 s (22%), 50 calls of about 19.5 s.
  - All model-free checks: 0.74 s.
  - About 24 minutes per correct accepted statement.
  - At this rate one subject ("window", on 391 pages) would take about 19 hours.
- **Causes:**
  - one call must find, copy, classify and structure everything on a page, under 1,400 tokens and at most 5
    statements;
  - copying source words, conditions and exceptions uses most of the answer;
  - nothing makes the model account for every sentence;
  - pages are read once per subject.

**Mechanism**
1. **Units first** (section 0). Each page becomes numbered units. Tables go to area 4 and need no model for values.
2. **Deterministic pre-reading of every unit**: numbers with units, bounds and their spans; force words and the
   nature (area 3); definition form; "such as" lists; expressions; qualifier cues and roles (area 1). Units with no
   signal at all (page furniture, "O N L I N E V E R S I O N", reference lists, contents pages) are marked "no claim"
   **with the reason**, so the filter can be audited and its misses measured.
3. **A pointer form instead of copying.** The model gets a block of up to about 12 numbered units with their
   pre-read fields. For each unit it answers "no claim", or claims made of pointers: unit id, subject term,
   predicate from a closed list (has property, has part, relation from a list, is defined as, is done by, exists),
   object term or a pre-read quantity (q1, q2), and qualifier units with roles. No source text is copied, so the
   answer is far shorter and cannot invent a proviso, a "However" or a number. Those three inventions (A5#1, T11#1,
   A7#1) become impossible: a pointer can only name what exists.
4. **Every unit must be answered.** Units missing from the answer are asked once more, alone. Coverage becomes a
   measured number: units answered / units given.
5. **One verification call per block**, with one short closed question per claim, instead of two calls per
   statement. Every claim is still second-read; the blind nature question is asked only where no force word decided
   the nature.
6. **The same prompt opening for extraction and verification** (the block of units first), so llama.cpp's prompt
   cache (`cache_prompt`, already on) reuses the work on the block.
7. **Record tokens and seconds of every call.** The runtime returns them; the run discards them today.
8. **Later, for bulk:** read each page once for all subjects (subjects attached afterwards through the concept
   vocabulary), instead of once per subject; a measured trial of the 3B model for the "no claim / claim" triage only.

**Why it does not weaken validation.** Every check of areas 1 to 4 runs on every claim. Evidence becomes exact by
construction (pointers to units and spans) instead of fuzzy-matched copies. The model's freedom shrinks to closed
predicates and pointers, which removes the inventions seen in the run. Every claim is still second-read; only the
number of calls falls. Coverage becomes measurable instead of silent.

**Expected effect (an estimate [A], to be measured, not promised).** The answer per block shrinks from about
1,000–1,400 tokens to a few hundred, and on this CPU writing the answer is most of the time. Model calls fall from 73
to about one extraction and one verification per block.

**Kept**: the model runtime and the way of asking; the closed forms; the checks; the piles; the report; the test
cases and the analysis script.

**Now**: units and pre-reading (shared with areas 1 to 4); the pointer form by blocks; the unit accounting and its
single re-ask; one verification call per block; token and time logging. **Later**: the subject-free bulk reading and
its filter; the 3B triage trial.

**Test**: the development set again, against today's baseline:

| Measure | Today | Required |
|---|---|---|
| Wrong statements accepted (a person reads every accepted claim) | 2 | 0 |
| Recall against the 31 right claims written before the run | 4 of 31 (13 %) | higher; it is measured, not targeted on the development set |
| Units accounted for | not measured | reported |
| Time per case | median 147 s | reported, with tokens per call |
| Model calls | 73 | reported |

Then the freeze, and the independent set with the thresholds fixed in the architecture (precision 100%; recall at
least 50% overall and at least 30% per category with 5 or more right claims).

---

## 6. Order of work, and what it would take

| Step | Work | Depends on | Estimate [A] |
|---|---|---|---|
| 1 | Structure tree and units; unit-letter and no-content-word fixes; model-free tests | - | 3 h |
| 2 | Nature from structure, cues and conventions; model-free tests | 1 | 1.5 h |
| 3 | Attachment: scope, roles, accounting; model-free tests | 1 | 2 h |
| 4 | Tables: find, normalise, generate claims, structural checks; ground truth for six tables; tests | - | 3 h |
| 5 | Pointer form by blocks, unit accounting, batched verification, logging | 1, 2, 3 | 2.5 h |
| 6 | Alignment, position table, clause accounting, doubt table, claim-written text; tests | 1, 5 | 2.5 h |
| 7 | Development set run (visible terminal) and a person's reading of every accepted claim | 1-6 | 1 h of the model + 1 h reading |
| 8 | Freeze; draw the independent set from the coverage matrix; write its right answers first | 7 | 3 h |
| 9 | Independent run and its report, per category | 8 | 3-4 h of the model + 2 h reading |

About 20 hours of work and 5 hours of model time in all, in pieces. Each step ends with its model-free tests before
the next begins. Nothing in the building-generation code or the runtime is touched at any step.

## 7. For the owner's review

1. The structure tree as the shared base (section 0).
2. Areas 1 to 5 as proposed, and their now/later split.
3. The rule in area 2, item 7: a model-supplied mapping can refuse or hold a claim, never accept one.
4. Area 3, item 5: a law's "should" stays a recommendation by its words, flagged for legal reading.
5. Whether to obtain the free ISO/IEC Directives Part 2 as the sourced default for verbal forms (area 3, later).
