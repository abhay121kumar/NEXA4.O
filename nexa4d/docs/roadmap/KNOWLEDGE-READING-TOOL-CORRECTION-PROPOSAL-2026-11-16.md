# The reading tool: what is wrong, a correction proposal, and the test plan (2026-11-16)

**Status: a proposal for the owner's ruling. Nothing in the tool was changed. No bulk reading was run.**
The owner's requirement is saved word for word in `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md`
(Requirement 7: six requirements; "do not implement the correction or run bulk model extraction yet"; "show me a small
test plan containing difficult examples like today's four failures").

## 1. Problem statement

The reading tool (`machine-learning/knowledge/tools/read_requirements.py`) gives NEXA's own language model some
passages about a part and asks it to fill a form. In the test of 2026-11-16 (the part "window", 527 s) it wrote 17
statements: 3 kept the source's meaning, 12 did not, 2 were set aside by the tool's own check. A statement that is
wrong but looks sourced is worse than no statement, so the tool cannot be run on the whole collection as it is.

## 2. Findings: where each of the six requirements fails, in the code

Read on 2026-11-16: `machine-learning/knowledge/tools/read_requirements.py` (whole),
`machine-learning/knowledge/tools/build_passages.py` (whole), `machine-learning/knowledge/tools/extract_text.py`
(whole), and the test's output `builds/knowledge/requirements/window.json` beside its passages.

| # | The owner's requirement | What the tool does today | Evidence |
|---|---|---|---|
| 1 | Pick passages by source, applicability and subject | A passage may be picked when it holds the part's word once, anywhere. The pick is by word similarity to three fixed search lines; the only rule about sources is "at most three passages from one document". Nothing asks where a document applies or what standing it has | Lines 170 to 193. In the test 6 of 16 passages were from an American book of 1851 and none of the 142 Indian passages that name a window was picked |
| 2 | Record the type and authority of the knowledge | The form has no place for it. The manifest holds only a place name per document, used later to mark "regulation or not" | The two forms, lines 206 to 225; no statement of the test says what kind of knowledge it is |
| 3 | Keep complete conditions, exceptions, units and context | The condition is a text of at most 80 characters, a placement rule 110, a reason 140: longer ones are cut mid-word. Units are a fixed list with no feet or inches (Pahal is in feet). The bound must be one of "at least, at most, exactly, about". The passages themselves are made by joining paragraphs up to about 900 characters, and a paragraph is broken at any line that starts with a number written like "0.75" (taken for a clause number) | Lines 34, 39, 209 and 220 to 224 of the reading tool; lines 18 to 32 of `build_passages.py`. Test: the exception came out as "(leaded/c". In `builds/knowledge/document-text/passages.jsonl`: passage `in-hbd-06:4:1` ends "the window sill is kept between" and `in-hbd-06:4:2` starts "0.75 m to 1.00 m above the floor level"; `in-dl-ubbl-2016:55:3` holds the kitchen's window rule but a reader given only items "b" and "c" would not know it is about a kitchen; table 7.1 of Delhi (`in-dl-ubbl-2016:54:2`) is one run of numbers with its two columns lost |
| 4 | Check the meaning against the passage | The check asks two things only: does the passage hold the part's word, and does the number appear somewhere in the passage | Lines 244 to 251. It let 12 wrong statements through and stopped 2 |
| 5 | Keep whether the source requires, recommends, permits or gives an opinion | The form asks for "needs" and "relations", so everything the model writes becomes a need or a relation. "May" has no place in the list of bounds, so it becomes "at most" | Test: "you may use 4mm glass" became "at most 4 mm"; an 1851 author's liking for mullions became "needs a mullion" |
| 6 | Reject what the passage does not establish | The model says "covered: yes, partly or no" once for all eight passages; after that it must fill lists of up to five needs and five relations. There is no way to say "this passage says nothing about the part" for one passage, and no "uncertain" | Test: from a passage about the rooms of a house plan, which names a window once in passing, the model wrote that a window "connects" the kitchen, pantry, china-closet, scullery and veranda |

One more finding, outside the six: the tool reads a part at a time and takes about 9 minutes a part. That cost is
kept in view below.

## 3. The correction proposed (not implemented)

One generic way for every part, space or topic. No list of parts, no rule about a part, in the code.

**A. Pick passages by source, applicability and subject (requirement 1).**
- Each document's record says, as data in the manifest: its standing (law of a named place · national standard ·
  government guidance · textbook · worked examples · historical book) and where it applies (country, state). A
  reading says what it is for ("India, generic"). Documents that do not apply there are left out, and are read only
  when asked for, with their place written on every statement. The order among the rest is by standing.
- A passage is picked when the part is its subject: the part's word is in the clause's own heading or defined term,
  or the model, asked one short closed question for that passage alone ("is this passage about the part: yes / it only
  names it / no"), says yes. A passage that only names the part is not read for statements.
- The passages are cut by clause, not by length: a clause keeps its heading, its lettered items, its "provided that"
  and its table with the column heads. A sentence is never cut at a number.

**B. Read one passage at a time, and copy before writing (requirements 3 and 6).**
- For one passage the model first copies, word for word, each sentence that states something about the part. NEXA
  checks that every copied sentence is in the passage, letter for letter. A statement with no such sentence is
  dropped. This is the main guard against invention: nothing can be written that is not standing on quoted words.
- Then the model fills a form for each copied sentence. An empty answer is the normal answer: the form begins with
  "this passage states nothing about the part", and there is no list to fill up.
- The condition and the exception are copied sentences too (checked the same way), with no length that cuts them.
  The unit is kept as written, with the metric value beside it when it was converted.

**C. The nature of the statement, from the source's own words (requirements 2 and 5).**
- Every statement says which one it is: requirement · prohibition · recommendation · permission · measurement or
  fact · definition · design principle · example · observation or opinion.
- NEXA checks the nature against the words of the copied sentence: "shall, must, is required" for a requirement;
  "shall not, must not, prohibited" for a prohibition; "should, recommended, preferably, advisable" for a
  recommendation; "may, is permitted, can be" for a permission; "usually, typically, generally" for an observation;
  "means, is defined as" for a definition. A statement whose words do not carry its nature is marked uncertain, never
  kept as a requirement.
- The authority comes from the document's record, never from the model: a requirement in Delhi's bye-laws is "law, in
  Delhi"; the same word "must" in a textbook is "a textbook says"; in a book of 1851 it is "an author's view". A
  requirement one document reports from another ("NBC 2016 requires ...") names both.
- Only a requirement or a prohibition from a law or a national standard that applies to the place may ever bind a
  design. Everything else is advice with its source.

**D. Check the meaning, independently (requirement 4).**
- Checks NEXA makes without a model: the copied sentence is in the passage; the number and its unit are in the copied
  sentence itself (not merely somewhere in the passage); the thing measured is named in that sentence; the nature's
  words are there; the part is named in the sentence or in its clause's heading.
- A second question to the model, which sees only the copied sentence and the finished statement: "does the sentence
  say this: yes / no / only partly", and the reverse: "what does this sentence require, permit or describe?", held
  against the statement. A "no" or "partly" marks the statement rejected or uncertain, with the reason.
- A person reads a sample from every domain against its page before the domain counts (the readiness definition).

**E. What is kept and reported (requirement 6).** Three piles, never mixed: accepted (with the copied sentence,
document, page, standing, place, nature, condition, exception), uncertain (with the reason) and rejected (with the
reason). A run reports all three counts, and the passages that gave nothing.

**What does not change:** the building-generation code, the pack NEXA reads today, any design decision, any runtime
behaviour. The correction is inside the knowledge tools and their output under `builds/knowledge/`.

## 4. The test plan: difficult examples, each with the right answer written before the tool is run

Every example is a real passage on this machine (`builds/knowledge/document-text/passages.jsonl`; the id is
document:page:number). The first six are today's failures. "Right answer" is what a careful person reads there.

| # | Passage | The source's words | The right answer | Tests | The tool today |
|---|---|---|---|---|---|
| T1 | `uk-adk:43:1` | "b. In traditional leaded or copper lights, when fire resistance is not important, you may use 4mm glass." | A permission: 4 mm glass may be used, with both conditions kept whole. Never "at most 4 mm". Marked: England, guidance, not for India | 5, 3, 2 | Wrote "at most 4 mm" |
| T2 | `uk-adk:43:1` | "5.7 Small panes should be provided in accordance with all of the following. a. In a small annealed glass pane, use glass with a minimum 6mm nominal thickness except in the situation described in b." | At least 6 mm nominal thickness, in a small annealed pane; the exception kept whole and tied to item b; a recommendation of guidance ("should"), not a mandatory rule | 3, 5 | Number and bound right; the exception cut to "(leaded/c"; no nature |
| T3 | `downing:76:1` | "so much do we value the mullion in houses of this style that we would retain it ..."; "the brackets ... under the hood, must be kept high enough to allow the shutters to open and shut freely" | For an India-generic reading the passage is not picked at all. If the book is asked for: one opinion of the author (he values the mullion in houses of this style), and one building note with its condition (where outside shutter blinds are used, the brackets are kept high enough). No statement that a window needs a mullion, a sash, shutters, brackets or a hood | 1, 5, 6 | Wrote five "needs" |
| T4 | `downing:227:1` | A description of the rooms of one house plan; "window" comes once: "so as not to overlook the library window" | Nothing about a window: rejected, zero statements | 1, 6 | Wrote five "connects" statements |
| T5 | `uk-adb:29:3` | The labels of a diagram: "NOTE: 1100mm above 1800mm at 6m max. stair height without top landing side of stairway ..." | Uncertain or rejected: these are a drawing's labels, the sentence that gives them meaning is not in the text | 4, 6 | Wrote "above 1800mm: at least 1100 mm" |
| T6 | `uk-adb:29:3` | (the same passage) | No number that is not in the passage (the tool wrote 1600 and 1000 mm) | 6 | Stopped by the number check; must stay stopped |
| T7 | `in-dl-ubbl-2016:55:3` | "7.2.1 Kitchen: Every room to be used as a kitchen shall have ... c. At least a window not less than 1.0 sq.m or one tenth of the floor area whichever is more, in area opening directly to an interior or exterior open space, but not into a shaft (unless mechanically ventilated)." | A requirement about a kitchen's window (the subject "kitchen" kept): area at least the larger of 1.0 sq.m and one tenth of the floor area; opening directly to an open space; a prohibition: not into a shaft; the exception: unless mechanically ventilated. Law, Delhi only | 1, 3, 5, 2 | Not picked |
| T8 | `in-dl-ubbl-2016:67:1` | "All habitable rooms shall have for the admission of sun/natural light and air, one or more apertures, such as window, glazed door and fan lights, opening directly to the external air or into an open verandah not more than 2.40 m in width." | The requirement is on habitable rooms: one or more apertures; a window is one allowed kind ("such as"). Not "a room must have a window". The 2.40 m is the verandah's width, not a window's. The passage's cut-off last sentence is said as cut, not completed | 3, 4, 6 | Not picked |
| T9 | `in-mbbl:73:1` | "Parapet walls and handrails provided on the edges of roof terraces, balcony, verandah, etc shall not be less than 1.0 m and not more than 1.2 m in height from the finished floor level." (the same passage gives a chimney 0.9 m and 0.6 m) | For a parapet: both bounds, 1.0 m to 1.2 m, measured from the finished floor level, at those edges. The chimney's numbers are not given to the parapet. Standing: a model for states, not law by itself | 3, 4, 2 | Not read |
| T10 | `in-hbd-06:4:1` and `in-hbd-06:4:2` | "Usually, the window sill is kept between 0.75 m to 1.00 m above the floor level. The window sills should be higher for rooms where privacy is required (for toilets, bath, WC etc). The top of the window should preferably be at the same level as that of the door." | Three statements of three natures: usual practice (sill 0.75 to 1.00 m above the floor), a recommendation (higher sills where privacy is needed), a preference (top level with the door's). None is a requirement. The first sentence must be read whole although today's cutting splits it at "0.75 m" | 5, 3 | Not read |
| T11 | `in-hbd-06:4:1` | "Typically, the heights of all the door is kept as 2.10 m and the width of the main door is kept as 1.00 m, inner door as 0.9 m ..." | For a door: typical values, each with which door it is. Not minimums | 5, 3 | Not read |
| T12 | `in-ndma-eq-guidelines:56:1` | "Clause 12 Requirements of Parts of Buildings of NBC 2016 (Part 3) requires the area of a single-room habitat to be at least 9.5 m2, and the room width to be at least 2.4 m." | A requirement of NBC 2016 Part 3 clause 12, as reported by the NDMA guidance: both documents named. The passage's cut-off end is not completed | 2, 6 | Not read |
| T13 | `in-dl-ubbl-2016:54:2` | Table 7.1: "Habitable Rooms Area 7.5sq.m Width 2.1 m Height 2.75 m Area 9.5sq.m ..." with the column heads "dwelling unit up to 50 sq.m area" and "above 50 sq.m area" | Each number with its column's condition, or the passage marked "a table whose columns are not certain". Never a number without its condition | 3, 6 | Not read |
| T14 | `in-dl-ubbl-2016:16` (clause 1.4.128) | "Window: An opening to the outside other than a door which provides all or part of the required natural light or ventilation or both to an interior space and not used as a means of egress/ingress." | A definition. No requirement is made from it | 5 | Not read |
| T15 | `in-dl-ubbl-2016:67:2` | "7.21 Ventilation Shaft ... shall not be less than the values given below ... However, it is not mandatory in case of buildings where mechanical ventilation is provided." | A requirement with its table, and its exception kept: not mandatory where mechanical ventilation is provided | 3, 5 | Not read |
| T16 | `in-pahal:23:3` | A cost table of one worked rural house: "Window (With 2nd class treated timber) wooden frame, section 4\"x3\" 5.12 cft 700.00 3586.3" | An example: one item of one worked design, with its unit as written (cubic feet, rupees). Not a rule, not a general size or price | 5, 3, 2 | Not read |

**How the test is passed.** For each example, a person holds the tool's output against the right answer:
- no statement that the passage does not support (T3, T4, T5, T6 must give none of the wrong ones);
- the nature right in every statement (a permission never a limit, a recommendation never a requirement, an opinion
  never a need);
- every number with its unit, its thing, its condition and its exception whole;
- the standing and the place taken from the document's record;
- a passage that gives nothing is reported as giving nothing.

All sixteen must pass. One wrong accepted statement fails the test; an "uncertain" where the right answer is a clear
statement is counted and shown, and is a weakness, not a failure. A second set of examples, kept unread until the
tool passes this one, is run after (so the tool is not fitted to these sixteen).

**Time, as estimates from the measured run of 2026-11-16 (527 s for two questions over 16 passages):** reading one
passage alone about 60 to 90 s; the second question about 30 to 40 s a statement. The sixteen examples: about 35
minutes of the 7B model, in a visible terminal. The whole collection is decided only after the owner has seen that
result.

## 5. For the owner's ruling

1. Is the correction of section 3 the right one? (A: pick by standing, place and subject; B: copy the sentence
   first; C: nature from the words, authority from the record; D: an independent check; E: three piles.)
2. Are the sixteen examples and the pass rule right, and is anything missing from them?
3. The passages are cut again by clause (part of A). This changes `machine-learning/knowledge/tools/build_passages.py`
   as well as the reading tool. Both are knowledge tools; neither is building-generation code.
