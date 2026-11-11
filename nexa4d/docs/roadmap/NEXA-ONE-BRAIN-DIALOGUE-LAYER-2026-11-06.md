# One brain: the backend dialogue layer (the owner's ruling of 2026-11-06, 15:05)

The owner's finding: the Studio and the CLI each held their own conversation flow and state, so a CLI test did not
test what the Studio does (mistakes 4 and 118 in the mistakes file are the two recorded costs). The owner's ruling,
with seven conditions: one backend dialogue layer that both front ends send every sentence to; an architectural move
only, no behaviour change; a baseline first; three steps, each verified before the next; stop on any regression;
asynchronous behaviour preserved; the approved corner work untouched; no new feature until the move is verified; the
five-step build flow built afterwards on top of it.

## The design, as built in step 1 (superseded by step 2's, below; kept as it was)

`backend/libs/dialogue/include/nexa/dialogue/dialogue.hpp` (module `dialogue`, above `revision`; the dependency
checker and the contract document carry its row).

- `Services`: what the process gives the conversation from outside, once - how it plans an understanding
  (`planner_for`), how a design is priced (`estimate_context`, `rates`), the words a brief is read with (`vocabulary`,
  `learned_words`), a local model for words the rules do not read (`model_available`, `read_with_model`), where this
  machine keeps what NEXA learns (`exe_dir`), the ledger's label and folder, how a reading is offered ("say it",
  "click it").
- `Dialogue`: the state and the flow, once. `open(understanding)` plans, admits, prices and PROPOSES the first design
  (or builds it at once when every proposal is approved as made). `say(sentence)` reads one sentence in the state the
  conversation is in: explain, approve / reject / approve over budget, where it is built, what NEXA assumed last, the
  question it asked last, a taught phrase, "what would change if", take back / put back, an amendment that becomes a
  proposal or a change by difference, the model's reading of words the rules did not read. `close()` records what the
  learning record is still owed. The world is reached only through `IRevisionWorld`.
- `Turn`: what one sentence did, as data - the notes said before the reply, the reply, applied or not, the world's hash
  and pieces, the outcome contract's result, the turn's record. The front end shows it and decides nothing.

Threads: none inside; the owner uses it on one thread (the Studio's game thread, the CLI's one thread).

## Step 1 - the CLI is the first consumer (2026-11-06, 15:30 to 16:35)

Moved: `cmdConverse` in `backend/cli/nexa_cli.cpp` (491 lines) became 78 lines that fill `Services` from the choices
the CLI already made, open the dialogue, hand it each sentence, print each turn's notes and TURN line, keep the record
and write the three files as before. Nothing in `backend/cli/nexa_cli.cpp` outside `cmdConverse` changed but one include.
Changed beside it: the root `CMakeLists.txt` of `nexa4d` (the module), `backend/cli/CMakeLists.txt` (the link), `qa/tools/check-dependencies.ps1`
(the module's allowed includes), `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT.md` (two rows: revision, which
was missing, and dialogue), the agent's syntax harness. The Studio is untouched in step 1.

Baseline before the move (`third_party/ai_agent_debugging/scratch/one-brain/BASELINE-2026-11-06.md`): native 81 of 81
(12:44 to 14:11), the five frozen CLI scripts at 16:08 (72 of 72, 138 of 138, conversation done, 48 of 48, 48 of 48),
the whole in-engine suite at 16:09 (26 of 26).

After the move: dependency check 308 files, 0 violations; syntax check of the CLI passed; the CLI rebuilt (16:28); the
five scripts at 16:31: 72 of 72, 138 of 138, conversation done, 48 of 48, 48 of 48. Then every `converse.json` of the
three scripts that run `nexa converse` was compared turn by turn with the baseline's (36 records, every field but the
seconds: said, applied, reply, hash, pieces, version, proposal, asked, assumed, offered, decided, diff, the outcome
contract) and every printed `converse.txt` (36) line by line: 0 differ
(`third_party/ai_agent_debugging/scratch/one-brain/compare-converse-records.py`; results `docs/results/asking/cli-asking-20261106-163104`,
`cli-owner-run-1851-20261106-163124`, `docs/results/n8/cli-modification-20261106-163201` against the 16:08 folders).

One difference found on the first run (16:24), and kept as it was: the old CLI wrote an applied add's `decided`
(the ask decider's score and decision) onto the record of the turn BEFORE, because it wrote to the last record pushed
before this turn's record existed. The dialogue now hands that back as `Turn::previous_record` and the CLI places it
where it always went, so step 1 changes nothing. It is a slip; putting `decided` on its own turn is a one-line change
for the owner to approve after the move (no script judges that field). The 16:24 result folders (five) are the run
without it and can be deleted.

A difference between the two brains, seen while reading, left for step 2: the Studio reads a sentence in a different
ORDER from the CLI (the Studio: explain, a bare "why", the proposal words, a plain yes to what NEXA assumed or offered,
a taught phrase, then pleasantries, a request to play the build or to see inside, the selected part's name for "it",
take back / put back, an appearance, "what would change if", what NEXA assumed, the question asked, the amendment, the
place; the CLI: explain, the proposal words, the place, what NEXA assumed, the question asked, a taught phrase, "what
would change if", take back / put back, the amendment). Step 2 makes the Studio a consumer of this one flow, so its
front-end-only readings (pleasantries, views, the selected part, appearance, a bare "why") stay in the Studio before the
sentence reaches the dialogue, and the rest follows the dialogue's order; every in-engine journey must still pass, and
any reply that changes is reported before it is accepted.

Not run after step 1: the native suites (no suite includes the CLI or the new header; the libraries it includes did not
change) and the in-engine journeys (the Studio did not change). Both run again in step 2 and the full chain at the end.

The owner accepted step 1 on 2026-11-06 and asked three questions before step 2 (answered in the chat the same evening):
the model and the understanding stay on their worker threads; the dialogue never starts a thread and never waits; the
Studio stays responsive because nothing runs on the game thread that did not run there before.

## Step 2 - the Studio is the second consumer (2026-11-06 23:00 to 2026-11-07 00:40)

The flow in `backend/libs/dialogue/include/nexa/dialogue/dialogue.hpp` is now the Studio's - the one the owner uses and
the in-engine journeys judge - in the Studio's order and words. A sentence goes in two halves, because a front end reads
some words of its own between them:

- `read(sentence)`: "explain", a bare "why", approve / reject / approve over budget, a "yes" to what NEXA assumed or
  offered, a taught phrase, the instruction inside a longer sentence. Settled, or the sentence to go on with.
- the front end's own readings (the Studio only): a sentence while the model works ("stop", a question about the wait),
  a kind word, a request to play the build or to look inside, the selected part's name for "it" (and the copies note).
- `change(sentence)`: take back / put back, an appearance ("make it look real", a colour on a draft), "what would change
  if", what NEXA assumed last, the question it asked last, the amendment (proposed; or, when every proposal is approved
  as made, applied as a difference, built whole when it cannot be), where it is built, a question answered.
- `unread`: the rules did not read it. The Studio tries its world-level readers of a thing with no design (a template
  world) and a thing to make; a sentence about the thing goes to the local model on the Studio's worker thread
  (`modelAsked`, then `modelAnswered` from `PollClosedReading`, the reply a late reply as before); else `refuse`.
- `open(understanding)`: the final answer, a loaded understanding or the sizes milestone: planned and admitted, then
  proposed (or built at once when every proposal is approved as made); `refine(final)`: the rest of a milestone's answer
  as a difference; `acknowledgement()`: the first design's reply.

What left the Studio (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`,
3811 lines before, 2670 after; its header 548 before, 473 after): SayRead, the conversation half of SayImpl, ChangeByDiff,
RefineByDiff, AnswerWhatWouldChange, EstimateContextNow, ProposeFromAmended, AnswerPlace, AnswerProposal, AnswerAppearance,
ProposeNewDesign, FillDesignInputs, ApproveNewDesign, AdoptCurrentRevision, BuildAcknowledgementWords, ComposeOutcome,
FingerprintsNow, LedgerRef, RecordAdd, and the state they kept (the revisions, the open proposal and the draft's history,
the pending question and assumption, the adds seen, the taught phrases, the ledger and the last contract). What stayed:
the worker threads (the understanding, the closed reading), progress, previews and the sketch, the parked final answer,
late replies, the drawing of a draft, the views, the selection, the clock. The Studio keeps mirrors the panel reads
(RefusalText, OpenQuestions, Suggestion), set from the dialogue after every turn. `NexaProjection.Build.cs` includes
`dialogue`. The CLI's `cmdConverse` calls the same two halves, with nothing of its own between them, and asks the model
on its own thread.

Two findings of the first in-engine run (00:36, 52 of 56; mistake 191): a whole build's pieces were queued one frame
later than the old stepped creation's first stage; queued in the same call now. Rerun 00:45: 56 of 56.

## Step 3 - the duplicates removed (2026-11-07 00:48)

Both front ends' copies of the flow went in steps 1 and 2 (the Studio cannot call the dialogue and keep its own flow).
Left over and removed: the CLI's own estimate reader (`estimateContextFor`, unused since step 2; the dialogue reads it
once, `estimateContextNow`). Not part of the conversation, so left as they are: the CLI's one-shot `nexa amend`
(`cmdAmend`, which the conversation script runs one sentence per process) and the Studio's world-level readers of a
template world.

## The proof (2026-11-07, one source state, nothing edited while it ran)

| check | baseline | after the move |
|---|---|---|
| full chain `logs/build/friday-chain-20261107-005023.log` | native 81 of 81 (12:44 to 14:11); in-engine 56 of 56 at 16:09 | PASSED: 81 of 81 native suites, 308 files 0 violations, Studio built, 56 of 56 in-engine |

A correction: the baseline and the step 1 report gave the in-engine suite as "26 of 26". The run of 16:09 ran 56 tests,
all passed: the report's index counts 26 "succeeded" and 30 "succeeded with warnings" (the Epic network's messages), and
I cited the first number alone (mistake 192). After the move: 56 run, 56 passed (24 and 32; the warnings that differ are
the same network's, in other tests).
| frozen CLI: asking v2 | 72 of 72 | 72 of 72 |
| frozen CLI: the owner's run of 18:51 | 138 of 138 | **132 of 138** (the "yes" check, below) |
| frozen CLI: conversation | every turn built | every turn built, SUMMARY.md identical |
| frozen CLI: modification | 48 of 48 | 48 of 48 |
| frozen CLI: timeline | 48 of 48 | 48 of 48, SUMMARY.md identical |
| the world after every turn of every CLI conversation (hash and pieces) | | 306 of 306 the same |
| the app, the journey photographed | | read; see below |

What the CLI says differently, every case found by `third_party/ai_agent_debugging/scratch/one-brain/diff-replies.py`
(the records of 16:08 against those of 00:55, the hash set aside; files
`third_party/ai_agent_debugging/scratch/one-brain/final-diff-asking.txt`,
`third_party/ai_agent_debugging/scratch/one-brain/final-diff-1851.txt`,
`third_party/ai_agent_debugging/scratch/one-brain/final-diff-mod.txt`):

1. **"yes" with nothing offered and nothing assumed.** The CLI said "NEXA found nothing to change in "yes" ..."; the
   Studio said, and says, "There is nothing to say yes to right now. Say what to make or change." (pinned by the
   in-engine P10_24). One brain gives one answer; it is the app's. The frozen script `qa/tools/cli-owner-run-1851.ps1`
   pins the CLI's words for this turn ('nothing to change') and fails it on its six homes. **The test is not changed:
   the owner rules** - the script's expected words become 'nothing to say yes to', or the app's reply changes.
2. **The Requested line names the words as typed** ("remove rood", "first floor, back"), as the app always did; the
   CLI named the sentence as read. The "Read as ..." line is still there. No script judges it.
3. **The first build's record (turn 0, every proposal approved as made):** its contract's "said" is the request (was the
   CLI's label "(built)"), and "pieces before" is 0 (was the count after the build, a slip). The reply is the same.

The app (`third_party/ai_agent_debugging/harness/pictures-outcome.ps1 -SmallFirst`, the two-storey request from the
answers kept on this machine, then: approve, make roof flat, approve, add windows 2, first floor, back, approve, take
back, yes, explain). The app's own log gives the pictures' sizes as 1120 x 560 and 1840 x 980 - the largest this
desktop gives for the 1200x572 and 1920x1080 windows, as for the reference-3 pictures of 2026-11-06. Read: every
journey picture at 1120 x 560 (10), nine of its twelve tab and view pictures, eight of ten journey pictures at
1840 x 980. Not read: the twelve warm-up pictures, the rest of the large ones. What they show: the draft, not built;
approve: version 1, 495 pieces; make roof flat proposed over the standing house; approve: version 2, 430 pieces, flat;
add windows 2 proposed with NEXA's place; "first floor, back" remakes the proposal; approve: version 3, 448 pieces, 11
openings; take back: 430 pieces, "exactly as it was ... (checked)"; yes: "nothing to say yes to" in red; explain: the
whole account. The view from below is empty sky, as on the same house on 2026-11-05 (`visual2-1200x572-20261105-030311`).
