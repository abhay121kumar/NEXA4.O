# Record: the owner's run of 2026-10-23 14:19 ("make ground floor", then the two-storey home)

Written 2026-10-23 by the AI agent, by the owner's checkpoint method. Nothing here is approved until the owner says
so. Nothing is committed; the owner commits.

The owner's words with seven screenshots: "see the screenshot match with log and i think it is working fine now if you
have seen any gap then fix that and now give the git command to commit then will move forward"

## 0. The exact state

- The run: `logs/app/run-nexa-app-20261023-141954.log`, 2441 lines, read to its last line (the window closed 14:40).
- Its build: `logs/build/run-nexa-build-20261023-141954.log` - `Target is up to date`, `0 action(s)`: the binaries of
  the chain of 12:36, today's final code before this record.
- The screenshots match the log turn by turn. The log also holds one turn the screenshots do not show: "remove the
  roof" (line 2273), which the later "undo" took back.

## 1. What worked as intended

The two-storey home built from the cache and said "built" with the list of what NEXA assumed (the fix of 11:28 D3);
"make roof flat" (66 pieces become 1); "add chimini" placed on the roof and said; "remove the roof" took the two blocks
on it too and said so; "add kitchen" on the ground floor, chosen and said; "take back" and "undo" each took back one
change; "add window" named each part once ("the Walls on the Ground Floor (6 pieces become 9)"); the engine's debugger
switch set from the config at start, and no overlay.

## 2. The gaps, with the evidence and the root cause

| | what happened | evidence | root cause |
|---|---|---|---|
| E1 | "nexa create ground floor house only" was refused: "Nothing here knows how to make a nexa create ground floor house yet." | lines 1621-1623 | the Studio decides a sentence asks for a thing to be made by its FIRST word only (`LooksLikeARequestToMake`); "nexa" is not such a word, so the sentence never reached the model, and the template registry's refusal named the whole sentence as the thing |
| E2 | "make ground floor": 11 minutes of the model, then "Not built yet. NEXA has 4 questions for you" - should the floor have this foundation, what carries the ground floor, an empty "Air Conditioning Unit", where is the foundation | lines 1902-1916, 2032-2054 | two causes. (a) The answer has no foundation. The builder's completion slots for a foundation, walls and a roof were still "NEXA provider policy", not entailed, so the foundation NEXA supplied was a provider default that the gate never counts, and the gate asked. The door, the windows and the staircase had been moved to "entailed" by the owner's rulings of 2 and 3 Oct; these three never were. (b) The validator's empty-group rule flags any part whose NAME ends in " unit", " assembly", " mechanism" or " train" and has nothing in it; the answer itself gives the "Air Conditioning Unit" the role equipment, one device |
| E3 | "add one more cimini" after "add chimini" added a second, different part called "cimini" | lines 2242-2267 | "one more" speaks of a thing that exists, but an unknown name was added as a new part without looking for the part it is a slip of |
| E4 | "good buddy it is wroking" was answered in red: "NEXA found nothing to change in ... For example: make the Foundation 2 m long." | lines 2302-2307 | the Studio thanks a sentence only when EVERY word is on its list of friendly words; one other word ("buddy") made it a sentence that asks for nothing, which is answered as a refusal |
| E5 | the first reply to "make ground floor" said "a new one takes a few minutes here"; the model took 11 minutes | line 1631; line 1976, "end : 667.2 s" | found by the AI agent while rereading the log, not raised by the owner. The sentence is fixed text written before the waits were measured. The Steps tab already says what was measured on this machine: "a whole run 5 to 13 minutes for a home" (`frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp`, `WorkingLine`, from four runs of 30 Sep and 1 Oct) |

**The AI agent's mistake behind E2.** On 22 Oct the ruling "never ask first" was applied to the sentence reader and to
the links the builder settles, and the record said "nothing is asked first". The completion slots that were still
provider policy - a third path that produces a question - were not searched for. This is the mistake recorded on 22 Oct
as item 1 ("list every path that produces the behaviour"), made again. It is item 21 in the mistakes file.

## 3. The changes, each the smallest for its cause

| | change |
|---|---|
| E1 | `backend/libs/application/include/nexa/application/sentence_reading.hpp` `withoutAddress`: NEXA's name at the start, after at most one greeting word, and a comma after it, is not part of what is asked; used by the Studio's `Say` (whose untouched words no longer flow on) and by the CLI's `converse` and `understand` |
| E2a | `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` `slots`: what carries the lowest storey, what encloses the rooms and what covers the top are entailed, each with its reason ("every storey rests on something, and at the ground that is a foundation"); what NEXA adds for them is worked out, counts, and is said in the list after the build. The slot for what carries the lowest storey says what it carries (`CompletionSlot.carries`, in `backend/libs/planning/include/nexa/planning/capability.hpp`), and `backend/libs/application/include/nexa/application/completion.hpp` links the part NEXA adds for it under the lowest storey, following what already carries it down to the part nothing carries (what this link changes is shown by its control in section 4) |
| E2b | `backend/libs/knowledge/include/nexa/knowledge/validator.hpp`: the empty-group rule does not apply to a part the answer calls equipment |
| E3 | `sentence_reading.hpp` `oneMoreOfAPart`, in `sentenceToRead`: when "one more" or "another" added a new part whose name is a slip of exactly one existing part's (the reader's own near-miss rule), the sentence is read with that part's name, and NEXA says so |
| E4 | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `IsPleasantry`: a short remark with a warm word in it is thanked when nothing else in it could be a change (no action word, no word the change reader knows, no number, no word of a part's name) |
| E5 | made after the owner's commit `0039842` (found at 15:20, while the chain of 15:01 was running; no source was edited during that chain): `BeginUnderstanding`, in the same `NexaProjectionSubsystem.cpp`, says "a new one has taken 5 to 13 minutes here for a home", the range the Steps tab gives, instead of "a few minutes"; Studio P10_34 checks the first reply for it. The proof on the old code is the owner's own log (line 1631, then 667 s) |

## 4. Proof (what has run, as of 17:30)

- **Native, the new suite.** `unit_owner_run_1419` on the changed source: 17 of 17 checks pass, and its control (a group
  name with no role is still flagged as an empty group) is red as it should be
  (`third_party/ai_agent_debugging/logs/build/one-suite-unit_owner_run_1419-20261023-145945.log`). The checks of E1 and
  E3 call functions that did not exist before; the old behaviour they replace is the owner's own log (section 2).
- **The full chain on this exact source PASSED** (`logs/build/friday-chain-20261023-150123.md`, 15:01 to 15:35):
  native 73 of 73 suites, `unit_owner_run_1419` among them; dependency contract 294 files, 0 violations; Studio built
  and automation 47 of 47, with P10_29 as changed and P10_34 new among them
  (`logs/build/friday-chain-20261023-150123-studio.txt`, 47 lines "[Success]", none failed).
- **The carry link's control** (17:05, on the committed source `0039842`,
  `third_party/ai_agent_debugging/scratch/control-e2-carry/run-control.ps1`): the 14:19 suite compiled against a copy
  of `completion.hpp` with only the 33 lines of the carry block taken out. Two checks go red, and only these:
  `E2_it_is_built_and_admitted` ("2 of 17 parts are connected to nothing: ground_floor,foundation"; no support path
  from the top storey to the foundation) and `E2_no_question_is_left` ("The answer does not say what holds up the
  ground floor. What carries it?", the owner's own question). The other 15 checks pass and the validator's control
  stays red. So without the link the gate asks again what carries the ground floor, and the admission refuses the build
  (`third_party/ai_agent_debugging/scratch/control-e2-carry/control.log`).
- **The frozen CLI scripts** on the committed source (17:06,
  `third_party/ai_agent_debugging/logs/harness/cli-scripts-20261023-170643.log`): asking v2 72 of 72, the owner's run
  of 19 Oct 18:51 126 of 126, changes 48 of 48, timeline 48 of 48, and the conversation script: all 24 turns built,
  the world evaluator passing every applicable criterion on every one. The same as at 12:44.
- **E5 and the chain after it** (17:08, `logs/build/friday-chain-20261023-170818.md`): **PASSED** - native 73 of 73,
  dependency contract 294 files 0 violations, Studio built and automation 47 of 47, P10_34 with its new check among
  them.
- **The owner's path, on those binaries** (17:15 to 17:20,
  `third_party/ai_agent_debugging/harness/pictures-owner1419.ps1`): "make ground floor", then every later sentence of
  the run in order, at the owner's 1200x572 after a warm-up and at 1920x1080 (laid out as 1840x980 on this machine).
  Both logs, read to their last line, say "0 asked of the model": 6 answers from disk for the ground floor, 15 in all.
  Logs: `third_party/ai_agent_debugging/logs/app/owner1419-1200x572-20261023-171631.log` and
  `third_party/ai_agent_debugging/logs/app/owner1419-1920x1080-20261023-171827.log`. Pictures, 23 in each folder, sizes
  read from the files: `third_party/ai_agent_debugging/pictures/live-verify/owner1419-1200x572-20261023-171631/` and
  `third_party/ai_agent_debugging/pictures/live-verify/owner1419-1920x1080-20261023-171827/`.

| the owner said | NEXA said in the owner's run | NEXA says now |
|---|---|---|
| make ground floor | "Not built yet. NEXA has 4 questions for you" (after 11 minutes of the model) | "Your Ground Floor is built as a rough first version ... Added, because nobody named them: foundation (every storey rests on something, ...)" - no question |
| Create a small two-storey family home ... | "... a new one takes a few minutes here ..." | "... a new one has taken 5 to 13 minutes here for a home ..." |
| add one more cimini | "Added a cimini on the Roof ..." (a second, different part) | "Read as "add one more chimini". Added a chimini. There are now 2 chiminis." |
| good buddy it is wroking | "NEXA found nothing to change in ..." (in red) | "Thank you. Tell me what to change next, or click any part." |
| make roof flat, add chimini, remove the roof, add kitchen, take back, undo, add window | as in section 1 | the same words as in the owner's run |

**What the first picture shows** (`conversation-0.png` at 1200x572, enlarged in
`third_party/ai_agent_debugging/pictures/live-verify/owner1419-ground-floor-enlarged.png`): the ground floor is built,
but it does not look like a home. A pitched roof about 50 m wide fills the picture; the door and the windows are specks
along its foot. The model's answer gives the floor slab 100 m by 50 m (`qa/tests/fixtures/owner-20261023-ground-floor/understanding.json`,
three sizes, all with provenance "unknown"), and NEXA built that: the foundation in the CLI's world of the same
understanding is a box 100.4 m by 50.4 m by 0.3 m. The reply does not say so (section 5).

**The other pictures read** (by the AI agent; `conversation-1`, `-2`, `-4`, `-5`, `-6`, `-7`, `-9` and `-10` at 1200x572,
`conversation-0` and `-9` at 1920x1080): the two-storey home looks like a two-storey house with windows, a door and a
pitched roof; "make roof flat" shows a flat roof; "add one more cimini" shows two blocks on it; "remove the roof" shows
the open walls; "add window" shows a third window at the front of the ground floor. After "undo" (`conversation-9`, at
both sizes) the roof and the two blocks are back, but the windows and the door are white: the time strip stands at
8.50 s of 10.5 s, so the openings are shown before their finish (section 5).
- **The owner's own saved home** of 14:40 was copied before any Studio run could overwrite it:
  `third_party/ai_agent_debugging/evidence/owner-run-20261023-1419/last.json`, the same SHA-256 as the original.

## 5. Open, with the reason

- **Questions can still come after a build.** They come from three places in
  `backend/libs/application/include/nexa/application/open_questions.hpp`: (1) a need of the construction gate that no
  entailed slot fills; (2) faults in the answer itself, such as three floors when two were asked (Studio P10_11), said
  as "NEXA found something in the answer it cannot settle by itself"; (3) a build that failed or a kind of thing NEXA
  cannot build. The sentence reader's typo questions ("Did you mean ...?", four places in `understanding_amendment.hpp`
  in the same folder) also remain; P10_12, P10_24, P10_26 and `qa/tools/cli-owner-run-1851.ps1` hold them from the
  owner's earlier runs until the owner rules.
- **A new request still takes the model's time.** "make ground floor" took 11 minutes of the local 7B model on this
  machine, which has no graphics card. Only a request answered before comes from the answers kept on disk. The fixes
  change what comes after those minutes, not how long they are; the first reply now says the measured range (E5).
- **Found by the replay: the ground floor is built at the model's 100 m by 50 m, and the reply does not say it.** Two
  causes. (1) The list of what NEXA assumed names a size the model gave only when its provenance is "estimated" or
  "model_inferred" (`backend/libs/application/include/nexa/application/assumptions_account.hpp`, line 86); the 7B's
  three sizes in this answer carry "unknown", so the size that decides how the whole home looks is built and never
  said, and the person cannot see what to correct. (2) Nothing in NEXA judges whether 100 m by 50 m is plausible for a
  ground-floor home: the documents' rules it checks are minimums (a door's width, a foundation's thickness). Working out
  a home's size from what its rooms need, from sourced knowledge, is checkpoint 5. Neither is changed here: the first
  is one condition, the second is a design step, and the owner chooses the order.
- **Found by the replay: after taking back a removal, the home is shown unfinished.** "remove the roof" shortened the
  build to 8.5 s and the time strip ended there; "undo" brought the roof back and the build to 10.5 s, but the strip
  stayed at 8.50 s, so the windows and the door show white, before their finish, at both sizes. After "add window" the
  strip is at the end again. The same code ran in the owner's run (it is older than today's changes). Not changed here.
- **"nexa create ground floor house only" was not said again in the Studio.** Without NEXA's name it is a new request
  with no answer kept, so it would start the model for many minutes. The name is proved in the Studio on a request that
  needs no model (P10_34, a stool), and on the owner's own sentence by the unit check.
- **The CLI does not thank a friendly remark; the Studio does.** The CLI's `converse` answers "good buddy it is
  wroking" with "NEXA found nothing to change in ...". The Studio's reader of friendly remarks (`IsPleasantry`) is its
  own, older than today. Sharing it would change answers that the frozen CLI scripts hold, which is the owner's call.
- **From the run of 11:28, still open:** "Only 5 more windows fit" gives no reason in numbers; the 20-word taught
  phrase in `builds/learning/taught-words.json` is the owner's file and is left as it is.
- **Checkpoints 5 and 6 stay OPEN.** The home is a rough first version whose sizes are mostly the model's estimates and
  NEXA's usual choices. The foundation, walls and roof NEXA adds now count for the gate, so more of the gate rests on
  parts NEXA assumed, each said in the list after the build.
