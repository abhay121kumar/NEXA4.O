# The outcome contract: every reply says what was asked, what was assumed, what is verified, and what stands

Checkpoint added by the owner on 2026-10-28, before any further roadmap item: "fill this remaining gap ... make
checkpoint and do review again everything and then start working on it". The owner's notes are quoted in section 1;
the review of what the code already does is section 2; what is built is section 3; the assumptions the AI agent made
are section 4; the tests and the evidence are section 5. Written by the AI agent; nothing here is a ruling until the
owner's run.

## 1. What the owner asked for (their words, shortened)

1. In the conversation "the summary and text is useless and they don't give any meaning to user understanding".
   Every reply, for every sentence, says four things in this order and nothing else first: **Requested** (what the
   person explicitly asked), **Assumed** (what NEXA inferred that the person did not say), **Verified** (what the
   system can prove actually changed), then a **small summary of what currently stands**. Point-wise, never a
   paragraph. The detail comes only when the person says they did not understand.
2. A verifiable outcome contract for every edit: user intention, proposed interpretation, actual state change,
   independent verification, honest response. "A model can say it moved the kitchen while the underlying geometry
   remains unchanged."
3. What "correct" means, and who decides: intent, geometric, constraint, regulatory and construction correctness are
   different checks; a clear line between what NEXA verifies itself, what it only flags, and what needs an architect
   or engineer. Never "the model looks fine" turned into "approved for construction".
4. A complete failure policy: no claim of success without checking the resulting state; no silent partial success;
   atomic edits; clear undo; conflicts preserve the person's earlier decisions; a record of what was attempted, what
   changed, what failed, what was restored.
5. A rigorous definition of "the obvious": an assumption policy with three levels - safe default, visible assumption,
   ask first.
6. Measurable first-minute targets: time to first useful response, time to first verified change, edit success rate,
   preservation rate, recovery rate, cold-start time - measured from the application, never invented.
7. A complete first-time journey a stranger can finish unaided: say it, see it, correct it, understand and trust it,
   use it outside NEXA.

## 2. The review: what the code already does, read file by file on 2026-10-28

| Need | What exists (file) | What is missing |
|---|---|---|
| Requested | The request anchor fixes the subject, the named parts and the floor count before the model speaks (`backend/libs/application/include/nexa/application/request_anchor.hpp`). A change's reading is the amendment's `explanation` lines (`backend/libs/application/include/nexa/application/understanding_amendment.hpp`), the typo reading is `sentenceToRead` (`backend/libs/application/include/nexa/application/sentence_reading.hpp`). | None of it is said as "Requested". The first reply is one paragraph (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`, `BuildAcknowledgement`); a change's reply is the explanation glued to the change words. |
| Assumed | The assumptions account after a build, grouped by why (`backend/libs/application/include/nexa/application/assumptions_account.hpp`); a change's own assumption as a `PendingAsk` ("NEXA chose where"); the plan's `assumed` layers (`backend/libs/planning/include/nexa/planning/plan.hpp`). | No levels. The account is long and reads as the reply itself. A change's reply names only the assumption of that sentence, never the new plan layers it brought. |
| Verified | The change path applies a plan difference and says it in words (`backend/libs/revision/include/nexa/revision/change_by_diff.hpp`, `backend/libs/creation/include/nexa/creation/change_impact.hpp`); the admission checks the validator's dimensions and the solver's hard constraints (`backend/libs/application/include/nexa/application/construction_admission.hpp`); the Studio logs the content hash after every change. | Nothing reads the WORLD back after a change and compares it with what the plan says changed. "Nothing else." is said from the plan difference, not measured on the built pieces. No kinds of correctness are named; the regulation checks are listed among assumptions. |
| Failure policy | A regeneration that fails part-way is undone as one and no revision is kept (`backend/libs/revision/include/nexa/revision/change_by_diff.hpp`); a refused plan changes nothing; take back / put back through the world's log (`backend/libs/application/include/nexa/application/revision_history.hpp`). | Nothing records attempted / changed / failed / restored per sentence. A reply says "applied" from the plan, never from the state. A sentence that changed a value the person stated earlier is not said as such. |
| Three levels of assumption | The ask decider decides act or ask for an add (`backend/libs/application/include/nexa/application/ask_decider.hpp`); the owner's ruling of 2026-10-22 made NEXA assume and say instead of asking; "what fits" stops and offers the number that builds (`backend/libs/revision/include/nexa/revision/what_fits.hpp`). | No level is named anywhere; a reply cannot tell a safe default from a consequential inference. |
| Measures | The Studio measures the acknowledgement, a selection and a change (`LastAckMs`, `LastSelectMs`, `LastChangeMs`); the tool `qa/tools/measure-run.py` reads a run's log against frozen speed targets. | No edit success rate, preservation rate, recovery rate; no record a tool can aggregate; cold start only as a log line. |
| Journey | Every step exists (say, see, correct, undo, save the conversation), proven one at a time (P10_22, P10_15, P10_17, P10_30). | No test walks the whole journey as a stranger would, with only what the screen says. |

Where the reply is composed today: `UNexaProjectionSubsystem::Say` (every sentence) and `BuildAcknowledgement` (the
first build) in `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`;
`cmdConverse` in `backend/cli/nexa_cli.cpp`. Both call the same backend functions for the words; neither has one
record of the sentence's outcome.

What pins the old wording: Studio tests P10_12, P10_15, P10_19, P10_24, P10_26, P10_29, P10_30, P10_31, P10_32,
P10_34 (StartsWith / EndsWith / the account's headings), `qa/tools/cli-modification.ps1` and
`qa/tools/judge-studio-modification.py` (a change's reply ends "Nothing else."). The content they check stays; the
place it stands in the reply moves (section 4, assumption 6). Built as planned; the verdicts are in the record
`docs/baseline/OUTCOME-CONTRACT-RECORD-2026-10-28.md`.

## 3. What is built (one generic mechanism, the same for the Studio and the CLI)

### 3a. The contract: `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`

One record per sentence, composed from what the sentence's path already produces, never from the words of the reply:

- **Requested**: the sentence as read (with "Read as ..." when it was corrected), and what NEXA understood it to
  mean (the amendment's explanation for a change; the request anchor for a build: the thing, the parts named, the
  floors counted).
- **Assumed**: every value the build or the change used that the person did not state, each with its level:
  - *safe default*: a convention or a checked rule with a sentence that changes it (a size, a thickness, a shape);
  - *visible*: a part NEXA added, a place or a count it chose, a room it laid out, a size the model estimated, or
    anything no sentence can change yet - said every time;
  - *ask first*: NEXA stopped and asked instead of acting - which floor and side when the decider says so, how many
    fit when more were asked than build - and the sentence that answers it.
- **Verified**, by kind, each with what NEXA did:
  - *intent* - after a change, the part the sentence named is measured on the built pieces (its height, length or
    width from the world's own geometry) against the value asked; after a build, the gate and the request coverage;
  - *geometric* - every piece the plan says changed is found changed in the world, piece by piece, and every piece
    the plan says is untouched is found identical (a fingerprint of each entity's own content before and after); a
    piece changed that the plan did not name is said as such, never hidden;
  - *constraint* - the solver's hard constraints and the validator's consistency checks that the admission ran;
  - *regulatory* - what was held against the documents NEXA read, said as a check, never an approval ("not an
    approval");
  - *construction* - always "not checked for building; an architect or engineer must check before anything is
    built".
- **Now**: the thing as it stands, one line from the understanding and the world: the floors, rooms and other parts
  by what they are (the vocabulary's own words), the pieces, what is not done yet.
- The record: what was attempted, what changed, what failed, what was restored; the content hash before and after;
  how long it took. Written as one JSON line per sentence to a ledger under `logs/outcomes/`, one file per session, stamped.
- `reply()` renders the four blocks point-wise; `explain()` renders the whole account (every assumption with its
  reason and change sentence, every check, the old wording, the limitations, the open questions, the record).

A sentence that says the person did not understand ("explain", "I did not understand", "tell me more", "what do you
mean", "in detail") is answered with the last contract's `explain()`. Nothing changes.

### 3b. Where it is wired

- The Studio: `Say` composes the contract after every sentence from the subsystem's own state (the amendment, the
  change outcome, the plans before and after, the world's fingerprints before and after, the revisions) and returns
  `reply()`; `BuildAcknowledgement` composes the build's contract; both append to the ledger; the measures are
  written beside it at every append and when the window closes.
- The CLI: `nexa converse` composes the same contract per turn and prints `reply()`; the record carries the contract.
- The game mode's `NexaConversation: step k said ... -> reply` line carries the reply on one line (newlines joined
  with " | "), so the log-based judge reads the whole of it.

### 3c. The measures (`OutcomeLedger::measures()` and the tool `qa/tools/measure-outcomes.py`)

| Measure | How it is read |
|---|---|
| Time to first useful response | the first contract whose Now line shows pieces standing, seconds from its sentence |
| Time to first verified change | the first Changed contract whose intent check passed, seconds from its sentence |
| Edit success rate | changes applied / changes attempted (a refusal with what fits counts as attempted, not applied) |
| Preservation rate | changes whose untouched pieces were all found identical / changes applied |
| Recovery rate | failures restored (rolled back as one, or taken back exactly) / failures |
| Cold-start time | the model runtime's "ready after" seconds from the run's log; "not measured" when no model started |

The tool aggregates every ledger under `logs/outcomes/` on the machine and writes the six measures with the
number of sessions they came from. Targets are what was measured, labelled with the machine and the runs; none is
typed in.

### 3d. The journey (Studio test P10_37)

A fresh world, no model: the frozen sentence through the one box; the first reply has the four blocks and the home
stands; "make the first floor 50 cm taller" - the reply's Verified block says the First Floor measures 3 m on the
built pieces and that the untouched pieces are identical; "explain" gives the whole account; "take that back" - the
reply says the home is exactly as it was and the world's hash proves it; the conversation saved; the outcome ledger on
disk holds every turn. No instruction is read from anywhere but the screen's own words.

## 4. What the AI agent assumed (owner's ruling of 2026-10-22: assume, build, explain; say the assumptions point-wise)

1. "Requested" for a change is the sentence as read plus NEXA's reading of it (the explanation lines), because the
   owner's chain names "user intention" and "proposed interpretation" as the first two links and the reply has one
   block for both.
2. The assumption levels are decided by what kind of value it is, not by part name: a part added, a place or count
   chosen, a room laid out, a model's estimate, or a value no sentence can change are *visible*; a convention or a
   checked size with a change sentence is a *safe default*; *ask first* is the existing decider's ask and the
   what-fits stop. Nothing asks first on the first build (the owner's ruling stands).
3. "Verified" is measured on the world, never taken from the plan's words: the fingerprints of every piece before and
   after, and the named part's size from its built geometry. A piece that changed outside the plan's difference is
   reported as a failed preservation check, not hidden.
4. "Now" is built from the parts' roles through the vocabulary (floors, rooms, openings, ways between floors), the
   pieces counted in the world, and the limitations; it names no building word in code.
5. The detailed account (today's whole first reply, the assumptions account with reasons, the open questions, the
   record) is given on "explain" or "I did not understand", and is never the first reply.
6. The frozen checkers of N8 ("a change's reply ends: Nothing else.") are read as "the reply says what changed and
   nothing else"; the words stay, the ending is the Now line now. `qa/tools/cli-modification.ps1` and
   `qa/tools/judge-studio-modification.py` check "contains" instead of "ends". The frozen prompt files are untouched.
7. "Move the kitchen to the left" (the owner's example) is NOT built in this pass: the room layout has no notion of a
   side (`backend/libs/creation/include/nexa/creation/procedural/space_layout.hpp`, `backend/libs/planning/include/nexa/planning/band_layout.hpp`: a spine and proportional slices), and giving a room a stated side is a
   planner feature of its own (a stated placement honoured by the layout, checked by its hard checks). It is listed in
   the record as the next item, with the reason. The journey uses corrections that exist (a floor taller, a roof
   flat, take back).
8. Conflicts with an earlier instruction: the person's own stated values (provenance user_stated) are compared before
   and after every change; one the sentence did not name and that changed is reported in Verified as a failed
   preservation check; one the sentence named and replaced is said as "this replaces what you said before (<old>)".
9. Cold-start time is read from the run's log ("model runtime is ready after N s"), not instrumented anew: the runtime
   already writes it and no session of this pass starts the model.

## 5. Tests and evidence

- `qa/tests/unit/outcome_contract_tests.cpp` (new, registered as `unit_outcome_contract`): on the frozen answer
  run1-20261001-0054 built through the shared change path - the build's contract (four blocks, levels, every check
  kind present, Now from the world); the kill sentence's contract (intent measured 3 m on the built pieces, untouched
  pieces identical, "Nothing else." inside Verified); a refused change (nothing changed, checked by hash); a change
  the world fails part-way (restored, said); take back (exactly as it was, checked); the record's JSON; the
  "explain" reader; a detection control: a piece changed behind the plan's back is reported.
- Studio tests: the assertions that pinned the old wording read the new blocks; P10_37 is the journey.
- `qa/tools/cli-modification.ps1`, `qa/tools/judge-studio-modification.py`: "contains" for "Nothing else.".
- The chain, then `nexa converse` on the frozen answer with the journey sentences (the CLI's replies as evidence),
  then the pictures at 1920x1080 and 1200x572 with the journey sentences (the owner's two-storey sentence from the
  cache), read corner by corner.
- The record: `docs/baseline/OUTCOME-CONTRACT-RECORD-2026-10-28.md`.

## 6. Time

Review 1 h 10 min (done, this document). Build: the header and its unit suite 1 h; the Studio and the CLI 1 h 15 min;
the tests and tools 45 min; native rebuild 60 min (-Parallel 2); Studio build and chain 40 min; pictures and the
record 40 min. About 5 hours from here, said at every step.

## 7. After the owner's run of 18:36: three defects, planned before they were touched

The owner ran the app and asked whether it works as discussed; it did not, in three places. The owner's words:
"fix whatever issue is there; check all the dependencies, don't make blind changes; first make a plan, then a
checkpoint, then start modifying the code; if it is not necessary, don't touch that part." The plan, the cause of each
defect read in the code, the one edit for each and what guards it are in the record's section 8
(`docs/baseline/OUTCOME-CONTRACT-RECORD-2026-10-28.md`). Dependencies read before the edits: the whole of
`frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp` and its header, the subsystem's tick order (`PollUnderstanding` consumes the answer and starts the build in the same
tick; after a milestone build the final answer is applied one tick after the drawing ends, so the panel also waits
for `FinalAnswerWaiting()`), `World::entityToJson` / `componentToJson` (the own-content hash), the unit suite's
sections C, D and G (the new section L goes after K so the take-back checks keep their revision). Time: 1 h 10 min
(plan 10, edits 15, unit suite 10, chain 10, pictures 10, record 15).
