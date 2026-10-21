# NEXA programme plan — adopted 2026-09-29

Owner: Abhay (product owner, acceptance judge, betting table). Executor and programme manager: Claude.
Adopted by the owner on 2026-09-29 ("okay i agree create now") after the review of 2026-09-27/28.

This plan does not replace the owner's checkpoint programme. It adds the management layer around it:
a calendar, five team roadmaps, a dependency board, a daily record, and a kill test per cycle.

- The programme (N0 to N13, verbatim): `docs/roadmap/OWNER-CHECKPOINT-PROGRAMME-2026-09-13.md`
- The tracker (checkpoints, board, dependencies, RAID, EOD): `docs/roadmap/NEXA-PROGRAMME-TRACKER.xlsx`
- The weekly files (one per week, EOD entries inside): `docs/roadmap/weekly/<year>-W<week>.md`
- Evidence of acceptance runs: `docs/results/cycle-<n>/week-<k>/` (records, scores, hashes); raw runs stay under `logs/runs/`

## 1. The goal, in the owner's words

> NEXA is a generic real-time 4D creation system. A normal person should be able to describe any physical thing in
> natural language, see it created immediately, explore every part of it, change it conversationally, and observe how
> it behaves and changes through time. NEXA is not supposed to become a better building generator or a collection of
> domain-specific templates. The long-term goal is a system that can replace traditional engineering/design tools like
> CATIA and AutoCAD by letting people work with physical systems through understanding + conversation.

The five questions every cycle is measured against:

| # | question | answered by |
|---|---|---|
| Q1 | Can a real user prompt create a real world through the entire pipeline? | N7, N11 |
| Q2 | Can the user modify that world by talking to it? | N8 |
| Q3 | Does the same architecture work for different physical categories? | N12, N13 |
| Q4 | Can those physical things exist and behave through time? | N9, N12 |
| Q5 | Can the geometry become engineering grade (CATIA grade)? | after N13; adopt a kernel, never write one |

Rule from the owner: if NEXA cannot reliably understand and modify a simple physical thing through conversation,
perfect geometry does not solve the product problem. Q5 is last.

## 2. The roadmap N7 to N13 stays; three things change in how it is run

Review of 2026-09-27 (evidence in the weekly file W40 and in `docs/baseline/`):

- The order N7 → N8 → N9 → N10 → N11 → N12 → N13 is correct and unchanged.
- 2026-10-19 (owner): a prerequisite is added before N11 - the learning checkpoint L1
  (`PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md`): a numerical layout proposal learned from reviewed examples and
  validated by the planner's hard checks. N11's content is unchanged; N11 packaging waits for L1.
- N8 to N13 need no change of content.
- N7 as written could not be passed: its gate demanded 14 of 14 from the frozen evaluator, and criterion 14 (outline
  within 30 s) belongs to N10 by the programme's own text; the other four failing criteria are the model not
  recalling door, windows and staircase, which the vision answers by asking the person, a loop the programme never
  named. Fourteen days and 26 baseline records went into the model's answer instead of that loop.

Decisions ruled by the owner on 2026-09-29:

| id | decision |
|---|---|
| D1 | N7 has two readings. **Machine-learning measurement**: the frozen evaluator's 13 semantic criteria over three clean 7B runs, reported every week, criterion 14 reported but owned by N10. **Product acceptance**: a complete coarse home stands in the Studio from the frozen prompt plus the recorded settling conversation (the person answers NEXA's questions in plain sentences). The frozen prompt, evaluator and model are not changed. |
| D2 | Calendar Monday to Friday, Friday demo through the real application. Holidays: the owner names them and the board shifts. |
| D3 | Break 21 Dec 2026 to 1 Jan 2027 inside Cycle 2. |
| D4 | Open. Until the owner rules on the Monitor tool (its bookkeeping file sits on C:), every model slot runs in a visible self-closing PowerShell window with a marker and log on D:, and the owner tells Claude when the window has closed. |
| D5 | Evidence of acceptance runs lives under `docs/results/cycle-<n>/week-<k>/`; raw runs stay under `logs/runs/`. |
| D6 | N12 is built on the generic relational assembly (the primitive-concept provider grown up: parts with shapes and sizes placed by supports, hosts, connects, inside, rotates about) plus a kinematic behaviour provider. Not on a second template. Specialised providers exist only where a domain has real rules (storeys, load paths). |

Per cycle, one kill test instead of a score. If a kill test fails, the work stops and the design is reviewed at the
betting table; no sub-checkpoint is added to rescue it.

| cycle | kill test | question |
|---|---|---|
| 1 | The frozen prompt plus at most four plain sentences from the owner produces a standing, saveable, reopenable coarse home in the Studio, every part showing who said it. | Q1 |
| 2 | "Make the first floor 50 cm taller" changes the first-floor walls, roof, stairs and upper openings and nothing else; undo restores the previous world; "Show the home being constructed from foundation to roof" scrubs deterministically. | Q2, Q4 |
| 3 | The packaged application on a clean start accepts an unseen equivalent prompt, shows a coarse concept within the measured budget, saves, restarts, modifies, undoes, runs the timeline, and the owner judges it as an ordinary user. | Q1 |
| 4 | The single-cylinder engine goes through the same core with no engine branch in the application layer, moves through one cycle, and takes one conversational size change. | Q3, Q4 |
| 5+ | Each ladder rung reuses a provider or adds a reusable capability, or returns an honest unsupported result. | Q3 |

## 3. Calendar

| period | dates | goal |
|---|---|---|
| Week 0 | Mon 28 Sep to Fri 2 Oct 2026 | plan and tracker frozen; two restructure defects fixed; re-baseline: three clean 7B runs of the frozen prompt through the Studio with the pack on, scored by the frozen evaluator, per-pass seconds measured |
| Cycle 1 | Mon 5 Oct to Fri 13 Nov | N7: one complete coarse home stands, settled through conversation |
| Cooldown 1 | 16 to 20 Nov | cycle report, betting table for Cycle 2, debt |
| Cycle 2 | 23 Nov to 15 Jan (break 21 Dec to 1 Jan) | N8 modification with impact and undo; N9 construction timeline |
| Cooldown 2 | 18 to 22 Jan 2027 | |
| Cycle 3 | 25 Jan to 5 Mar | N10 speed architecture; N11 packaged home; owner's ordinary-use judgement 8 to 12 Mar |
| Cooldown 3 | 8 to 12 Mar | |
| Cycle 4 | 15 Mar to 23 Apr | N12 engine through the same core (D6) |
| Cooldown 4 | 26 to 30 Apr | |
| Cycle 5 onward | from 3 May | N13, one rung per three weeks |

Week numbering: Week 0 is ISO week 40 of 2026. Cycle 1 week 1 is ISO week 41.

## 4. How the work is run (copied from product companies, sized for two people)

| practice | source | NEXA version |
|---|---|---|
| product roadmap | every product company | N7 → N13, unchanged |
| program increment and PI planning | SAFe (8 to 12 week increments, teams plan together, a program board with dependency strings, run by a Release Train Engineer) | a 6-week cycle plus 1 cooldown week; the board below; Claude keeps it, the owner approves it on Fridays |
| cycles and a betting table | Basecamp Shape Up (6-week cycles, cool-down, bets placed on shaped work, no backlog) | the cooldown week is the only place a roadmap change is made; new ideas go to the Later list |
| RAID log | technical programme management (risks, assumptions, issues, dependencies; each with owner, date, status, slip impact; walked weekly) | the RAID sheet in the tracker, walked every Friday |
| written end-of-day update | PPP form: Progress, Plans, Problems, 5 to 7 lines, blockers with the action taken | the EOD entry Claude writes in the weekly file every working day, mirrored in the EOD sheet |

Roles:

- **Owner (Abhay)**: product owner; judges acceptance through the real application; runs the Friday review; places the
  bets in cooldown; commits to git (the machine never commits); rules every D-decision.
- **AI agent**: executes all five lanes; keeps the board, the RAID log and the EOD; measures and reports; never claims
  "done" or "recognisable" without the engine's own picture and the frozen evaluator's numbers.

Rules:

1. **Dependency rule.** A board cell cannot start until the cell it waits on is DONE with evidence. A waiting lane
   does its own tests, measurements or documentation, never new scope.
2. **Work-in-progress limit.** At most two lanes active per day, because one executor serves all five. Model runs only
   in fixed slots (three runs of the frozen prompt are about 45 minutes of machine); nothing heavy runs beside them.
3. **Betting table only in cooldown.** Mid-cycle changes are scope cuts only. A new sub-checkpoint exists only after it
   is on the board and approved on a Friday. At most one model protocol version per cycle.
4. **Every EOD names its board cell.** Work not on a cell is a deviation and is written down as one.
5. **Friday shows the real application**, not a test log. A checkpoint is product-accepted only with the engine's own
   pictures and the frozen evaluator's numbers, and the record states the non-achievements.
6. **Bigger prompts, new categories, new models, downloads, packaging changes** go to the Later list until a betting
   table takes them. The frozen prompt, evaluator and model are never changed to make a gate pass.
7. **Evidence** for each acceptance run: the run folder under `logs/runs/`, the scores, the pictures, and a hash list,
   copied under `docs/results/cycle-<n>/week-<k>/`.

Cadence:

| when | what | who |
|---|---|---|
| every working day, end of session | EOD in PPP form in the weekly file; tracker sheets Board, RAID, EOD updated | Claude |
| Thursday | model slot: three clean runs of the frozen prompt; scores and timings into the weekly file | Claude runs, owner confirms the window closed (D4) |
| Friday | demo through the real app; board review; next week's cells confirmed from the plan; owner commits | both |
| cooldown week | cycle report; betting table; the next cycle's board filled in this file and the tracker | both |

## 5. Cycle 1 (5 Oct to 13 Nov): N7, one complete coarse home settled through conversation

In one sentence: the frozen prompt goes in; the model proposes; NEXA lists what it still needs as questions with one
example sentence each; the person answers in plain sentences (add a door in the walls; add two windows in the walls;
add a staircase from the ground floor to the first floor; the foundation supports the ground floor); the gate passes;
a coarse home with foundation, two storeys, walls, door, windows, staircase and roof stands; every part shows who
said it (person, model, or NEXA's assumption); save and reopen gives the same home.

This closes points 3, 4 and 5 of the owner's eight-point flow (identify missing information, ask the person, the
person settles), the only three with no path on 2026-09-27, and it is the first proof of "understanding + conversation".

### 5.1 Week 0 board (28 Sep to 2 Oct)

Cell ids: `W0-BE` (backend), `W0-FE` (frontend), `W0-ML`, `W0-QA`, `W0-DO` (devops). Cycle cells: `C1-W3-BE` etc.

| cell | deliverable | done means | evidence | waits on |
|---|---|---|---|---|
| W0-DO | this plan, the tracker, the weekly file W40; evidence folder `docs/results/cycle-1/week-0/` | files exist, owner has read them | the files | nothing |
| W0-BE | one shared rule for finding the shipped knowledge pack, used by the CLI and the Studio (the Studio still looks for the pre-restructure path `assets/knowledge/...`, `NexaComposition.h:73`); both log "Knowledge: loaded <path>" or "Knowledge: none" at start | a Studio run log shows the knowledge line and the same path the CLI prints; unit test for the rule | run log lines, ctest result | nothing |
| W0-ML | three clean 7B runs, frozen prompt v2, Studio, pack on, protocol v4 untouched; frozen evaluator score per run; per-pass seconds table | three run folders preserved; a table of scores and seconds in W40 | `docs/results/cycle-1/week-0/` | W0-BE |
| W0-QA | the three answers frozen as fixtures with SHA256; the v4 baseline recorded (scores, timings, what the gate says is missing) | fixtures under `qa/tests/fixtures/`, hashes listed | `docs/results/cycle-1/week-0/BASELINE-V4.md` | W0-ML |
| W0-FE | stopwatch expectations replaced by the Week-0 measured seconds per pass | numbers in `NexaStudioPanel.cpp` equal the table | diff and the table | W0-ML |

### 5.2 Cycle 1 board

Backend:

| cell | dates | deliverable | done means | waits on |
|---|---|---|---|---|
| C1-W1-BE | 5 to 9 Oct | amendment verb "add X in / through / on Y": a person-stated part with a role and a hosting relation, provenance user-stated | on the Week-0 answers, `nexa amend` adds a door hosted by the walls and the gate's door row turns present; an unknown target is refused | W0-QA |
| C1-W2-BE | 12 to 16 Oct | "add X connecting A and B"; counted parts ("add two windows in the walls"); a stated relation ("the foundation supports the ground floor") replacing an inverted model relation, provenance user-stated | staircase and windows rows turn present; the support path closes; a model relation is never relabelled as the person's | C1-W1-BE |
| C1-W3-BE | 19 to 23 Oct | the ask: the gate's missing list becomes ordered questions with one example sentence each, generated from the answer's own names; one question object exposed to the frontend | leakage scanner passes; no building word in code; the question object documented in the interface note | C1-W2-BE, C1-W1-FE |
| C1-W4-BE | 26 to 30 Oct | save and reload of an amended understanding and its world; "zero unexplained entities" as a test | the reopened home equals the saved one; every entity has an origin | C1-W3-BE |
| C1-W5-BE | 2 to 6 Nov | the whole conversation on the three Week-0 answers through the CLI; fix what breaks; freeze | three of three build | C1-W4-BE |
| C1-W6-BE | 9 to 13 Nov | bug fixes only, demo support | | |

Frontend:

| cell | dates | deliverable | done means | waits on |
|---|---|---|---|---|
| C1-W1-FE | 5 to 9 Oct | interface note for the question object (fields, order, example sentence), no code | agreed in writing before either side codes; stored in `docs/specifications/` | nothing |
| C1-W2-FE | 12 to 16 Oct | parts drawer shows origin per part: person, model, NEXA assumption | visible in an engine screenshot | nothing new (origins exist) |
| C1-W3-FE | 19 to 23 Oct | question card: NEXA's questions with example sentences; typing one routes to amend, which exists | the card shows the questions on a Week-0 answer | C1-W3-BE |
| C1-W4-FE | 26 to 30 Oct | after each answer the preview redraws and the card updates; wording follows the gate state ("coarse concept ready" until admission passes) | one screenshot per step | C1-W3-BE |
| C1-W5-FE | 2 to 6 Nov | the whole conversation in the real app on the Week-0 answers, engine screenshots | pictures of the standing home | C1-W5-BE |
| C1-W6-FE | 9 to 13 Nov | demo run, nothing new | | |

Machine learning (Thursday slot):

| cell | dates | deliverable | done means | waits on |
|---|---|---|---|---|
| C1-W1-ML to C1-W6-ML | every Thursday | three clean runs, frozen prompt, protocol v4 untouched, scored by the frozen evaluator; raw transcripts kept with hashes; the weekly trend line | the table in the weekly file; evidence folder per week | W0-ML |
| C1-W2-ML | 15 Oct | candidate qualification checked on Studio answers: do basement and attic appear, does the level count hold | a short note with the counts | C1-W1-ML |

No prompt, schema, candidate or model change inside the cycle. Any such change is a betting-table item.

QA:

| cell | dates | deliverable | done means | waits on |
|---|---|---|---|---|
| C1-W1-QA | 5 to 9 Oct | the N7 conversation script frozen and hashed: prompt plus settling sentences; negative controls: an unknown part is refused, a model relation never becomes person-stated | `qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json` with SHA256 | nothing |
| C1-W2-QA | 12 to 16 Oct | test that the CLI and the Studio resolve the same knowledge pack (the Week-0 defect can never return); leakage scan over the new question texts | tests green | W0-BE, C1-W3-BE for the texts |
| C1-W3-QA, C1-W4-QA | 19 to 30 Oct | world evaluator on the built home; save/reload and zero-unexplained-entities as automated gates; Studio automation for the question card | gates green on the fixtures | C1-W3-BE, C1-W4-BE |
| C1-W5-QA | 2 to 6 Nov | the acceptance: three conversations through the real app, scored, pictured | `docs/results/cycle-1/week-5/` | C1-W5-FE |
| C1-W6-QA | 9 to 13 Nov | the N7 record: product-accepted or not, with explicit non-achievements | `docs/baseline/N7-...-RECORD-2026-11-13.md` | C1-W5-QA |

DevOps:

| cell | dates | deliverable | done means | waits on |
|---|---|---|---|---|
| C1-W1-DO | 5 to 9 Oct | the Friday chain as one script with a marker on D:: native build, ctest, Studio build, automation, dependency check, a status block for the weekly file | one run produces the block | nothing |
| C1-W2-DO | 12 to 16 Oct | the app harness runs a whole conversation script and captures a picture per step | one run on a Week-0 answer | C1-W1-DO |
| C1-W3-DO | 19 to 23 Oct | log retention for the daily files under `logs/` | old files rotated, nothing lost | nothing |
| C1-W4-DO | 26 to 30 Oct | the owner's Friday commit checklist (the machine never commits) | checklist in the weekly file | nothing |
| C1-W5-DO | 2 to 6 Nov | hashing of the acceptance evidence | SHA256 list in `docs/results/cycle-1/week-5/` | C1-W5-QA |
| C1-W6-DO | 9 to 13 Nov | demo build, tagged by the owner | tag exists | C1-W6-BE |

Measured 2026-09-27 (Studio, 7B, protocol v4), for sizing the model slot:

| pass | seconds |
|---|---|
| systems | 13 |
| outline | 47 |
| hierarchy plus two repairs | 35, 36, 21 |
| relations | 72 |
| sizes plus retry | 166, 179 |
| materials (20 Sep) | 183 |
| whole run | 600 to 960 |

## 6. Cycles 2 to 5, per team (boards filled in at each betting table)

| cycle | backend | frontend | machine learning | QA | devops |
|---|---|---|---|---|---|
| 2: N8, N9 (23 Nov to 15 Jan) | modification targets semantic ids; re-plan and regenerate; impact analysis as a plan diff shown before applying; undo and redo on understanding revisions; construction stages derived from the support graph with prerequisites, intervals and deterministic scrubbing; sentence understanding: rules first, the model as fallback in a closed form | impact preview before apply; undo and redo; timeline scrubber; stage names on the card | weekly measurement continues; the fallback parser's closed form measured for time | frozen N8 and N9 instructions with hashes; closure tests (what must change, what must not); scrub determinism tests | harness for modification and timeline pictures; evidence hashing |
| 3: N10, N11 (25 Jan to 5 Mar) | cache of validated graphs keyed by model, knowledge and provider identities; coarse construction after the outline with background refinement; acknowledgement under 200 ms; malformed-answer survival | first coarse proposal shown within the budget; honest wording throughout | latency profile of the whole pipeline; one planned protocol version if the profile says so | latency gates as tests; packaged acceptance script with an unseen equivalent prompt | packaging restored (runtime owned and shut down by the app), clean-machine install test, crash recovery |
| 4: N12 engine (15 Mar to 23 Apr) | generic relational assembly provider (D6); kinematic behaviour provider (rotates about, translates along, four-stroke states); no engine branch in the application layer | motion playback; part exploration on a moving assembly | engine prompt runs weekly; kinematic answers in closed forms | frozen engine prompt and kinematic gate; anti-overfitting checks (no building vocabulary on the path) | packaged engine run |
| 5+: N13 ladder (from 3 May) | one rung per three weeks: building with interior programme, park, stool without the template, car, motorcycle, spacecraft, anatomy | | | each rung: reuse, reusable capability, or honest unsupported | |

Q5 (engineering-grade geometry) is decided after N13 begins: adopt a kernel (OpenCascade is the candidate) behind the
plan-to-generated-piece boundary; never write one.

## 7. RAID log (initial; the live copy is the RAID sheet)

| type | id | description | owner | raised | target | status |
|---|---|---|---|---|---|---|
| Issue | I1 | The Studio does not load the shipped knowledge pack since the 26 Sep restructure (`NexaComposition.h:73` old path); every Studio run since answered unaided | Claude (W0-BE) | 2026-09-27 | 2026-10-02 | open |
| Issue | I2 | The Studio log never says which knowledge it loaded; the CLI does | Claude (W0-BE) | 2026-09-27 | 2026-10-02 | open |
| Risk | R1 | The 7B never recalls door, windows, staircase unaided; the product must never depend on the model's completeness | Claude | 2026-09-27 | Cycle 1 | mitigated by D1 and the ask loop |
| Risk | R2 | Latency is the hardware: about 3.5 tokens per second on CPU; "immediately" is reachable only by shape (coarse first, refinement behind) and caching | Claude | 2026-09-27 | Cycle 3 | accepted; no prompt tuning for speed |
| Risk | R3 | One real construction provider exists; a provider per category would recreate the template problem | Claude | 2026-09-27 | Cycle 4 | mitigated by D6 |
| Risk | R4 | The sentence parser is hand-written and will not scale to any sentence | Claude | 2026-09-27 | Cycle 2 | rules first, model fallback in closed form |
| Assumption | A1 | Three clean runs per week fit in one 45-minute slot on this machine | Claude | 2026-09-29 | Week 0 | to be measured in W0-ML |
| Assumption | A2 | The amend path can carry parts and relations with the same provenance rules it carries sizes | Claude | 2026-09-29 | C1-W2 | to be proved |
| Dependency | X1 | Frontend question card (C1-W3-FE) waits on the backend question object (C1-W3-BE) and the interface note (C1-W1-FE) | Claude | 2026-09-29 | 2026-10-23 | open |
| Dependency | X2 | Every Week-0 cell except W0-BE and W0-DO waits on the pack fix and the three runs | Claude | 2026-09-29 | 2026-10-02 | open |
| Dependency | X3 | Model slots need the owner's confirmation that the window closed until D4 is ruled | Owner | 2026-09-29 | open | open |

## 8. Later list (nothing here is worked on until a betting table takes it)

- Bigger home prompts (three storeys, room programmes, 45 by 60 footprints).
- A stronger local model as a diagnostic (ceiling versus pipeline); needs a machine check and the owner's approval before any download.
- A general local knowledge corpus (a filtered Wikidata subset) instead of per-subject packs.
- Photoreal rendering, lighting, shadows.
- The runtime-player application (an empty folder today).
- Q5 kernel adoption.

## 9. What the past month left that this plan builds on

Not wasted: provenance on every fact and entity, the relation vocabulary, shared admission for CLI and Studio, previews
while the model works with a stopwatch per step, the amendment path for sizes and shapes, the generic evidence gate,
the space layout capability, the company log format, the team layout of the repository.
Wasted: evaluator-chasing model runs and the records written to justify them. Reason: N7 was read as a model-recall
test. That reading ends with D1.

## Sources consulted for section 4

- Easy Agile, The Ultimate Guide to PI Planning: https://www.easyagile.com/blog/the-ultimate-guide-to-pi-planning/
- Aha!, PI Planning: What SAFe Product Teams Should Know: https://www.aha.io/roadmapping/guide/product-development-methodologies/what-is-pi-planning
- Lucid, What is PI planning: https://lucid.co/blog/what-is-pi-planning
- Basecamp, Shape Up, The Betting Table: https://basecamp.com/shapeup/2.2-chapter-08
- Asana, RAID log: https://asana.com/resources/raid-log
- Smartsheet, RAID in project management: https://www.smartsheet.com/content/raid-project-management
- status.net, daily report template: https://status.net/templates/daily-report-template-free-download/
