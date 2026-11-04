# One house, changed by priced proposals the owner approves (record, from 2026-10-30)

Written for: the owner, and any AI agent that works on NEXA after this.

The owner's requirement of 2026-10-30 (about 16:00), with a reviewer's verdict: NEXA is an ongoing, budget-aware design
conversation, not a one-time house generator. The house on screen is the active design. A sentence that adds, removes or
changes something becomes a proposal on that exact design: its visual change, what it adds, removes and changes, its
estimated cost and the revised total, compared with the budget. Nothing is built until the owner approves that proposal;
a rejected, stale or failed proposal leaves the approved house as it was. A new house only when the owner asks for one.
Eight checkpoints, in order. The second brief's record (`docs/baseline/SECOND-BRIEF-CHECKPOINTS-RECORD-2026-10-30.md`) is
evidence for this work and closes none of it.

## Checkpoint 1: what exists in the code, and what is only written in records

Read from the source on 2026-10-30, 15:56 to 16:05, on the tree saved at
`third_party/ai_agent_debugging/scratch/budget-cp1-20261030` (`tracked.patch`, `untracked.tar`, the status; commit
`427db8b` plus today's uncommitted work). Nothing was changed for this checkpoint.

### The path of a sentence in the app

`SNexaStudioPanel::SendAsTyped` -> `UNexaProjectionSubsystem::Say`
(`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`, line 770; the line
numbers below are this file's): fingerprints what
stands, reads the sentence (`SayRead`, line 794), and composes the reply (`ComposeOutcome`, the outcome contract).
`SayRead` answers a bare "why", takes "yes" as the last offered sentence or as keeping what NEXA chose, reads taught
phrases, then calls `SayImpl` (line 899), which routes in this order:

1. while the model works: only "stop" is taken (line 913);
2. a kind word; a request to watch the build (line 935); "show inside" / "real view" (line 938) - views, never changes;
3. with something understood and built: "take that back" / "put that back" (`UndoInstruction` 1405, `RedoInstruction`
   1437), and "what would change if ..." (`AnswerWhatWouldChange` 1949);
4. the sentence amends a COPY of the understanding (`amendUnderstanding`, line 1042); when it applies, the understanding
   is replaced at once and the change is built at once (`ChangeByDiff`, line 1073) - there is no step between them;
5. a refused change puts the understanding back and says why (line 1079 to 1090);
6. otherwise a world-level change, or a request to make something new (`BeginCreation`, which starts the model:
   `BeginUnderstanding`, line 1622); a new thing, when admitted, replaces the world.

The command line runs the same functions (`backend/cli/nexa_cli.cpp` `cmdConverse`, line 701: `whatWouldChange` 849,
`undoRevision`/`redoRevision` 813 and 858, `amendUnderstanding` 872, `changeByDiff` 915).

### What exists in the code

| what | where | what it does |
|---|---|---|
| one change path for the app and the command line | `backend/libs/revision/include/nexa/revision/change_by_diff.hpp` `changeByDiff` | plans the amended understanding, admits it as a final build, changes the standing world by the difference of the two plans, undoes a failure part-way as one, says what changed, keeps a revision |
| a change said without making it | `backend/libs/revision/include/nexa/revision/what_would_change.hpp` `whatWouldChange` | the same reading, planning and admission on a copy; the world is only compared with; ends "Nothing has changed yet." |
| revisions: take back, put back | `backend/libs/application/include/nexa/application/revision_history.hpp` | each revision holds the sentence, the understanding after it, the plan, the builder's record and the transactions; a cursor moves back and forth |
| the world's identity | `UNexaProjectionSubsystem::ContentHash` (line 201); `HashAtRevision` | a content hash of the world (entity ids included), logged after every change and checked by the outcome contract |
| the checks a change must pass | `backend/libs/knowledge/include/nexa/knowledge/validator.hpp`; the construction gate in `backend/libs/application/include/nexa/application/planning_service.hpp`; `backend/libs/application/include/nexa/application/construction_admission.hpp` | run by `changeByDiff` before anything is written; a refusal changes nothing |
| an offered sentence taken by "yes" | `SayRead` (line 825 to 859); `LastSuggestion` | NEXA offers a sentence ("make the Roof flat" for "make the roop flat"); "yes" or the button says it |
| what the brief reads | `backend/libs/application/include/nexa/application/brief.hpp`, `backend/libs/application/include/nexa/application/brief_reply.hpp`, `backend/libs/application/include/nexa/application/brief_programme.hpp` | the plot, the money, the people, the way it faces, a road, rooms and floors - each with the words it came from |
| rooms and floors from the brief | `backend/libs/application/include/nexa/application/completion.hpp` `completeSpaces`; `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` `floorsByUse` | the counts the brief's words mean are demands the builder meets and says; which floor each room is on is NEXA's convention, said as one |
| the plot | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` `siteCheck` (line 433) | after a build, the pieces are held against the plot and the reply says NOT when they reach past it |

### What does not exist in the code

- **No cost.** No quantity is taken off a design to price it, and no rate, cost index, contingency or estimate exists
  anywhere in `backend` or `frontend` (searched for cost, price, rate, estimate, lakh, rupee, INR). The only "cost" in the
  code is a builder's relative execution cost used to choose between builders
  (`backend/libs/planning/include/nexa/planning/capability.hpp` line 38),
  not money. The money in a brief is read, said under Requested ("money to spend: INR 4,500,000") and used for nothing.
- **No design version.** A revision has no identity of its own: its place in the history (the cursor) shifts when the
  oldest is dropped (32 are kept) and when a new sentence follows a take-back. No proposal or approval names a version.
- **No proposal and no approval.** An applied amendment is built in the same call (`SayImpl` line 1073). "yes" takes an
  offered sentence or keeps what NEXA chose; it approves nothing priced. There is no stale check because there is
  nothing to be stale.
- **No overlay.** A preview REPLACES what is on screen, and only when nothing is built or a sketch stands
  (`bWorldIsPreview`, lines 1095 and 2129). Nothing can show a proposed change beside the approved house.
- **A new request replaces the house.** A sentence that is not a change to the understood thing goes to `BeginCreation`
  and, once admitted, replaces the world. In the owner's run of 08:29 and again at 15:17 the second brief replaced the
  first house with nothing asked; that is what this requirement forbids without an explicit request.
- **No floor can be added.** Any added part whose word is a floor is refused
  (`backend/libs/application/include/nexa/application/understanding_amendment.hpp` line 793 to 797: "NEXA cannot add a
  whole floor yet; ask for a new house with the floors you want").
- **The people and the budget design nothing; the plot only checks.** `siteCheck` reports the house reaching past the plot
  (the second brief at 15:39: the walls are the plot's own size, the foundation and roof reach past it); nothing sizes a
  house from its plot, its people or its money.
- **Kinds of statement are not kept apart.** The graph keeps a provenance per part and relation (`user_stated`,
  `model_inferred`, `derived`, ...) and the brief keeps who gave each meaning, but there is no separate record of the
  person's requirements and preferences across sentences: a requirement lives in the graph only while the part it made
  stands.

### Written in records, not in the code (or not shipped)

- The room sizes NEXA's model read from the documents on 30 Oct (162 claims): not shipped, several wrong (second brief
  record, section 4 and 5). No document size designs a room.
- "Sourced" pipe and fitting sizes: the code calls them conventions (mistake 40); no demand, pressure or fall is worked out.
- The take-back history is kept only while the app is open (I16, open).

### What follows from this

The pieces to build on are there: one change path, a dry run on a copy, revisions, a world hash, the checks. The work is
to put a proposal between the reading and the change (checkpoints 2, 3, 5), to price designs from sourced, dated rates
(checkpoint 4), to let a floor be added (checkpoint 6), and to prove the whole conversation in the app (7, 8).

## Checkpoints 2 to 6: what was written (2026-10-30, 16:05 to 16:48), before any build

Written in one batch, syntax-checked on every source it touches (`third_party/ai_agent_debugging/logs/build/syntax-20261030-164630.log`
and `third_party/ai_agent_debugging/logs/build/syntax-20261030-164711.log`, 8 sources, 0 errors), not yet built or run. Nothing here is claimed to work until the
build, the suites and the app say so (sections below).

**2. A design version.** `backend/libs/application/include/nexa/application/revision_history.hpp`: every revision kept gets
a version from a count that never goes back (`version`, `next_version_`); taking back and putting back return to a
revision with the version it had; a new change after taking back gets a version never given before.

**3. A sentence as a change to the design on screen.** The app
(`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `SayImpl`) and the command
line (`backend/cli/nexa_cli.cpp` `cmdConverse`): a sentence that would change the understood thing is read on a copy, and
instead of being built it becomes a proposal (below); words said while a proposal is open change the proposal (its
understanding is the one amended). A request for the same kind of thing as the one on screen (the second brief over the
first house) is no longer started as a new one unless the words ask for a new one ("new", "another", "start over", "from
scratch", "instead"); NEXA says how to do either (`BeginCreation`, `HeadOfRequest`, `AsksExplicitlyForANewOne`). What the
person said, what NEXA assumed and what the model gave stay apart as before: the graph's provenance per part and relation,
the brief's meanings with their sources, the proposal's own record of the sentences that made it.

**4. Costing from a named, dated document.** Data: `backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json` - the
Government of Odisha, Works Department, Office Memorandum No. 07559600152022 1951/W of 30 Jan 2024 ("Adoption of an uniform
Plinth Area Rate (PAR) while preparing rough cost estimates"), page 4, every rate checked against the page's picture; the
GST rate from the UP PWD order of 26 Oct 2023 (its table: "21.27 % for 18% GST"). CPWD's own site refused the downloads
("Request Rejected"), so CPWD's rates are not used. Code: `backend/libs/revision/include/nexa/revision/cost_estimate.hpp` -
each storey's plinth area measured on the plan's own wall pieces (their outside faces), the document's rate for that
storey's place in the building (the ground storey by how many storeys the building has; the others by their height in it),
GST added; what the document prices by Government norms NEXA does not have (electrical installation, water supply and
sanitary installation, centages) is listed as not priced, and the estimate is then marked incomplete; the rates' date
and place are said, and that they are not brought to today's prices; the budget the brief says is compared (within it
or over it, by how much, and the plinth area it would cover at the design's average rate). A design whose plinth area does
not change (a flat roof) costs the same by these rates, and the reply says so with the reason.

**5. The approval boundary.** `backend/libs/revision/include/nexa/revision/proposal.hpp`: a proposal is planned and admitted
as a final build is, on a copy, against the standing design's version; it keeps what it would add, remove and change, and
both designs priced; the reply's first line is the owner's own shape ("Add one more floor: estimated INR X more; revised
total INR Y.") with the budget compared, then what would change, then how to approve, change or reject it. Approval
(`approvalBlocked`, then the one change path `changeByDiff`) builds it only while the version it was priced on stands; a
total over the budget needs "approve over budget"; a stale approval, a rejection or a failed build leaves the design as it
was. The app draws the proposal over the design that stands as glass - green what it would add or change, red the standing
pieces it would take away or change (`ShowProposalOverlay`; `ANexaEntityActor::SetProposalMark`; `NexaRender::BuildPlanItem`
draws a plan's piece with no entity). The reply has a Cost block; the result kinds Proposed and Dropped are new in the
outcome contract. A test run about the change path itself approves every proposal as made (`NEXA_APPROVE_EVERY_PROPOSAL=1`
in the frozen CLI scripts; the in-engine tests by `GIsAutomationTesting`); the person's app never does.

**6. Floors added on top.** `backend/libs/application/include/nexa/application/understanding_amendment.hpp`
`addFloorsOnTop`: "add one more floor" adds the next floor above the top one, named by its place from the ground as NEXA
names the floors it adds, with a way up from the floor below when the thing has one, every room kept on the floor it
stands on now (the plan's record of where each was built), the new floor said to be open; "add a fourth floor" reaches the
floor named Fourth Floor, counted from the ground, and says so. The person's word on how many floors there are now wins
(`level_count_said`). Replaces the refusal "NEXA cannot add a whole floor yet".

## Checkpoint 7, first app run (2026-10-30, 16:55 to 17:14): what it showed

The owner's example brief ("House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms,
separate toilet, store beside kitchen") and fourteen sentences (`third_party/ai_agent_debugging/scratch/budget/pictures-budget-journey.ps1`),
said in the app at 1200x572 with the local 7B model answering (`NexaCacheSummary: 0 from memory, 0 from disk, 6 asked of
the model`; log `third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-165703.log`), then at
1920x1080 from those answers kept on disk (`6 from disk, 0 asked of the model`; log
`third_party/ai_agent_debugging/logs/app/budget-journey-1920x1080-20261030-171225.log`). What held, from the log:

- the first house priced: INR 2,291,238 (plinth area 116.88 m2, GST 18%), within the 30 lakh budget, incomplete (E.I.,
  P.H., centages not priced), the rates' source, date and place said;
- "add a bedroom" proposed and nothing built (the world's hash unchanged), "approve" built it on the same house
  (`#1 approved and built - version 3 -> 4`);
- "remove the kitchen" proposed, "reject" left the world as it was (hash `4715303973873153629` before and after);
- "add one more floor" proposed: estimated INR 2,343,372 more, revised total INR 4,634,610, over the budget by
  INR 1,634,610; "approve" refused for the budget; "approve over budget" built it (version 4 -> 5, 378 pieces);
- "take that back" returned the world to version 4 exactly (hash `4715303973873153629` again), and the open proposal,
  priced on version 5, was refused as stale.

What was wrong, each found in the replies or the log:

1. The first house was "version 3": the sizes milestone, the rest of the answer and a restart each took a version.
2. "add a bedroom" would have taken away the model's Bedroom 3: the brief's "3 bedrooms" was applied again after the
   person's own add (`completeSpaces`).
3. "Added the the First Floor" (a doubled word in the floor's sentence).
4. The stale approval's cost said "unchanged: INR 4,634,610", the proposal's design; the house standing was version 4.
5. A change within the walls (a room added) was drawn over the house where it could not be seen: the roof covers it.
6. "add 50 windows on the first floor at the front" was refused as "NEXA cannot yet choose the floor for it", with the
   example "add a Window in the Foundation": the model's answer hung its Window under the Foundation, so two parts held
   openings and NEXA would not choose between them.
7. "make the second floor 3 m tall" and "add a bedroom on the second floor" were the script's words; the floor added on
   a one-floor house is named the First Floor. The first was refused ("no part called 'second floor'"); the second was
   read as the 2nd floor counted from the ground, the First Floor, and said so.
8. Found on a second read (mistake 96): "add the bedroom on the First Floor on the First Floor", a second part of a
   name being named by where it is, and the change's words adding the storey again.
9. Found on a second read: a proposal did not say what the change would leave the house without (the reason a change
   gives once built since 2026-10-23, "Now nothing in the house is ...").
10. The brief's "1 kitchen" was "not understood", and "separate toilet" and "store beside kitchen" were not said at all
    under Requested. Not changed in this round: labelled below.

## After the first app run: what was changed (2026-10-30, 17:15 to 17:32), one batch

| finding | change | where |
|---|---|---|
| 1 | the refinement of the first house works on a copy of the history and takes no version; the house keeps its first version | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `RefineByDiff`; `backend/libs/application/include/nexa/application/revision_history.hpp` `start(first, keepItsVersion)` |
| 2 | a count from the brief is not applied again when the person has since added one (or taken one away) themselves | `backend/libs/application/include/nexa/application/completion.hpp` `completeSpaces` |
| 3 | the floor's sentence names the floors once | `backend/libs/application/include/nexa/application/understanding_amendment.hpp` `addFloorsOnTop` |
| 4 | a stale or rejected proposal's cost is the standing design's | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` (the Dropped cost from the estimate of what stands); the app and the command line pass it |
| 5 | while a proposal is drawn, the inside view is on (roof and floors lifted away), and it goes off with the proposal unless the person chose it | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `ShowProposalOverlay`, `ClearProposalOverlay` |
| 6 | when the openings hang on more than one part and exactly one of them is named as a wall, an opening asked for on a floor goes in that wall; the example in such refusals names a wall first | `backend/libs/application/include/nexa/application/understanding_amendment.hpp` (the opening's place; `exampleOfAdding`) |
| 7 | the script says "make the first floor 3 m tall" and "add a bedroom on the first floor" | `third_party/ai_agent_debugging/scratch/budget/pictures-budget-journey.ps1` |
| 8 | a storey the part's own name already says is not said again | `backend/libs/creation/include/nexa/creation/change_impact.hpp` |
| 9 | a proposal says what it would leave the house without ("Then nothing in the house would be ...") | `backend/libs/revision/include/nexa/revision/change_by_diff.hpp` `lostNeedsWords(..., would)`; `backend/libs/revision/include/nexa/revision/proposal.hpp` |

Syntax-checked (`third_party/ai_agent_debugging/logs/build/syntax-20261030-172002.log`,
`third_party/ai_agent_debugging/logs/build/syntax-20261030-172029.log`, `third_party/ai_agent_debugging/logs/build/syntax-20261030-172930.log`,
`third_party/ai_agent_debugging/logs/build/syntax-20261030-173148.log`: 8 different sources, 0 errors); the plain-words check found no
building word in the person-facing files (`scanned=4 literals_with_building_words=0`); the Studio built at 17:37 (exit 0).

## Checkpoint 7, second app run (2026-10-30, 17:37 to 17:43): what it showed

The same brief and sentences, the floor's names corrected (finding 7). Both sizes used the model's answers kept on disk
from the run of 16:57 (`NexaCacheSummary: 0 from memory, 6 from disk, 0 asked of the model`): a cached replay, not a
live-model run; everything after the model's answers ran as it does for the owner. Log
`third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-173904.log`; pictures
`third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1200x572-20261030-173904/` (every one 1200 x 572 by the
app's own log) and `third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1920x1080-20261030-174114/`.

| said | what the log shows |
|---|---|
| the brief | built, 349 pieces, version 1; estimated INR 2,291,238, within the 30 lakh budget |
| add a bedroom | proposal #1 on version 1: 29 added, 84 changed, 0 removed (no bedroom taken away: finding 2); nothing built |
| approve | built: version 1 -> 2, 378 pieces, 8 rooms; "Checked piece by piece: 84 changed, 29 added, 0 removed, 264 untouched pieces identical" |
| remove the kitchen | proposal #2 on version 2; nothing built |
| reject | "the world is as it was (hash 2027988795891478342)", the hash of version 2 |
| add one more floor | proposal #3 on version 2: estimated INR 2,343,372 more, revised total INR 4,634,610, over the budget by INR 1,634,610; drawn as green glass on top, the roof it replaces red (picture conversation-5) |
| make the first floor 3 m tall | "changes the open proposal \"add one more floor\"", proposal #4 on version 2, priced again (the same total: the plinth area does not change with a storey's height, and 3 m is under the document's 3.6 m) |
| approve | refused: over the budget by INR 1,634,610; say "approve over budget" |
| approve over budget | built: version 2 -> 3, 407 pieces, 2 floors; "the First Floor: asked 3 m tall, built 3 m, its pieces span 3 m (measured)"; now INR 4,634,610 (was INR 2,291,238) |
| add 50 windows on the first floor at the front | refused: "Only 8 more windows fit there, so NEXA has not added 50 ... For example: add 8 windows on the first floor at the front. Nothing is proposed" (finding 6: no longer "add a Window in the Foundation") |
| add a bedroom on the first floor | proposal #5 on version 3 (finding 8: "add the bedroom on the First Floor (6 pieces)", said once) |
| take that back | the world back to hash 2027988795891478342, version 2, exactly; the open proposal said to be no longer approvable |
| approve | refused: "priced on version 3 of the design, and version 2 stands now"; cost "unchanged: INR 2,291,238", the house standing (finding 4) |
| show inside, real view | the view changed, the house did not (checked) |

What was still wrong, from reading every reply twice and the pictures:

11. The refusal of "add 50 windows" first said the refused reading as done: "Added 50 windows in the Exterior Wall. There
    are now 54 windows. It was in the Foundation before.", then "not done: Only 8 more windows fit there". Since the
    outcome contract of 28 Oct a refused change listed its reading before "not done"; the owner's journey is the first
    to show it.
12. "make the first floor 3 m tall", said to the open proposal, was priced again, but nothing in the reply said the 3 m
    was taken; the approval then said only the last sentence's reading ("The First Floor is now 3 m tall"), not the
    first one's ("Added the First Floor above the Ground Floor ...").
13. The mode buttons follow only clicks: with the inside shown by a sentence or by an open proposal, "Real View" stayed
    lit (pictures conversation-1, -5 and -13).
14. Labelled, not changed: the four windows NEXA assumed are spread over the whole house, so the floor added has no
    window at the front (picture conversation-8); the reply says it as an assumption to check ("Window number and place:
    4, spread along the walls").

## After the second app run: what was changed (2026-10-30, 17:44 to 17:52), one batch

| finding | change | where |
|---|---|---|
| 11 | a refused or failed change says why and what would do, never its reading as done | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` (Requested) |
| 12 | a proposal keeps the readings of all its sentences and the approval says them all; a size asked of an open proposal is held against the proposal's own plan: "the First Floor: asked 3 m tall, planned 3 m in the proposal; not built" | `backend/libs/revision/include/nexa/revision/proposal.hpp` (`explanation`); `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` (Requested, Verified) |
| 13 | the lit mode button is the view on screen | `frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp` `ShownMode` |

New checks in `qa/tests/unit/outcome_contract_tests.cpp`: Q7b (the size asked of an open proposal, as planned, not built),
Q9b (the approval says what each sentence did), Q11b (a refused change is not said as done).

## Checkpoint 7, third app run and a second journey (2026-10-30, 17:54 to 18:05)

The Studio built at 17:54 (exit 0). The same journey again (log
`third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-175539.log`, pictures
`third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1200x572-20261030-175539/` and
`third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1920x1080-20261030-175750/`), a cached replay at both sizes. Every hash, version and proposal line is the
same as in the second run, at both sizes. What this batch was for, read in the replies and the pictures:

- "make the first floor 3 m tall": "the First Floor: asked 3 m tall, planned 3 m in the proposal; not built" (pictures
  conversation-6 at both sizes);
- "approve over budget": the approval says "Added the First Floor above the Ground Floor. There are now 2 floors ...",
  "Every room stays on the floor it is on ...", "The First Floor is now 3 m tall, as you said.";
- "add 50 windows ...": only "not done: Only 8 more windows fit there ... For example: add 8 windows on the first floor at
  the front. Nothing is proposed; the house stands as it was." (conversation-9), the sentence offered as a button;
- "Inside" is lit while a proposal is drawn inside the house (conversation-1 and -6) and "Real View" after it.

The pictures said "1920x1080" are 1840 x 980 by the app's own log: a window asked for at 1920 by 1080 comes out that
size on this machine, every time (a note of 2 Oct); every 1200 x 572 picture is that size.

The second journey (`third_party/ai_agent_debugging/scratch/budget/pictures-budget-more.ps1`; log
`third_party/ai_agent_debugging/logs/app/budget-more-1200x572-20261030-180119.log`, pictures
`third_party/ai_agent_debugging/pictures/live-verify/budget-more-1200x572-20261030-180119/`), the sentences a person types
next that the first did not try (rule 83), a cached replay:

| said | what the log shows |
|---|---|
| make the roof flat | proposal #1 on version 1: the Roof's 74 pieces become 1; drawn red (the pitched roof) and green (the flat one); the cost unchanged, with the reason |
| approve | built: version 1 -> 2, 276 pieces; "Checked piece by piece: 0 changed, 1 added, 74 removed, 275 untouched pieces identical" |
| add bathroom in the bedroom 1 | proposal #2 on version 2 |
| approve | built: version 2 -> 3, 302 pieces; "the bathroom is inside the Bedroom 1, and its way in is from the Bedroom 1 (measured on the built pieces)" |
| make the hall 5 m long | WRONG: "make the hall 5 m long (a question)", "Nothing that is built would change: the house is already that way" |
| approve | "There is no proposal to approve or reject right now" |
| take that back | the world back to version 2's hash, 15121544280131421017, exactly |

15. A change whose plan does not change was answered "the house is already that way" without measuring anything, and
    labelled a question. Before proposals the same sentence was built as a change and the reply measured the size
    asked against the size built; the proposal path dropped that measure when the plan did not change. A regression of
    today's code, found by the second journey.

## After the third run: what was changed (2026-10-30, 18:05 to 18:08)

| finding | change | where |
|---|---|---|
| 15 | a size asked for that the plan does not give is said as not done, with the size the plan keeps ("NEXA cannot make the Hall 5 m long yet: the plan it makes would not change, and keeps the Hall X m long. Nothing is proposed"); "already that way" only when the plan already has it; a change with nothing to do is reported as not done, never as a question, in the app and the command line | `backend/libs/revision/include/nexa/revision/proposal.hpp` `proposeChange` (`isSizeMeasure` moved there from `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`, one copy); `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` `ProposeFromAmended`; `backend/cli/nexa_cli.cpp` |
