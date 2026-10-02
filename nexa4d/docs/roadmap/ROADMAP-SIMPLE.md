# NEXA roadmap — simple checklist

One line per item. Use it to check that what I finish is what the roadmap says, and nothing else.

`[x]` done · `[~]` started, not finished · `[ ]` not started · `[you]` needs Abhay

Status as of 2026-10-02 22:10. N7 is closed; N8 is next.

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
- [you] 1. The test conversation, in your words: a draft is written (`qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json`) — approve or change it
- [x] 2. A test that the question texts use no jargon and that the code names no building part
- [x] 3. Automatic checks: save and reopen, no unexplained pieces, the world checker on every built home
- [~] 4. The acceptance: three live conversations, scored, with pictures. Round 1: 2 of 3 fully built. Round 2: 2 of 3.
  Each failure was fixed the same day. Round 3, on the fixed code: 3 of 3 built at every step, 13 of 14 each (only
  speed fails). It stays [~] until you approve the conversation script.
- [~] 5. The N7 record: written for you to rule on (`docs/baseline/N7-CONVERSATIONAL-LOOP-RECORD-2026-10-02.md`)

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
- [you] X4: may NEXA count a door or window it supplies, or must it ask you, as now?
- [you] X5: when the model's answer lost one piece and the rest passes every check, keep refusing and ask again (your
  2026-09-10 ruling; your 11:11 run waited 8 minutes for that), or build what remains and say what was left out?
- [x] N7 accepted and closed by you, 2026-10-02 22:10 (your live run of 21:44); the AI agent's mistakes and the rules
  for N8 are in `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`

Cooldown 1 — 16 to 20 Nov — [you] decide what Cycle 2 builds

---

## N8 — change the home by talking — Cycle 2 — 23 Nov to 15 Jan

**Done when:** "make the first floor 50 cm taller" moves the walls, roof, stairs and upper windows, nothing else, and undo brings it back.

- [ ] A change aims at the named part, and everything depending on it is rebuilt
- [ ] NEXA shows what will change before applying it
- [ ] Undo and redo
- [ ] Understand more ways of saying a change (rules first, the model only as a fallback)

## N9 — the home through time — Cycle 2

**Done when:** "show the home being built from foundation to roof" plays in order and can be scrubbed back and forth.

- [ ] Building stages worked out from what supports what
- [ ] A timeline scrubber on screen
- [ ] Changing a height also changes the later stages

Break: 21 Dec to 1 Jan. Cooldown 2: 18 to 22 Jan.

---

## N10 — speed — Cycle 3 — 25 Jan to 5 Mar

**Done when:** NEXA answers in under 0.2 s and shows a coarse first picture fast; a whole run is not 10 minutes of waiting.

- [ ] Remember answers already checked (a cache)
- [ ] Show the coarse thing first, refine behind it
- [ ] Measure the whole pipeline before changing anything

## N11 — the packaged home — Cycle 3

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
