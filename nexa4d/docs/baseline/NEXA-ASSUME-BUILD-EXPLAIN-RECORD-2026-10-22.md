# Record: assume, build, explain, change — and what the documents say (2026-10-22)

The owner's process of 2026-10-22, and what was built for it the same day. Plan:
`docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md`. The owner's ruling decides; nothing here is
approved until the owner says so.

## 1. What the owner asked

- Understand the request.
- For every part, work out what it is for, what it needs, its sizes and where it goes, from documents NEXA's own model
  read.
- Never ask first. Assume what nobody said, by reasoning, build, then say point-wise and short what was assumed and why.
- Any layer can be changed. NEXA then works it out again, or proves why it cannot.
- One generic mechanism. No part names in code unless the owner names one.

## 2. What NEXA does now

**After every build, a short list of what NEXA assumed.** The Studio's reply and `nexa build` / `nexa converse` give
the same list (`backend/libs/application/include/nexa/application/assumptions_account.hpp`). It is grouped by reason,
so it stays a few lines however many parts there are:

- parts NEXA added that nobody named, and why;
- sizes the model estimated and the build used;
- sizes set by the documents NEXA read;
- sizes checked against those documents;
- NEXA's usual choices where nothing was said.

Each line says how to change it. Until 2026-10-22 the Studio found its "assumed" words by searching the builder's
notes for fixed phrases ("door on the south face", "pitched roof was added"). That search is gone.

**Every unsaid value the builder chooses is recorded with its reason.** This covers storey height, roof shape, floor
plan, wall thickness, foundation thickness, opening size, opening count and place, stair size, and the size of what
stands on the roof (`CreationPlan::assumed`). A value an earlier step chose but the build replaced is not reported as
an assumption. One example is a height the floors set.

**What stands is held against the documents** (`sourced_sizes.hpp`, inside `WorldPlanningService::planWithCompletion`).
NEXA's model read eleven legally free sources for every part of the owner's home:

- UK Approved Documents, Open Government Licence;
- the Indian Model Building Bye-Laws 2016;
- two public-domain books.

A statement may size what NEXA builds only when all of these hold:

- ONE sentence of a regulation holds the part, the measure and the number;
- the size is of the part itself, not of its step, pane or tread;
- the case the rule is for is one NEXA can test (storeys, height).

Statements that pass are written as normative claims in a knowledge pack. A built size that breaks such a rule, and
that nobody stated, is set to the rule's number, and the thing is planned again. A size the person stated is kept, and
reported beside the rule it breaks. The pack is shipped in `backend/assets/knowledge/requirements/`.
`NEXA_REQUIREMENTS_PACK=none` switches it off.

**NEXA never asks first.** These used to ask a question first; now each one acts and says what it chose:

| sentence | what NEXA assumes now | how it chooses |
|---|---|---|
| "add 2 windows" | the floor and the side | the floor and side with the fewest of that part, else the lowest floor and the front |
| "add windows" | how many | two, the fewest that "more than one" can be |
| "add bathroom" | the floor | the floor with the fewest rooms |
| "remove the window" | which one | where there are the most, else the last one placed |
| "remove the walls" | what goes with it | what they hold goes too, and NEXA says so |
| "add chimni" (a part NEXA cannot place) | where it goes | on the top of the home, said plainly |

The next words that name only a floor, a side, a number or a place change that choice. For example, "first floor,
back" takes the change back and makes it again there. "yes" keeps it.

## 3. Evidence

**The documents.**
- 11 sources were fetched with their SHA256 (`builds/knowledge-sources/fetched.json`).
- 10 parts of the owner's home were read in about 80 minutes, giving 75 statements.
- The pack holds 71 claims; 8 are size rules NEXA uses and 63 are shown only (`builds/knowledge/packs/`).
- The rules used: a door at least 0.85 m wide (Approved Document M, page 40); a foundation at least 0.15 m thick
  (Approved Document A, page 38); a stair at least 0.9 m wide (Approved Document M, page 13); and three wall-thickness
  rules for cases this home is not (three storeys, under 3.5 m, over 9 m).

**The account on the owner's frozen home** (`qa/tests/fixtures/owner-20261021-chimney-windows`, unit
`unit_assumptions_account`): 13 checks.
- It is four short points.
- Every assumption is in it.
- Every size it calls the model's estimate is the size that stands. A height the floors set is never called an estimate.
- A length the person states leaves it.
- On the stool it names no building word.
- **Every one of the 14 sentences it offers changes the home when said:**
  - remove the door / window / staircase;
  - make the Foundation / Walls longer;
  - make the Ground / First Floor taller;
  - make the Roof flat;
  - make the Walls 0.3 m thick;
  - make the door / window 1.5 m wide;
  - make the staircase 1.2 m wide;
  - add a door / window on the First Floor at the back.

**What stands, held against the documents** (unit `unit_sourced_sizes`, the frozen pack): 20 checks.
- On the owner's home: the foundation's 0.5 m meets the 0.15 m minimum and is said with its page. The wall rules for
  other cases are not used. Nothing on screen changes.
- With the model's foundation made 0.12 m, it is built 0.15 m and the understanding records it as the document's, with
  the page. The account says "it was 0.12 m, so NEXA made it 0.15 m", and the home is still admitted.
- "make the Foundation 0.1 m thick" is built as said, and the rule it breaks is said beside it.
- A rule for two storeys builds the walls 0.4 m thick; a rule for three storeys is not used.
- Two minimums: the larger decides. Rules that cannot both hold change nothing and say so.
- With no rules, the world is exactly as before.

**Never asked first.**
- The frozen script v2 through the CLI (`qa/tools/cli-asking.ps1`): 72 of 72 on the six frozen answers.
- The owner's run of 19 Oct 18:51 (`qa/tools/cli-owner-run-1851.ps1`): every turn as the new rule says. "take back"
  after "remove the walls" gives the same world back; on the first run the script's own check read the wrong turn.
- Unchanged: `cli-modification` 48 of 48, `cli-timeline` 48 of 48, `cli-conversation` every turn built with the world
  evaluator at 8 of 8.
- The reader's unit suites (asking, modification, relation_amendment, removal) pass under the new rule.

**Guards.**
- The dependency contract: 288 files, 0 violations.
- The plain-words check: no building word typed into the person-facing code. It caught "wall", "floor" and "rooms" in
  the new replies on the first build; they now come from the construction vocabulary.

**After the last rebuild (11:26).**
- Native: 63 of 63 suites pass.
- Command-line scripts:
  - asking v2: 72 of 72;
  - the owner's run of 18:51: 126 of 126;
  - changes: 48 of 48;
  - timeline: 48 of 48;
  - conversation: every turn built.

**The chain** (`logs/build/friday-chain-20261022-113730.md`): **PASSED**.
- Native: 63 of 63.
- The dependency contract: 0 violations.
- The Studio: built, and automation 43 of 43. This includes P10_25 (assume where, say why, the next words move it),
  P10_26 (the owner's run of 18:51) and the new P10_30 (the point-wise list after a build, with the document's page).

The chain before it failed only P10_25. In the Studio, "yes" after NEXA had assumed a side was answered "There is
nothing to say yes to right now", because the Studio read "yes" as taking an offered sentence before it looked at what
NEXA had just assumed. The CLI already read it in the right order. Fixed: "yes" answers the newest assumption first and
keeps it.

## 4. Limits, said plainly

- **The reading is weak.** The model wrote 75 statements about the 10 parts of the home. NEXA's own checks let 8 of
  them size anything; 63 are shown only. Most of the rest were off the point: fire escape rules read as roof rules, a
  stair's riser read as the stair's height, a book's retaining-wall advice read as a foundation's needs. The owner's
  review page is `machine-learning/knowledge/review/requirements-review-v1.md`; marking it is optional.
- **For the owner's home, every rule that applies is met.** The rules are a door at least 0.85 m wide, a foundation
  at least 0.15 m thick and a stair at least 0.9 m wide. Nothing on screen changes; the list only says it was checked.
- **What a part needs, and where it goes, are read but not yet used.** "A fireplace needs a flue", "a window on an
  outside wall" and placement distances are shown, never built from (plan steps S4 for needs, S5 for placement).
- **"Where" is reasoned from counts.** It uses the fewest copies on a wall and the fewest rooms on a floor. It does not
  yet use daylight, ventilation or room use.
- **A case NEXA cannot test is never used.** Examples are "for residential buildings" or "where the number of flats is
  more than 20".

## 5. The owner's run of 22 Oct 12:46, "make ground floor house"

The run is frozen at `qa/tests/fixtures/owner-20261022-ground-floor-house`.

**Slow: 16 min 39 s.** The logs show four causes.

1. **Memory.** Before NEXA started, only 377 MB of 16 GB was free; the open desktop programs held about 15 GB.
   Windows paged part of the 7B model out: its memory fell from 5.8 GB to 4.4 GB. It wrote 1.3 to 2.9 tokens a second
   instead of about 3.5, slower as the run went on.
2. **A new sentence.** Nothing was kept from before, so every step went to the model.
3. **Four extra model calls**, about 2.5 minutes, to fix mistakes in the model's answers.
4. **Nothing else ran.** None of the AI agent's builds or tools ran at that time.

**It asked "What carries the ground floor?" instead of building.**
- What happened: nothing in the answer joined the storey to the parts the foundation carries. The builder's own
  design had chosen what the storey stands on, but only as a provisional note, which the evidence check never counts.
  So the person was asked.
- That is against the owner's ruling. The AI agent had changed the sentence reader to never ask first, and missed this
  question at the first build.
- **Fixed** (`WorldPlanningService::adoptOpenDesign`): when the check is not met and the builder's design settles a
  link the answer left open, NEXA takes that link as its own assumption (derived, with the reason), builds again, and
  keeps it only when the home can then be built. The list after the build says it: "ground floor stands on: the
  Structural Frame". The plain evidence check is unchanged.
- **The AI agent's first version of this fix was too wide.** It kept the link whenever fewer needs were missing, even
  when the build was still refused for another reason. The link then sat in the understanding unsaid, and with three
  floors it could stand against the person's answer to the other question. The full rebuild found it: two suites,
  26 checks. Now, when something else still stops the build, nothing is taken and the questions stay as before.
- **Proof.**
  - Unit `unit_open_design`, 8 of 8 on the frozen run: the home is built and admitted, no question is left, the link
    is NEXA's with its reason, the list says it, and a link that does not let the home be built is not kept.
  - Unit `unit_realisation`, 64 of 64. Its checks of the builder's own choice (it chooses, records it, writes nothing)
    now read the builder's step (`planAndComplete`); they held only there before as well. Four new checks run the
    path the Studio and the CLI use, on the model's two-storey answer: built and admitted, no question, each floor
    stands on the part the builder chose, now NEXA's own, and the list says what each floor stands on.
  - Unit `unit_open_questions`, 17 of 17, unchanged.
  - `nexa build` on the frozen run now builds 107 pieces.
- **Still asked, said plainly.** When the answer has one floor more than was asked for, the build is refused for that.
  NEXA then still asks what a staircase joins, beside the floor question, because it takes nothing while the build is
  refused (open-questions Q4).

**The Steps card showed "Naming the thing and its systems 7 m 32 s"** for a step that took 39 s.
- The panel's log has no step change from 12:46:52 to 12:54:24, then a jump from step 0 to step 4, while the engine ran
  at 30 frames a second throughout. The panel's stopwatch ran only when the panel was drawn, and a minimised window is
  not drawn.
- **Fixed** (`SNexaStudioPanel::UpdateStopwatch`, also run every frame by an engine ticker).

**Seen, not changed:** the block standing on the roof in that sketch is the model's "Ceiling". The model called it a
space carried by the roof.

**After both fixes (22:25).**
- Native: 64 of 64 suites pass.
- Command-line scripts: asking v2 72 of 72; the owner's run of 18:51 126 of 126; changes 48 of 48; timeline 48 of 48;
  conversation every turn built, the world evaluator 8 of 8 on all 20.
- The chain (`logs/build/friday-chain-20261022-222531.md`): **PASSED**. Native 64 of 64, the dependency contract 0
  violations, the Studio built and automation 43 of 43.
- **Not proved by a test:** the stopwatch with the window minimised. No automated test minimises the window, and a
  real run needs the model. The owner's next run shows it.
