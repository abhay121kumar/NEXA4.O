# N7 record: a home, made by talking and corrected by talking (2026-10-02)

**Status: N7 closed by the owner, 2026-10-02 22:10,** after their live run of 21:44 (the home built in 8 min 3 s; every
correction built again; `logs/app/run-nexa-app-20261002-214441.log`). This record says what was built, what it was
checked against, and what is not done. The AI agent's mistakes and the rules for N8: `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`.

It supersedes `N7-HOME-CONSTRUCTION-RECORD-2026-09-13.md` (N7 failed then: 8 of 14, three times).

## 1. What N7 is (the owner, 2026-10-02)

> 1. The user gives the initial natural-language prompt.
> 2. NEXA/AI should understand, reason, resolve what it can, and build the world as correctly as possible.
> 3. The user then sees the created world and checks whether it matches their intent.
> 4. If something is wrong or missing, the user should be able to tell NEXA conversationally what is wrong, and NEXA
>    should modify/correct the world.
>
> NEXA should not make obvious mistakes intentionally and wait for the user to fix everything. The user correction is
> for genuine mistakes, missing intent, ambiguity, or changes in requirements. Don't redefine N7 as "AI must produce a
> perfect world from one prompt", nor as "user must manually complete/fix the AI's understanding".

The boundary: N7 = create the home and correct it by conversation. N8 = modify the created home and regenerate the
affected geometry (for example, "make it bigger" changing the picture).

The owner's further rulings followed throughout: **evidence wins** (NEXA reasons with knowledge, constraints, relations,
context and physics, and asks only when it genuinely cannot determine the answer); every question or refusal is
**short, plain English**, in the answer's own part names, with no "role", "level", "circulation", "gate", "storey" or
"admission".

## 2. The loop, step by step, and what shows it works

Unless a step says otherwise, the evidence is on the four frozen Week-0 answers: real 7B output of the frozen home
prompt "Create a small two-storey family home with a ground floor and a first floor.", in
`qa/tests/fixtures/baseline-v4-20261001/`, hashed.

### Step 1: the person asks

The frozen prompt is unchanged (`qa/tests/prompts/CATEGORY-LADDER-FROZEN-v2.json`). The model and protocol v4 are
unchanged.

### Step 2: NEXA understands, reasons, and resolves what it can

What NEXA now gets right by itself (`backend/libs/application/include/nexa/application/derivations.hpp`):

| what | before | now | test |
|---|---|---|---|
| a staircase for the upper floor | NEXA's guess, which did not count, so every home was refused | worked out by NEXA (people use the upper floor) | completion C4, relation A1 |
| what the staircase joins | the person had to say it | with exactly two floors, those two; with three, NEXA asks | A1, gate G3, realisation P1 and Q6b |
| which floor is on top | the model's order, inverted in 3 of 5 runs | the order the names mean; the model's opposite statement removed and said plainly | O1, O2 |
| rooms named after a floor ("Ground Floor Rooms") | read as a third and fourth floor | rooms (the head word decides); older saved answers repaired | V3, storey solver S5 |
| "Windows" and "Doors" the model called equipment (live run 1) | the home had no door or window that counted | in a thing with floors, a door or a window is an opening | L2 |
| an opening placed nowhere, one wall part | asked | in that wall (the owner's example: "put a door in the wall" is obvious) | L2 |
| a circle of support statements, e.g. the Roof holds up the Frame, which holds up the Walls, which hold up the Roof (live run 1) | refused as SUPPORT_CYCLE, with nothing to type | broken by vertical order: the statement whose supporter stands highest is removed and said; a circle NEXA cannot rank is asked in plain words | L1, plan U6/U6b, solver control F |
| the model's "Floors" (what the floors are made of) given the role of a floor beside the two named floors (live round 2, run 1) | three floors for a two-storey home, refused | the floor structure, when the floors the request names are already there; an extra floor with any other name ("Mezzanine Floor") is asked about | L6, Q11, Q12 |
| an answer the model would not correct, with nothing removed (live round 2, run 1) | recorded as having lost information, refused for good with an untrue reason | only an answer that lost something is marked so; what is left open stays open, and NEXA settles it or asks | L5 |

What the person states is never overridden by any of these (C2, V5).

### Step 3: NEXA builds as correctly as it can

- All four frozen answers are admitted and built with no sentence at all (A6). In each, the ground floor is below the
  first floor.
- `qa/tools/evaluate-world.py` passes 8 of 8 criteria on each built world
  (`docs/results/cycle-1/week-5/cli-conversation-20261002-050904/`).
- Picture, Studio, frozen run 1 before any sentence:
  `docs/results/cycle-1/week-5/studio-pictures-20261002/conversation-run1-step0.png`. It shows two storeys, a gable
  roof, a front door and a window. The card says "Built from what NEXA understood - coarse, nothing measured", and
  the staircase is "worked out by NEXA".

### Step 4: the person inspects

The card says whose claim each part is: "said by you", "from your request", "from the model", "from the knowledge
pack", "NEXA's assumption", "worked out by NEXA" (C1-W2-FE). The reply line uses plain words. It never says
"GEOMETRY_GENERATED", "construction gate" or a capability id.

### Step 5: the person corrects, and NEXA understands

Sentences NEXA now reads (`backend/libs/application/include/nexa/application/understanding_amendment.hpp`), each
checked on the BUILT world in `qa/tests/unit/relation_amendment_tests.cpp`:

| the person says | what NEXA does | test |
|---|---|---|
| add four windows in the walls | 5 windows, 5 window panels built | P1 |
| there are six windows | 6, stated by the person | P2 |
| add a door | one more where the door is | P3 |
| put a chimney on the roof | a new part the roof carries; it stands on the roof | P4 |
| add another staircase | a second flight beside the first | P5 |
| the door is in the walls | recorded as the person's ("NEXA had worked this out too") | P6 |
| add a door in the walls (when NEXA had only guessed one) | the guessed door becomes the person's: one door, not two | P7 |
| add a kitchen on the ground floor | a room of that floor, laid out | P8 |
| the ground floor rooms are rooms | recorded as the person's, never undone by NEXA | V5 |
| the staircase connects the ground floor and the first floor | recorded as the person's | A2 to A5 |

When NEXA cannot tell, it asks one plain question, and nothing changes (Q1 to Q8). For example:

- "You asked to add a chimney, but not where. Where should it go? For example: add a chimney on the Roof."
- "You asked to add a kitchen. Which floor should it be on: the Ground Floor or the First Floor?"
- "You asked for a home with 2 floors, and it has 2: the Ground Floor and the First Floor. If the First Floor were a
  room, it would have 1. NEXA keeps the floors you asked for."

When a build is refused, NEXA asks the questions it could not settle
(`backend/libs/application/include/nexa/application/open_questions.hpp`, `docs/specifications/OPEN-QUESTIONS-INTERFACE-v2.md`):

- each question is plain words in the answer's own names, with a sentence that settles it;
- every example is tried on a copy of the understanding before it is offered (`unit_open_questions`, 17 of 17);
- no building word is typed into this code (`unit_plain_words`);
- no jargon reaches the person (Q9, Q10).

### Step 6: NEXA rebuilds, and the person inspects again

- **Studio, no model, frozen run 1** (`docs/results/cycle-1/week-5/studio-pictures-20261002/conversation-run1-*`):
  - step 0: 41 entities;
  - "add four windows in the walls": 61 (windows on the front and the side);
  - "put a chimney on the roof": 62 (the chimney on the roof);
  - "add a kitchen on the ground floor": 69.

  Each step was admitted. The front view shows a recognisable two-storey home with a chimney, a door and a window on
  each floor. These pictures predate the card and reply-line fixes of section 3; the same run on the final code is
  `docs/results/cycle-1/week-5/studio-pictures-20261002-final/` (section 4).
- **Studio, the questions** (`questions-three-floors-step0..2.png`; since the owner's check, lines in the
  conversation: `studio-pictures-20261002-conversation/questions-step0..2.png`, section 4b). Run 1 is given a third
  floor:
  - NEXA first shows two plain questions with "Say: ..." buttons;
  - after the first answer, one question is left;
  - after the second, the home is built and nothing is open.

  In-engine test P10_11 runs the same flow.
- **CLI, the whole conversation on six frozen answers** (C1-W5-BE, `qa/tools/cli-conversation.ps1`,
  `docs/results/cycle-1/week-5/cli-conversation-20261002-062457`): the four Week-0 answers and the two live answers
  NEXA could not build on the morning of 2 October. All 24 turns were built, and the world evaluator passes every
  applicable criterion on every turn (8 of 8, and 9 of 9 for the live answer with separate Windows and Doors).
- **Save and reopen** (C1-W4-BE): an amended home reopens as the same understanding and builds the same world. Every
  entity names the part it came from (S1 to S3, W2).

### The live acceptance (C1-W5-QA)

Three fresh live runs of the frozen prompt through the real app, each followed by the draft conversation's three
sentences (`qa/tools/acceptance-live.ps1`): **see section 3**.

## 3. Live acceptance results

Each round is three fresh live runs of the frozen prompt through the real app (7B, protocol v4, the shipped knowledge
pack), each followed by the three draft sentences: "add four windows in the walls", "put a chimney on the roof", "add a
kitchen on the ground floor" (`qa/tools/acceptance-live.ps1`). The frozen evaluator scores the model's own answer
(step 0). The numbers below are the pieces in the built world after each step. Every step listed with a number was
admitted. I read every picture.

| round | run | the model's answer (frozen evaluator) | step 0 | after 1 | after 2 | after 3 |
|---|---|---|---|---|---|---|
| 1, 03:53 (`acceptance-20261002-035314`) | 1 | 9 of 14 | refused | refused | refused | refused |
| | 2 | 13 of 14 | 41 | 61 | 62 | 69 |
| | 3 | 13 of 14 | 41 | 61 | 62 | 69 |
| 2, 05:10 (`acceptance-20261002-051012`) | 1 | 11 of 14 | refused | refused | refused | refused |
| | 2 | 13 of 14 | 41 | 61 | 62 | 69 |
| | 3 | 13 of 14 | 41 | 61 | 62 | 69 |
| 3, 06:25 (`acceptance-20261002-062522`), with every fix below except the materials one | 1 | 13 of 14 | 41 | 61 | 62 | 69 |
| | 2 | 13 of 14 | 42 | 62 | 63 | 70 |
| | 3 | 13 of 14 | 41 | 61 | 62 | 69 |

In every run that was built, the one criterion that fails is speed: the outline took 67 to 93 s against a 30 s target
(N10). In round 3, every step of all three runs was built, and after each correction NEXA said so in plain words,
for example "Added 4 windows in the Walls. There are now 5 windows. The thing will be planned again from this. Built
again: 61 pieces you can select and change."

**The two refused runs, and what was done about each.**

- **Round 1, run 1** (frozen as `qa/tests/fixtures/live-variants-20261002/live1-20261002-0407.json`):
  - the model stated a circle of support: the Roof holds up the Structural Frame, which holds up the Walls, which
    hold up the Roof;
  - it called its Windows and Doors equipment;
  - the card said "SUPPORT_CYCLE ..." with nothing to type.

  Fixed by rules 0c, 4 and 5 (section 2, step 2), and pinned by tests L0 to L4.
- **Round 2, run 1** (frozen as `live2-20261002-0525.json`):
  - the model gave its "Floors" (what the floors are made of) the role of a floor, so the two-storey home had three
    floors and the staircase three to choose from;
  - asking the model twice did not settle it;
  - NEXA then recorded the answer as having lost information, although nothing had been removed, and refused it for
    good with an untrue reason;
  - its question offered "the First Floor is a room" as the answer, which would have been wrong.

  Fixed:
  - a name made only of floor words with no number ("Floors") is the floor structure when the floors the request
    names are already there (rule 0d);
  - an answer is recorded as having lost information only when something was removed; what is left open stays open,
    and NEXA settles it or asks;
  - the question about one floor too many offers the odd one out ("the Mezzanine Floor is a room").

  Pinned by tests L5 to L7, Q11 and Q12.

**What the pictures show** (`run<k>/conversation-<step>.png` in each round's folder):
- step 0: a two-storey home with a gable roof, a door and a window;
- after "add four windows in the walls": windows on both floors and on more than one side;
- after "put a chimney on the roof": a chimney standing on the roof;
- after "add a kitchen on the ground floor": nothing new outside, as expected (the kitchen is inside).

In these pictures the roof draws white wherever the model wrote "uncertainties" as its material. This is RAID I7,
fixed after round 3 (below).

**Found in the pictures, and fixed before round 3:**
- in every picture after the first, the reply line still showed the first build's message, because the harness sent
  its sentences past the command bar;
- a correction that was built did not say so (it now says "Built again: N pieces you can select and change.");
- the card showed role ids ("[circulation]", "[structural element]") and a step called "Sizes, materials and roles";
- the model's own notes showed part ids ("material of foundation_2").

**Found in round 3's pictures, and fixed after it** (RAID I7): in runs where the model wrote "uncertainties" as the
material of six parts, the card showed "(uncertainties)" as their material and the roof drew white. In the run where
it did not (round 3, run 2), the roof drew as the usual tile. NEXA now reads a material that says it is not known as
no material, so those parts get their usual material too. This is checked by test K5e and the chain, and pictured
in the Studio without a model (`studio-pictures-20261002-final`); no live round was run after it.

## 4. Checks and their state

- **The chain on the final code** (`logs/build/friday-chain-20261002-163909.md`): PASSED. Native 52 of 52 suites,
  dependency contract 141 files with 0 violations, Studio automation 27 of 27 (P10_13 now also checks that the copy the
  person had selected is selected again after its rebuild; P10_14: a card beside the home moves the camera back only as
  far as the home needs, at most a quarter, and a distance the person chose is kept). The person's corrections,
  `unit_relation_amendment`, are 135 of 135 with 4 detection controls red as expected; new since the first pass of round
  4 are N7G1 to N7G3 (the gable stays under the slopes and closes them) and the control C4 (item 12 of 4c).
- **The chain after the first pass of round 4** (`logs/build/friday-chain-20261002-152737.md`): PASSED. Native 52 of
  52 suites, dependency contract 141 files with 0 violations, Studio automation 26 of 26 (P10_13: the windows nobody
  counted are one on each side of each floor, "there are six windows?" is answered and changes nothing, a selected
  copy is its part). The person's corrections, `unit_relation_amendment`, are 132 of 132: the 19 new checks are N7C1
  to N7C4 (counts; the sketch and the build have the same windows on the same sides), N7B1 to N7B7 (sizes from the
  build, judged on the rebuilt world), N7Q1 to N7Q5 (questions, a name alone), N7T1 and N7T2 (a misspelt word) and N7P1
  (plain words in every reply). Construction 31 of 31, origins 15 of 15, the stool slice 37 of 37.
- **The chain** (`logs/build/friday-chain-20261002-121213.md`, before round 4): PASSED. Native 52 of 52 suites,
  dependency contract 141 files with 0 violations, Studio automation 25 of 25 (P10_12: a typo names the part meant
  and starts nothing). Within it:
  - the person's corrections, `unit_relation_amendment`: 113 of 113, with 3 detection controls (T1 to T3: the typo;
    R1, R2: taking a part away; W3: a window asked for on a floor; I1 to I6: every way of asking for a change of size,
    quotation marks, "add an amount to a measure", a part named with a place);
  - the questions, `unit_open_questions`: 17 of 17;
  - the knowledge reader, `unit_knowledge`: 56 of 56 (K5e: a material that says it is not known is no material);
  - no building word in the code that talks to the person, `unit_plain_words`: passed, with its self-test.
- **The CLI conversation on the final code** (`docs/results/cycle-1/week-5/cli-conversation-20261002-164732`): 24 of
  24 turns built on the six frozen answers, the world evaluator passing on every turn (8 of 8; 9 of 9 on live answer
  1). It was the same before round 4 (`cli-conversation-20261002-073946`), whose built worlds first carried a tile
  roof and concrete slabs, where they had the material "uncertainties" 19 times before.
- **The Studio on the final code, no model, with the owner's 13:04 sentences**
  (`docs/results/cycle-1/week-5/studio-pictures-20261002-round4-pass2`, at the owner's 1200x572 and at 1840x980): every
  sentence built again or answered as its README table says, and the pictures show what items 12 to 16 of 4c changed.
  The first pass of round 4 is `studio-pictures-20261002-round4`.
- **The Studio before round 4, no model** (`docs/results/cycle-1/week-5/studio-pictures-20261002-final`): frozen run 1
  and the three sentences. Every step was built. The card shows no "(uncertainties)", the roof draws as tile, and
  every reply ends "Built again: N pieces you can select and change."
- **The world evaluator** found three defects on its first run on built homes, none caught by a unit test (run
  `cli-conversation-20261002-030803`). All three are fixed and pinned by test W2:
  - a part that makes every floor had no entity;
  - rooms had no origin;
  - a room's walls named a part called "layout".
- **The pictures** found what no test did: windows drawn as pale glass on pale walls, and none on the front. The
  glass is now blue-grey, and windows start at the front.

## 4b. The owner's own run (08:17), and what it changed

The owner ran the app, asked for the home (built at 08:26, 41 pieces), then typed **"make the roop flat"** (a typo
for roof). What happened, from `logs/app/run-nexa-app-20261002-081710.log`:

- NEXA rightly found no part called "roop", but then took the sentence for a request to make a new thing, ran the
  model for 4.5 minutes on a "Roop" (Frame, Surface, Supports, Material) and asked three questions about their sizes.
- The home stayed on screen, yet the card said "a coarse roop concept is ready" and the reply "What you see is a coarse
  preview": both untrue.
- The three questions were on a card the owner could not see: at the owner's window size and scale the steps card
  filled the left column and the questions card had no room.
- "make the walls bigger", typed while the model was busy, bypassed the understanding and scaled the pieces on screen.
- The owner did not know what "coarse preview" meant. It was my word.

Spelled correctly, **"make the roof flat"** already worked: the Roof's shape becomes flat, said by the person, and the
home is rebuilt with a flat slab roof (28 pieces instead of 41). The run proving it, with no model:
`third_party/ai_agent_debugging/pictures/live-verify/construction-20261002-084129/conversation-1.png`.

What changed, all built and checked by the chain:

1. **A sentence about a part this thing does not have is answered, never handed on.** "This home has no part called
   'roop'. Did you mean the Roof? Say: make the Roof flat." The offered sentence is tried on a copy first and comes as
   a one-click button. With nothing close, the parts are listed. A new thing starts only when the sentence asks for
   one of its own ("make me a stool") and names no "the ...". Tests T1 to T3 and P10_12.
2. **The conversation is one column at the left of the screen**, beside the home and never over it: the steps while
   the model works, then what you said (right) and what NEXA answered (left), newest at the bottom, and the box you
   type in at its foot. NEXA's questions are lines in it, each with its "Say: ..." button; one click sends. Nothing
   NEXA says is shown anywhere else, so no screen size can hide it. What NEXA understood, part by part, is one click
   away ("Show the parts", opening on the right) instead of always on screen.
3. **"Coarse" is gone from every line a person reads.** "A rough first version", "a rough sketch", "sizes are guesses,
   nothing is measured".
4. **The reply after a refused build says what is on screen:** "a rough sketch of it" or "What is on screen is
   unchanged."
5. **While the model works,** a sentence is answered with "I am still working on your last sentence ... Wait for it to
   finish, or say stop", and "stop" stops the run.

**The owner's second run (10:16), on that build.** What worked, in the owner's own words typed into the app: "make
the roop flat" was answered with the part meant and the sentence to say; "make the roof flat" rebuilt the home with a
flat roof; "make the ground floor bigger" raised the ground floor by a fifth; the parts card showed concrete and glass,
not "(uncertainties)"; the owner wrote "i like the ui this time". What did not work, from the log
(`logs/app/run-nexa-app-20261002-101544.log`), and the fixes:

6. **"remove the roop"** went past the understanding to the old world-level reader, which said 'nothing here is
   called "roop"'. Taking a part away is now read by the understanding: a part that is not there gets the near miss
   ("Did you mean the Roof?"); one that is gets "NEXA cannot take a part away yet. The Roof stays; you can change its
   size or shape instead." Tests R1, R2.
7. **"good nexa"** was answered 'I do not know the word "good" as something to do.' A kind word is now answered in
   kind: "Thank you. Tell me what to change next, or click any part." (and "hello", "bye" likewise).
8. **"add 2 window in first floor in back side of home"** put the windows through the First Floor, so the build was
   refused with the raw reason and no question. An opening asked for on a floor now goes in the wall (the floor is
   where, the wall is what it is in): the window already in the Walls gains two ("Added 2 windows in the Walls. There
   are now 3 windows."), the home is built, and NEXA says "NEXA cannot yet place them exactly 'in back side of home'
   or choose the floor, so they go where there is space in the Walls." When an opening is nonetheless in something
   that is not a solid part, the question now says so and asks for the wall. Test W3.
9. **Two layout faults at the owner's window size:** the box to type in sat at the top of the column before the first
   line (the empty thread took no room), and the timeline ran under both the column and the view buttons. The thread
   keeps its room, and the timeline fits the space between.

**The owner's third run (11:11), and a reviewer's reading of it against this record.** Two live requests on the
build above (`logs/app/run-nexa-app-20261002-110833.log`):

- The first (8 m 18 s) was refused: after three repair rounds the model's answer still had a part it could not
  place, NEXA left that one piece out, and an answer that lost information is never built (owner ruling 2026-09-10).
  NEXA said "Part of the model's answer did not hold together, so NEXA left it out. Ask for the home again to get a new
  answer." The sketch on screen was its 87 pieces. The reviewer is right that this is not the built home this record
  describes; it is the other path, and it worked as designed. Whether it is the right design is decision D below.
- The second (5 m 11 s) was built: 41 pieces, concrete and glass on the cards, the staircase "worked out by NEXA".
  The reviewer notes the time was shorter than the "10 to 13 minutes" the card promised; today's live runs took 5 to
  12 minutes, and the card now says so.
- Then the owner typed, pasted in curly quotes, **"Make the ground-floor walls bigger."** and got *I do not know the
  word "“make"*; and **Increase the height of the ground-floor walls by 0.5 m.** and got *I do not know the word
  "increase"*. The reviewer's instruction, followed: not two more words in a list, but the one mechanism every way of
  asking for a change of size goes through - a direction from the verb (increase, reduce, widen, add), the measure from
  a noun ("the height of"), a comparative ("taller") or the verb itself, the part by name, the amount by "by"/"to" or
  a bare size, in whatever order. Quotation marks are not words. "add 0.5 m to the height of the walls" is a change of
  height, never a part added. "the ground-floor walls" are the Walls, and NEXA says that it cannot yet change them on
  one floor only. With a part selected, "make this taller" is about that part. Tests I1 to I6. Checked in the built
  world, not only in the words: after "increase the height of the ground floor by 0.5 m" the ground floor's pieces
  stand 0.25 m lower and the first floor's 0.25 m higher than before (the home grows half each way about its centre),
  so "Built again" is true even where the picture barely moves.
- The reviewer's interface findings, all fixed: the conversation had only two lines of room because the steps stayed
  open after the run (they now fold to their title, with "Steps" to open them); the parts card said "Built as 87
  pieces" beside "not built yet" (it now says built only when the build was let through); "Not known:
  material_behaviours" showed a field's name (now "how each material behaves"); tooltips stayed standing while the
  camera was dragged and covered the home (none while a mouse button is down).

Pictures of all of this, from the real app with no model, at the owner's screen size (1920x1080) and the harness
default (1600x900): `docs/results/cycle-1/week-5/studio-pictures-20261002-conversation/` (hashed). `typo-step1` shows
the typo answered with its button, `typo-step2` the flat roof after one click, `questions-step0` the two questions as
lines with their buttons, `home-step3` the three corrections of the draft script in the conversation, and `home-front`
the standing home. `owner-step1..4` are the owner's own sentences of the 10:16 run on the build that fixed items 6 to
9: "remove the roop" answered with the part meant, "good nexa" answered in kind, the two windows in the Walls (51
pieces), and the flat roof (38 pieces). The chain on that build: `logs/build/friday-chain-20261002-105149.md`.

## 4c. The owner's fourth run (13:04), and what it changed

The owner asked for the home again, then tried the conversation step by step (`logs/app/run-nexa-app-20261002-130341.log`,
24 screenshots). Built in 9 min 14 s, 41 pieces. What the owner found, and the mechanism that now answers each one:

1. **The sketch had a window on every side; the finished home had one.** While the model worked, the sketch drew the
   house's own windows (no window was understood yet). The finished home drew the one window the knowledge pack's
   "window" stood for, because a count of 1 was taken as "one". Now a count is either *said* (by the person, by the
   request, or by the model listing a part twice) or not; a count nobody said is the house's convention, **one window
   on each side of each floor** (8 for this home), and the sketch uses the very same rule and layout. NEXA writes the
   number into what it understood, still marked as not said, so the parts card, the answers and "add four windows"
   (8 + 4 = 12) all match what is built. The planner's limit rose from 8 to 24 openings, so 12 are really built.
2. **"make the walls bigger", "make the chimney bigger", "Make the ground-floor walls bigger." were refused**, "no
   size is known", beside walls standing 8 m long. A change of size now starts from the size NEXA *built*, when
   nothing was said, and the build now honours a size said for a window, a door, a part on the roof, a staircase's
   width and run, and the foundation's height. What another part decides is never "changed" in words only: the walls
   are as tall as the floors, so "make the walls taller" is answered "The Walls' height comes from the floors, so
   NEXA cannot change it on the Walls themselves. Say: make the Ground Floor taller" (tried first); the roof covers
   the floor plan, so "make the roof bigger" offers "make the Ground Floor bigger". Checked on the built world: bigger
   walls make a bigger foundation and footprint, a bigger chimney is built 0.72 by 0.72 by 1.8 m, bigger windows
   1.44 m.
3. **"there are six windows?" was applied as a statement** and took a window away. A sentence that asks is now
   answered and never applied: "No: there are 14 windows, in the Walls. To have six, say: there are six windows" (14
   after the owner's two additions on the 8 built; the offer is tried first). "how many", "where", "what is it made of" and "how big" are answered from what NEXA knows and
   how it built it.
4. **"chimney" alone was refused** as an unknown verb. A part's name alone is described: what it is, where, how big,
   and one thing to say about it ("You can say, for example: make the chimney taller", tried first).
5. **"make the wall biger" got 'I do not know "biger"'.** A word one or two letters from one NEXA reads is answered
   with the word meant, the corrected sentence tried first: 'I do not know the word "biger". Did you mean "bigger"?
   Say: make the wall bigger'. The words come from the reader's own vocabulary, the same rule as for part names.
6. **"make this bigger" with window 5 selected** was read as a part called "window 5". The selection is now its
   understood part (a counted copy is that part), and the reply says "All 8 windows are one part, so they all change
   together."
7. **Replies in plain words.** "now 3.000 m (derived, replacing 2.500 m unknown)" is now "The Ground Floor is now 3 m
   tall (it was 2.5 m)."; "flat (a plate) (stated, was unknown)" is "The Roof is now flat."; "The thing will be planned
   again from this." is gone (the reply says "Built again"); a refusal starts with a capital and ends with a full stop;
   "554 s" is "9 min 14 s"; "0 not done" is no longer said; NEXA says which choices it made ("NEXA chose 8 windows,
   one on each side of each floor. Say otherwise and NEXA changes it.").
8. **The cards.** "Type: Understood" and "Size: Box, 3.905 m x 1 m x 0.2 m" are now "What it is: A way between floors",
   "Part of: the Walls", "Size: 3.9 m long, 1 m wide, 2.5 m tall (NEXA's guess)", and a material nobody said is marked
   "(NEXA's guess)". Wall pieces are named by their floor ("south wall, Ground Floor"), never "storey". "Where it comes
   from" says "NEXA made it as a piece of the Walls", never "storey-envelope generated it to realise". The "..." detail
   is labelled "For engineers", is taller, and closes when another part is selected; a new card opens at its top.
   "Show how it works" and the timeline appear only for a thing that moves. A staircase NEXA adds is listed with the
   floors it joins, not under "Foundation". The parts card's rows are plain text, so its two lists can no longer be
   drawn over each other; a part drawn as a small marker says so instead of showing the model's size beside it.
9. **The parts drawer** listed the world's categories ("30 x Piece, 10 x Understood part") and the refused sentences
   under "What you asked for". It now lists the home's parts by name and number, and only what was asked for and
   done. "Take back" and "Put back" are offered only where they take back what they say: a thing NEXA understood is
   rebuilt after every sentence, so for it they would have undone a step of the building (taking back a sentence is
   N8). The drawer scrolls inside its edge; sending a sentence closes it, so the reply is seen.
10. **Every text card can be read whole** (the owner's request): the conversation column, the parts card and the
    selected part's card are made wider or narrower by dragging their edge; a grip between the steps and the
    conversation gives either more room; A- and A+ set the text size in every card; "Full view" gives the conversation
    the whole column; "Copy" puts the whole conversation on the clipboard and "Save" writes it to a text file under
    the Studio's `Saved/conversations`.
11. **The view.** The Explode button stayed lit while every rebuilt home stood assembled; the explode view is now
    re-applied to every rebuilt piece, and the camera steps back to show the pulled-apart pieces. Every change sent the
    camera back to the home angle; the same thing built again now keeps the view the person chose, and is fitted again
    only when it has grown out of it. Found in my own pictures at the owner's real layout (1200x572, the 1280x720
    desktop at 150 %): the home stood half behind the conversation column, because the camera centred it in the whole
    window. It is now framed in the part of the view the column leaves free, and stays there while it is turned or the
    column is dragged.

Found afterwards in my own round-4 pictures, read corner by corner as the owner asked, and fixed the same way:

12. **Rows of white dots on the roof.** The slats that close each gable end were as wide as the triangle at their
    middle, so their upper corners stood out through both slopes (the new check N7G1 measured 0.18 and 0.21 m on the old
    code). Each slat is now as wide as the room under the roof's underside at its top, no wider than the walls, and
    about 0.25 m high; under each slope a board turned with the slope closes the steps the slats leave, so the gable is
    a clean triangle with no teeth along the roof's edge. Judged on the built world: N7G1 (no corner of a gable piece
    above a slope's underside), N7G2 (each end is still closed from the walls to near the ridge), N7G3 (points just
    under the slopes all lie inside the gable) and the detection control C4 (with the slats alone, the same points
    find the steps open). The first build now has 92 pieces where it had 76.
13. **A change lost the selection.** "make the chimney bigger", said with the chimney selected, closed its card, so the
    new size was never shown beside the reply. A rebuild makes every entity anew; NEXA now keeps what the selection is
    (its understood part and its own name, "window 5") and selects it again as the rebuilt pieces land: the same piece,
    else the part's first copy, else nothing when the part is gone. A part the person clicks meanwhile wins. Studio
    test P10_13; the run log says "NexaSelect: kept through the rebuild".
14. **The Timeline button** stayed on a home that never moves, and pressing it played one empty second. It now appears
    only when something moves, as the time strip and "Show how it works" already did.
15. **The selected part's card was cut off at the owner's size.** It stopped 166 px above the bottom, for a command bar
    that has since moved into the left column, so the window's card lost its last button with empty room below it. It
    now stops above the view buttons, as the card of what NEXA understood does.
16. **With a card open, the home stood behind both the column and the card**, because the camera kept its distance when
    the room beside the thing shrank. While the view follows its fit (until the person zooms, pans or goes to a part),
    a card that opens moves the camera back only as far as the home's corners need to fit between the column and the
    card, and never more than a quarter farther: beyond that the white air of the scene pales the home more than a
    card's edge over it costs. It comes back when the card closes; a distance the person chose is kept. Studio test
    P10_14.

17. **One card with tabs (the owner's ruling, 17:30).** After items 12 to 16 the owner's own run showed a grip bar
    standing alone in the middle of the empty screen, "Full view" hiding the steps, and the Timeline gone; the owner
    ruled: "only one card, and in it multiple tabs, like Chrome ... don't remove anything, don't remove the
    information". The cards that floated on their own are now the tabs of one card at the left, with the box you type
    in at its foot: Conversation, Steps, Understood, Part, Parts. Nothing in them was removed. A tab appears once it has
    something to show; clicking a part opens its tab; a model run opens Steps and its answer brings back Conversation; a
    sentence sent always shows Conversation. A-, A+ and "Full view" (the card as large as the window allows, and back;
    nothing is hidden) work in every tab; the card's right edge makes it wider and its top edge taller. The Timeline
    button, the time strip and "Show how it works" are always shown again, as in the committed interface (item 14 is
    withdrawn: hiding them was my idea, not the owner's). Chain `friday-chain-20261002-175326` (Studio 27 of 27);
    pictures of every tab at 1200x572 and 1840x980 in `studio-pictures-20261002-one-card`.

18. **The owner's run at 18:02: the PC slow, nothing built, every step ticked green.** Measured from the run's log:
    the Studio was not heavier (4.4 % CPU at 21 fps, 2.4 GB, against 5.9-6.6 % in the 13:04 and 17:16 runs; the model
    runs in its own process and the Studio's worker thread). The 7B took 4 min 0.1 s to load where it takes 13-23 s
    (15.2 s again when measured at 18:13): Windows was short of memory right after my build and picture runs, and the
    fixed 240 s limit stopped the load a tenth of a second before it answered. Three fixes: the wait goes on while the
    model's memory still grows, up to 600 s, and ends after 60 s without growth (`llama_cpp_config.hpp`); a run that
    ends with nothing understood says why in the conversation ("The model did not finish loading within ... Nothing was
    built. Send your sentence again to try once more."); and its steps show the ones reached ticked, the one it stopped
    at crossed in the refusal colour and the rest empty, never all green. Chain `friday-chain-20261002-181631`.

Not done in this round, said plainly: "add 2 window in first floor in back side of home" still puts the windows where
there is space and says so (choosing the floor or the side is N8); "make the ground floor bigger" grows the whole
floor plan, both floors with it (the plan has one footprint). On a window narrower than the owner's 1200x572, or with a
card dragged wide, a card can still cover the edge of the home: the camera steps back at most a quarter. The gable
leaves a small open corner, about 0.3 m long and under 0.2 m high, at each of its lower ends under the eaves (N7G3
tests the gable up to 5 cm inside the lowest slat's end, not beyond it).

## 5. What is not achieved (explicit)

1. **A change of size rebuilds the whole thing from what NEXA knows; it does not yet aim at one part.** Since round 4
   the build honours a size said for the walls, the floors, the foundation, a window or door, a part on the roof and a
   staircase, so the picture follows (item 2 of 4c). Changing one piece and only what depends on it, showing the change
   before it is made, and taking it back are N8, as ruled. A part drawn as a small marker (a part the house has no
   layout for, such as the model's "Structural Frame") does not follow a size said for it, and NEXA says so.
2. **Taking a part away.** "There are no windows" and "remove the chimney" do not change the understanding. They are
   refused in one plain line, or handled by the world-level conversation as a picture change (N8).
3. **Choosing a floor or a wall side for a window.** "In the walls on the first floor" puts the window wherever there
   is space, and NEXA says so. A wall side ("the south wall") is not a part of the answer.
4. **Adding a floor.** Refused in plain words. The number of floors comes from the request.
5. **Doors and windows NEXA supplies are asked about, not counted.** The staircase is counted, because the owner ruled
   that NEXA works it out. Whether supplied openings may count is the owner's decision (RAID X4). When the knowledge
   pack lists a door, as it does for a house, the door is a sourced one and counts.
6. **The model still writes "uncertainties" into material fields** (RAID I7). NEXA now reads that as "not known", so
   the card no longer shows it and the parts get their usual material. The answer itself is unchanged, and correcting
   the contract the model answers is the model lane's work.
7. **Rooms are laid out as rectangles off a spine.** One added kitchen takes a whole band of the ground floor.
8. **Speed.** The live model takes about 10 to 13 minutes per answer on this CPU (N10).
9. **Open issues.** Backend log lines inside the NexaStudio DLL are lost (I4). The naming step showed no time once
   (I5). The Monitor tool's bookkeeping file is on C: (deferred by the owner).
10. **The conversation script is a draft.** It is not frozen until the owner approves it (C1-W1-QA). Every result here
    is "on the draft script".
11. **An answer that really lost information stays refused.** Sometimes the model, asked twice, still leaves a part
    joined to nothing or a value that cannot be read. NEXA then keeps what holds together and says what it left out.
    That answer is not built, and the card asks for the home again. A sentence from the person, even one that places
    the part, does not lift this. It did not happen in the six live runs of 2 October.

## 6. Decisions for the owner

1. Approve, change or replace the conversation script; then it is frozen and hashed.
2. X4: may NEXA count a door or window it supplies?
3. Is N7 accepted?
4. D: when the model's answer lost one piece that would not hold together (a relation to nothing, say) and everything
   that remains passes every check, NEXA today refuses to build and asks for the home again (your ruling of
   2026-09-10: an answer that lost data never reads as clean). Your 11:11 run hit this: eight minutes, then "ask
   again". The alternative is to build what remains as a rough first version and say plainly what was left out, so
   the person can correct it in the conversation instead of waiting for a second answer. Which do you want?

(An opening placed nowhere when there is exactly one wall part is now placed by NEXA itself, following the owner's own
example "put a door in the wall" is obvious; it is no longer a pending decision.)
