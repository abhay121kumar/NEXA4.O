# The map of the 16 knowledge domains (2026-11-16)

The owner's word (Requirement 7, `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md`): "Build a generic map
of the 16 knowledge domains." This map is generic: it is about any house on any plot, and no house is its subject.
It belongs to the status file `docs/baseline/KNOWLEDGE-FOUNDATION-AUDIT-2026-11-16.md` (its section 2.2 lists the same
domains with their gaps).

**What the map is for.** To design a house NEXA must answer a chain of questions. Each domain is one group of those
questions. The map says, for each domain: the questions, the topics inside it, where its knowledge applies, which
other domains it needs first, and which documents on this machine speak of it today.

Where knowledge applies (the five kinds of the audit's section 2.1): **U** everywhere · **N** all India · **L** one
state or city · **C** one climate or hazard zone · **T** one building type or structural system.

## 1. The domains

| # | Domain | The questions it answers | Topics inside it | Kinds | Needs first |
|---|---|---|---|---|---|
| 1 | Site and plot | What land is there to build on, and what does it allow? | plot size and shape; corner, narrow and odd plots; road side and access; slope and levels; soil and its bearing; water table and flooding; trees and neighbours | U, L, C | the brief |
| 2 | Regulations | What does the law of the place allow on this plot? | setbacks; ground coverage; floor area ratio; height and storeys; parking; plot subdivision; permits and papers | L | 1 |
| 3 | Building types | What kind of house fits this plot, family and budget? | single storey, duplex, three storeys and more; detached, row, courtyard; rural and urban types; structural system that goes with each | T, U | 1, 2, 6 |
| 4 | Spaces | Which rooms and spaces, and how big and high at least? | kinds of room and what each is for; least area, width and height; wet rooms; storage; open spaces of the house (verandah, balcony, terrace, court) | N, L | 3, 6 |
| 5 | Relations between spaces | What goes beside what, what is kept apart, and how do people move? | grouping (living, sleeping, service); privacy; circulation, horizontal and vertical; entrance; aspect and prospect; wet rooms stacked; noise | U, T | 4, 6 |
| 6 | Family and use | Who lives here and how? | number and ages of people; elderly and disabled users; daily life in Indian homes (cooking, washing, worship, guests, work at home); growth of the family | N, U | the brief |
| 7 | Components | What is a house made of, and what does each part need and join? | every part of the fabric (foundation, plinth, wall, column, beam, slab, lintel, sill, chajja, parapet, roof, stair, door, window ...); what each is for; what it rests on and carries; what it joins | U, N | - |
| 8 | Structure | What holds the house up, and against what? | load path; structural systems (load-bearing masonry, framed concrete, confined masonry, timber, bamboo); foundations by soil; spans and sizes of members; earthquake, wind and flood resistance | N, C, T | 1, 3, 7 |
| 9 | Envelope | What keeps weather out and comfort in? | external walls; openings; roofs, flat and pitched; damp-proofing and waterproofing; plaster and finishes; thermal behaviour | U, N, C | 7, 8, 12 |
| 10 | Stairs and safety | How do people go up and down, and stay safe? | stair width, riser, tread, headroom, landings; railings and parapets; ramps; fire escape; safety glazing | N, L | 4, 5 |
| 11 | Daylight and ventilation | How do light and air reach every room? | window and opening area by room; cross ventilation; shafts and courts; kitchens and wet rooms; artificial light and mechanical air when natural is not enough | N, C | 4, 9, 12 |
| 12 | Climate response | How does the house answer its climate? | climate zones; orientation; sun and shade; wind; rain; roof form; wall and roof heat limits; materials by climate | C | 1 |
| 13 | Services | How do water, waste, power and rain move through the house? | water supply and tanks; drainage, sanitary fittings, septic tank; rainwater; electricity; gas; where pipes and wires run | N, L | 4, 5, 7 |
| 14 | Materials and methods | What is it built of, and how is each job done well? | stone, brick, block, cement, lime, sand, steel, timber, bamboo, earth; mortar and concrete; masonry bonds; plastering, flooring, painting; curing; workmanship and tests | N | 7 |
| 15 | Quantities and cost | How much of everything, and what does it cost here and now? | measuring work; quantities by item; rates by place and date; labour; plinth-area rates; shop prices | N, L | 7, 14 |
| 16 | Reference designs | What have others built for a like need? (examples, never rules) | worked plans by region and type; their materials, quantities and costs; pictures of real houses and parts | T, C | - |

## 2. How the domains depend on each other

The order in which a design is reasoned, from the customer's brief to a priced proposal:

1. **The brief** gives the customer's own constraints (plot, rooms, people, budget, wishes). They are not a domain:
   they are never stored as knowledge, and they win unless a law or a safety rule is broken.
2. **Site (1)**, **family (6)** and **climate (12)** are read from the brief and the place.
3. **Regulations (2)** then say what may be built on that plot; the **building type (3)** is chosen inside that.
4. **Spaces (4)** and their **relations (5)** make the plan; **stairs and safety (10)** and **daylight and
   ventilation (11)** check and shape it.
5. **Components (7)**, **structure (8)** and **envelope (9)** turn the plan into a building; **services (13)** run
   through it.
6. **Materials and methods (14)** say how each part is made; **quantities and cost (15)** price it.
7. **Reference designs (16)** stand beside every step as examples to compare with.

A statement of one domain often belongs to a second one too (a kitchen's window is spaces, daylight and envelope at
once), so a statement carries all its domains, and is found from any of them.

## 3. Where each domain sits in the documents on this machine today

From `builds/knowledge/document-catalogue.md` (made by
`third_party/ai_agent_debugging/scratch/knowledge-foundation/document_catalogue.py`). The number after a document is
on how many of its pages the domain's words appear. **It shows where knowledge may sit. It is not a count of
statements, and it proves nothing about what a page says.** Indian documents only; the document ids are those of
`machine-learning/knowledge/sources-manifest.json`.

| # | Domain | Documents that name it most (pages) | State of the sources |
|---|---|---|---|
| 1 | Site and plot | model bye-laws 65, Delhi 63, Pahal 47, Odisha 46, compendium 45, Earthquake Tips 20, NDMA guidelines 18 | Rules and hazard guidance present; nothing on soils or slopes as a subject of its own |
| 2 | Regulations | Delhi 104, model bye-laws 97, Odisha 49 | Two places and a national model; other states postponed by the owner |
| 3 | Building types | Pahal 60, model bye-laws 35, Delhi 25, Odisha 13, compendium 10 | Rural types present (Pahal); urban types (duplex, row, courtyard) only as the rules name them |
| 4 | Spaces | Pahal 92, model bye-laws 44, Delhi 32, Odisha 28, plumber books 22 and 13 | Least sizes in the three rule documents; what each room is for is thin |
| 5 | Relations between spaces | model bye-laws 47, Delhi 44, Odisha 42 | **Weak.** The pages named are rules about adjoining plots and access, not about planning a home. One free source found, not yet taken (section 4) |
| 6 | Family and use | model bye-laws 104, Delhi 85, Odisha 51, Pahal 31 | **Weak.** Mostly "occupancy" in the legal sense and accessibility rules; little on how families live |
| 7 | Components | Pahal 202, model bye-laws 95, Delhi 76, compendium 71, Earthquake Tips 46, Odisha 44, mason class 9: 43 | Good. 558 definitions found word for word (`builds/knowledge/component-list-from-documents.md`) |
| 8 | Structure | Pahal 170, compendium 125, NDMA guidelines 111, Earthquake Tips 69, mason class 11: 61, mason class 9: 61 | Much better than this morning (nothing Indian then); still no design standard (the BIS ones are postponed) |
| 9 | Envelope | Pahal 193, compendium 82, model bye-laws 60, mason class 11: 54, mason class 9: 52, Delhi 42 | Present; damp-proofing has a digest of its own |
| 10 | Stairs and safety | model bye-laws 116, Delhi 92, Odisha 57, compendium 25, mason class 9: 24 | Present in the rules |
| 11 | Daylight and ventilation | model bye-laws 44, Delhi 44, Odisha 20, Pahal 10 | Rules present; no guidance on good practice |
| 12 | Climate response | Delhi 27, Pahal 24, model bye-laws 24, compendium 20, Odisha 14 | **Weak.** No climate guidance document; postponed by the owner with the state-wise data |
| 13 | Services | model bye-laws 112, plumber class 11: 88, Delhi 83, Odisha 77, plumber class 10: 55, plumber class 9: 50 | Much better than this morning: three plumbing textbooks and the water and drainage digests. Electricity: nothing (the digest listed as "Electrification" is in fact "Prevention of Dampness") |
| 14 | Materials and methods | Pahal 189, compendium 128, mason class 11: 90, mason class 9: 77, mason class 10: 66, brick mason: 62, mason class 12: 54 | Good: five mason textbooks and the digests |
| 15 | Quantities and cost | Pahal 220, model bye-laws 217, Delhi 187, Odisha 123 | The page counts here are inflated by the word "Rs" and by fees; the real sources are the rate books under `resources/prices/` |
| 16 | Reference designs | Pahal 182, model bye-laws 77, compendium 43 | Rural designs present (Pahal); no worked urban house plans |

## 4. What the map shows

- **Construction side** (domains 7, 8, 9, 13, 14): sources are now on the machine and extracted. This was the
  owner's first priority ("how a building/house is designed and constructed").
- **Design side** (domains 4, 5, 6): still the weakest. The one free source found for it is the INFLIBNET e-book
  "Residential space designing" (chapters on principles of planning, space planning, components of a building,
  windows, doors and staircases, plans for income groups, selection of site): free to read on its publisher's own
  site, all rights reserved, and made of web pages, which the extraction step does not read yet (it reads PDF and
  plain text). It was not downloaded.
- **Postponed by the owner, kept in the roadmap:** domain 12 (climate), the local part of 1 and 2 (other states), the
  BIS standards behind 8 and 11.
- **Read by nobody yet:** all of this is text and passages. No statement has been made from the new documents: the
  reading tool waits for its correction and its test (`docs/roadmap/KNOWLEDGE-READING-TOOL-CORRECTION-PROPOSAL-2026-11-16.md`).
