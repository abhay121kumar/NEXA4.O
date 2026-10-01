# NEXA roadmap — simple checklist

One line per item. Use it to check that what I finish is what the roadmap says, and nothing else.

`[x]` done · `[~]` started, not finished · `[ ]` not started · `[you]` needs Abhay

Status as of 2026-10-01 04:30.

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

## N7 — a home, settled by talking — Cycle 1 — 5 Oct to 13 Nov

**Done when:** the home prompt plus a few sentences from you gives a complete coarse home in the Studio, three times, live.

Backend
- [ ] 1. A sentence can add a part: "add a door in the walls"
- [~] 2. A sentence can state how parts relate: "the staircase connects the ground floor and the first floor" (done) — counted parts like "add six windows" (not done)
- [ ] 3. NEXA asks its open questions in the answer's own words, each with an example sentence
- [ ] 4. Save and reopen gives the same home; every built piece says where it came from
- [ ] 5. The whole conversation works on the saved answers
- [ ] 6. Bug fixes only

Frontend
- [x] 1. Written agreement on what a "question" looks like
- [x] 2. The card shows who said each part: you, the model, the knowledge pack, or NEXA's guess
- [ ] 3. A question card on screen with example sentences
- [ ] 4. After each answer the picture and the card update
- [ ] 5. The whole conversation shown in the real app, with pictures

Machine learning
- [ ] Every Thursday: three runs of the home prompt, scored, nothing changed
- [ ] Check that the knowledge pack's suggestions fit a small home

QA
- [you] 1. The test conversation, in your words (draft: the two sentences above)
- [ ] 2. A test that the question texts leak no expected answers
- [ ] 3. Automatic checks: save and reopen, no unexplained pieces
- [ ] 4. The acceptance: three live conversations, scored, with pictures
- [ ] 5. The N7 record: passed or not, and what is still missing

DevOps
- [x] 1. One command checks everything (native tests, dependencies, Studio tests)
- [x] 2. The live test can type follow-up sentences and take a picture of each step
- [x] 3. Old logs are archived, never deleted
- [x] 4. Your Friday commit checklist
- [ ] 5. Hashes for the acceptance evidence
- [ ] 6. Demo build

Decisions waiting for you
- [you] R5: do backend items 1 and 2 swap order? Item 2 matters more for the home
- [you] R7: add a sentence that says what a part is ("the ground floor rooms are rooms, not storeys")? A live answer needed it
- [you] R6: should the gate check that the ground floor is below the first floor?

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
