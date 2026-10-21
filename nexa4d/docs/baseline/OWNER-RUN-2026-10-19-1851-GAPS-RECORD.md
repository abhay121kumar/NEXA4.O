# Record: the gaps of the owner's run of 2026-10-19 18:51, fixed (for the owner's ruling)

Plan: `docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md`. The run's log: `logs/app/run-nexa-app-20261019-185019.log`.
Every gap was first reproduced through the CLI on a frozen home (`third_party/ai_agent_debugging/scratch/gaps-1851/before`),
so each fix is in the shared reader, planner or change path and reaches the Studio and the CLI alike.

## 1. What the owner met, and what NEXA does now

| said | before | now |
|---|---|---|
| "add door in back" | "You asked to add door, but not where. ... Which floor: Ground Floor and First Floor?" | "You asked to add a door at the back, but not on which floor. ... Which floor: Ground Floor or First Floor?" |
| "remove 1 window in front of house ground floor" | "NEXA cannot take a part away yet" | "Took away a window on the Ground Floor at the front. There are now 7 windows." No other window moves. |
| "remove roof" | "NEXA cannot take a part away yet" | "Took away the Roof." The home stands without it; no roof is invented in its place. |
| "no i wanted do it, remove the roof i want to see how it look, after then i will take back" | 'I do not know the word "no"' | 'Read as "remove the roof". Took away the Roof.' |
| "take back" | asked the local model for 40 s; nothing | the last change taken back, as "take that back" always was |
| "take back means what ever previous recent pompt i have given you need to undo" | 'I do not know the word "take"' | 'NEXA already reads "take back" as "undo": it takes back your last change.' A phrase NEXA does not know is kept from then on. |
| (the local model's refusal) | "could not tell ... either (the model could not tell what to change either)" | one sentence; the model's closed form also offers "remove" and "undo" |
| the first sentence | "starting the local model ... takes a few minutes", then "Took 0 s" | the first reply says a kept answer comes back at once; the build line says when every answer was kept |

Also, following from the same run: "remove the window" asks which floor and which side, with where the windows are;
"first floor, back" answers it. "remove the walls" names what goes with them (the windows, the doors, and the roof
that rests only on them) and asks; "yes" takes them all. "remove the first floor" is refused plainly, as adding a
floor is. A removal the home cannot be built without is refused with the reason, and nothing changes.

## 2. How (one mechanism each)

- **Taking away is the inverse of adding.** The understanding records copies taken from a floor and a side
  (`PhysicalPart.taken`) and whole parts taken away with their relations (`PhysicalGraph.taken_away`). Where each copy
  of an opening stands is one function in the planning layer (`planning/opening_copies.hpp`), used by the storey
  planner to build and by the reader to know which copy is meant; the planner's output for every frozen home is
  unchanged (the existing suites pass), and a copy taken away keeps its turn, so no other window moves.
- **The gate is judged twice** (`planning_service.hpp`, `judgeAgainWithWhatWasTaken`): a requirement that fails only
  because the person took its part away is present as "none, the person took it away"; completion does not refill
  it and the envelope builds no assumed roof or openings in its place.
- **The reader of removals** (`amendRemoveImpl`): count, thing (the longest run of words that names a part) and place
  (floor and side words, as for adding); asks when the matching copies stand in more than one place; names what goes
  with a part and asks; refuses a floor.
- **The instruction inside a sentence** (`sentence_reading.hpp`, `instructionWithin`): each clause from its first
  action word (the sentence reader's own words), the first one the rules read, shortened to the fewest words that read
  the same; a negated clause is never acted on.
- **Taught phrases** (`TaughtWords`, `readTeaching`): "X means Y" or "by X I mean Y"; kept in
  `builds/learning/taught-words.json` from a person's runs only (scripts and the Studio's automation neither read nor
  write it); read when a sentence is not read otherwise. "I mean" after a sentence is a correction, not a teaching.
- **One decision for both roots** (`sentenceToRead`): the teaching first, then the sentence as said, then a taught
  phrase, then the instruction inside. The Studio's Say and the CLI's converse call it before anything else.
- Two latent faults the run's sentences reached, fixed where they were: a piece with no "built" keyframes failed a
  whole change ("no keyframes for entity 48"); a build shortened by a removal could not end earlier because the names
  of its removed stages were still on the timeline (a new change operation removes events after a time, undone with
  the timeline's before-image like every timeline change).

## 3. Evidence

| what | where | result |
|---|---|---|
| removal, copies, asking which, what goes with a part, a floor refused, the instruction inside, take back, teaching, the closed form, the wording | `qa/tests/unit/removal_tests.cpp` (new, 39 checks) | passed |
| the suites that touch the changed code, four with expectations rewritten for the owner's ruling (the old refusal, "and" for "or") | unit_relation_amendment, unit_modification and 12 more | 14 of 14 suites passed (19:35) |
| the owner's 18:51 sentences, and what follows from them, on the six frozen homes in one process each | `qa/tools/cli-owner-run-1851.ps1` | 114 of 114 |
| the frozen asking script | `qa/tools/cli-asking.ps1` | 72 of 72 (unchanged) |
| the full chain, with the Studio test of the owner's run (P10_26) | `devops/build/friday-chain.ps1` | see section 4 |

## 4. The full chain

`logs/build/friday-chain-20261019-195813.md`: **PASSED** - native 58 of 58 suites (unit_removal among them),
dependency contract 157 files and 0 violations, Studio build exit 0 and automation 39 of 39, P10_26 (the owner's
18:51 run) and the rewritten P10_19 among them. The first chain at 19:44 failed at the Studio build: a variable in
the new timeline operation hid another, which Unreal's compiler treats as an error; renamed, and the chain re-run.

Final evidence on that build: `docs/results/asking/cli-owner-run-1851-20261019-201417` (114 of 114) and
`docs/results/asking/cli-asking-20261019-201421` (72 of 72). `builds/learning` holds only the one line the owner's own
run of 18:58 wrote; no taught-words file was written by any test.

## 5. The owner's rerun of 21:47 (`logs/app/run-nexa-app-20261019-214636.log`), and what it changed

The 18:51 fixes behaved as recorded (the first reply about kept answers, "Took 0 s: the local model had answered this
before", the bathroom added on the floor said, flat, take back, put back). Three faults were found and fixed:

| said | NEXA did | now |
|---|---|---|
| "add bathroom", then "ground flor" | asked the floor but did not hold the question; "ground flor" went to the local model, "ground floor" was described | the question is held like an opening's, with an example; "ground flor" answers it and the bathroom is added on the Ground Floor |
| (the model's reading of "ground flor", 45 s later) | "take that back" - its answer even named the Ground Floor; clicked, it took back "make roof flat" | refused: a "take that back" that names a part, or whose words name something of the home, is no reading; and a reading that arrives after the home has changed is not offered |
| "add a bathroom at ground floor" | the log said "NexaDecide: ask" for a room NEXA placed | the add reading and the learned decision are for windows and doors only; no false line |

Not changed, for the owner: "increase roof height by 30meter" is refused because a roof's height comes from its shape
(its slope, or its being flat), and NEXA has no word yet for a sloped roof of another height. Whether that sentence
should raise the roof (a taller top floor) or make the roof itself taller is the owner's to say. "30meter" is read as
30 m (checked: "by 1meter" and "by 1 meter" give the same home).

Evidence: chain `logs/build/friday-chain-20261019-215450.md` PASSED (58 of 58, 0 violations, Studio 39 of 39 with P10_26
extended by the rerun's sentences); unit_removal 42 of 42; `docs/results/asking/cli-owner-run-1851-20261019-220810`
126 of 126 (two turns added for the rerun); `docs/results/asking/cli-asking-20261019-220814` 72 of 72.

## 6. What is not done

- Moving a part to another floor or side by talking ("move the door to the back") is not part of this work.
- A taught phrase is kept as words for words; NEXA does not yet learn a phrase from how a person corrects it.
- After a removal, the build's stage names for stages that still exist are not renamed; only those past its new end go.
