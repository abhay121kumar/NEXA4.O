# Record: the owner's run of 2026-10-23 11:28 ("Create a small two-storey family home ...")

Written 2026-10-23 by the AI agent, by the owner's checkpoint method of 2026-10-23. Each checkpoint is PASS, FAIL or
OPEN with its evidence. Nothing here is approved until the owner says so. Nothing is committed; the owner commits.

The owner's words with the four screenshots: "see the attached screenshot read the log file and also in the ui i don't
what something new come which i never said to add like graphi real time something happend. also there are so many
issue are there fix everything. claude dont blindly make changes in the code follow this steps to fix the issue. save
this and start working on it" (the steps are saved in `docs/roadmap/NEXA-LEARNING-AGENT-STEPS-A1-A6-2026-10-23.md`).

## 0. The exact state

- Last commit `d823383` (2026-10-21). 80 paths uncommitted at 11:36, none touched except the changes listed in section
  3 and the new files of the learning steps (`docs/roadmap/NEXA-LEARNING-AGENT-STEPS-A1-A6-2026-10-23.md`).
- The run: `logs/app/run-nexa-app-20261023-112801.log`, 2061 lines, read to its last line (the window closed 11:31:53).
- Its build: `logs/build/run-nexa-build-20261023-112801.log` - `Target is up to date`, `0 action(s)`. So the owner ran
  the binaries of the chain of 2026-10-23 01:58 (`UnrealEditor-NexaProjection.dll` 01:52, `UnrealEditor-NexaStudio.dll`
  01:59), the ones last night's record tested.
- No build, model or Unreal process was running at 11:36.

## 1. What the owner saw, and what the log says caused it

| | what the owner saw | evidence in the log | root cause (first point of divergence) |
|---|---|---|---|
| D1 | a debug overlay over the app ("Navmesh, AI, BehaviorTree, EQS, Perception", "No Controller abhay-...") | line 1551: the engine module `GameplayDebugger` loaded; the overlay appeared while "hmm you don't know ..." was typed - the apostrophe is the debugger's key | `NexaStudio.uproject` lists `"GameplayDebugger"` as a disabled **plugin**, but in this engine it is a built-in module, so that line does nothing. The engine's own switch is the console variable `GameplayDebugger.AutoCreateGameplayDebuggerManager` (in the engine at E:\dekstop application\software\UE_5.8: Engine/Source/Runtime/GameplayDebugger/Private/GameplayDebuggerModule.cpp, line 21), never set |
| D2 | (not seen as such) | the apostrophe typed into the text box reached a key binding of the 3D view | a key the text box does not use goes on to the game's input. The Studio's own keys - 1 to 4 (camera views) and Space (play the timeline) - are bound the same way (`frontend/studio/Source/NexaStudio/NexaPlayerController.cpp`, lines 39-43) and do not check whether the person is typing; only Escape does. To be proved by a test before it is changed |
| D3 | "NEXA understood the Two-Storey Family Home but could not build it yet. 7 parts, 128 pieces ..." | lines 1706-1740: gate PASSED, 128 pieces built and admitted at the sizes milestone at 0.0 s; the reply (1739) was written before the world line (1740) | all nine answers came from the cache, so the final answer landed while the first build was still being drawn and was parked (`PollUnderstanding`, `PendingFinal`). The reply is written the moment the model's work ends, and at that moment the parked answer - with no build recorded in it yet - was the one on hand. The reply then said "could not build" and left out the list of what NEXA assumed. P10_22 replays the same answers 0.4 s apart, so the final always landed after the drawing: the warm case had no test |
| D4 | "take nake", "take bake": "I do not know the word "take" as something to do"; "now take bake" went to the local model for 45 s | lines 1969-1997 | the reader takes "take" as "take back" only when the next word is exactly "back"; otherwise it blames "take", a word it knows, so the typo finder has nothing to correct. "now take bake" went to the model because the model was free; the other two came while it was still reading, so the rules' refusal was shown |
| D5 | the teaching "... so nexa save this into your model that take bake means undo my previous suggestion" kept the whole sentence before "means" as the phrase | line 2001; `builds/learning/taught-words.json` holds that 20-word phrase | `readTeaching` takes every word from the start of the sentence to "means" as the phrase, and the meaning whole ("undo my previous suggestion") |
| D6 | "This changed the Walls on the Ground Floor (6 pieces), ... and added the Walls on the Ground Floor (6 pieces) and the window on the Ground Floor (2 pieces)" | lines 1837, 1934 | the reply groups by kind of change (changed, added, removed), so a part touched two ways is named twice |
| D7 | "Only 5 more windows fit there ... For example: add 5 windows in the fron 1st floor." | line 1904 | the offered sentence is the person's own sentence with the number replaced, so the typo comes back; the reply gives no reason why only 5 fit |
| D8 | "The local model's reading of "now take bake" came after the home had changed, so it is not offered." | lines 1996-1997: the model had found nothing to change | the "home changed" branch is checked before whether the model read anything |
| D9 | (not seen as such) | "fron" was not read as "front"; NEXA "chose where" and the front was its own choice (line 1932) | a misspelt side word is ignored silently. "fron" is as close to "from" as to "front", so a nearest-word rule cannot settle it |

What was right in the run: the build itself, "make roof flat" (66 pieces become 1), "add windows" and "add 5 windows"
built and placed as said in the replies, the fit check, "add cimini" placed and said, "undo" took back the last change.

## 2. Baseline that must stay

The chain of 01:58 (`logs/build/friday-chain-20261023-015818.md`): native 65 of 65, dependency contract 0 violations,
Studio automation 44 of 44. Every frozen CLI script of 22 Oct. The typo questions ("Did you mean the Roof?", "Did you
mean "flat"?", "Did you mean a chimney?") are fixed by owner-run tests P10_12, P10_24, P10_26 and `cli-owner-run-1851`:
they stay as they are until the owner rules (last night's open decision 1).

## 3. What is fixed, and how each is proved

Every check below was run on the OLD code first and went red there, except where a row says otherwise.

| | the change (smallest for the cause) | proof on the old code | proof on the new code |
|---|---|---|---|
| D1 | `frontend/studio/Config/DefaultEngine.ini`: `[ConsoleVariables] GameplayDebugger.AutoCreateGameplayDebuggerManager=0`, the engine's own switch | Studio test P10_33 red: the switch on, a `GameplayDebuggerPlayerManager` in a new game world; the typing check found 2 debugger actors in the running app | P10_33 green (0 debugger actors), chain of 12:14 |
| D2 | **none - disproved.** | the typing check (`third_party/ai_agent_debugging/harness/typing-check.ps1`, the real app, keys sent through Slate as a keyboard sends them) typed "add 2 windows don't 1" into the box: the camera did not turn, the timeline did not play; the control - the same "2" with the 3D view focused - did turn the camera | nothing changed in the player controller (mistakes file, item 18) |
| D3 | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `PollUnderstanding`: while the final answer is parked, the answer the world was built from stays on hand; `FinishWithTheFinalAnswer` applies the final one as before | Studio test P10_32 red: replayed with no delay, the final answer parked while the first build was drawn, and the first reply was "NEXA understood the Two-Storey Family Home but could not build it yet. 7 parts, 128 pieces ..." - the owner's words | P10_32 green at five replay timings, the parked case reproduced: "Your Two-Storey Family Home is built as a rough first version ... What NEXA assumed ..." |
| D4 | `backend/libs/application/include/nexa/application/sentence_reading.hpp` `slipRead`, called by `sentenceToRead` (the Studio and the CLI) only for a sentence nothing else reads: a word NEXA does not know is put as a close word of the reader's own (its phrase words "back", "away", "off", "out", or its vocabulary), kept only when the rules then read it, the closest unique one | `unit_owner_run_1128` red: "take bake", "take nake", "now take bake" left as said | read as "take back", with "Read as ..." in the reply; "take photo", "make it nice", "make roof flat", "take back" and "make the roop flat" unchanged |
| D5 | `readTeaching`: the phrase is the words just before "means" in its own clause, after the last joining word ("that", "so", ...); the meaning shortened to the fewest words that read the same | red: the 20-word phrase | the owner's sentence teaches "take bake" = "undo"; "scrap that means undo", "take back means ... undo" and "by X i mean Y" as before |
| D6 | `backend/libs/creation/include/nexa/creation/change_impact.hpp` `words`: a part touched in more than one way is said once, as rebuilt ("6 pieces become 12") | red: the owner's own add of windows named the Walls and the window twice | each part once; changes that only changed, only added, or went and came back are worded as before |
| D8 | `PollClosedReading`, in the same `NexaProjectionSubsystem.cpp` as D3: a reading that found nothing is said as such, whatever changed meanwhile | (no automated check: the local model is not started in tests; the change is one condition, `R.ok &&`, reread) | the reply is then "The local model could not tell what you meant by ... either: it found nothing to change in those words. Nothing has changed." |
| D9 | `backend/libs/application/include/nexa/application/sentence_reading.hpp` `slipFillsAssumption`, in `sentenceToRead`: in a sentence NEXA reads only by assuming where or how many, an unknown word one letter from exactly one word of that kind (a side, a floor, a count) is read as it, when NEXA then no longer has to assume | detection control (`third_party/ai_agent_debugging/scratch/control-d9/`): with only this call removed, the two D9 checks red, the reply the owner saw ("NEXA chose where ... started from the front") | "add 2 windows in the fron 1st floor" read as "... in the front 1st floor", the side the person's; a word near no place word, and a sentence that said where, unchanged. Also ends D7's typo in the offered sentence, which is built from the sentence read |

Chain of 12:14 (`logs/build/friday-chain-20261023-121440.md`): **PASSED** - native 70 of 70, dependency contract 294
files 0 violations, Studio automation 46 of 46. (D9 and steps A5, A6 came after it.)

**Chain of 12:36 on the final code** (`logs/build/friday-chain-20261023-123605.md`): **PASSED** - native 72 of 72 (the
six `unit_agent_*` suites of the learning steps and `unit_owner_run_1128` with D9 among them), dependency contract 294
files 0 violations, Studio built and automation 46 of 46. No code was edited after it started (only this record).

**Unchanged behaviour, on the same build** (`third_party/ai_agent_debugging/logs/harness/cli-scripts-20261023-124410.log`):
the frozen CLI scripts - asking v2 72 of 72, the owner's run of 2026-10-19 18:51 126 of 126, changes 48 of 48,
timeline 48 of 48, and the conversation script: all 24 turns built, the world evaluator passing every applicable
criterion on every one. The typing check in the real app after the fix
(`third_party/ai_agent_debugging/logs/harness/typing-check-after-fix-20261023-124510.json`): 6 of 6 - the words reach
the box, the camera and the timeline do not move, no debugger actor, and the control still turns the camera.

## 3b. The owner's path: the run of 11:28 said again, word for word

`third_party/ai_agent_debugging/harness/pictures-owner1128.ps1` started the Studio the owner runs (the binaries of the
chain of 12:36), said the owner's first sentence, then every sentence of the run in order, and photographed each step
at the owner's 1200x572 (after a warm-up) and at 1920x1080 (laid out as 1840x980 on this machine, as before). The owner's
own files were not touched: the learning record off, taught phrases to a scratch file.

- Logs, read to their last line:
  - `third_party/ai_agent_debugging/logs/app/owner1128-1200x572-20261023-124649.log`
  - `third_party/ai_agent_debugging/logs/app/owner1128-1920x1080-20261023-124839.log`

  Both: "9 from disk, 0 asked of the model", as in the owner's run; the engine's debugger switch set from the config
  at start; all 12 steps settled. (The owner's own run log is the one under `logs/app/`; the harness writes its logs
  under `third_party/ai_agent_debugging/logs/app/`.)
- Pictures, `conversation-0.png` to `conversation-11.png` in each, sizes read from the files:
  - `third_party/ai_agent_debugging/pictures/live-verify/owner1128-1200x572-20261023-124649/`
  - `third_party/ai_agent_debugging/pictures/live-verify/owner1128-1920x1080-20261023-124839/`

| the owner said | NEXA said in the owner's run | NEXA says now |
|---|---|---|
| Create a small two-storey family home ... | "... but could not build it yet. 7 parts, 128 pieces ..." | "Your Two-Storey Family Home is built as a rough first version ... What NEXA assumed, because nobody said it: ..." |
| add windows | "... This changed the Walls on the Ground Floor (6 pieces), ... and added the Walls on the Ground Floor (6 pieces) and the window ... (2 pieces)." | "... This changed the door on the Ground Floor (1 piece), and rebuilt the Walls on the Ground Floor (6 pieces become 12) and the window on the Ground Floor (1 piece becomes 3)." |
| add 20 windows in the fron 1st floor | "Only 5 more windows fit there ... For example: add 5 windows in the fron 1st floor." | "Read as "add 20 windows in the front 1st floor". Only 5 more windows fit there ... For example: add 5 windows in the front 1st floor." |
| add 5 windows in the fron 1st floor | "... NEXA chose where: every side has as many windows, so NEXA started from the front ..." | "Read as "add 5 windows in the front 1st floor". Added 5 windows ... on the First Floor, at the front. This rebuilt the Walls on the First Floor (4 pieces become 19) and the window on the First Floor (1 piece becomes 6)." |
| now take bake | sent to the local model for 45 s, then "came after the home had changed, so it is not offered" | "Read as "now take back". Taken back: "add cimini"." - no model |
| take nake / take bake | 'I do not know the word "take" as something to do.' | "Read as "take back". Taken back: ..." |
| (typing "don't") | the engine's debug overlay over the app | no overlay; no debugger actor exists |
| hmm you don't know about the take bake ? so nexa save this into your model that take bake means undo my previous suggestion | kept the 20 words before "means" as the phrase | "From now on, "take bake" means "undo"." |

What these 24 pictures show, read by the AI agent corner by corner at both sizes: the home built at the first step; a
flat roof; three windows at the front of the ground floor, then six at the front of the first floor; each "take back"
stepping the home back one change, to the pitched home at "undo"; the card, its tabs, the rail of tools, the time strip
and the three view buttons inside the frame at 1200x572; nothing drawn over the app. These are one person's reading of
these pictures, not a check a test makes.

## 3d. What this evidence does not show (added after the owner's review of 2026-10-23)

- **The home is a rough first version, not a complete, evidence-backed home.** The reply says so: "built as a rough
  first version. Sizes are guesses". From the replay log
  (`third_party/ai_agent_debugging/logs/app/owner1128-1200x572-20261023-124649.log`, lines 1640-1664):
  the model's answer had no door, no windows, no staircase and no opening in a wall, and the construction gate
  reported all four missing; NEXA's own completion then added them, from a Wikidata "has part" claim and its own
  rules, and the gate passed with those added parts counted. So four of the gate's nine requirements are met only by
  parts NEXA assumed. The sizes are the model's estimates and NEXA's usual choices; three of them were checked against
  documents (a door's width, the foundation's thickness, a stair's width). The one item "not done yet" is, by the CLI on
  the same understanding (`nexa build` on
  `third_party/ai_agent_debugging/pictures/live-verify/owner1128-1200x572-20261023-124649/understanding-0.json`): "unsupported: precision.fitted/v1 (the
  thing needs fitted precision to work)" - the answer asks for parts fitted to a precision no builder in NEXA supports.
  Checkpoint 5 (a generic, evidence-backed design mechanism) is OPEN.
- **"Only 5 more windows fit" gives no reason in numbers** (section 4).
- **One replay, at two window sizes.** It proves these twelve sentences on cached answers. It does not cover every UI
  state, a run with the local model answering live, or other timings of the model's answers (P10_32 covers five replay
  timings of one recorded run).
- **The chains prove their named tests on that source snapshot.** They do not prove the visual statements in this
  record, which rest on the pictures listed above.
- **The learning steps run in grid worlds.** The Deep Q-Network's results show generalisation to unseen grid mazes. They
  say nothing about architectural reasoning, and nothing connects them to the home yet.

## 3c. Closing, checkpoint by checkpoint

| checkpoint | state | evidence |
|---|---|---|
| 0 exact state | PASS | section 0; nothing reset, discarded or committed |
| 1 outcome criteria | PASS | written in section 1 as what each defect should become; the outcome for the home itself is in 5 |
| 2 baseline | PASS | section 2 |
| 3 dependency path | PASS | section 1, the root cause of each row |
| 4 gaps apart from defects | PASS | D2 disproved by test, not changed; D7's reason and the typo questions left open (section 4) |
| 5 evidence-backed design mechanism | OPEN | section 3d: the home rests on NEXA's assumed parts and guessed sizes; one requirement unsupported |
| 6 the model's role and limits | OPEN, unchanged | the local model was not run today; the learning steps are separate and not connected |
| 7 checks before the fix | PASS | every new check red on the old code or by a control (section 3), except D8 (one condition, reread, no automated check) |
| 8 smallest change | PASS | one config line, one function of the subsystem plus one condition, three functions of the shared reading, one of the change words |
| 9 full chain, one source | PASS | chain of 12:36: native 72 of 72, 0 violations, automation 46 of 46; frozen CLI scripts unchanged |
| 10 the owner's path | PASS for these twelve sentences, cached answers, no live model | section 3b; its limits in 3d |
| 11 close only what evidence closes | this table | the defects D1, D3 to D6, D8 and D9 are closed by the evidence above; D2 was disproved; D7's reason, the typo questions and checkpoints 5 and 6 are open |

## 4. Open, with the reason

- **D7, the reason why only so many fit.** The refusal says "Only 5 more windows fit there" without the numbers behind
  it (the wall's length, the room each window takes). The count is found by trying smaller numbers through the real
  planner on a copy, deliberately with no capacity rule of its own; saying the reason needs the planner to report
  the wall run and the spacing it used. Not done here.
- **The typo questions** ("Did you mean the Roof?", "Did you mean "flat"?") stay as they are: P10_12, P10_24, P10_26
  and `cli-owner-run-1851` hold them from the owner's earlier runs, and the 22 Oct ruling says never ask first. The
  owner decides; the same reading as D4 would then apply to them.
- **"take back" after a sentence that changed nothing** takes back that empty sentence (from last night's record),
  unchanged.
- **The taught phrase saved on this machine by the run of 11:28** (`builds/learning/taught-words.json`: the 20-word
  phrase meaning "undo my previous suggestion") is the owner's file and is left as it is; it can never match a typed
  sentence. Deleting it is the owner's call.
- **The refusal message that blamed "take"** ('I do not know the word "take" as something to do') is still what the
  interpreter says for a "take" sentence it cannot complete; D4 means the owner's sentences no longer reach it.
