# Knowledge foundation: audit and status (started 2026-11-16)

The owner's requirement: `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md` (saved word for word, with the
correction of about 12:25). This file is its status. No building-generation code is changed in this phase.

**Problem statement.** NEXA designs a house from the local model's general knowledge and from conventions written in
code. The construction knowledge it should decide from is mostly not on the machine, and what is on the machine is
mostly not extracted or not used. The goal is a generic, reusable knowledge foundation for residential design - any
plot, building type, family, orientation, place and budget - not the knowledge for one house.

**Revised on 2026-11-16 at the owner's correction.** The first version of sections 2, 6 and 7 was built round one brief
(the 30 by 40 feet duplex); the owner: "The 30 × 40 duplex is only one test case. It is not the product requirement."
They are now built round knowledge domains and kinds of applicability; that brief is one of ten tests (mistake 262).

Status words: **Done** (with its evidence) · **In progress** · **Not started**.

| Deliverable | Status |
|---|---|
| 1. Inventory of existing knowledge | Done, 2026-11-16 (section 1); every document catalogued (section 1.8, `builds/knowledge/document-catalogue.md`) |
| 2. Knowledge-gap report, by domain and by kind of applicability | Revised version done (section 2); the map of the 16 domains: `docs/baseline/KNOWLEDGE-DOMAIN-MAP-2026-11-16.md` |
| 3. Prioritised list of missing resources, across the domains | Revised version done (section 3); every address still to be opened and checked |
| 4. The collected resources, with source references | In progress: 23 free Indian documents collected and recorded on 2026-11-16 (section 4) |
| 5. Organisation plan round reusable knowledge | Outline (section 5) |
| The generic list of building components from technical sources (Requirement 7) | First version done: 558 definitions, 402 terms, word for word with document and page (section 1.8) |
| The reading tool: investigation, correction proposal, test plan (Requirement 7) | Written for the owner's ruling: `docs/roadmap/KNOWLEDGE-READING-TOOL-CORRECTION-PROPOSAL-2026-11-16.md`. Nothing implemented |
| 6. Generic coverage matrix, on ten representative briefs | First version done (section 6): today's evidence only |
| 7. Definition of "ready", by domain coverage and evidence quality | Proposed (section 7), for the owner's ruling |

## 1. Inventory: what exists today

How this was read: `builds/resources/resources-list.md` (the resources tool's own list),
`third_party/ai_agent_debugging/scratch/knowledge-foundation/inventory_of_extracted_knowledge.py` (counts of what was
extracted) and `third_party/ai_agent_debugging/scratch/real-surfaces/show_knowledge_in_use.py` (what NEXA is given).

### 1.1 Documents in `resources/documents/` (18 files on the morning of 2026-11-16; 41 by the evening, section 1.8)

"Extracted to text?" is as it stood in the morning; Delhi, Odisha and Pahal were extracted in the afternoon (1.6).

| Document | Issuer, date | Applies to | Extracted to text? |
|---|---|---|---|
| Model Building Bye-Laws 2016 | Ministry of Housing and Urban Affairs, India | A model for states to adapt; not law anywhere by itself | Yes, 270 pages, 709 passages |
| Unified Building Bye-Laws for Delhi 2016 (to Feb 2020) | Delhi Development Authority | Delhi only | **No** |
| Odisha Planning and Building Standards Rules 2020 | Government of Odisha | Odisha development authority areas | **No** |
| Pahal: compendium of rural housing typologies | CSIR-CBRI / Ministry of Rural Development | Rural houses by region of India | **No** |
| Approved Documents A, B, F, J, K, L, M, O | UK government, 2013 to 2026 | England only | Yes, 8 documents |
| Nationally described space standard, 2015 | UK government | England only | **No** |
| Vitruvius, Ten Books on Architecture (1914 translation) | Historical book | Not a standard | Yes |
| Downing, The Architecture of Country Houses (1851) | Historical book, USA | Not a standard | Yes |
| 3 saved pages (India's states list and portal) | National Portal of India | Names of states | Used for the places list |

### 1.2 Prices in `resources/prices/` (170 files)

13 official rate books and wage orders (CPWD Analysis of Rates for Delhi 2023 in two volumes, Arunachal Pradesh
analysis 2021 and schedule 2023, a Schedule of Rates 2022, Odisha and central wage notifications) and 157 saved store
pages of 2026-11-08. In the product: 31 kinds of work with CPWD 2023 quantities, 37 items, 254 store offers, 6 Odisha
wages, and two plinth-area rates.

### 1.3 Pictures in `resources/pictures/` (168 files)

Parts 97, outside 57, buildings 6, equipment 4, furniture 3, materials 1. They say how things look, not how a house is
designed. 17 surface pictures are cut from them for the Studio.

### 1.4 What was extracted from the documents

- 4,416 passages from 11 documents: Downing 1,101, Vitruvius 882, the Indian model bye-laws 709, the eight English
  documents 1,724 together. **45 percent of the passages are from two historical books; 16 percent are Indian.**
- NEXA's own model read the passages for 22 parts and wrote statements.
- The pack NEXA reads (`backend/assets/knowledge/requirements/requirements-from-documents-v1.json`, built
  2026-10-22): **71 statements**, 10 parts (staircase 17, door 10, walls 9, window 8, foundation 7, roof 6, ground floor
  5, first floor 3, floors 3, structural frame 3). By document: England 44, **India 16**, the two old books 11.
  **Only 8 of the 71 may size what is built** (one sentence of a regulation holding the part, the measure and the
  number); the other 63 are only suggestions.
- A newer pack (2026-10-30, `builds/knowledge/packs/requirements-from-documents-v1.json`): 162 statements, 20 parts,
  the rooms included, India 43, 19 that may size. **Built and never switched on.**

### 1.5 What NEXA is given while it designs

| File | Holds | Used for |
|---|---|---|
| `backend/assets/knowledge/dwelling-candidates-20260913/wikidata-house-candidates.json` | 72 "a house has this part" names from Wikidata | A list of part names handed to the model |
| `backend/assets/knowledge/dwelling-candidates-20260913/bot-vocabulary.json` | 12 definitions of relations | Meanings of relation words; states no fact about a house |
| The 71 statements | above | A size check after the plan; relation statements as suggestions to the model |
| `backend/assets/knowledge/vocabulary/price-book-v1.json` | prices | The price list |
| The look files beside it (styles, finishes, look, textures) | the look | Drawing |

Evidence of use in a real run (13 November): "24 candidates from bot + wikidata" were given to the model; "Sizes from
the documents: 6 rule(s) for parts of this thing; 0 met, 0 set by them" - the documents changed nothing in that house.

### 1.6 Done on 2026-11-16, afternoon: the documents already on the machine, extracted

The owner, about 12:50: "before downloading new material, inspect and extract the resources we already have but
haven't used, including Pahal, Delhi and Odisha documents. Avoid duplicate work"; and both kinds of knowledge are
wanted, how a building should be designed and how its components are constructed; and every resource's licence or
usage restrictions are recorded from the beginning.

- The product's own extraction step was run, unchanged, over all 15 documents of the manifest
  (`machine-learning/knowledge/tools/extract_text.py`, started by
  `third_party/ai_agent_debugging/scratch/knowledge-foundation/run_extract_text.py`, which only adds the PDF library's
  folder to the path). Newly extracted: **Pahal 341 pages, Delhi 222 pages, Odisha 145 pages**, and England's space
  standard 5 pages.
- The passages were cut again (`machine-learning/knowledge/tools/build_passages.py`): **5,670 passages, up from
  4,416**. Indian documents now give 1,954 of them (34 percent, up from 16): the model bye-laws 709, Delhi 634, Pahal
  419, Odisha 192.
- On how many pages of each Indian document each domain's words appear
  (`third_party/ai_agent_debugging/scratch/knowledge-foundation/topics_by_document.py`; a count of pages naming a
  topic, not of statements, and no proof of what a page says):

| Domain | Model bye-laws (270 pages) | Delhi (222) | Odisha (145) | Pahal (341) |
|---|---|---|---|---|
| 1 Site and plot | 65 | 63 | 46 | 47 |
| 2 Regulations | 97 | 104 | 49 | 3 |
| 3 Building types | 35 | 25 | 13 | 60 |
| 4 Spaces | 44 | 32 | 28 | 92 |
| 5 Relations between spaces | 47 | 44 | 42 | 13 |
| 6 Family and use | 104 | 85 | 51 | 31 |
| 7 Components | 95 | 76 | 44 | 202 |
| 8 Structure | 55 | 57 | 33 | 170 |
| 9 Envelope | 60 | 42 | 32 | 193 |
| 10 Stairs and safety | 116 | 92 | 57 | 15 |
| 11 Daylight and ventilation | 44 | 44 | 20 | 10 |
| 12 Climate response | 24 | 27 | 14 | 24 |
| 13 Services | 112 | 83 | 77 | 11 |
| 14 Materials and methods | 50 | 39 | 25 | 189 |
| 15 Quantities and cost | 217 | 187 | 123 | 220 |
| 16 Reference designs | 77 | 35 | 27 | 182 |

  What it shows: Pahal is the richest document on the machine for components, structure, envelope, materials and
  worked house types; the three rule documents are the richest for regulations, stairs, services and spaces.
- **Not done yet:** NEXA's own model has not read these new passages into statements (step 4 of the knowledge tools,
  which needs the language model), so nothing new is in a pack. The pack NEXA reads is unchanged.
- One new document was downloaded before the owner's word to extract first: the IITK-BMTPC Earthquake Tips (2015, 76
  pages, 8.8 MB), through the resources tool's `add`, to `resources/documents/books/`. It is not in the manifest yet,
  so it is not extracted.
- Licence and date, in each document's own words where it has them, written into the records of five documents by
  the tool's `register` (`third_party/ai_agent_debugging/scratch/knowledge-foundation/licence-facts-1.json`): the
  Earthquake Tips ("may be reproduced without changing its contents with due acknowledgement", page 74); the model
  bye-laws ("may be used for educational or other purposes with due credits", page 4); Pahal, Delhi and Odisha state
  no conditions in the document, and their records say so. The tool's check after: 357 files, 357 records, 0 problems.

### 1.7 The reading test of 2026-11-16, 12:51 to 13:00: one part, judged statement by statement

The owner, about 12:55: a model's reading of a passage is not verified knowledge; show the journey of real passages;
report extracting, generating and making usable as three separate stages; decide on the full run only after.

The product's reading tool, unchanged (`machine-learning/knowledge/tools/read_requirements.py`), read the passages for
one part, "window" (the first name in NEXA's own list of a house's parts), with the 7B model. Output:
`builds/knowledge/requirements/window.json`; printed beside its passages by
`third_party/ai_agent_debugging/scratch/knowledge-foundation/show_reading.py`. The older readings are kept aside in
`third_party/ai_agent_debugging/scratch/knowledge-foundation/requirements-before-2026-11-16/`.

**Time:** 527 s for one part (13 s to name its words, 257 s for what it is and needs, 243 s for sizes and placement),
with 5.5 GB of memory free at the start.

**Stage 1, extracting passages: works.** 5,670 passages with their document and page; 142 Indian passages name a
window, among them real rules (Delhi page 55: a kitchen window "not less than 1.0 sq.m or one tenth of the floor area
whichever is more"; Delhi page 67: lighting and ventilation of habitable rooms).

**Stage 2, generating statements: not good enough to run on everything.**
- Which passages the model is given: 16 were picked (8 for each question) by word similarity alone. 6 are from an
  American book of 1851, 9 from England's rules, **1 is Indian, and it is about plot sizes for group housing**. None of
  the 142 Indian window passages was picked. Nothing in the picking looks at where a passage applies.
- 17 statements were written. Read against their passages by the agent:
  - 3 keep the source's meaning, number, unit and condition (glass at least 6 mm in a small annealed pane; a small
    pane at most 0.5 m2; at most 250 mm wide). All three are England's rules.
  - 1 turns the meaning round: the source says "you may use 4mm glass" (a permission) and the statement says
    "at most 4 mm".
  - 5 turn a remark of taste in the 1851 book into a need ("needs a mullion", "needs a sash", shutters, brackets, a
    hood), each with a reason the passage does not give.
  - 5 are about something else altogether: from a passage on the rooms of a house plan, with no window in it, the
    model wrote that a window "connects" the kitchen, the pantry, the china-closet, the scullery and the veranda.
  - 1 is a jumble of a diagram's labels ("above 1800mm: at least 1100 mm").
  - 2 were set aside by NEXA's own check (a number not in the passage). The check let the other 12 wrong ones through:
    it only asks whether the passage names the part or holds the number.
- No statement says what kind of knowledge it is (principle, requirement, recommendation, measurement, method), and
  none says where it applies beyond a condition copied, sometimes cut off mid-word, from the sentence.

**Stage 3, usable by NEXA: nothing.** The reading is a file under `builds/`; the tool's own header says "Nothing in the
product reads it yet". Statements reach NEXA only when a pack is built from them and switched on, and NEXA then loads
the whole pack once at start: it has no retrieval of the statements that apply to a decision.

**What it means:** the full reading is not run with the tool as it is. It would take about 9 minutes a part and would
mostly produce statements like these.

### 1.8 Done on 2026-11-16 after the owner's Requirement 7 (about 13:15): the approved non-invasive work

No building-generation code, design decision or runtime behaviour was touched. No model was run. The reading tool is
unchanged.

**a. The 19 picture descriptions, judged against their pictures:** right 6, small faults 12, wrong 1. The table and
what it shows are in `docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md` (point 4, second round).

**b. 22 more free Indian documents found, checked, downloaded and recorded** (with the Earthquake Tips of the
morning: 23). Each was found by a web search, asked once for its first bytes
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/check_addresses.py`), downloaded by the resources
tool's `add` into the existing folder `resources/documents/books/`, and its rights and date then read from its own
pages and written into its record by the tool's `register`
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/licence-facts-2.json`). The tool's check after: 379
files, 379 records, 0 problems. The list is in section 4.

**c. All of them extracted and cut into passages** by the product's own steps, unchanged
(`machine-learning/knowledge/tools/extract_text.py`, `machine-learning/knowledge/tools/build_passages.py`), after the
23 were added to `machine-learning/knowledge/sources-manifest.json`: **7,275 passages, up from 5,670; 3,559 of them
are Indian (49 percent; this morning 16 percent)**. Six of the twelve digests are scans with no text in them (91
pages): the extraction step cannot read them, and they gave no passage.

**d. The catalogue of every document:** `builds/knowledge/document-catalogue.md` - 38 documents, 3,523 pages, 3,221
with text; for each its issuer, where it applies, its usage words, its passages, and on how many pages each of the 16
domains' words appear (`third_party/ai_agent_debugging/scratch/knowledge-foundation/document_catalogue.py`).

**e. The map of the 16 domains:** `docs/baseline/KNOWLEDGE-DOMAIN-MAP-2026-11-16.md` - for each domain its
questions, its topics, where it applies, which domains it needs first, and where it sits in the documents today.

**f. The list of building components from technical sources:** `builds/knowledge/component-list-from-documents.md`
(every definition: `builds/knowledge/defined-terms.jsonl`). 558 definitions of 402 different terms, each the
document's own words with its page, found by their written form with no model
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/defined_terms.py`): Odisha 150, the model bye-laws 134,
Delhi 129, and 145 from the glossaries and lessons of five textbooks. Sorted by the first telling word of each
definition: 58 terms are parts of the building's fabric (balcony, canopy, chajja, cornice, damp-proof course,
external wall, footing, foundation, lintel, mumty, parapet, partition, plinth, staircase, ventilator, window ...) and
60 are rooms, spaces or levels. Its limits, said plainly: the sorting is by word lists the agent wrote, a reading aid
and not knowledge (some terms are in the wrong pile, 49 are in none); a part the documents describe but never define
(door, beam, column, slab, sill) is not in it yet; nothing in the product reads it. It replaces nothing yet: the 72
Wikidata names NEXA is given today are unchanged.

**g. The reading tool investigated; the correction proposal and the test plan written** for the owner's ruling:
`docs/roadmap/KNOWLEDGE-READING-TOOL-CORRECTION-PROPOSAL-2026-11-16.md` - where each of the six requirements fails in
the code, the correction proposed, and sixteen difficult examples (today's failures among them), each with its right
answer written before any run. Nothing was implemented.

**Found on the way, not yet done:**
- Six scanned digests (things to know, roles, procedures, foundations, superstructure, plastering) need character
  recognition to be read. A recognition program is already on this PC (Tesseract); using it means a small addition
  to the extraction step.
- The one free source found for the design side (domains 4, 5 and 6), the INFLIBNET e-book "Residential space
  designing", is web pages; the extraction step reads PDF and plain text only. Not downloaded.
- The digest the issuer's page lists as "Electrification" is in fact "Prevention of Dampness" (named so in the
  folder and the record, mistake 263). So nothing on electricity in a house is on the machine.

## 2. The knowledge NEXA needs, and the gaps

### 2.1 Five kinds of knowledge, by where each applies

A statement is reusable only when it says where it applies. Every statement belongs to one of these, and is retrieved
by it:

| Kind | Applies | Examples of what it holds | Changes with |
|---|---|---|---|
| U. Universal principles | Any house anywhere | A load must have a path to the ground; an opening is in a wall or a roof; a room needs a way in; water runs downhill | Nothing |
| N. National standards and guidance | Anywhere in India | Least room sizes and heights, stair dimensions, daylight and ventilation openings, structural design, methods of measurement | The edition of the standard |
| L. Local regulation | One state, city or authority | Setbacks, ground coverage, floor area ratio, height, parking, plot subdivision | The place and the date |
| C. Climate and hazard guidance | One climate zone, seismic zone, wind or flood region | Orientation, shading, roof form, wall heat limits, earthquake bands, cyclone fixing | Where the plot is |
| T. Building-type guidance | One kind of house or system | Single-storey, duplex, three storeys, row house, courtyard house; load-bearing masonry, framed concrete, confined masonry | The type chosen |

The customer's own constraints (plot, rooms, people, budget, wishes) are a sixth thing, **P**: they come from the
brief, are never stored as knowledge, and always win unless a law or a safety rule is broken.

### 2.2 The domains, and what exists for each today

"Have" is a document on the machine; "in use" is a decision that reads it. Kinds are those of 2.1.

| # | Domain | Kinds needed | Have today | In use today | The gap |
|---|---|---|---|---|---|
| 1 | Site and plot (shape, size, slope, access, soil) | U, L, C | Model bye-laws | No | Nothing on plot shapes, corner or narrow plots, slopes, soils |
| 2 | Regulations (setbacks, coverage, floor area ratio, height, parking) | L | Model bye-laws (a model, not law); Delhi 2016; Odisha 2020 | No | Delhi and Odisha not extracted; no other state; no way to pick the rules of the customer's place |
| 3 | Building types and configurations | T, U | Pahal (rural types) | No | Not extracted; nothing on duplex, multi-storey, row or courtyard houses |
| 4 | Spaces (kinds of room, purpose, least size and height) | N, L | Model bye-laws; England's space standard (not applicable) | A table in code, "to be checked" | The National Building Code is missing; room statements exist only in the pack that is switched off |
| 5 | Relations between spaces (beside, apart, privacy, circulation) | U, T | Nothing reliable | Planner policy in code | Entirely missing |
| 6 | Family and use (people, elderly, accessibility, daily life in Indian homes) | N, U | Nothing Indian | No | Entirely missing |
| 7 | Components and assemblies (what a home contains, what each needs and joins) | U, N | 72 names from Wikidata; 63 suggestion statements | Names to the model | No catalogue with purpose, dependencies and connections (the checkpoint's 1a) |
| 8 | Structure (system, foundations by soil, spans, load path, earthquake, wind) | N, C, T | England's Approved Document A (not applicable) | A rule in code | Nothing Indian at all |
| 9 | Envelope (walls, openings, roofs, damp and water) | U, N, C | Model bye-laws; England's rules | Suggestions | Mostly English; nothing on Indian roofs and waterproofing |
| 10 | Stairs, vertical movement, safety | N, L | Model bye-laws; England's K and M | Suggestions | 17 statements, mostly English and about fire escape |
| 11 | Daylight and ventilation | N, C | Model bye-laws (42 pages) | No | Nothing extracted into use |
| 12 | Climate response (zones, orientation, shading) | C | Nothing | No | Entirely missing |
| 13 | Services (water, drainage, electricity, rainwater) | N, L | Nothing as a source | Planner policy in code | Entirely missing as evidence |
| 14 | Materials and methods (specifications, standards) | N | CPWD Analysis of Rates | For prices only | No specifications or material standards |
| 15 | Quantities and cost (measurement, rates by place and date) | N, L | CPWD 2023; Odisha rate; store offers | Yes | Steel unpriced; no method of measurement; rates of one place; one product per item |
| 16 | Reference designs (worked plans, as examples and never as rules) | T, C | Pahal; 4 reference pictures | The look only | No worked Indian house plans in machine form |

Summary: of 16 domains, 1 is in real use from sources (15, partly); 5 have nothing at all (5, 6, 12, 13 and, for India,
8); the rest have a document that is not extracted, not Indian, or not used.

Not applicable in India and to be marked so: the eight English documents (44 of the 71 statements) and the two
historical books (11 statements; 45 percent of all passages).

## 3. Missing resources, across the domains, in priority order

Seen in a web search on 2026-11-16, or named from general knowledge where marked (g). **None has been opened and
checked yet; nothing was downloaded.**

| Priority | Resource | Issuer | Kind | Domains | How it can be obtained | Limits |
|---|---|---|---|---|---|---|
| left out | National Building Code of India 2016 (SP 7) | Bureau of Indian Standards (BIS) | N | 1, 4, 8 to 11, 13 | **Paid (about Rs 12,000): left out by the owner's Rs 0 rule of 2026-11-16.** Copies on the Internet Archive are not BIS's own and are not taken | What it would have given is sought from the free BIS standards it draws on, the model bye-laws and the states' rules; what none of them gives is listed as a gap |
| 1 | BIS standards: IS 8888-1 (housing guide), SP 41 (daylight, ventilation), IS 456 and IS 875 and IS 1893 (structure, loads, earthquake), IS 1905 and IS 4326 (masonry), IS 1904 (foundations) (g), IS 1200 (measurement) | BIS | N, C | 4, 8, 9, 11, 15 | Free from BIS after logging in to its portal | Needs an account, which is the owner's to make |
| 2 | Eco Niwas Samhita 2018 | Bureau of Energy Efficiency (BEE) | C, N | 9, 11, 12 | Listed on beeindia.gov.in | A 2024 draft exists; check which is in force |
| 2 | Handbook of Replicable Designs for Energy Efficient Residential Buildings | BEE | T, C | 3, 12, 16 | PDF on beeindia.gov.in | Examples, not rules |
| 2 | Earthquake Tips (2015) | IIT Kanpur and BMTPC | U, C | 8, 9 | PDF on bmtpc.org | Guidance, not a code |
| 2 | Guidelines for Earthquake Resistant Non-Engineered Construction | IAEE, reprinted by NICEE, IIT Kanpur | C, T | 8, 9 | PDF on nicee.org | 1986 text |
| 2 | Harmonised Guidelines and Standards for Universal Accessibility in India 2021 (g) | Ministry of Housing and Urban Affairs | N | 6, 10 | To be found on the ministry's site | Written for public buildings; what applies to a house must be said |
| 3 | Building rules of a set of states chosen to span the climate zones (for example Karnataka, Maharashtra, Tamil Nadu, Kerala, Telangana, Uttar Pradesh, Gujarat) (g) | State governments | L | 1, 2 | Each state's own site | Each applies in its own state only; the set is the owner's choice |
| 3 | Vulnerability Atlas of India (earthquake, wind and flood zones by district) (g) | BMTPC | C | 8, 12 | To be found on bmtpc.org | - |
| 3 | CPWD Specifications 2019 | Central Public Works Department | N | 9, 14 | cpwd.gov.in (refused this PC's automated downloads on 2026-11-13) | Only unofficial copies found so far |
| 3 | Manual on water supply; manual on sewerage; rainwater harvesting manual (g) | CPHEEO; Central Ground Water Board | N | 13 | To be found on the issuers' sites | - |
| 3 | Handbook on Energy Conscious Buildings (2006) | IIT Bombay and the Ministry of New and Renewable Energy | C | 12 | Only a third-party copy found | Official address not found |
| 4 | Already on the machine, not extracted: Odisha 2020, Delhi 2016, Pahal | - | L, T | 2, 3, 16 | Run the existing extraction tools | No download needed |

Still with no source named at all: domain 5 (relations between spaces) and most of domain 6 (family and use). The
commercial books architects use for these (Neufert, Time-Saver Standards) are not free and are not proposed; whether
the National Building Code and IS 8888 cover them is to be read, not assumed.

Not proposed: general articles and blogs; more English or American codes.

### 3.1 The Rs 0 rule and the wider search (the owner, 2026-11-16, requirement 4)

Nothing is bought and no paid dependency is made: no paid code, book, coaching material or subscription. A copy of a
copyrighted work put online without its publisher's leave is not taken (read from the owner's words "legally available
at no cost" and "legally accessible free resources"). Where a free source needs an account, the owner makes it.

Where knowledge is looked for, and what each family may be used as:

| Family | Examples | May be used as |
|---|---|---|
| Government and research bodies | BIS free standards, ministries' guidelines, BEE, BMTPC, NDMA, CSIR-CBRI, CPWD, CPHEEO, state rules | Evidence, by its standing |
| Educational institutions | IIT, NIT and university course notes, dissertations and theses (Shodhganga), research papers | Evidence when the author and institution are named and the claim rests on a standard or on measurement; otherwise a lead |
| Open educational resources | NPTEL and SWAYAM courses, IGNOU's eGyanKosh units, openly licensed textbooks | Teaching evidence: explains principles; a number it gives is traced to its standard |
| Professional communities | Reddit, Quora, LinkedIn, forums of architects, engineers and contractors | **Leads only**: what problems, mistakes and trade-offs people meet. Never evidence; likes and shares count for nothing |
| Videos | University lectures, site demonstrations, material tests | A lecture as teaching evidence; anything else as a lead |
| Practical experience | Accounts of real construction problems and fixes | Leads; an important technical claim is checked against a reliable source before it is kept |

Every resource's record says its usage class, one of three:

1. **Free and reusable**: an open licence or a government publication that allows reuse; statements and short quotes
   may be kept with the source named.
2. **Free to read, reuse restricted**: free online but all rights reserved or non-commercial only (NPTEL is likely
   non-commercial share-alike, to be read on each course's own page; eGyanKosh says "all rights reserved unless
   otherwise indicated"). NEXA keeps its own statement of the fact with the source and page, never the text itself.
3. **Copyrighted, online without leave**: not taken.

Each record also says: source address, author or issuer, publication date, licence or usage conditions, subject (the
domains of 2.2), technical reliability (the standing of section 5), where it applies, and its limits. The resources
tool's records already hold the address, issuer, title, licence, date and checksum; the usage class, the domains, the
reliability and the limits are fields still to be added to them.

### 3.2 Can each proposed source be had at Rs 0? Checked from this PC on 2026-11-16

One small request to each address; nothing was downloaded
(`third_party/ai_agent_debugging/scratch/knowledge-foundation/check_free_access.py` and
`third_party/ai_agent_debugging/scratch/knowledge-foundation/check_free_access_again.py`).

| Source | Price | Answered from this PC? |
|---|---|---|
| Accessibility guidelines 2021 (government PDF, 50.6 MB) | Free | Yes |
| IITK-BMTPC Earthquake Tips 2015 (PDF on bmtpc.org) | Free | Yes, once the site's name was looked up over HTTPS (this PC's name service does not find bmtpc.org) |
| BIS standards (Know Your Standards) | Free after login | The page answers; a download needs the owner's account |
| IGNOU eGyanKosh | Free to read | Yes |
| NPTEL | Free to read | Yes |
| Shodhganga theses | Free to read | Yes |
| NDMA (its own site) | Free | The home page answers; the guide's own address is still to be found there |
| BEE: Eco Niwas Samhita 2018 and the Handbook of Replicable Designs | Free, by BEE's page as the search showed it | **No**: both addresses answered "not found" to this PC |
| NICEE: IAEE non-engineered construction guidelines | Free, by NICEE's page as the search showed it | **No**: refused (403) |
| NDMA home owner's guide, the copy at IIT Madras | Free | **No**: refused (403) |
| BIS summary files of SP 41 and IS 8888 | Free | **No**: refused (403) |
| States' rules; Vulnerability Atlas; CPHEEO and CGWB manuals; CPWD Specifications | Free, as government publications | Not checked yet: their addresses are still to be found |

So: no proposed source costs money. Seven answered free from this PC; five are free by their publishers but did not
answer this PC's automated request, and for those the right address or another way to fetch them is still to be found.
Nothing on this list is paid, and nothing paid has been put in its place.

## 4. The collected resources

Collected on 2026-11-16, all free on their issuers' own sites, all in `resources/documents/books/`, each with its
record in `resources/sources.json` (address, issuer, title, the document's own words on rights, date, size,
checksum) and its id in `machine-learning/knowledge/sources-manifest.json`:

| Documents | Issuer | Pages (with text) | Passages | Rights, in the document's own words | Domains it serves most |
|---|---|---|---|---|---|
| Earthquake Tips (2015) | IIT Kanpur, published by BMTPC | 76 (70) | 266 | "may be reproduced without changing its contents with due acknowledgement" (page 74) | 8, 7, 14 |
| Simplified Guidelines for Earthquake Safety of Buildings from National Building Code of India 2016 | NDMA with BIS | 128 (104) | 150 | not stated | 8, 1, 3 |
| Compendium of Building Technologies | CSIR-CBRI and BMTPC | 158 (140) | 150 | not stated | 14, 8, 9 |
| House Building Digest 6, 7, 9, 10, 11, 12 (doors and windows, flooring, painting, water supply, sanitary and drainage, prevention of dampness) | BMTPC | 118 (116) | 138 | not stated | 7, 9, 13, 14 |
| House Building Digest 1, 2, 3, 4, 5, 8 (things to know, roles, procedures and terminologies, foundations, superstructure, plastering) | BMTPC | 91 (0: scans) | 0 | not stated (covers looked at by eye) | not readable yet |
| Assistant Mason, classes 9 and 10; General Mason, classes 11 and 12; Brick Mason, class 12 | NCERT (PSSCIVE) | 455 (439) | 613 | all rights reserved; no reproduction without the publisher's permission | 14, 8, 9, 7 |
| Plumber (General), classes 9, 10 and 11 | NCERT (PSSCIVE) | 260 (255) | 288 | all rights reserved; no reproduction without the publisher's permission | 13 |

The NCERT textbooks are free to read and all rights reserved: NEXA may keep its own statement of a fact with the
document and page, never their text (the second usage class of section 3.1). The General Mason class 12 file is a
draft (its ISBN is printed as zeros). The NDMA guidelines are the one free, official account found of what the
National Building Code 2016 asks of a house against earthquakes.

Looked for and not obtained: the ILO and Ministry of Rural Development handbook for rural masons (its page is a
program, no file address found); the NDMA home owner's guide and the confined masonry manual (IIT Madras host
refuses, 403); the NIDM earthquake guide (no answer); a craftsman's handbook on EERI's site (403); NDMA's own
guidelines page (not found). Nothing paid was taken, and no copy from a site that is not the issuer's or a
government host.

## 5. How the knowledge would be organised (outline)

Built round reuse: a statement is found by what it is about and by where it applies, never by a house it was first
used for. NEXA already has a record form for a statement read from a document (`nexa.knowledge-pack.v1`: the part, the
kind of statement, the value, the source with its page, the cases it applies to); the plan extends that form.

Each statement would say:

- **About:** the domain (section 2.2), and the component, space or relation it speaks of, with its purpose.
- **What it says:** one of a fixed set of kinds - is a part of, depends on, may connect to, must be beside or apart
  from, has a dimension limit (least, most or usual, with its unit), requires, forbids, is a method, costs.
- **Where it applies** (the keys retrieval uses): the kind of 2.1 (U, N, L, C, T); the place (country, state,
  authority); the climate zone and the earthquake, wind and flood zones; the building type and number of storeys; the
  structural system; the plot's size and shape; the date it is in force from and to.
- **Evidence:** the document, issuer, edition, page and the sentence itself, word for word.
- **Standing:** law of a named place · national standard · government guidance · technical publication · worked example.
- **Verification:** whether a qualified engineer or architect must confirm a decision that rests on it.
- **Who wrote the statement down:** NEXA's own model from the passage, with NEXA's check against the passage and, where
  given, the owner's mark.

How a decision would use it (for the later phase, not built now): the brief gives P; the place, climate and type
select which L, C and T statements apply; U and N always apply; where two statements conflict, the order is law of the
place, then national standard, then guidance, then example, and the conflict is shown. A decision with no applicable
statement is said as unsupported.

Not yet decided: the exact field names; how the place and the climate zone of a brief are found when the customer names
neither.

## 6. Generic coverage: ten representative briefs

The briefs are an exam, not the scope: chosen to differ in plot, type, storeys, family, place, climate, hazard,
structure and budget. A second set, kept unread while the knowledge is prepared, is used for the final check
(the owner's rule of 2026-10-29: examples are only an exam, generated wide, with a held-out half).

| Brief | What it tests |
|---|---|
| B1. A small one-storey 2 BHK on a 20 by 30 feet plot, hot dry region, low budget | Small plot, single storey, climate, cost floor |
| B2. A 3 BHK duplex, east-facing, on a roadside 30 by 40 feet plot, 5 people, 46 lakh, place not said | Two storeys, stated orientation, unknown place |
| B3. A three-storey 4 BHK on a 40 by 60 feet corner plot in a large city | Corner plot, local rules, framed structure, parking |
| B4. A house on a sloping site in a cold hill region with high earthquake risk | Slope, cold climate, earthquake design, pitched roof |
| B5. A house on the coast, warm and humid, heavy rain and cyclones | Humid climate, wind, rain, materials |
| B6. A low-cost one-storey rural house with load-bearing walls | Rural type, masonry structure, minimum cost |
| B7. A row house on a narrow 15 by 50 feet plot with shared side walls | Narrow plot, shared walls, light and air from two sides only |
| B8. A home for three generations, one person using a wheelchair | Family needs, accessibility, ground-floor living |
| B9. A large villa on a 60 by 80 feet plot with a courtyard and parking | Large plot, courtyard type, long spans |
| B10. "A small house for 4 people" and nothing more | Few details: everything from knowledge |

Which domains each brief leans on hardest (every brief needs all sixteen; ● marks where it differs from the others):

| Domain | B1 | B2 | B3 | B4 | B5 | B6 | B7 | B8 | B9 | B10 |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 Site and plot | ● | | ● | ● | | | ● | | ● | |
| 2 Regulations | ● | ● | ● | | | | ● | | ● | ● |
| 3 Building types | | ● | ● | | | ● | ● | | ● | ● |
| 4 Spaces | ● | | | | | ● | | ● | | ● |
| 5 Relations between spaces | | ● | | | | | ● | ● | ● | ● |
| 6 Family and use | | ● | | | | | | ● | | ● |
| 7 Components | | | | | | ● | | | | ● |
| 8 Structure | | ● | ● | ● | ● | ● | | | ● | |
| 9 Envelope | | | | ● | ● | | ● | | | |
| 10 Stairs and safety | | ● | ● | | | | ● | ● | | |
| 11 Daylight and ventilation | ● | | | | ● | | ● | | ● | |
| 12 Climate response | ● | ● | | ● | ● | | | | | |
| 13 Services | | | ● | ● | ● | ● | | | | |
| 14 Materials and methods | | | | ● | ● | ● | | | | |
| 15 Quantities and cost | ● | ● | | | | ● | | | ● | |
| 16 Reference designs | | | | | | ● | ● | | ● | ● |

**Coverage today:** for every one of the ten briefs, the only domain with sources in use is 15 (cost), and only for
rates of Delhi and Odisha. No brief is supported in any other domain. This matrix is filled in again, statement by
statement, after the resources are gathered and extracted: each cell then says "supported by" its statements, or "gap".

## 7. When the foundation is ready (proposed, for the owner's ruling)

Judged by domain coverage and evidence quality, never by whether particular houses can be generated.

**Coverage, per domain of section 2.2:**
1. The domain has at least one source of the right kind (2.1) and standing for India, recorded by the resources tool; or
   it is written down as "no authoritative source found", with where it was looked for.
2. Location, climate and type knowledge is said to be present only for the places, zones and types it was gathered
   for; everything else is listed as not covered.

**Evidence quality, per statement:**
3. Every statement carries its document, edition, page and sentence, its standing and where it applies.
4. Nothing written by a model stands as knowledge without its passage; nothing English or historical is marked as
   applying in India.
5. A sample from every domain, drawn at random and of a size the owner sets, has been read against its page; a domain
   whose sample has a wrong statement is read again before it counts.

**Use, on the ten briefs and then on the held-out set:**
6. For each brief and each domain, the statements retrieved are the applicable ones (right place, climate, type), no
   inapplicable one is retrieved, and every decision with no statement is listed as a gap.
7. The gaps are few enough, and of a kind, that the owner accepts starting the decision-making phase; the list of what
   remains unsupported goes with that ruling.

## Open choices for the owner

1. (Closed by the owner on 2026-11-16: nothing is bought; the National Building Code is left out.)
2. (Postponed, about 12:45: no BIS account now.)
3. (Postponed, about 12:45, and kept in the scope at the owner's word of about 12:50: choosing states, climate-zone
   data and state rules are not gathered now; domains 1, 2 and 12 stay in the roadmap.)
4. Is section 7 the right definition of "ready", and what sample size per domain?

**The owner's ruling of about 12:45, in their words:** "i don't think we required state wise data for climate because
this is not important here construction of the building house details is important. and also i don't think BIS portal
account needed, we don't required here license or anything in the starting ... this is the last when our product is
ready, first our top most priority is product development requirement gathering means construction of building and
house generic not hardcode with few example only."

So the order of collection is: **first, how a house is built** - its parts, how each is made, what each needs and
joins (domains 3, 7, 8, 9, 10, 13, 14 and 16 of section 2.2), from sources that are free and open now. State rules,
state-wise climate data, the BIS account and the licence sorting of section 3.1 come last, when the product is ready.
Copies put online without their publisher's leave are still not taken.

Free sources on how a house is built, found on 2026-11-16 and asked once each from this PC (nothing downloaded yet):

| Source | Issuer | Answered this PC? |
|---|---|---|
| Earthquake Tips 2015 | IIT Kanpur and BMTPC | Yes |
| Handbook for Rural Masons; Training Rural Masons learning units (2017) | ILO with the Ministry of Rural Development | Its page yes |
| Housing and space planning e-book | INFLIBNET (e-PG Pathshala) | Yes |
| Building Materials and Construction course (IIT Delhi) | NPTEL | Its syllabus file yes; its course page "not found" |
| Manual on Hazard Resistant Construction in India (2008) | Ministry of Home Affairs and UNDP | No answer |
| Mason (Building Constructor) curriculum | Directorate General of Training | No answer |
| Class 9 Construction textbook | Rajasthan education department | No answer |
| Mason participant handbooks | National Skill Development Corporation | No answer |
| Confined masonry house manual; NDMA home owner's guide | IIT Madras host | Refused (403) |
| IAEE guidelines for non-engineered construction | NICEE, IIT Kanpur | Refused (403) |
| Handbook of Replicable Designs | Bureau of Energy Efficiency | No answer |
| On the machine, not extracted: Pahal (rural house types) | CSIR-CBRI | No download needed |

This PC's name service fails for several of these hosts (as for github.com on 2026-11-13); "no answer" is that, not a
price or a login.

## Changes made in this phase

| Date | What | Why |
|---|---|---|
| 2026-11-16 | `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md` (new), this file (new, then revised round domains), scratch readers under `third_party/ai_agent_debugging/scratch/knowledge-foundation/`, `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistake 262) | the owner's requirements and correction of 2026-11-16 |
| 2026-11-16, afternoon | `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md` (Requirement 7 added word for word); `machine-learning/knowledge/sources-manifest.json` (23 documents added); `resources/sources.json` (22 new records and their rights, written by the resources tool); `resources/documents/books/` (22 new files); made under `builds/knowledge/`: the pages and passages, `document-catalogue.md`, `defined-terms.jsonl`, `component-list-from-documents.md`; new: `docs/baseline/KNOWLEDGE-DOMAIN-MAP-2026-11-16.md`, `docs/roadmap/KNOWLEDGE-READING-TOOL-CORRECTION-PROPOSAL-2026-11-16.md`; `docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md` (the 19 descriptions judged); mistake 263 | the owner's Requirement 7: the approved non-invasive work. No code of the product or of the knowledge tools was changed |
