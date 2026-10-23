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
| E5 | **not changed yet** (found at 15:20, while the chain of 15:01 was running; no source was edited during that chain). The planned change: `BeginUnderstanding`, in the same `NexaProjectionSubsystem.cpp`, says the measured range the Steps tab gives instead of "a few minutes", with a check added to Studio P10_34 |

## 4. Proof (what has run, as of 15:30)

- **Native, the new suite.** `unit_owner_run_1419` on the changed source: 17 of 17 checks pass, and its control (a group
  name with no role is still flagged as an empty group) is red as it should be
  (`third_party/ai_agent_debugging/logs/build/one-suite-unit_owner_run_1419-20261023-145945.log`). The checks of E1 and
  E3 call functions that did not exist before; the old behaviour they replace is the owner's own log (section 2).
- **The full chain on this exact source PASSED** (`logs/build/friday-chain-20261023-150123.md`, 15:01 to 15:35):
  native 73 of 73 suites, `unit_owner_run_1419` among them; dependency contract 294 files, 0 violations; Studio built
  and automation 47 of 47, with P10_29 as changed and P10_34 new among them
  (`logs/build/friday-chain-20261023-150123-studio.txt`, 47 lines "[Success]", none failed).
- **Not run yet:** the control of the carry link
  (`third_party/ai_agent_debugging/scratch/control-e2-carry/run-control.ps1`, written and checked to remove that block
  alone); the frozen CLI scripts; the owner's run of 14:19 said again in the Studio with pictures
  (`third_party/ai_agent_debugging/harness/pictures-owner1419.ps1`, written).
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
  change what comes after those minutes, not how long they are. The first reply still says "a few minutes" (E5).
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
