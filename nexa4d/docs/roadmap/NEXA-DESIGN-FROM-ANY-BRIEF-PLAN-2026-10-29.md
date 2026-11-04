# NEXA: a design from any brief, learned, never hard-coded (plan, 2026-10-29)

**The owner's decision, 2026-10-29:** option A - make houses generic before N11. And, on the first version of this
plan: "I will go with option A, but here you are still hard-coding with 30*60 instead of making generic code, the model
self-learning." The owner is right: a short list of fixed example briefs invites tuning to them, which is the same loop
as tuning to the one sample sentence. This plan answers both. It is the checkpoint before code (the owner's process:
plan, then checkpoint, then code).

Written for: the owner, and any AI agent that works on NEXA after this.

## 1. What is true today (read in the code on 2026-10-29; nothing was run for this)

| A client says | What the code does with it | Where |
|---|---|---|
| "budget 30 lakh" | files it as a quality word; nothing uses it | `backend/libs/application/include/nexa/application/request_anchor.hpp` line 154 |
| "60 by 30 feet plot", "30x40" | no idea of a plot; "30x40" is not read; the size is a stated wall or floor size, else 8 m by 6 m | `backend/libs/creation/include/nexa/creation/procedural/storey_planner.hpp` line 44 |
| the plot's edge | always 3 m beyond the walls | `backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` line 46 |
| "family of 4", "3BHK", "G+1" | not read anywhere | |
| no rooms named | always the same rooms: living room, kitchen, bath and bedroom below; 2 bedrooms and a bath on each upper floor | `backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` line 180 |
| road, facing, parking, pool, garden, setback, vastu | none of these words exists in the backend | |
| shape | each floor one rectangle; rooms are rectangles off one straight corridor | `backend/libs/planning/include/nexa/planning/space_programme.hpp` line 13 |

What already exists and is generic, and this plan reuses:

- **NEXA learns rules from documents with its own model.** For a concept, the model reads passages from the documents on
  this machine and fills a closed form; every number must appear in the passage it cites, or the statement is set
  aside (`machine-learning/knowledge/tools/read_requirements.py`, the owner's instruction of 2026-10-22: "the documents
  are the neural network's input, not rules written by the AI agent"). It was pointed at the ten parts of the one sample
  house only (door, first floor, floors, foundation, ground floor, roof, staircase, structural frame, walls, window).
- **India's Model Building Bye-Laws 2016 are on this machine**, 270 pages (`builds/knowledge-sources/in-mbbl.pdf`). They
  speak of setbacks on 32 pages, ground coverage on 19, floor area ratio on 45, habitable rooms on 10, kitchens on 19,
  parking on 65 and plot sizes on 35. NEXA kept 16 rules from them, nearly all about doors and stairs.
- **A claim system that keeps every statement with its source and its kind**: an alias, a requirement, an inference with
  its premises (`backend/libs/knowledge/include/nexa/knowledge/claims.hpp`).
- **Built sizes are held against the documents' rules** and said in the reply
  (`backend/libs/application/include/nexa/application/sourced_sizes.hpp`).
- **A small network that learns numbers from examples** on this CPU, whose proposals the planner's rules accept or
  refuse (`backend/libs/application/include/nexa/application/layout_learning.hpp`, checkpoint L1). It has no real
  examples yet.
- **Closed readings by the local model**: one bounded question, every answer from a list
  (`backend/libs/application/include/nexa/application/closed_reading.hpp`).
- **What cannot be done on this machine**: training the 7B language model. A small adapter on a 1.5B or 0.5B model is
  possible later, with the owner's approval for the downloads (`machine-learning/language/README.md`).

## 2. The rules this work follows

1. **No example is ever written into the code or into NEXA's knowledge.** Examples are only an exam.
2. **The exam is generated wide.** Hundreds of briefs with random plot sizes, budgets, family sizes, floors, facings,
   road sides and features, in many units (feet, metres, square feet; lakh, crore, rupees) and many ways of saying them.
   A held-out half is never read by the agent while building; only its score is. The owner's own briefs, in the owner's
   words, are held out too.
3. **The design code holds no number and no word about a kind of building or room.** Every value is one of: said by the
   person; read from a document by NEXA's model and checked against the passage it cites; learned by the small network
   from checked examples; or worked out by a stated rule from those. The reply says which, for every value.
4. **A check enforces rule 3**: it fails when new design code contains a room word, a plot size, a money amount or any
   other domain number. What is hard-coded today is listed in section 6 as debt and moved out step by step.
5. **One path for every building, later for every thing.** No "if house" anywhere.
6. **Read the code first; run the app only for what the code claims; the agent runs every check; the owner runs only the
   final app** (mistakes 60 to 62).

## 3. What "NEXA learns" means on this machine

- **Words.** A word NEXA does not know ("plot", "BHK", "G+1", "east facing") is looked up in the definitions of the
  documents it holds; if no document defines it, its model reads it in a closed form; the person can always teach it.
  The meaning is kept with where it came from, and read from then on. Units and number words (a foot is 0.3048 m, a
  lakh is 100,000) are definitions with a source, kept as data.
- **Rules.** When a brief or a design needs a concept (a plot, a setback, a bedroom, parking), NEXA's model reads what
  its documents say about it, and every number is checked against its passage. NEXA chooses the concepts from the
  brief; the agent never writes the list.
- **Numbers.** The small network learns proportions - how many rooms for a family and a budget, how floor area is
  shared - from checked examples: designs a person accepted in the app, and plans from sources the owner approves. The
  rules decide whether a learned proposal may be built.
- **Only checked information is learned** (the owner's ruling of 2026-10-02: evidence wins), and everything learned
  keeps its source.

## 4. One path from a brief to a design

1. **Read the brief.** Every number with its unit and what it is about: a site 60 by 30 feet, a budget of ₹30,00,000,
   4 people, a road on one side, facing east. The reply's Requested block lists each one.
2. **Learn what is needed.** For each concept in the brief, NEXA reads its documents (section 3).
3. **Work out the numbers.** Each is a rule with its premises, shown on "explain": the buildable area from the plot and
   its setbacks; the floor area that coverage and floor area ratio allow; the floor area the budget pays for, from a cost
   source; the number of floors; the least size of each room.
4. **Choose the rooms.** Said by the person; else learned from examples for this family and budget; else the
   documents' least sizes. Each said as an assumption with its level.
5. **Lay them out.** Inside the buildable area, the entrance on the road side, rooms by size and by what each needs;
   the small network proposes, the rules decide. Not only one straight corridor.
6. **Build and verify.** Every value of the brief is checked on the built world in the Verified block: inside the
   setbacks, within the area the budget pays for, each room at least its least size, parking on the road side.
7. **Learn from the result.** A design the person accepts or corrects becomes a checked example; the next design uses it.

## 5. Checkpoints, each with its own proof and one account to the owner

| | what | done when | time, first estimate |
|---|---|---|---|
| G1 | read briefs (a reading checkpoint only: no design, no local rules, judged on a held-out half of my own templates, not on any brief a person may write - the review of 2026-10-29) | the exam is generated with its held-out half; on the held-out half no value is read wrong - each is right, or NEXA says plainly it did not understand it; words NEXA did not know are labelled by its local model and saved with their source as the model's proposal (no model is trained); the reply lists the brief and says it is not yet used in the design; the check of rule 3 runs with the native suites | 2 days |
| G2 | NEXA learns what the brief needs | rules for plots, setbacks, coverage, floor area ratio, room sizes and parking read from the bye-laws by NEXA's model, every number found in its passage; the concepts chosen by NEXA from the exam's briefs | 2 days, plus hours of model time |
| G3 | the numbers | for every exam brief: buildable area, floors, floor area and least room sizes, each with its premises | 3 days |
| G4 | the rooms | a room list for every exam brief that meets every rule, and that changes as the family and the budget change | 4 days |
| G5 | the layout | every exam brief laid out inside its buildable area with every rule holding; the pictures differ as the briefs differ | 8 to 10 days |
| G6 | verify and learn; the owner's briefs in the app | the owner's held-out briefs built in the app, every brief value verified on the world; corrections become examples | 3 days |

About 5 to 6 weeks in all. The estimate is corrected after G1.

**Corrected after G1 (2026-10-29).** G1 took one day of the two planned. Its app run showed where the rest of the time
goes: for the owner's brief NEXA's model names the rooms (bedroom, kitchen, bathroom, living room) as parts of the
house, and the builder refuses them in its own words: "occupied spaces need their own boundaries, placement and
access"; the walls, windows and doors get no size. Placing rooms that come from the brief is G4 and G5,
already planned, and G5 stays the largest and least certain step. G2 to G6: about 4 to 5 weeks, unchanged in total.
G2 assumes the Model Building Bye-Laws 2016 already on this machine unless the owner names a city.

## 6. Hard-coded today, to move out (the debt of rule 4)

- The fixed room set: `backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` line 180.
- The 8 m by 6 m footprint: `backend/libs/creation/include/nexa/creation/procedural/storey_planner.hpp` line 44.
- The plot edge 3 m beyond the walls: `backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` line 46.
- The word lists for kinds of rooms: `backend/libs/planning/include/nexa/planning/vocabulary.hpp` line 160.
- The quality words that swallow "budget": `backend/libs/application/include/nexa/application/request_anchor.hpp` line 154.
- Window counts by convention and the other conventions of the storey planner.

Each moves to a document, a learned value or a stated rule. Until then the reply already says it is NEXA's convention.

## 7. The owner's decisions, each needed only by the checkpoint that uses it

1. **G3: a cost source** for the floor area a budget pays for. A public candidate is the CPWD Plinth Area Rates
   (Government of India). Downloading it needs the owner's yes.
2. **G4 and G5: examples to learn from.** Designs the owner accepts in the app, and public collections of house plans;
   the agent lists the collections with their licences first (most allow research use only).
3. **G2: which city's bye-laws.** The model bye-laws are a model for the states; a city has its own numbers.
4. **Later, optional:** a small language-model adapter trained on this CPU; the downloads need the owner's yes.

## 8. Paused

- N11 packaging, until G6.
- The four earlier points. "Kitchen on the left" becomes part of G5; L1's examples come from G6; take back after
  reopening and support for an overhanging floor wait.
