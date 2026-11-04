# NEXA roadmap — simple checklist

One line per item. Use it to check that what I finish is what the roadmap says, and nothing else.

`[x]` done · `[~]` started, not finished · `[ ]` not started · `[you]` needs Abhay

Status as of 2026-10-19. N7 is closed; N8 is closed by the owner (approved 2026-10-18 after their runs of 14, 17 and 18 Oct); N9 is closed by the owner (approved 2026-10-19 after their run of 19 Oct); N10 is closed by the owner (approved 2026-10-19 after their runs of 12:49 and 15:35). The asking work (ask, do not guess) is built the same day (`ASK-NOT-GUESS-ENGINEERING-PLAN-2026-10-19.md`) and waits for the owner's run and ruling; its learned decision is a narrow prototype trained mostly on the rule's own answers, not the learning layer. Before N11 (owner, 2026-10-19): the learning checkpoint L1 (`PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md`); N11 packaging waits for it.

Status as of 2026-10-29: the outcome contract and inside the home are approved by the owner for what was tested (29 Oct); L1 waits for the owner's choice; N11 waits for L1; the N8 leftovers I16 and I17 are next, oldest first (I15 was done on 3 Oct).

---

## The goal

A person describes any physical thing, sees it built, explores it, changes it by talking, and watches it change through time.

## The five questions every stage must answer

1. Can a real prompt make a real world?
2. Can the person change that world by talking?
3. Does the same system work for different kinds of things?
4. Can things behave and change through time?
5. Can the geometry become engineering grade? (last)

---

## Week 0 — 28 Sep to 2 Oct — preparation

- [x] Plan, tracker and weekly file written
- [x] Studio loads the knowledge pack again (it was broken by the folder move)
- [x] Three baseline runs of the home prompt, scored: 11, 11, 12 of 14
- [x] The answers saved as frozen test files
- [x] Stopwatch on the card shows real measured times per step
- [you] Friday 2 Oct: look at the result and commit

---

## N7 — a home, made by talking and corrected by talking — Cycle 1 — 5 Oct to 13 Nov

**Done when (your words, 2 Oct):** you ask for a home; NEXA understands, reasons, resolves what it can and builds as
well as it can; you look, say what is wrong or missing, and NEXA understands and rebuilds; you look again. Not "perfect
from one prompt", and not "you complete NEXA's understanding". Changing the built geometry ("make it bigger") is N8.

NEXA gets the obvious right by itself (2 Oct)
- [x] The staircase the home needs is worked out by NEXA, and joins the only two floors
- [x] Rooms named after a floor ("Ground Floor Rooms") are rooms, not floors
- [x] The floors stand in the order their names give; a model order saying the opposite is removed and said plainly
- [x] A door or window the model called "equipment" is an opening; one placed nowhere goes in the only wall
- [x] A circle of "holds up" statements (each part carrying itself) is broken where NEXA can tell up from down
- [x] The model's "Floors" (what the floors are made of) is not taken as a third floor, and an answer is only called
  "information lost" when something was really lost

Backend
- [x] 1. A sentence can add a part: "add a door in the walls", "put a chimney on the roof"
- [x] 2. A sentence can state how parts relate, and count parts: "add four windows in the walls", "there are six windows", "add another staircase", "the door is in the walls", "the hall is a room"
- [x] 3. NEXA asks its open questions in the answer's own words, each with an example sentence it has tried first
- [x] 4. Save and reopen gives the same home; every built piece says where it came from
- [x] 5. The whole conversation works on the saved answers (CLI: 24 of 24 turns built on six answers, including the two
  live answers that failed on 2 Oct; the world checker passes on each)
- [x] 5b. Your 13:04 run (2 Oct), each gap a mechanism: windows nobody counted are one on each side of each floor, in
  the sketch and the build alike; "make the walls bigger" starts from the size built; a question is answered and
  never applied; a part's name alone is described; "biger" is answered with "bigger"; a selected window is its part;
  the gable stays under the pitched roof and closes it (no white dots, no teeth along its edge)
- [ ] 6. Bug fixes only

Frontend
- [x] 1. Written agreement on what a "question" looks like (version 2, with your plain-words rule)
- [x] 2. The card shows who said each part: you, the model, the knowledge pack, or NEXA's guess
- [x] 3. A question card on screen with example sentences you can click
- [x] 4. After each answer the picture and the card update (one picture per step)
- [x] 5. The whole conversation shown in the real app, with pictures of the standing home
- [x] 6. One column to type and read (your check of 2 Oct): what you said and what NEXA answered, newest at the bottom;
  NEXA's questions are lines in it with one-click sentences; "coarse" gone from every line; a typo is answered with the
  part meant ("Did you mean the Roof?") instead of starting a new thing
- [x] 7. Every card with text can be read whole (your 13:04 request): drag a card's edge to widen it, A- / A+ for the
  text size, "Full view" for the conversation, "Copy" and "Save" for all of it; the cards and the parts list in plain
  words; the explode view and the camera follow every rebuild; a change keeps the part you had selected; the Timeline
  button only for a thing that moves; the part's card whole at your 1200x572; a card beside the home moves the view
  back just enough to keep the home in sight

Machine learning
- [~] Every Thursday: three runs of the home prompt, scored, nothing changed (the acceptance runs of 2 Oct are scored)
- [x] Check that the knowledge pack's suggestions fit a small home (no basement or attic appeared)

QA
- [x] 1. The test conversation, in your words: approved by you 2026-10-03 and frozen with its hash
  (`qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json`, `.sha256` beside it; every run checks it)
- [x] 2. A test that the question texts use no jargon and that the code names no building part
- [x] 3. Automatic checks: save and reopen, no unexplained pieces, the world checker on every built home
- [x] 4. The acceptance: three live conversations, scored, with pictures. Round 1: 2 of 3 fully built. Round 2: 2 of 3.
  Each failure was fixed the same day. Round 3, on the fixed code: 3 of 3 built at every step, 13 of 14 each (only
  speed fails). Your own run of 2 Oct 21:44: built in 8 min 3 s, every correction built again. Script approved 3 Oct.
- [x] 5. The N7 record: written, and closed by your ruling of 2 Oct 22:10 (`docs/baseline/N7-CONVERSATIONAL-LOOP-RECORD-2026-10-02.md`)

DevOps
- [x] 1. One command checks everything (native tests, dependencies, Studio tests)
- [x] 2. The live test can type follow-up sentences and take a picture of each step
- [x] 3. Old logs are archived, never deleted
- [x] 4. Your Friday commit checklist
- [x] 5. Hashes for the acceptance evidence
- [ ] 6. Demo build

Decisions waiting for you
- [x] R5: settled — both backend items done
- [x] R7: settled — you said yes (2 Oct); "the X is a room" works, and NEXA fixes the floor-named rooms itself
- [x] R6: settled — NEXA corrects the floor order from the names; your own stated order is never overridden
- [x] X4: settled — you said yes (3 Oct): a door and windows nobody named are worked out by NEXA, counted and built,
  and NEXA says "NEXA added a door, which nobody named. Say otherwise and NEXA changes it."
- [x] X5: settled — you said yes (3 Oct): when the model's answer lost one piece and the rest passes every check, NEXA
  builds what remains and says what was left out, instead of refusing and asking the model again (8 minutes in your
  11:11 run)
- [x] N7 accepted and closed by you, 2026-10-02 22:10 (your live run of 21:44); the AI agent's mistakes and the rules
  for N8 are in `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`

Cooldown 1 — 16 to 20 Nov — [you] decide what Cycle 2 builds

---

## N8 — change the home by talking — Cycle 2 — 23 Nov to 15 Jan

**Done when:** "make the first floor 50 cm taller" moves the walls, roof, stairs and upper windows, nothing else, and undo brings it back.

Started 2026-10-03 (early). The engineering plan with its six steps and tests: `N8-ENGINEERING-PLAN-2026-10-03.md`.

- [x] 1. A change reaches the home as a difference between the old plan and the new: unchanged pieces stay the same
  pieces; only what changed is changed (3 Oct: the kill test was red first, then green on the built world; the CLI
  prints "This changes 18 pieces ...; 74 pieces stay as they are")
- [x] 2. A change aims at the named part: the first floor taller moves only what stands on it; the Studio keeps the
  selection, the camera and "Only this" by itself; "make the ground floor bigger" grows the ground floor only and says
  the first floor stays (where it reaches past, the first floor's slab covers it as a terrace); a room's card shows the
  room's size; a size NEXA would not build ("50 metres taller") is refused in words
- [x] 3. Take back and put back: the previous home comes back exactly (the same content hash), in the Studio (sentence
  and button) and the CLI; "There is nothing to take back." when nothing is
- [x] 4. NEXA says what a change did: "This changed the First Floor (1 piece), the Walls on the First Floor (16 pieces)
  and the Roof (1 piece). Nothing else."; "what would change if ..." answers without changing, the sentence offered as
  one click
- [x] 5. A window placed on the floor and side you say (your own "add 2 window in first floor in back side of home");
  sentences the rules do not know are asked of the local model in a closed form, checked by the rules and offered as
  one click, never applied by themselves
- [x] 6. The acceptance: the frozen modification script through the CLI (48 of 48 on six answers) and in the real app
  (10 of 10 at both sizes); the N8 record for your ruling (`docs/baseline/N8-CHANGE-THE-HOME-BY-TALKING-RECORD-2026-10-03.md`);
  the leftovers closed (refused sketches logged as information, "Only this" kept, the gable's lower corners closed)
- [x] Your own run and your ruling on N8: approved 2026-10-18 ("i N8 approve"), after your runs of 14, 17 and 18 Oct and the fixes of 14 and 18 Oct (record, section 8). Open beside it: I15 (stairs and upper windows move with the ground floor), I16 (take back after reopening), I17 (support for an overhanging storey).
  - I15 is done, and was done on 3 Oct: "Make the ground floor 50 cm taller" raises the first floor, its windows, the roof and the top of the stairs, and keeps the ground floor's door and windows; tested in `qa/tests/unit/modification_tests.cpp` (K2) and the frozen script `qa/tests/prompts/ACCEPTANCE-MODIFICATION-HOME-v1.json` (corrected 2026-10-29: the line above kept it as open)
  - Take back inside one session: confirmed again in your run of 29 Oct 15:31 ("take back" after "make roof flat", "take bake" after "remove roof": the home exactly as it was both times)
  - Still open: I16 (close NEXA, open it again, then "take back": what was said before closing cannot be taken back), I17 (a storey made bigger than the one below hangs out over nothing; said as not done, nothing built to hold it)

## N9 — the home through time — Cycle 2

**Done when:** "show the home being built from foundation to roof" plays in order and can be scrubbed back and forth.

Started 2026-10-18 (early). The engineering plan with its six steps and tests: `N9-ENGINEERING-PLAN-2026-10-18.md`.

- [x] Building stages worked out from what supports what (built 2026-10-18: the schedule is derived from the plan's relations and each piece's height; site, foundation, each storey's structure, roof, openings and finish; `nexa timeline` prints it, 48 of 48 on the six frozen answers)
- [x] A timeline scrubber on screen (built 2026-10-19: the slider scrubs the build both ways, the strip names the stage, "show the home being constructed from foundation to roof" plays it; Studio test P10_21)
- [x] Changing a height also changes the later stages (built 2026-10-18: "Make the first floor 50 cm taller" puts the roof 50 cm higher at its stage with the same keys, a wall is half its new height half-way through its stage; take back restores the story exactly)
- [x] Your own run and your ruling on N9: approved 2026-10-19 ("N9 approve"), after your run of 19 Oct 07:29-07:47 (record: `docs/baseline/N9-THE-HOME-THROUGH-TIME-RECORD-2026-10-18.md`, section 8)

Break: 21 Dec to 1 Jan. Cooldown 2: 18 to 22 Jan.

---

## N10 — speed — Cycle 3 — 25 Jan to 5 Mar

**Done when:** NEXA answers in under 0.2 s and shows a coarse first picture fast; a whole run is not 10 minutes of waiting.

Started 2026-10-19 (early). The engineering plan with its six steps and tests: `N10-ENGINEERING-PLAN-2026-10-19.md`.

- [x] Measure the whole pipeline before changing anything (done first, 2026-10-19: your run of 07:30 measured from its own log and transcripts - 593 s of 596 in ten model calls, 25 % reading the prompt, 72 % writing; a thread bench; `qa/tools/measure-run.py` against frozen targets)
- [x] Remember answers already checked (a cache) (built 2026-10-19: every model answer remembered by everything that can change it; the runtime starts only on a miss; your own run is the recorded fixture; the CLI replays the frozen prompt in 1 s with no model)
- [x] Show the coarse thing first, refine behind it (built 2026-10-19: the home is built the moment the sizes and roles land, before the materials; the rest of the answer is applied as a difference, no rebuild)
- [x] Your own run and your ruling on N10: approved 2026-10-19 ("i approve N10"), after your runs of 12:49 and 15:35 (record, sections 9 and 10). Open beside it, first in line: a sentence that does not say where or how many is asked back, never guessed ("add windows 2": which floor, which side); "1st floor" in digits names the storey.

## Before N11 — the learning checkpoint L1 (added by the owner, 2026-10-19)

**Done when:** a numerical layout proposal is learned from reviewed examples, validated by the planner's own hard
checks, compared with the planner on held-out independent examples, and run once through the Studio on a fresh case;
or, if no independent examples exist yet, the mechanism is finished and says "independent learning evidence pending".

- [x] The learning core checked (widths, finite numbers, model files, gradient against finite differences, same seed same result, save and load) (built 2026-10-19)
- [x] One rule for the layout geometry; the model proposes, the planner's checks decide (built 2026-10-19)
- [x] Examples with where they came from; splits by source; manifest, report and model identity (built 2026-10-19)
- [x] `nexa layout` capture, training and prediction; the Studio path in shadow and in use (built 2026-10-19; record `PRE-N11-LEARNING-CHECKPOINT-RECORD-2026-10-19.md`)
- [ ] Independent examples: layouts you review (`nexa layout capture`) or measured plans (`nexa layout example`); none exist yet, so the verdict is "mechanism implemented; independent learning evidence pending"
- [ ] [you] Your run and ruling on L1

## Before N11 — inside the home (added by the owner, 2026-10-27)

**Done when:** a home made by talking can be looked into - the walls, floors and roof seen through, the rooms with what is in them (a fan, a sofa, a bed, a person), and the water, drains and wiring from their source to every fitting, flowing - with one control, and the 4D play laying the services in their stage. Plan: `NEXA-INSIDE-THE-HOME-ENGINEERING-PLAN-2026-10-27.md`.

- [x] Rooms assumed when none to live, cook, wash or sleep in is named; fewer when they do not fit; said as assumptions (built 2026-10-27)
- [x] Fittings by what a room is for: light, switch and socket everywhere; fan, sofa, table, a person; bed; sink; basin, WC, shower (built 2026-10-27)
- [x] Water supply, drainage and electricity routed from a source to every fitting, every piece knowing its place along the route; sizes from NEXA's reference table with the standard named (built 2026-10-27)
- [x] The schedule lays the mains with the foundation, the services after the roof, the fittings with the finish (built 2026-10-27)
- [x] "Inside": the shell as glass, the services pulsing, the fans turning; by the button or by "show inside" / "real view" (built 2026-10-27)
- [x] Second pass (your run of 28 Oct): Explode gone, Inside in its place; the roof and the floors lifted away where they hide the rooms, the near walls one layer of glass, the far walls solid; floors by what each room is for; the lights on inside (built 2026-10-28; record section 8)
- [x] Your run and ruling: approved 2026-10-29 for what was tested ("what we have tested and it is working i am approving that point"): the Inside view used throughout your run of 29 Oct 15:31, with the rooms, fittings and services showing through the glass
- [ ] [you] Still open: whether the standards named may be fetched from the internet to check NEXA's size table

## Before N11 — the outcome contract (added by the owner, 2026-10-28)

**Done when:** every reply says, in this order and point-wise, what was requested, what NEXA assumed (with its level:
safe default, visible, ask first), what is verified on the built world (by kind: intent, geometric, constraint,
regulatory, construction - and what needs a professional), and what stands now; the detail only on "explain"; every
sentence recorded (attempted, changed, failed, restored) with the six first-minute measures read from the records; a
stranger's whole journey proven with only the screen's words. Plan: `NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md`.

- [x] The contract and its composer, one for the Studio and the CLI (`backend/libs/revision/include/nexa/revision/outcome_contract.hpp`); verified on the world piece by piece, the named part measured on its pieces (built 2026-10-28; `unit_outcome_contract` 34 of 34 after the fixes of your 18:36 run, 3 detection controls red on the old behaviour)
- [x] The three levels of assumption, by what kind of value it is (built 2026-10-28)
- [x] The Studio: every reply and the first build are the contract; "explain" / "I did not understand" give the whole account; the ledger under `logs/outcomes` (built 2026-10-28)
- [x] The CLI: `nexa converse` prints the contract per turn and records it (built 2026-10-28)
- [x] The six measures: the ledger's own, and `qa/tools/measure-outcomes.py` over every session on the machine; no target typed in (built 2026-10-28)
- [x] The journey test P10_37: say, see, correct, understand, trust, keep - with only the screen's words (built 2026-10-28)
- [x] The chain on the final source: PASSED 2026-10-28 17:14 (native 77 of 77, 297 files 0 violations, automation 50 of 50); the CLI replay and the pictures in the record
- [x] Your run of 28 Oct 18:36 found three defects; fixed the same evening (record, section 8); the chain of 29 Oct 04:55 on the committed code PASSED (77 of 77, 0 violations, 50 of 50)
- [x] Your run and ruling: approved 2026-10-29 ("what we have tested and it is working i am approving that point"), after your runs of 29 Oct 04:44 and 15:31 (every reply Requested / Assumed / Verified / Now; "make roof flat", "remove roof", "take back", "take bake" read as "take back")
- [ ] Not built, for your ruling: "put the kitchen on the left" - the room layout has no side yet (record, open items)

## Before N11 — a design from any brief, learned, never hard-coded (the owner's decision, 2026-10-29: option A)

**Done when:** an ordinary brief in any words ("a house for a family of 4 on a 60 by 30 feet plot beside the road, budget 30 lakh") is read whole, the numbers are worked out from rules NEXA's own model read in its documents and from what it learned from checked examples, the house is laid out inside its plot and verified against every value of the brief - on a wide generated exam whose held-out half the agent never reads while building, and on the owner's own briefs in the app. No example, plot size, budget or room list in the code. Plan: `NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md`.

- [x] G1. Read a brief's numbers (a reading checkpoint only): numbers, units, what each is about; a word NEXA does not know is asked of its local model and saved as the model's proposal (no model is trained); my own template exam with a held-out half; the check that keeps domain numbers and words out of the reading code (2026-10-29/30; held-out half of the template exam 801 right, 67 said as not understood, 0 wrong, 0 missed with nothing said; record `docs/baseline/DESIGN-FROM-ANY-BRIEF-G1-RECORD-2026-10-29.md`)
- [x] A brief whose answer names rooms and no floor is built, on one floor NEXA assumes and says; the reply holds the house against the plot given (2026-10-30; the chain of 01:06 PASSED, 79 of 79, 0 violations, 50 of 50; the owner's brief built in the app; record `docs/baseline/BRIEF-HOUSE-BUILT-RECORD-2026-10-29.md`). NOT designed from the brief: it covers the whole plot and its foundation, walls and roof reach past it; one bedroom; every room the same size; budget and road not used (G2 to G5)
- [ ] [you] Your run and ruling: type your brief in the app; NEXA builds a house and says plainly, under Verified, what of your brief it does not use yet and that parts of the house reach past your plot
- [ ] G2. NEXA learns what a brief needs from its documents (plots, setbacks, coverage, floor area ratio, room sizes, parking)
- [ ] G3. The numbers: buildable area, floors, floor area, least room sizes, each with its premises
- [ ] G4. The rooms, from the brief, learned examples and the documents
- [ ] G5. The layout inside the plot, not only one corridor
- [ ] G6. Verify every brief value on the world; learn from accepted designs; the owner's briefs in the app
- [ ] [you] Decisions, each when its checkpoint needs it: a cost source (G3), examples to learn from (G4, G5), which city's bye-laws (G2)

---

## N11 — the packaged home — Cycle 3

Waits on the learning checkpoint L1 above (owner, 2026-10-19). What N11 is does not change.

**Done when:** the installed app, on a clean start, does the whole home story (make, save, restart, change, undo, timeline) with no developer help.

- [ ] Packaged app that starts and stops its own model
- [ ] Clean-machine install test
- [ ] [you] 8 to 12 Mar: you judge it as an ordinary user

Cooldown 3: 8 to 12 Mar.

---

## N12 — an engine, same system — Cycle 4 — 15 Mar to 23 Apr

**Done when:** "a single-cylinder four-stroke engine, show one cycle" is built and moves through the same core, with no engine-only code.

- [ ] A general "parts placed by how they relate" builder (not an engine template)
- [ ] Motion: turning, sliding, the four strokes
- [ ] One size change by talking updates the motion

Cooldown 4: 26 to 30 Apr.

---

## N13 — more kinds of things — Cycle 5 onward — from 3 May

One kind every three weeks. Each one must reuse what exists, add something reusable, or honestly say "not supported".

- [ ] Building with rooms
- [ ] Park
- [ ] Stool (without the old template)
- [ ] Car
- [ ] Motorcycle
- [ ] Spacecraft
- [ ] Anatomy

## After N13

- [ ] Engineering-grade geometry: adopt an existing geometry kernel, never write one
