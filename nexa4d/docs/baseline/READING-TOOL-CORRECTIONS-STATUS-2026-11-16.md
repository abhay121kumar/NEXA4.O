# Reading tool corrections: status by stage (from 2026-11-16)

The owner's Requirement 13 (`docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md`) approved the corrections of
`docs/roadmap/KNOWLEDGE-READING-TOOL-TARGETED-CORRECTIONS-2026-11-16.md` in stages, each reported with its changes,
tests, failures and evidence before the next. Scope: the reading tool only. No building-generation code, runtime
behaviour, problem 2 or problem 3 is touched.

| Stage | Status |
|---|---|
| 1. Structure tree and model-free tests | Done 2026-11-16 (below) |
| 2. Knowledge classification and model-free tests | Done 2026-11-16 (below) |
| 3. Evidence attachment and model-free tests | Done 2026-11-16 (below); approved by the owner as a development implementation |
| 4. Table extraction and cell-level ground truth | Done 2026-11-16 (below); kept as preparatory work (the owner's decision of 2026-11-16, about 20:50) |
| 5. Pointer-based extraction, verification and performance logging | **Paused**, not begun: the owner's decision of 2026-11-16, about 20:50, returns the work to the main checkpoint's order (`docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md`); after its item 1a is approved, this work is aligned with 1a's part and material classification |
| 6. Semantic preservation and doubt-resolution tests | Not started |
| 7. Development test again, every accepted claim read by a person | Not started |
| 8. Freeze, then the independent test | Not started |

## Stage 1: the document structure tree

**Owner's decision 1**: "Build the shared structure tree with document-level logical relationships and page-level
evidence locations. Preserve original text spans. Sentence segments must not automatically become independent claims."

### Changes

| File | What |
|---|---|
| `machine-learning/knowledge/tools/document_structure.py` (new) | builds one tree per document from its extracted pages; writes `builds/knowledge/document-structure/<id>.structure.json`; `load()` and `Structure` let later stages read it |
| `machine-learning/knowledge/tools/document-structure-policy.json` (new) | the written forms and thresholds as data (furniture, table-like runs, headings, clause sequence, units that cannot follow a clause number, abbreviations, proviso and note openers, footnote marks, captions, inline titles, segment cues) |
| `qa/tests/unit/document_structure_tests.py` (new) | 28 tests: 17 on pages written in the tests, 11 on real pages |

Nothing else changed. The older reading tools, the corrected reading tool of the development run and its policy are
unchanged; the tree is not used by them yet.

### What the tree holds

- **Units**: document; clause (a dotted number, accepted only in sequence); item (a list mark, accepted only as a
  sequence a, b, c ... / i, ii ... / 1, 2 ...; a slip of up to 3 numbers only when the next mark confirms it);
  section (an unnumbered heading; a heading followed at once by numbered clauses groups them); caption (Table,
  Figure, Diagram ... and a number: a one-line label); note; proviso; footnote and the marks that point to it;
  paragraph (role lead-in or body; a paragraph after an item in blank-line text is marked as following the item);
  sentence; segment; label and heading text; furniture (running headers, footers, page numbers); table-like run.
- **Locations**: every unit has its page-level spans in the original page text, `[page, start, end]`; a unit that
  runs over a page break has one span on each page.
- **Structure only**: no unit carries a meaning or a claim. A segment is a unit to point at. Which claim a proviso
  or note belongs to is not decided here (stage 3); where the document's own position is ambiguous (a note after the
  last item of a list), the tree records where it stands, nothing more.
- **Visible, never dropped**: furniture and table-like runs are units; every mark the parser did not accept is listed
  with the reason; every non-blank character of every page belongs to exactly one leaf unit, checked on every build.

### Tests (model-free)

`D:\personal project\NEXA-4\.tools\python-knowledge\python.exe qa/tests/unit/document_structure_tests.py` → **28 of 28
pass** (final run 2026-11-16).

| Rule | Right reading tested | Wrong reading tested |
|---|---|---|
| list marks are sequences | a., b., c. with (i), (ii) nested under b. | "m." in "2.4 m. In case" never an item |
| letter or roman by sequence | "i." after "h." is the letter i; "i." starting a list is roman | - |
| clause numbers in sequence | 4.11, 4.12, 4.13 with headings | "1.0 m", "2.4 m" and "0.5 of the area" at a line start are not clauses |
| furniture | headers and page numbers on four pages | body lines are never furniture |
| provisos, notes | two provisos and a note with i., ii. in their clause | - |
| footnotes | "*" footnote and the sentence carrying the mark | - |
| sentence ends | "Factory Act. 1948 shall apply." is one sentence; "rooms.Usually" splits; "Fig. 2" does not | - |
| table-like runs | a one-cell-per-line table is set aside; the text after it stays in its clause | no sentence is made of table values |
| headings | "Sizes" | broken lines ("connectivity", "The right door will") are not headings |
| inline titles | Odisha-style "Title.— (1) ..." heads its rule; rules are siblings | - |
| captions | "Table No. 5: ..." is a label; the text after it stays with its clause | - |
| group headings | "Glazing in small panes" holds 5.6 and 5.7 | - |
| page breaks | a sentence across a page break has a span on each page | - |
| original spans | spacing kept exactly | - |
| segments | cues recorded; a segment holds no claim | - |

Real pages (expectations written from the raw page lines before the tests were run): model bye-laws p73 (clauses
4.11-4.14 with headings, the Note's i., ii. under 4.12, 4.14's lead-in and a) b) c), no "m." item); Delhi p67 (7.20
to 7.22, the two sentences of 7.20.1, Table 7.4 set aside inside 7.21 and the "However, it is not mandatory" sentence
kept in 7.21); England K p43 (the group heading, 5.7's lead-in and exactly a., b., c.: "described in b." is not an
item); NDMA p56 (no clause "2.4", the two-room sentence whole); Odisha p10-11 (roman (c)=100, (ci)...(civ), the letters
(a)(b)(c) inside (ci), (a) running over the page break); Odisha p38-40 (three rules as siblings; the crèche proviso
that development case A1 wrongly attached sits in "Means of access", not in "Minimum setbacks for low risk
buildings"); BMTPC digest p4 ("2." a numbered heading with "Sizes" inside it); web chapter p3 ("(f)" sixth in its
list; the kitchen paragraph marked as following it); textbook p30 (header as furniture; headings); scanned digest p4
(the wall-thickness sentence whole); and complete coverage of nine documents.

### Whole collection

All 54 documents built in 42 s: 52,326 sentences, 2,509 clauses, 15,551 items, 5,972 sections, 342 captions, 262
notes, 66 provisos, 163 footnotes, 628 table-like runs, 8,853 furniture lines; **0 characters in no unit and 0 in
two**; 1,918 marks not accepted, each with its reason; 53 clause sequences resumed after a gap and 39 list jumps
accepted with the next mark confirming them. Log: `builds/knowledge/document-structure-build.log`.

### Failures found during the stage, all fixed before this report

1. Text after a table-like run belonged to no unit (about 6,000 characters each in Delhi, the model bye-laws and
   Odisha): it now stays with the block the table stands in.
2. "Provided that—" was read both as a proviso and as a heading: a proviso opener, or a line ending in a dash, is
   never a heading.
3. A clause number alone at a page top ("4.11") was taken for a running header: a repeated line must hold words to
   be furniture.
4. "Factory Act. 1948 shall apply" was cut in two: a stop before a number ends a sentence only when the word after
   the number starts one.
5. Odisha's definitions list broke after (lxxxvii): my item pattern allowed 7 letters and "(lxxxviii)" has 8.
6. A note inside a definition closed the definitions list: a note now stands where the document puts it.
7. Group headings nested inside one another, and a heading after a numbered heading closed its list: group headings
   are siblings; a numbered heading holds the line headings under it; an inline rule title is a sibling of an
   earlier inline-titled rule.
8. A caption held the prose after it; a separate paragraph after a list item was taken into the item; a stray letter
   "I" became a heading: captions are labels, later paragraphs follow the item, a heading needs a word of 3 letters.
9. A blank line at a page's end broke a sentence running over the page break, and the fix first broke a heading at a
   page top: blank page edges are skipped, and a page start counts as a break for headings only.
10. Synthetic tests showed that short clause lines could be swallowed as a table: a value line must be mostly figures
    or a few tokens with a number, and a dotted number alone above a capitalised line is a clause number.

### Known limits (not fixed in this stage)

- **Tables not ruled into one-cell lines are read as text.** Delhi Table 7.1 (p54-55) becomes numbered items 9. to
  13. with the two columns' values in one sentence; a table with long lines (England M p67) becomes one sentence.
  Stage 4 takes table regions over with the PDF's own table detection, which recovered Table 7.1 in the probe.
- **Heading levels without numbers are guessed by position only.** England B p89: "Requirement B4" (a new part of
  the document) was placed inside clause 9.29 of the page before. Fonts and indentation (available from the PDF) are
  the later remedy.
- **Drawings on scanned pages**: the labels of a drawing come out of recognition as short headings and fragments
  (BMTPC digest 4 p12). They are visible units; separating drawings is later work.
- **Rule numbers printed in a margin are not in the text** (Odisha), so its rules are known by their titles only.

### Evidence

- Outlines of any page: `third_party/ai_agent_debugging/scratch/knowledge-foundation/show_structure.py <document> <page>`.
- Text in no unit or two: `third_party/ai_agent_debugging/scratch/knowledge-foundation/show_uncovered.py <document>`.
- Pages seen during development (to be excluded from the independent test with their neighbours):
  `third_party/ai_agent_debugging/scratch/knowledge-foundation/pages-seen-during-development.json`.
- Checksums at the end of stage 1: `document_structure.py` 660140c4f0624474..., `document-structure-policy.json`
  69a161b9bf9f3a0e..., `document_structure_tests.py` 05a4bb745b34ff4a....
- The repository's separation check passes (product code never reads tests).

## Stage 2: knowledge classification

**Owner's decision 4**: "Separate provision type, discourse role and legal status. Do not classify an entire requirement
as an example just because it contains "such as". Do not use a universal force-word precedence hierarchy. Use
document-specific drafting conventions and keep unresolved legal interpretations explicit."

### Changes

| File | What |
|---|---|
| `machine-learning/knowledge/tools/classify_units.py` (new) | classifies every sentence unit of a document's tree, without a model; writes `builds/knowledge/classification/<id>.classification.json` |
| `machine-learning/knowledge/tools/classification-policy.json` (new) | the plain English readings of the forms (shall, should, may, can, need not, "shall not be less than", "No ... is allowed", ...), words of usual practice, the marks of roles, the kinds of part and the open legal questions, each with why and, where a sample showed it, the page |
| `machine-learning/knowledge/drafting-conventions.json` (new) | one entry for each of the 54 documents: its own words on how it is to be read, with pages: which parts are law (England's green boxes), where its definitions are (Delhi clause 1.4, Odisha rule 2, model bye-laws chapter 1, England's key terms), who decides a doubt of interpretation (Delhi: the Grievance Redressal Committee, final and binding, pages 16 and 18; Odisha: the State Government, page 87; model bye-laws: the adopting Authority, page 47) |
| `qa/tests/unit/knowledge_classification_tests.py` (new) | 45 tests (26 on pages written in the tests and one PDF drawn in the test; 19 on 49 real sentences) |
| `machine-learning/knowledge/tools/document_structure.py` (one line) | each page file is now closed after reading (the stage-1 tool left it open; found by the test runner's warnings). Stage 1's 28 tests pass again |

The reading tool of the development run (`read_statements.py`, `reading-policy.json`) is unchanged; it does not use the
classification yet (stage 5 does).

### What each sentence gets: three separate records

- **Provision type**, from the words: every form found is kept with its page location and the reading that applies in
  this document, the document's own stated convention first, else the plain reading, and the record says which. Types:
  requirement, prohibition, recommendation, recommendation against, permission, no obligation, possibility,
  impossibility, instruction, definition, applicability, usual practice, statement (no form). A form the words alone do
  not settle ("may", "can") is recorded with both readings ("permission or possibility"). A list item's first sentence
  also carries the obliging, advising or permitting forms of its list's lead-in, kept apart as "from the lead-in".
- **Discourse role**, from the tree and the words: main text, lead-in, list item, follows a list item, note, proviso,
  footnote, explanation, example, question (or an exercise's blank), caption, cross-reference, the author's own view, a
  report of another document's provision, a remark on the standing of other text ("indicative only"). A list inside a
  sentence ("such as", "including", "namely", "i.e.") is recorded as a part of the sentence with its kind.
- **Legal status**: the source's standing (manifest), the part's status by the document's convention, the document's
  interpretation authority, and every open legal question, each with who decides it where the document says.

### How the four points of decision 4 are met

| Point | How | Shown by |
|---|---|---|
| Three separate dimensions | three separate records; no field derives one from another; the open questions read the two first and add, never change them | every test |
| "such as" | a list of examples is a part of its sentence; the sentence's type comes from its forms | Delhi 7.20.1 (development case T8): requirement, its "such as" list recorded, not an example; a synthetic case each way |
| No universal precedence | every form is kept; a sentence with two types has both, marked "several", for stage 3 to attach; the only ordering is that a phrase is read whole ("shall not be less than" is one phrase) | "shall ... but may" in either order keeps both; Delhi 7.22 keeps recommendation and applicability |
| Document conventions, open questions explicit | the 54 convention entries; England's law extracts found as the green boxes the documents name; a document's own reading of a word is used before the plain one; a misprint is flagged, not corrected | Delhi 7.22's "should" in a law: the question is asked, with the Grievance Redressal Committee as the decider; a test document that states "should means shall" is read so; Delhi page 55's "same maybe adopted" is held as a doubt, not read as a permission |

### Tests (model-free)

`D:\personal project\NEXA-4\.tools\python-knowledge\python.exe qa/tests/unit/knowledge_classification_tests.py` → **45 of
45 pass**; the stage-1 tests 28 of 28.

- **49 real sentences**, expectations written from the pages' words before the classifier ran on them: 26 of the
  development test (each nature the agent had judged right) and 23 of other documents (laws, the model, guidance,
  England's law and guidance, textbooks, a course, a historical book). All 49 passed on the first run. Caveat: on five
  of those pages (Delhi 16, 55, 67; England K 13, 43) I read the classifier's output before writing the test file; their
  expectations had been written before, and the faults fixed then were in other sentences of those pages.
- **The green boxes**: a PDF drawn in the test (a "Requirement" bar and box, guidance below, a green caption bar and a
  page band): the requirement is law, the guidance is guidance, the caption and the band are not law, 0 words misaligned.

### Random samples (a person's reading of sentences from unseen pages)

Four samples of 40 sentences, each drawn at random from pages not seen before (the sampled pages then added to the
pages seen); each later sample was drawn after the faults of the one before were fixed.

| Sample | Drawn after | Fragments (not sentences) | Real sentences | Type right | Wrong |
|---|---|---|---|---|---|
| 1 | the tests | 5 | 35 | 28 (2 more left open) | 5: "needs to", "It may be added that", "may not only ... but also", a glossary entry without a colon, a "could" of a side clause given as the sentence's type |
| 2 | fixes of 1 | 10 | 30 | 27 | 3: **"No construction is allowed on wetland" read as a permission** (a ban), "is necessary", an old imperative ("Let ... be set off") |
| 3 | fixes of 2 | 9 | 31 | 23 | 8: "should they choose" (a condition), "always", an exercise taking its lead-in's "should", "should not be confused with", "may be considered", a lead-in's definition taken by its item, a term and meaning outside a definitions part, a drawing's label |
| 4 | fixes of 3 | 8 | 32 | 30 | 2: an imperative after an "if" clause; "We advise" (fixed after) |

In all, 108 of 128 real sentences right (84 %); only sample 4 measures the classifier as it now is (30 of 32), and it is
small. 32 of 160 drawn units were not sentences (headings, table cells, scan noise): a stage-1 and extraction matter.

### Whole collection

All 54 documents in 73 s; every one of the 52,326 sentences classified. Types (a sentence counts once for each):
statement 33,081; requirement 6,113; recommendation 5,336; "may"/"can" left open 4,058; usual practice 1,240; definition
923; permission 886; possibility 722; instruction 568; prohibition 552; applicability 259; recommendation against 251;
no obligation 179; "cannot"/"may not" left open 345. 1,991 sentences have several types; 9,239 have at least one open
legal question. Parts: binding 6,237, guidance 12,249, model 4,396, standard 49, not a rule 29,395. England's law boxes
found on 47 pages of 8 documents, every one a "Requirement" or "Regulation" extract (listed by
`show_law_boxes.py`), 0 words misaligned. Log: `builds/knowledge/classification-build.log`.

### Failures found during the stage, all fixed before this report

1. A list item took the force of any paragraph before its list (England K page 13): the lead-in must stand just before
   the list, and only an item's first sentence takes its forms (mistake 275).
2. "in no case less than", "No ... is allowed", "shall not be mandatory": negations read without what they negate
   (mistake 276).
3. A test page with an out-of-sequence clause number; the cross-reference pattern stopped at the dots of "5.6"; the
   stage-1 tool's open files (mistake 277).
4. The faults of the four samples above (mistake 278).

### Known limits (not fixed in this stage)

- **A sentence's types are those of all its forms**: a form in a condition or a side clause ("where there has to be a
  fire", "which could be a source of leaks") is listed with the main clause's; which form belongs to which claim is
  stage 3's question.
- **Definitions are found by a defining verb, by the legislative form, or by place in a named definitions part**; "A
  tap is a valve used for ..." stays a statement whose kind is open.
- **The word lists are not complete**: every sample found wording not yet listed. An imperative inside a sentence ("If
  ..., then straighten it") is not found.
- England's conventions pages show a sample law box in "Diagram i"; its words are a real extract and are marked as law.
- England M's own page 2 settles that M4(1) binds although its law box says "should"; the sentence is recorded in the
  conventions but not yet linked to the box, so the box carries the open question.
- About 2,300 sentences of laws and the model get the question "a statement without a verbal form": many are headings or
  table cells that the tree reads as sentences.

### Evidence

- Any page's classification: `third_party/ai_agent_debugging/scratch/knowledge-foundation/show_classification.py <document> <page>`.
- The law boxes: `.../show_law_boxes.py`. A random sample: `.../sample_classification.py <count> <seed>` (samples kept in
  `builds/tmp/classification-sample-40*.txt`).
- The search for each document's own conventions: `.../find_convention_statements.py`.
- Pages seen, now 637: `.../pages-seen-during-development.json`.
- Checksums at the end of stage 2: `classify_units.py` aa58bccdbb1e1f94..., `classification-policy.json`
  48f1657bfb9636f8..., `drafting-conventions.json` 86155bca0180025b..., `knowledge_classification_tests.py`
  629425d311262913..., `document_structure.py` 921b0c2ca543982c....
- The separation check passes (159 product sources; product code never reads tests).

## Stage 3: evidence attachment (the qualifier relationship model)

**The owner's instruction of the evening (stage 3)**, after approving stages 1 and 2 as development implementations:
preserve them first; then every qualifier keeps its source span, structural unit, role, target and attachment status;
it may qualify a claim or another qualifier, with several targets where the source requires them; no role or target
from a cue word alone; conditions, exceptions, restrictions, purposes, explanations and the rest kept distinct;
negation kept with the exact words it negates; ambiguity kept uncertain; every accepted relation with its evidence and
a valid target; no unsupported inference. Do not claim that passing model-free tests proves semantic correctness.

### Stages 1 and 2 preserved first

`builds/knowledge/snapshots/correction-stages-1-and-2-approved-2026-11-16/`: 165 files (110.6 MB): code, policies,
conventions, tests with their results (28 of 28, 45 of 45), the outputs for the 54 documents, the evidence, and
`MANIFEST.json` with the SHA-256 of every file and of the 54 input texts. Every copy was read back and matched.

### Changes

| File | What |
|---|---|
| `machine-learning/knowledge/tools/attach_qualifiers.py` (new) | the qualifier relationship model, without a model; writes `builds/knowledge/attachment/<id>.attachment.json` |
| `machine-learning/knowledge/tools/attachment-policy.json` (new) | the cue words, what each takes (a clause, a phrase, a relative clause), the roles, the grammatical tests, the sentence openers of qualifiers, the tests for units that are not prose, each with why and, where a page showed it, the page |
| `qa/tests/unit/qualifier_attachment_tests.py` (new) | 43 tests |
| `machine-learning/knowledge/tools/classify_units.py` (one line, stage 2) | `phrase()` now groups the alternatives of a word list before guarding its word boundaries (mistake 279). Stage 2's tests pass (45 of 45); the collection was classified again: 21 of 52,326 sentences changed, 20 false readings removed (for example "is essentially" no longer read as "is essential") and one lost that was right only by accident (Delhi's misprint "shallbe permitted" is no longer read as a permission) |

Nothing else changed: not the reading tool of the development run, not stage 1, not the building-generation code, not
the runtime, not problems 2 and 3.

### What the model holds, for every sentence

- **Prose or not.** Table-like runs, the text of drawings and tables, labels (four or more measurements and no form),
  page decoration, headings and form text in capitals, fragments, recognition fragments of low confidence and units of
  more than 700 characters are kept visible with their reason and not read as claims. A short list item that completes
  its lead-in ("b. An impermeable floor;") is prose. A caption inside a sentence ends the prose there.
- **Claims.** What the qualifiers leave. A sentence holds several claims only where its own grammar joins clauses that
  each have a form: ";", "and", "but" or "so" before a new clause, a comma before a new subject, a sentence break after
  "etc." that stage 1 did not cut. Each claim has its own forms and types; forms inside qualifiers stay with them.
- **Qualifiers.** Each with its span and unit, its cue and the cue's grammatical place, its role and why, its extent and
  how (or "not known"), its target(s) and status (attached, uncertain with every candidate, not attached), and the forms
  inside it. Roles: condition, exception, restriction, definitional limit, purpose, reason, concession, scope,
  override, selector, illustration, inclusion, enumeration, restatement, dependency, detail, modifier.
- **Across units.** A proviso, a note, a footnote, an explanation and a sentence opening "However", "Provided that" or
  "This does not apply" reach only claims in their structural scope: the block they stand in, before them, never past a
  new clause, item or heading, crossing paragraphs and tables inside the block. One candidate: attached. Several:
  uncertain, all named. A "Provided further that" qualifies what the proviso before it qualifies. A "However" sentence
  with its own obligation is a separate claim ("contrast"), not a qualification. A sentence that Stage 1 put inside a
  proviso but that does not open it is "placement uncertain".
- **Several targets** only where the source requires them: a condition of a list's lead-in reaches every item that
  completes it ("Where the building is above 15 m, the following shall be provided: a. ...; b. ...").
- **Negations.** Every negating word with the exact words it negates (a bound, a form, a restriction, or content) and
  the claim or qualifier it stands in.
- **Nothing derived.** No claim or qualifier holds a word that is not in the source; no consequence is added.

### How the decisions are made (not by the cue word alone)

| Cue | Decided by |
|---|---|
| where, when | after a comma, at the start, after a verb or "apply": condition; after a noun: it narrows the noun (modifier); after a noun of circumstance ("in cases where"): condition; with a pronoun subject ("where this is taller"): condition; "when" after a noun of time: modifier; "how and when to use": no cue |
| except, excluding, other than | in a definition: definitional limit; after a comma or at the start: exception; joined to the words before: restriction; "except in/for/where ...": exception |
| for | only at the start of a clause; with a verb in -ing or a noun of purpose: purpose; "For it is ...": no cue |
| provided that | inside a sentence: condition; after "be" ("shall be provided that"): no cue; as a proviso unit or sentence: its role is read from its own claim (relaxes: exception; obliges: a proviso that adds to or replaces, which stays open) |
| a parenthesis | its first words; otherwise a reference (dependency) or detail; labels "(a)", "(2B)" and unit parts "3m3/(h·m2)" are none |
| a clause right after a phrase ("other than a door which provides ...") | uncertain between the phrase and what the phrase qualifies |

### Tests (model-free)

`D:\personal project\NEXA-4\.tools\python-knowledge\python.exe qa/tests/unit/qualifier_attachment_tests.py` → **43 of
43 pass**; stage 1: 28 of 28; stage 2: 45 of 45 (116 in all; results in `builds/tmp/stage-3-*.result.txt`).

- **Pages written in the tests (34 tests)**: scope (a proviso of one clause never reaches the next; a "However" after a
  table reaches its clause across the paragraph; a "However" in the next clause never reaches back; "This does not
  apply" stays with its item; a footnote by its mark; a note after two claims stays uncertain; a further proviso);
  roles, each with the right and the wrong reading; targets (a qualifier inside a qualifier; a parenthesis after a
  restriction stays uncertain; a clause opening two claims joined by "and" stays uncertain; a ";" sets claims apart; a
  qualifier between two claims joined by a comma stays uncertain; a lead-in condition reaches its items); negations
  (each with its words; "not only" negates nothing; a "not mandatory" in a side clause stays there and the claim stays a
  requirement); claims keep only their own forms; units that are not prose; a caption inside a sentence; and a check
  of evidence on every result (every span inside its sentence, every target a real unit, every attached relation with
  its basis, nothing derived). 6 of these were written after the samples showed their faults (labelled so).
- **Development pages (9 tests)**: T7 (Delhi p55), T8 and A4 and T15 (Delhi p67), T5 (England B p29), A1 (Odisha
  p39), A3 (Odisha p40), A4-Odisha (p11) and T14 (Delhi p16), A8 (England F p47), T4 (Downing p227). These pages were
  seen during development: they are regression cases, not an independent measure.

**Passing these tests does not prove that meaning is read rightly**: they hold structure and form.

### Manually checked samples (development, not the independent evaluation)

Qualifiers drawn at random from pages not seen before (those pages are now marked as seen); each judged by reading the
sentence.

| Sample | Drawn after | Role and target right | Fully right (extent too) | Main faults |
|---|---|---|---|---|
| 1 (40) | the first build | 32 | 20 | extents that ran on (a condition over the item's own words, "back and forth" taken for a list's end), "how and when to use" as a condition, a unit "(h·m2)" as a parenthesis, tables read as prose |
| 2 (40) | the fixes of 1 | 32 | 28 | "which" as a question word, "For the holes ..." (because), "refer to ..." (the claim itself), "(2B)", "where" after a place name, "such as" after a condition |
| 3 (30) | the fixes of 2 | 27 | 23 | a footnote attached to four sentences (a star read inside words by recognition), a whole sentence opening "Though", a relative inside a relative |

The footnote fault of sample 3 was fixed after it (one marked sentence: attached; several: uncertain); no sample has
measured the tool after that last change.

### Whole collection

All 54 documents in 27 s. 52,326 sentences: 42,737 prose, 9,589 kept visible as not prose (fragments 5,831,
heading-like 2,516, drawing or table text 393, labels 218, page decoration 191, capitals 173, possibly several
sentences 124, value runs 96, recognition of low confidence 47); 168 sentences read only up to a caption inside them.
43,468 claims (41,304 sentences with one, 973 with two, 70 with three or four, 390 with none). 24,703 qualifiers:
23,795 attached, 473 uncertain with their candidates, 435 not attached; 252 with several targets; 296 whose extent is
marked not known. Roles: condition 6,901; modifier 5,070; detail 3,833; dependency 3,077; purpose 1,156; illustration
1,032; reason 1,003; inclusion 579; exception 546; restriction 428; concession 355; restatement 242; scope 236;
enumeration 137; selector 65; override 26; definitional limit 17. 6,576 negations (content 4,268, deontic 1,251, bound
849, restriction 208). 887 relations across units: 440 attached, 277 uncertain, 90 not attached, 80 "However"
sentences that are separate claims. Log: `builds/knowledge/attachment-build.log`.

### Failures found during the stage, all fixed before this report

1. Stage 2's word patterns guarded only their first and last alternative (mistake 279); fixed in stage 2 and measured.
2. Extents that ran on, and the first sample's 20 of 40 (mistake 280); the rules were narrowed and measured again.
3. A failed edit not read before the tests ran, and two code slips (mistake 281).
4. From the regression pages: lists after "such as" cut at the first comma; "whichever is more" taking the next part; a
   sentence break after "etc." lost where a qualifier opened the next sentence; a fronted clause marked "end not known"
   though a comma ended it; "For ventilating ..." read as a condition; "(minimum E 30)" attached to "insulation" inside
   the parenthesis before it; drawing labels read as prose; a negation running into the next claim; ambiguity
   candidates spanning a ";".

### Known limits (not fixed in this stage)

- **Extents come from punctuation and word lists, not from a parse.** Where the source has no comma, a clause or a
  relative may take the predicate after it ("the ease with which this plan may be varied ... will occur to every one");
  296 extents are marked not known, others are wrong without being marked. A relative inside a relative, a sentence
  that is all one "Though" clause, and a coordinated "and which" are read wrongly.
- **High or low attachment** (a clause after a phrase, "such as" after a qualifier) is left uncertain, not resolved.
- **Stage 1's tree decides scope.** Where the tree is wrong (Odisha page 40's provisos inside a note under a table's
  column label), the candidates are the tree's, honestly uncertain, but not the document's.
- **Tables, drawings and their notes** are for stage 4: a table note's target is a table, not yet a claim.
- **England M's own words that M4(1) binds** remain unlinked (stage 2's limit).
- **No model reading is used yet**; a person's or the model's reading of an uncertain relation is a later stage's work.

### Evidence

- Any page: `third_party/ai_agent_debugging/scratch/knowledge-foundation/show_attachment.py <document> <page>`.
- The samples: `builds/tmp/attachment-sample-40.txt`, `attachment-sample-40-second.txt`, `attachment-sample-30-third.txt`
  (drawn by `.../sample_attachment.py <count> <seed>`, seeds 3, 11 and 29).
- What the stage-2 fix changed: `.../compare_classification.py` against the snapshot.
- Pages seen, now 747: `.../pages-seen-during-development.json`.
- Checksums at the end of stage 3: `attach_qualifiers.py` c50c412ab6244ecc..., `attachment-policy.json`
  4279605be85e6cb3..., `qualifier_attachment_tests.py` 067c12fe207d5ebc..., `classify_units.py` 2123d8a42171885b...
  (was aa58bccdbb1e1f94... at the approval of stage 2); unchanged since: `classification-policy.json`
  48f1657bfb9636f8..., `drafting-conventions.json` 86155bca0180025b..., `document_structure.py` 921b0c2ca543982c...,
  `document-structure-policy.json` 69a161b9bf9f3a0e..., the tests of stages 1 and 2 05a4bb745b34ff4a... and
  629425d311262913....
- The separation check passes (159 product sources).

## Stage 4: table extraction and cell-level ground truth

**The owner's instruction of the night (stage 4)**, after approving stage 3 as a development implementation: preserve
stage 3 first; keep a raw table (cell text, page places, coordinates, row and column, blank and merged cells, footnote
marks) apart from a normalized one whose every header, label, value, relation and reading traces back to raw cells;
keep multi-row and grouped headers, labels, units, ranges, conditions, footnotes and merges; join tables across pages
only on several signals, ambiguous joins uncertain; never correct a printed or recognition error silently; invent
nothing; mark only the affected cells or relations uncertain; never take the PDF library's table as proof - check it
against the page. Ground truth cell by cell, written from page pictures before the extraction ran; categories measured
apart; Delhi Table 7.1 and the Pahal cost table included. Keep it separate from the reading tool; stop after stage 4.

### Stage 3 preserved first

`builds/knowledge/snapshots/correction-stage-3-approved-2026-11-16/`: 170 files (97.9 MB): the code of stages 1 to 3
with the corrected classifier, the policies and conventions, the tests with their results (116 of 116), the
regenerated classification outputs, the attachment outputs, the evidence, and `MANIFEST.json` with the SHA-256 of every
file; stage 1's 55 outputs listed by checksum as unchanged. The manifest says the first snapshot's classifier is the
one before the stage-3 fix and is not the baseline. The first snapshot (stages 1 and 2) was checked intact. At the end
of stage 4, all 170 files of the stage-3 snapshot are unchanged in the working tree.

### Changes

| File | What |
|---|---|
| `machine-learning/knowledge/tools/extract_tables.py` (new) | the table extractor, without a model; writes `builds/knowledge/tables/<id>.tables.json` |
| `machine-learning/knowledge/tools/table-policy.json` (new) | how tables are found and checked, the header, unit, bound, range, mark and footnote words, the proposed corrections, the continuation signals, every threshold with why and the pages it was set from |
| `qa/tests/unit/table_extraction_tests.py` (new) | 35 tests and the ground-truth measure |
| `qa/tests/fixtures/knowledge/table-ground-truth.json` (new) | cell-level expected answers for 7 real tables, written from page pictures before the extraction ran; one row revised after it, stated in the file |

Nothing else changed: not stages 1 to 3, not the reading tool of the development run, not the building-generation
code, not the runtime, not problems 2 and 3. Nothing reads the tables yet.

### What a table holds

- **Raw.** Every cell with the page's own words (never the library's text), visual lines, box in PDF points (pixels for
  a scanned page), row, column, row and column span, blank or not, marks, and its places in the stored page text, so a
  cell points at the page as prose does. A word the PDF prints twice in one place is read once and the second drawing
  is listed in the cell. The grid says which cell covers each place.
- **Checks against the page.** Words inside the table in no cell; grid places in no cell; per cell: a word crossing its
  line, the library's own text differing from the page's words (ligatures, control characters and a few edge letters
  allowed for), two different words printed over each other, letters from a font with no character map, a table inside
  the cell, low recognition confidence. A doubt makes that cell uncertain, not the table.
- **Normalized.** A caption row and note rows inside the table; header rows and each column's header path (a merged
  header covers its columns); column groups ("Open platform" over quantity, unit, rate, amount) and labels inside a
  group, whose values keep both candidate labels and stay uncertain; label columns and each row's label path (a merged
  label covers its rows; a group shown only by layout is uncertain); every value with its number as printed, unit (from
  the cell, the column's header or the caption, said which; the column's unit kept beside a cell's own, "50%" under
  "%age of total plot area"), bound, bracketed second value, amount mark ("/-"), dash; conditions only where words bound
  a number (ranges with inclusion only where the words say it); footnote marks linked to a note in the cell or the one
  note below the table with that mark (several: uncertain; none: not found); proposed corrections beside the printed
  text, never applied, with readings under them marked uncertain; the line just above a table without "Table N" kept
  as an uncertain title.
- **Across pages.** A join only when the first table ends its page, the next opens its page, at least two signals of
  content agree (same columns at the same places, serials go on, no header or the same header, "contd") and no new
  caption stands against it; otherwise "uncertain". Nothing is merged; a continuing part takes the header paths of the
  part before it, pointing to that part's cells.
- **Set aside as no table, with the reason.** A ruled box of one row or one column; a grid whose cells hold no words
  (drawings); a table found again inside a larger one across several of its cells; a text-alignment table whose words
  lie mostly outside the stage-1 run that prompted it, or whose columns cut more than 10% of its words.

### How tables are found

The library's ruled-line finder on every page, counting only drawn lines and thin boxes as rules; the page's drawings
are handed to it turned into the page as shown, every upright four-sided shape as a box (on Pahal page 23, printed
sideways, the library otherwise chained the hairlines either side of a shaded column into one rule and lost a column).
Where a stage-1 table-like run has no ruled table: the finder again with shaded boxes counted, then its text-alignment
finder, checked as above. Scanned pages: rows and columns from the recognised words inside a stage-1 table-like run.

### Tests (model-free)

`D:\personal project\NEXA-4\.tools\python-knowledge\python.exe qa/tests/unit/table_extraction_tests.py` → **35 of 35
pass**; stage 1: 28 of 28; stage 2: 45 of 45; stage 3: 43 of 43 (151 in all; results in
`builds/tmp/stage-4-*.result.txt`). The stage 1 to 3 tests pass unchanged.

- **Pages written in the tests (29 tests)**: raw cells and their places; a one-row box; a merged cell; blank and dash;
  a word crossing a line (only the cells it touches doubt); words printed over each other; a word printed twice; an
  empty grid; a table inside a frame's cell; a turned page; hairlines and a mark beside a shaded column on a turned page
  (the test prints that the library alone loses the column there: edges 100, 160, 224.3, 290, 350); units from headers,
  none from inside a word ("Room"); a merged header; ranges only from bounding words; a misprint kept with its proposal;
  ligature proposals; an amount mark; footnotes below (one, several, none); labels inside a column group; continuation
  (joins, a new caption, one signal only, not at the page foot); the two text-alignment checks; the comparison of two
  readings; unreadable letters; a scanned table's lead-in and rule set aside and a missing value left blank.
- **Real pages (6 tests)**: the ground-truth measure below, and the six brick-bond drawings of NCERT General Mason 11
  page 40 set aside as no table.

**Passing these tests does not prove that tables are read rightly in general.**

### Cell-level ground truth (development pages, not the independent evaluation)

Seven tables, written from page pictures before this stage's extraction ran on them: Delhi Table 7.1 (pages 54-55,
continuation, footnotes in a cell and below), Delhi 7.4 (header units, ranges, the misprint "Upton"), Odisha Table 6
(caption and note inside, two header rows, ranges, dashes; a table the structure tree had fragmented), England's
space standard Table 1 (merged groups, shaded blanks, unit in the caption, a footnote, "39 (37)"), BMTPC digest 1
page 7 (scanned, recognised), Pahal page 23's cost breakup and the first ten rows of its cost estimate (the
previously identified cost table: grouped headers, a right-hand list whose labels stand above their values). One row
of the Pahal estimate was revised after the extraction was seen: the page has no rule between "Brickwork above plinth
( 1:4 )" and the quantity column, so the label's cell spans it (written in the file, with the picture).

| Measured apart | Result |
|---|---|
| Cell text (220 non-blank cells) | 218 exact; 1 matches under a proposed correction ("Open plaƞ orm", a font ligature); 1 blank where "10%" is printed (the recognition program did not read it; left blank, never filled) |
| Missing cells | 0 |
| False cells | 0; no other table found on these pages |
| Row and column association (137 value cells) | 134 right; 2 right and held uncertain; 1 right with its row label under a proposed correction; the right-hand list's values tied to their own label ("min 3" dia bamboo posts"), not to the room item of their row |
| Header inheritance | 51 of 51 through merged header cells; 9 of 9 across pages (Delhi 7.1 page 55) |
| Units | 76 of 76 (cell, header, caption; values with their labels and bounds) |
| Conditions | 9 of 9 (column conditions; row ranges with inclusion only where the words say it; no range read from "Upton 9.0", one read under its proposed correction and marked uncertain) |
| Footnotes | 4 of 4 linked (in the cell, below the table, page 55) |
| Blanks, merges, dashes | 48 of 48, 14 of 14, 2 of 2 |
| Continuation | Delhi 7.1, page 54 to 55: "continues" on three signals |
| Corrections | 2 of 2 proposed, none applied (7 of 7 checks) |
| Held uncertain where the page is ambiguous | Delhi 7.1's door ways row: every value uncertain |

### Real pages looked at (manual inspection)

Beyond the seven tables, 14 pages were drawn as pictures and held against their extraction while the runs were
checked: Pahal pages 23 (a close-up), 27 (every word printed twice), 47, 61 (a real cost table found by text
alignment), 175 and 208 (floor plans made into tables); England B pages 144 (Table B2, no vertical rules: kept) and
185 (its index); England M page 45 (a diagram's labels round a small table); the compendium's page 97 (two texts printed
in one place); NCERT Assistant Mason 10 pages 14 (prose) and 23 (a numbered list), General Mason 12 page 12 (prose and
figure captions), General Mason 11 page 40 (six brick-bond drawings as empty grids). Cell text was read on more pages
in the survey samples. They showed the faults listed below and set every threshold the policy names. Pages seen during
development are now 796 (`.../pages-seen-during-development.json`).

### Whole collection

36 PDF documents with a structure tree, 2,959 pages, in 300 s; no page failed. 864 tables (754 by ruled lines, 101 by
text alignment, 8 by ruled lines and shaded boxes, 1 recognised); 40,401 raw cells (14,956 blank); 26,421 normalized
value cells: 24,970 read, 1,451 uncertain. Doubts: 922 cells of unreadable letters (16 Pahal pages), 262 words
crossing a line, 182 library texts differing, 49 different words printed over each other, 13 tables inside a cell. 32
tables have words in no cell (239 words) and 65 have grid places in no cell, each recorded in its checks. Captions:
206 "Table N", 515 a line above (uncertain), 143 none. Footnote marks: 42 linked, 79 with no note found, 9 uncertain.
Joins: 19 "continues", 69 "uncertain". 1,310 proposed corrections (mostly Pahal's ligature letters). Set aside as no
table: 90 boxes of one row or column, 52 grids with no words, 68 text-alignment grids cutting words, 40 text-alignment
grids mostly outside their run, 2 parts found again. Logs: `third_party/ai_agent_debugging/logs/knowledge-tables/`.

### Stage 3 compatibility

Stages 1 to 3 are unchanged, and their tests pass. How they meet the tables:

- 409 of stage 1's 568 table-like runs lie in a table found here; 159 do not (lists, drawings' labels, runs whose
  table was set aside).
- 2,556 sentences that stage 3 read as reliable prose lie inside table cells, carrying 2,532 claims. 825 of them (813
  claims) lie in short cells of values and labels: there stage 3 read a table's row across its cells as one sentence
  ("2.5 1.2 b)High voltage lines up to and including 11 KV 3.7 1.2 c)High voltage lines above 11 KV ...", Delhi), and
  such claims can tie a value to the wrong label. 1,731 (1,719 claims) lie in long cells, text set in a box (one Delhi
  cell holds 215 words): prose, but without the row and column they stand in.
- 1,219 sentences inside table cells were already not read as prose by stage 3 (headings, fragments, table text).

So stage 3's claims inside tables are not reliable as they stand. Nothing in stages 1 to 3 was changed for this (the
instruction keeps the table tool apart); how claims and tables meet is for the owner to decide before or in stage 5.

### Failures found during the stage, all fixed before this report

1. A sideways page's words matched to tables without turning them (mistake 282).
2. A rule for nested tables that dropped the real cost-breakup table (283).
3. A command hung by a leftover `cat` (284).
4. "Room" giving the unit m (285); "rate" over two grid columns taken for a column group (286).
5. One ground-truth row wrong, revised after the extraction and stated (287); the measure's own faults (288).
6. Text-alignment tables of prose, drawings and an index kept unchecked: 102 of 203 (289).
7. Doubts counted before they were read: 5,905 "library text differs" and 564 "printed over" in the first run, mostly
   noise (290).
8. 51 empty grids from drawings counted as tables (291).
9. From the ground-truth pages: serials taken for values, cell lines split by the PDF, a note inside a cell cut, a mark
   between a number and its unit, a wrapped caption row, a value cell over two grid columns losing its header, a scanned
   table split one per line, the library's grid losing a column on a turned page, a frame taken for the outer table,
   the in-cell note's words counted as a text cell.

### Known limits (not fixed in this stage)

- **Footnotes on a later page.** A note printed after the last page of a long table (England B Table B2's † and ‡) is
  not searched: most of the 79 marks with no note found are of this kind.
- **Drawings with ruled boxes and words** still come out as tables (Pahal's plan pages; their unreadable letters are
  marked); 24 tables have under 15% of their cells filled, real forms among them.
- **Contents pages in two columns** that stage 1 calls table-like pass the text-alignment checks (England's contents).
- **Unit columns.** A column headed "unit" ("cft", "R.ft") is read as words; it is not tied to the quantity beside it.
- **Header rows** are found by layout (the first row with a value after the label columns); a table whose first data
  row holds no number may be misjudged. A title above a table without "Table N" stays uncertain.
- **Grids the library builds wrongly** are flagged (words in no cell, places in no cell) but not rebuilt.
- **Recognition.** One scanned table was found; a value the recognition did not read stays blank.
- **Ground truth.** Seven tables, all development pages. A borderless text table (Table B2) and a "(contd.)"
  continuation were looked at but have no cell-level answers yet. Thresholds are the agent's, from the pages named.
- **No model reading is used.**

### Evidence

- Any page: `third_party/ai_agent_debugging/scratch/knowledge-foundation/show_tables.py <document> <page>`; its
  picture: `.../render_page.py <document> <page> [dpi] [top bottom] [left right]`.
- The measure: `builds/knowledge/tables/ground-truth-measure.json`; the collection: `builds/knowledge/tables/collection-survey.json`
  (`.../survey_table_run.py`, `.../survey_stage3_overlap.py`, `.../survey_text_tables.py`).
- Checksums (SHA-256, first 16): `extract_tables.py` eed3365813a90a57..., `table-policy.json` 2116ac99ff12cf0e...,
  `table_extraction_tests.py` 4cd9f09b1eea8e78..., `table-ground-truth.json` 19de001bf6c0d124...; all 38 outputs in
  `builds/knowledge/tables/STAGE-4-CHECKSUMS.json`; the 170 files of the stage-3 snapshot unchanged.
- The separation check passes (159 product sources); no product file names the table tool or its output.
