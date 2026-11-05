# One active house, every design a proposal first: checkpoints A to J (record, from 2026-10-30, about 20:30)

Written for: the owner, and any AI agent that works on NEXA after this.

The owner's ruling of 2026-10-30 (about 20:30), with a review of the work before it: NEXA is an ongoing house-design
conversation. The house in the UI is the active design. The FIRST brief also produces a draft proposal - the rooms asked
for, the site's constraints and a cost estimate - and nothing is built or replaced until the owner approves it and its
budget. Every later add, remove or change is a proposal on the same approved house, showing the visual change, what is
added, removed and changed, the change's estimated cost and the new total. Rejecting, changing, a stale approval or a
failed build leaves the approved house as it was. A different house only when asked for clearly. The owner's answers to
my seventeen questions and the checkpoints A to J are in my memory note of that ruling and are quoted where each applies.
The budget record (`docs/baseline/BUDGET-AWARE-DESIGN-RECORD-2026-10-30.md`) is evidence for this work; it closes none of
it. Nothing here is called done until the app shows it with the exact example prompt.

## A. Dependency and baseline audit (2026-10-30, from 20:31)

### The paths as they are, read in the code before any change

The app (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`; line numbers
of the tree saved below):

1. A sentence: `Say` (821) -> `SayRead` (845) -> `SayImpl` (962).
2. A first brief: `BeginCreation` (719) compiles the sentence and tries the templates (724, 742); for a house there is
   none, so `BeginUnderstanding` (776, defined at 1704) starts the local model, which answers in passes.
   - While the model works, `PollUnderstanding` (1801) draws each pass as a coarse preview INTO THE WORLD:
     `BuildFromUnderstanding(true)` (2354) calls `NewWorld` and synthesises into the kernel (2454 to 2468), allowed when
     the world is empty or already a preview (2400).
   - At the sizes milestone the answer is planned and admitted as a final build and BUILT INTO THE WORLD (1821 to 1838).
   - The final answer: `FinishWithTheFinalAnswer` (1909) applies it as a difference on that world (`RefineByDiff`, 1927)
     or builds it again in full (`BuildFromUnderstanding(false)`).
   - When the synthesis ends, `StepCreation` (590) starts the revision history (602): the house is revision 1, version 1,
     the active design. Nothing approves it.
3. A change: `SayImpl` reads it on a copy -> `ProposeFromAmended` (2080) -> `proposeChange`
   (`backend/libs/revision/include/nexa/revision/proposal.hpp`) -> drawn as glass (`ShowProposalOverlay`, 2185); "approve"
   -> `AnswerProposal` (2125) -> `approvalBlocked` -> `ChangeByDiff` (1975) -> `changeByDiff`
   (`backend/libs/revision/include/nexa/revision/change_by_diff.hpp`) -> a new revision.
4. The reply: `ComposeOutcome` (2638) -> `composeOutcome` (`backend/libs/revision/include/nexa/revision/outcome_contract.hpp`).

The command line (`backend/cli/nexa_cli.cpp`): `cmdConverse` (729) builds the first world at once and starts the history
with it (744); changes are proposals (proposed 1009, approved or rejected 853 to 900); with `NEXA_APPROVE_EVERY_PROPOSAL=1`
(755) every change is built as said, for the scripts about the change path.

### Against the ruling, each point checked in the code

| the ruling asks | what the code does | checkpoint |
|---|---|---|
| the first brief is a draft proposal; nothing built before approval | built into the world (previews, the milestone, the final answer) and made the active design at once (above) | C |
| the active design apart from the draft, a draft with its base version and hash, operations, assumptions, plan, cost, validation | the active design is the history's current revision; a proposal keeps its base version, its sentences, its last reading, the plan, the difference and both costs, but not the base world's hash, typed operations or its validation result | B, H |
| never "within budget" on a partial estimate | `budgetWords` (`backend/libs/revision/include/nexa/revision/cost_estimate.hpp` 310 to 317) says "within it" for any total under the budget; `approvalBlocked` (proposal.hpp 204) checks only "over" | F |
| a bill of quantities for approval; local, dated rates; no tax from another jurisdiction | plinth area x the Odisha rates of 30 Jan 2024 for any place; GST 18% from a UP PWD order about government works | E, F |
| no fixed ranking; typed relations | floors by a fixed order of purposes (`backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` 1299 to 1301); a new house by a fixed word list (`AsksExplicitlyForANewOne`, 712); a request to make by fixed first words (`LooksLikeARequestToMake`, 634) and articles (`AsksForAnotherThing`, 693) | D, G |
| the exact example read in full | "1 kitchen" not understood; "separate toilet" and "store beside kitchen" not read (budget record, finding 10) | D |

### The baseline kept

The uncommitted tree as it stood at 20:33, before any change for this ruling:
`third_party/ai_agent_debugging/scratch/active-design/baseline-20261030-203340` - HEAD, the status (74 entries), the 53
changed tracked files byte for byte (`tracked-files.tar`), the 25 untracked files (`untracked.tar`) and a patch.

The native build and every native suite on that tree (18:18 to 20:40; the laptop ran on battery at 1.7 GHz for part of
it; log `third_party/ai_agent_debugging/logs/build/native-20261030-181819.log`, the suites' own output
`builds/windows-x64/release/Testing/Temporary/LastTest.log`): **78 of 79 suites pass; `unit_outcome_contract` fails one
check**, Q5: "add one more floor" on the frozen two-storey home of 1 Oct is refused - "Construction is incomplete. support
path from the top storey to the foundation (no chain of 'supports' leads from the top storey down to the foundation)". The
checks that build on Q5's proposal (Q6 to Q10, Q13, and the new Q7b and Q9b) did not run; Q0 to Q4, Q11, Q11b and Q12 pass.

Finding A1, the cause, read in the fixture and the code: in that answer "Floors" supports both the Ground Floor and the
First Floor (and the Structural Frame supports "Floors", the Foundation the frame); `addFloorsOnTop`
(`backend/libs/application/include/nexa/application/understanding_amendment.hpp` 745 to 806) gives the new floor a way up
and an "above", but nothing it stands on. In the app's run of 17:39 the one-floor house's new floor was given its support
by completion ("First Floor stands on: the Structural Frame"); here it was not, and the gate refused. So adding a floor
works only where completion happens to settle the support - a defect of this round, before the ruling. The command-line
budget journey on the owner's second brief (below) is refused for the same reason: a second house, the same defect.

The command line on that tree (20:41 to 20:43; runner
`third_party/ai_agent_debugging/scratch/active-design/baseline-cli.ps1`):

| what | result | where |
|---|---|---|
| the six frozen scripts of `qa/tools` | cli-asking 72 of 72, cli-modification 48 of 48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, cli-check 13 of 13; **cli-conversation: every turn builds, and the world evaluator fails all 24 worlds** (finding A2) | `third_party/ai_agent_debugging/scratch/cp0-baseline-20261030/frozen-cpA-baseline` |
| the approved two-storey home's journey, each change built as said | world 5061379996908704920 -> 9790257410342765935 -> (explain) -> 5061379996908704920: as protected | `third_party/ai_agent_debugging/scratch/spaces/protected-20261030-204258/journey.txt` |
| the same journey with proposals | 5061379996908704920 -> proposed, unchanged -> approved 9790257410342765935 -> (explain) -> taken back 5061379996908704920 | `third_party/ai_agent_debugging/scratch/spaces/protected-20261030-204258/journey-approved.txt` |
| the first brief's house | 289 pieces, 2741946145332477304: as protected | `third_party/ai_agent_debugging/scratch/spaces/protected-20261030-204258/first-brief.txt` |
| the owner's second brief (the live answer of 15:39) and the budget journey | the duplex is estimated at INR 4,563,236, over the 45 lakh by INR 63,236, so every plain "approve" is refused as over the budget; "add one more floor" is refused for the support (A1); the world never changes (hash 4573337749703259679 on every turn) | `third_party/ai_agent_debugging/scratch/budget/cli-20261030-204309` |

Finding A2: the world evaluator's "every_entity_traces_to_a_part" fails on every world of `qa/tools/cli-conversation.ps1`
because the assumed water, drainage and electricity pieces name no part ("pieces under no part: Water supply (assumed),
... Water supply pipe 1 (20 mm) ..."). Every run of that script passed 24 of 24 up to 24 Oct 18:58
(`docs/results/cycle-1/week-5/cli-conversation-20261024-185852`); the run of 30 Oct 11:14, before any edit that day, fails
24 of 24 - so it broke with the work of 27 and 28 Oct (the inside of the home), approved on 29 Oct. It was not seen because
the script exits 0 whatever its evaluator finds, the chain does not run the frozen scripts, and the record of 30 Oct
11:13 read the exit code (mistake 107).

### Callers, data and tests (inventory by a read-only search of the tree, 20:37 to 20:47; the points used below were checked in the code)

- **Every writer of the world without an approval**, in the app: the template path (`BeginCreation` 793 to 811:
  `NewWorld` and synthesis at once, before any guard - "make me a stool" would replace an approved house; finding A3);
  `BuildFromUnderstanding` (previews, the milestone, the final answer); the change words of a thing with no understanding
  (`SayImpl` 1273, `Kernel->submit`); an instruction in data form (`ApplyInstruction`, a sentence starting "{");
  take back and put back. Loading a saved world, a saved understanding or the recovery file replaces the world too
  (the game mode's and the tests' entry points). In the command line: `create`, `modify`, `build`, `amend` (file tools)
  and `converse`, which builds its first world before reading a turn (741 to 744).
- **Proposals are tested only by `qa/tests/unit/outcome_contract_tests.cpp` Q5 to Q13.** Every in-engine test runs with
  every proposal approved as made (`GIsAutomationTesting`), and none turns that off; approval exists only as typed words
  (no button). Finding A4.
- **Data read at run time** (each with its file and the code that reads it): the knowledge pack
  `backend/assets/knowledge/dwelling-candidates-20260913` (`NEXA_KNOWLEDGE_PACK`), the requirements pack, the brief
  vocabulary, the word definitions, the rates (`backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json`), the answer
  cache `builds/cache/answers` (`NEXA_ANSWER_CACHE=off` turns it off - the way to a live-model run), the learned words,
  the taught phrases, the ask-decider record and parameters, the layout model (`NEXA_LAYOUT_MODEL`: shadow by default), the
  local model's settings, the recovery file. `NEXA_LOG_DIR` moves the `builds` folders with the logs.
- **Fixed lists and rankings that decide meaning or placement** (to be replaced by checkpoints D and G, each with
  file:line in the inventory): the first words of a request to make, the kind remarks, "a/an/another/new" as another
  thing, the new-house words, the assent and refusal words, the approve and reject words, the room purposes
  (`backend/libs/planning/include/nexa/planning/vocabulary.hpp` 170 to 183), "a place to live in", the floor ranking
  (`floorsByUse`), the rooms assumed (`backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` 165 to
  193), the structure "rcc_frame" assumed for pricing.

### What checkpoint A leaves for the others

| finding | goes to |
|---|---|
| the first brief built and made active with no approval; the template path replaces any house; the milestone and the previews write the world | C (with B's state) |
| A1, a floor added stands on nothing | H (approval re-validates) and the floor operation itself, before C's app proof |
| A2, assumed services name no part; the conversation script exits 0 on a failed world | the services' origins, and the script's exit, in the first slice (a protected script must fail when its check fails) |
| A3 (template path), A4 (no in-engine proposal test) | C and J |
| "within budget" on an incomplete estimate; plinth area only; Odisha and UP for any place | F and E |
| "1 kitchen", "separate toilet", "store beside kitchen"; fixed lists | D and G |

Checkpoint A was read and run from 20:31 to 20:55; no product code was changed.

## B. The active design apart from any draft (2026-10-30, from 20:55)

What was written, one place for the app and the command line
(`backend/libs/revision/include/nexa/revision/proposal.hpp`):

- `ActiveDesign` - the approved version that stands and the world's content hash as it stands (`activeDesignOf`); before
  anything is approved there is none (version 0).
- A draft (`Proposal`) now carries its base version AND the world's hash when it was made (`base_hash`); whether it is a
  whole design or a change (`new_design`); what it asks for, one typed operation per sentence (`ProposedOperation`: verb,
  part, measure, size in metres, whether NEXA assumed something, the person's words); what NEXA assumed in its plan; and
  what the checks of a build said (`ProposalValidation`: admitted, the gate's scope, the admission's notes).
- Stale is now the version OR the world: `isStale`, and `approvalBlocked` refuses a draft whose world changed since it was
  priced, on the same version ("What stands on screen has changed since that proposal was priced ..."). Before, only the
  version was compared, so a change to the world that made no revision (a sentence on a thing with no understanding, a
  reload) let an old draft through.
- Callers pass the world's hash: the app (`ProposeFromAmended`, `AnswerProposal`), the command line (`cmdConverse`).

Checked (`qa/tests/unit/active_design_tests.cpp`, a new suite, `unit_active_design`; run of 20:52 to 21:02, targets
built at two compiles, log `third_party/ai_agent_debugging/logs/build/targets-20261030-205222.log`): every check passes -
B0 no active design before an approval, then the approved version and the world as it stands; B1 a draft names its base
version and world, its operation ("change First Floor height 3.5 m", the person's words), the checks and NEXA's
assumptions, and the world is unchanged by it; B2 words said to an open draft add a second operation on the same base; B3
(a control) the same version with one piece renamed behind the draft is refused as stale, and with the world put back it
is not; B4 a rejected draft builds nothing.

Finding A1 in the same slice: a floor added on top now stands on what the floor below it stands on
(`backend/libs/application/include/nexa/application/understanding_amendment.hpp` `addFloorsOnTop`). The run of 20:52 shows
the support chain no longer refused, and one more cause behind it: the new way up was named "staircase to the Second
Floor", and NEXA reads a name by its last word, so it was taken for a fourth floor ("the request asks for 3 stacked
levels and the answer has 4"). It is now named with its own kind last ("Second Floor staircase").

The run after both fixes (21:03 to 21:13, log `third_party/ai_agent_debugging/logs/build/targets-20261030-210324.log`;
the suites' own output in `builds/windows-x64/release/Testing/Temporary/LastTest.log`): `unit_relation_amendment`,
`unit_outcome_contract` and `unit_active_design` pass, 0 failed checks. In `unit_outcome_contract` Q5 (a floor added to the
frozen two-storey home, proposed and priced, nothing built) now passes, and with it the checks that stood behind it and
had never run: Q6 to Q10, Q13, Q7b (the size asked of an open proposal, planned, not built), Q9b (the approval says what
each sentence did). Checkpoint B and finding A1 are closed by this run; the app has not been run on them yet (that is
checkpoint I).

## C. The first brief through the same approval (design, written before the code, 2026-10-30 21:05)

The decisions, each with its reason:

1. **A whole design is a proposal like a change** (`proposeDesign`, beside `proposeChange`): planned and admitted as a
   final build is, priced, with its base version (0 when nothing is approved) and the world's hash (an empty world, or the
   approved house), and NOT built. Approving it builds it and makes it the active design. Reason: the ruling - "NEXA must
   not construct or replace the active house until I approve that proposal and its budget".
2. **Its checks run on a trial world, never the one on screen**: the plan is built into a world of its own in memory,
   and the same checks a built house gets (the rooms asked for, the plot, a room inside a room) are measured on that
   trial world's pieces, worded "planned", not "stand". Reason: the proposal must show "the requested rooms, site
   constraints and cost estimate", and a check of a plan that measures nothing would repeat mistake 84 (a count called a
   verification).
3. **While the model works, the sketch is drawn as glass over the world, not into it**: the previews and the sizes
   milestone no longer write the world; they are drawn as the proposals are, so the world stays empty (or the approved
   house) until "approve". Reason: the ruling's proof - "the world remains empty or remains the previous approved world
   until approval" - and the owner's ruling of 19 Oct that a person sees the thing take shape while the model works.
4. **A request for a different thing while a house stands** (the template path: "make me a wooden stool") is a proposal
   too, and says that approving it replaces the house that stands; nothing is replaced before. Reason: finding A3, and
   "start a different house only when I clearly ask for a new one".
5. **The command line does the same** (`nexa converse` starts with the first design proposed, unless the test switch
   approves every proposal as made), so what the scripts prove is what the app does (the audit of 14 Oct).
6. **A price that is not complete is never "within budget"**: the budget line says the priced part, under or over, and
   that the estimate does not show the design fits; an approval of a design with a preliminary price says the cost
   approval is pending. Reason: the ruling's answers 2 and 13 (checkpoint F does the rest: quantities and local rates).

### C, as written (21:15 to 21:31)

- `backend/libs/revision/include/nexa/revision/proposal.hpp`: `TrialWorld` and `trialBuild` (a plan built into a world of
  its own in memory); `proposeDesign` (a whole design proposed on what stands - nothing approved, or the house it would
  replace - with its trial world, its estimate, and the words that change it); `proposalSummary` and `proposalCostLines`
  say a whole design's estimate, never "more" or "less" of a house not built.
- `backend/libs/revision/include/nexa/revision/cost_estimate.hpp` `budgetWords`: an incomplete price says "the parts priced
  come to X, Y under it; the estimate is preliminary (not everything is priced), so it does not show the design fits".
- `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`: `planned_only` - the checks measured on a trial world
  say "planned" and "would", never "stand"; a whole design's reply is composed as a built one's (what was asked, the brief
  as read, what NEXA assumed, the checks on its plan, its cost) under "proposed, not built", with "nothing on screen was
  built: it is as it was before the request (checked)" and "Now: nothing is built yet; the proposal waits ..."; its
  approval says "approved and built: now version N"; a dropped first design costs nothing.
- `backend/cli/nexa_cli.cpp` `cmdConverse`: the first design is proposed (the world stays empty); words change it, "approve"
  builds it and starts the history, "reject" drops it; the test switch builds it at once, as before.
- The app (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`): while the
  model works its passes are drawn as a sketch of glass (`ShowSketchOverlay`), never written into the world; the sizes
  milestone no longer builds; the final answer becomes a proposal (`ProposeNewDesign`), drawn as glass and framed by the
  game mode (`frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp`); words said to it re-plan it
  (`ProposeFromAmended`); "approve" builds it whole in one step and makes it the active design, and what stood comes back
  if the build stops (`ApproveNewDesign`); "reject" leaves what stood, with what NEXA understood of it; a request for
  another thing while a design stands is not started in its place unless the words ask for a new one (finding A3; a
  thing made from a template, a stool, is still built at once when nothing approved stands - labelled, not changed).

### C, checked so far

- Native (21:22 to 21:27, log `third_party/ai_agent_debugging/logs/build/targets-20261030-212232.log`): `unit_active_design`
  C1 to C5 pass - proposed on nothing approved and an empty world, its plan built apart from the world and priced, the
  world still empty; its reply says what would be built, checked on its plan, and that nothing is built; words change it,
  still nothing built; approved, it is built and becomes the active design, piece for piece the house that was checked
  (C4); an earlier draft is stale once a design stands. `unit_outcome_contract` passes, with Q3b (an incomplete price is
  never "within" the budget).
- The command line (21:27 to 21:29, the runner with `-Label cpC`): the six frozen scripts as in the baseline (72 of 72, 48
  of 48, 138 of 138, 48 of 48, 13 of 13; cli-conversation's 24 world failures, A2, unchanged); the approved home's journey
  with proposals now opens on an empty world (hash 7666821461829363656, 0 pieces), "approve" builds it to the protected
  5061379996908704920, the change proposed leaves it, approved gives 9790257410342765935, taken back 5061379996908704920;
  the first brief proposed, and its plain "approve" refused because its price (INR 3,413,922) is over its 30 lakh - a
  correct refusal my script did not expect, now followed by "approve over budget"; the owner's second brief proposed on an
  empty world, "approve over budget" builds the 380 pieces of the baseline's direct build (4573337749703259679), and a
  floor added on top builds (380 to 408 pieces: finding A1 fixed on a second house); take back restores the hash.
- The app (the Studio built at 21:36, exit 0; the owner's exact example brief, then the journey's sentences with "approve"
  first; 21:36 to 21:42; logs `third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-213732.log` and
  `third_party/ai_agent_debugging/logs/app/budget-journey-1920x1080-20261030-213943.log`, pictures
  `third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1200x572-20261030-213732/` and
  `third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1920x1080-20261030-213943/`). A cached replay: the
  model's six answers came from disk ("0 asked of the model"); every other step ran as it does for the owner. The brief
  became proposal #1 "on no approved design - 349 pieces planned, built apart from the world; estimated INR 2,291,238
  (22.91 lakh) (preliminary); nothing built", drawn as green glass and framed, the timeline at 0.00 s (picture
  conversation-0); its reply: what was asked, what NEXA assumed, "1 hall asked ("1 hall"), 1 planned", "3 bedrooms asked,
  3 planned", "parts of the house would reach past the plot", "349 pieces planned, built apart from what is on screen",
  "nothing on screen was built: it is as it was before the request (checked)", the price "preliminary ... so it does not
  show the design fits", "Now: nothing is built yet; the proposal waits". "approve" built it - version 1, 349 pieces
  (conversation-1, solid, "approved and built: now version 1"); the change journey then ran as before on that same house
  (version 1 -> 2 -> 3, the reject leaving the hash, take back restoring version 2's hash exactly, the stale approval
  refused). Both sizes give the same hashes at every step; the pictures said "1920x1080" are 1840 x 980.

Still open in C: a thing made from a template (a stool) is built at once when no design stands (it never replaces one);
the approval's first line says "priced on no approved design" where it should say "made when no design was approved";
no in-engine test holds the first design's proposal yet (finding A4 - checkpoint J); the run above is a replay of kept
answers, and the live-model run is checkpoint I.

## D. Brief facts and room programme (2026-10-30, from 21:45)

The owner's words for D (`docs/baseline/OWNER-RULING-2026-10-30-2030-WORD-FOR-WORD.md`, written into the repo at 22:00 so
data can cite it): "Parse the exact example into typed facts with original words and provenance: occupants, budget, plot
dimensions/units, rooms/counts, toilet separation, store adjacency, road and facing. Add tests that fail if any requested
fact is lost or silently changed."

### What the exact example read before any change (21:49, the CLI built at 21:26, this machine's learned words)

`nexa brief "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store
beside kitchen"` (output kept in `third_party/ai_agent_debugging/scratch/active-design/d-baseline/brief-before.txt`): for 4
people; INR 3,000,000 (currency taken as INR); a site 60 by 30 feet (18.29 m by 9.14 m); 1 hall (a document's meaning); 3
bedrooms (the model's). Not read: "1 kitchen" ("NEXA has not learned what this word means yet"), "separate toilet" and
"store beside kitchen" (no number, so no reading of any kind); "kitchen" and "separate" listed to learn. Found by reading
the code behind it (`backend/libs/application/include/nexa/application/brief.hpp`):

- D1. Only phrases with a number were read; a room named without one was never counted, and no word between two rooms was
  read at all.
- D2. "store" was silently read as "storey": the reader takes a word one letter off a learned word of five letters or more
  (`LearnedWords::find`), this machine learned "storey", and nothing in the reply ever said a word was read as another (the
  vocabulary held the words "read as" and no line used them). Had the person written "2 store", it would have been two
  storeys.
- D3. A word read through that rule took its kind from the person's slip ("2 bedrom" counted two "bedrom"), not from the
  word it was read as.
- D4. Nothing the brief said besides rooms and floors was kept: the money, the plot and the people were read again from the
  sentence wherever wanted, and never saved with the design.

### D, as written (21:55 to 22:13)

- Data. `backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json`: "kitchen" and "store" (with "store room" as
  its other name) by the Model Building Bye-Laws 2016 (the copy fetched 22 Oct, SHA-256 40dfd3fd...a3174, the same source as
  the requirements pack; quotes from PDF page 70, 4.4.2 and 4.4.3, the store room's rules at 4.8, page 72), each called
  reference material, not the site's rules (answer 3); "toilet" by the owner's answer 6, a source of its own whose `by` is
  "person". `backend/assets/knowledge/vocabulary/brief-vocabulary-v1.json` `relations`: "beside", "next to", "adjacent to",
  "adjacent", "near" mean `adjacent_to` (near; a shared wall not asked - answer 7); "shares a wall with", "sharing a wall
  with", "attached to", "attached" mean `attached_to` with a shared wall (answer 7); "inside", "within" mean `contains`
  with the holding room first; "above", "on top of" mean `above`; "below", "beneath", "underneath" mean `below` (answer
  12); "separate" denies `contains` - a room of its own (answer 6). Each names one of the knowledge layer's stored relations
  (`backend/libs/knowledge/include/nexa/knowledge/relations.hpp`); the reader refuses a vocabulary that names any other.
  The dictionary senses beside them are Wiktionary's, fetched 2026-10-30 with each file's SHA-256. "Accessible through"
  (answer 12) has no stored relation, so it is not listed and is said as not understood - written in the data as such.
- Reader (`brief.hpp`). The relation phrases are found first, longest first. A room named in the singular with no number
  is one of it, and the line says "(one: named once, with no number)"; in the plural with no number, "how many is not said,
  and NEXA does not guess it". A room already counted is the same room named again ("store beside kitchen" after "1
  kitchen"). Between two rooms of one clause, a relation phrase becomes a typed relation; any other word of its own there
  is said as not understood; a relation word in a clause that names a room but gives it no other is said; one about the
  land ("a plot adjacent to the road") is left as it was. Only kinds the design reads as rooms (data:
  `design_reads_it_as`) are counted or paired. D2: every line read through a slip now says `"bedrom" read as "bedroom"`;
  D3: the kind is the word's it was read as.
- Typed record (`backend/libs/knowledge/include/nexa/knowledge/graph.hpp`): `BriefSpace::count_basis`; `BriefRelation`
  (the stored predicate, the two kinds in its direction, denied, shared wall, the person's words, the relation words, whose
  meaning and their words, the line); `BriefFact` (every other thing read: role, the person's words, the word whose meaning
  placed it and who gave it, count, amount and currency with why a currency was taken, the size as said and in metres, the
  unit's words, a road's side, the way it faces). Saved with the understanding and read back. `empty()` still means
  "nothing asked of the design", so a brief of facts alone plans as before (level_completion 14).
- `backend/libs/application/include/nexa/application/brief_programme.hpp` fills all three; the planner's ask says why a
  count no number gave is what it is (`planning_service.hpp`).
- The account (`backend/libs/revision/include/nexa/revision/outcome_contract.hpp`): each relation is a visible assumption
  with the owner's words it rests on; each is checked on the pieces - a room of its own is placed inside no other; a shared
  wall is two rooms at most the layout's own partition (0.12 m, `planning/band_layout.hpp`) apart along a side they have
  more than a partition's length of in common; inside is the plan's placement; above and below by height. "Beside" is
  passed when the rooms share a wall; otherwise their distance is said and the check is "not checked", because NEXA has no
  measure of near and does not yet place rooms by it (checkpoint G).

### D, checked

- Native, slice by slice at two compiles (logs `third_party/ai_agent_debugging/logs/build/targets-20261030-221351.log`,
  `targets-20261030-221855.log`, `targets-20261030-222434.log`, `targets-20261030-223358.log`; the programs' own output
  `third_party/ai_agent_debugging/logs/build/d-suites-20261030-223311/`). `unit_brief` 97 of 97 and 13 of 13 controls:
  X1 reads every fact of the exact example typed with the person's words, and nothing else (no road, no facing, no
  storeys, nothing not understood); X5's ten mutations each go red - the definitions not loaded, "1 kitchen" dropped,
  "separate" dropped, "beside" made "inside", "shares a wall with" for "beside", 2 bedrooms, a budget with no scale, metres
  for feet, 5 people, a road said; X4 the typed record read back from the saved understanding equal to what was saved; Y1
  to Y8 the general cases (a plural with no number said, a room named again the same room, "store room" one name, "inside"
  the stored contains, other words between two rooms said, a relation word with no two rooms said and one about the land
  left alone, "2 separate toilets", grammar alone between two rooms, a vocabulary naming a relation the knowledge layer
  does not store refused). `unit_outcome_contract` 79 of 79: X0 to X5, the exact example on the saved answer of the first
  brief, planned, admitted and built - 1 kitchen, 1 hall (the Living Room), 3 bedrooms, 1 toilet ("separate toilet") and 1
  store ("store beside kitchen") each stand; "the Toilet is placed inside no other room (measured on the built pieces)";
  "the Store and the Kitchen are 4.45 m apart (measured on the built pieces); NEXA has no measure of how near is near, and
  does not yet place rooms by it, so this is not checked"; each word's meaning said with whose it is. `unit_level_completion`,
  `unit_active_design` and `unit_no_domain_literals` pass.
- D5, found by that test: a kind of room the answer did not have (the toilet, the store) was added by completion
  connected to nothing, the understanding failed its own check, the builder's "the floor stands on" could then not be
  taken, and the house was refused ("3 of 16 parts are connected to nothing: toilet, store, ground_floor"). Fixed in
  `backend/libs/application/include/nexa/application/completion.hpp` `completeSpaces`: the room is put on the only
  storey when there is one, else where the answer hangs its own rooms, and the line says where.
- This machine, the CLI rebuilt at 22:33 (`third_party/ai_agent_debugging/scratch/active-design/d-baseline/brief-after.txt`):
  the exact example reads, with the words this machine learned, as for 4 people; INR 3,000,000 (currency taken as INR);
  a site 60 by 30 feet; 1 kitchen; 1 hall; 3 bedrooms; 1 toilet (one: named once, with no number); 1 store (the same);
  the store beside the kitchen (near it; a shared wall not asked); the toilet as a room of its own, which no other room
  holds - nothing not understood, no word left to learn.
- The command line, everything as before (22:34 to 22:36, the runner with `-Label cpD`, compared with the cpC run of 21:28
  by `third_party/ai_agent_debugging/scratch/active-design/compare-journeys.py`): the six frozen scripts 72 of 72, 48 of 48,
  138 of 138, 48 of 48, 13 of 13, and cli-conversation's 24 world-evaluator failures (A2) unchanged; the protected journeys'
  hashes identical step by step (5061379996908704920, 9790257410342765935, 7666821461829363656, 2741946145332477304 - the
  first brief approved over its budget now builds the protected 2741946145332477304, the step added to that script after
  the cpC run); the second-brief and budget journeys identical turn by turn. (Correction to C, checked above: the 380 to
  408 pieces of "a floor added on top" came from the budget journey's script, which starts from the second brief's live
  answer, not from the second-brief script.)
- The app (the Studio built at 22:48 - the first try at 22:40 stopped on mistake 111 - then the owner's exact example and
  the journey, 22:48 to 22:54; logs `third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-224948.log`
  and `third_party/ai_agent_debugging/logs/app/budget-journey-1920x1080-20261030-225203.log`, the replies read out to
  `third_party/ai_agent_debugging/logs/app/budget-journey-1200x572-20261030-224948.replies.txt`, pictures
  `third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1200x572-20261030-224948/` and
  `third_party/ai_agent_debugging/pictures/live-verify/budget-journey-1920x1080-20261030-225203/`, taken at 1200 x 572
  and 1840 x 980). A cached replay: "0 asked of the model; 261 answers on disk". The brief's proposal says under
  Requested every fact read (4 people; INR 3,000,000, currency taken as INR; the site 60 by 30 feet; 1 kitchen, 1 hall, 3
  bedrooms; 1 toilet and 1 store, each "one: named once, with no number"; the store beside the kitchen; the toilet as a room
  of its own); under Assumed whose meaning each word is (the bye-laws for kitchen and store, L&T for hall, NEXA's model for
  "bedrooms", not checked by a person, the owner's ruling for toilet); under Verified "1 toilet asked ("separate toilet"),
  1 planned: Toilet", "1 store asked ("store beside kitchen"), 1 planned: Store", "the Toilet would be placed inside no
  other room", "not checked: ... the Store and the Kitchen are 5.85 m apart ...", "nothing on screen was built"; the
  pictures (conversation-0) show the glass proposal at 0.00 s. "approve" built version 1, 349 pieces (conversation-1,
  solid, 10.50 s), with the same checks said of what stands. The house the model answered already held a toilet and a
  store, so the pieces are those of the run of 21:36; what changed is that the brief now asks for them and checks them.
- Found by reading those replies twice, and fixed after the run (native suites pass at 22:57, log
  `third_party/ai_agent_debugging/logs/build/targets-20261030-225721.log`; in the app at the next Studio build, not yet):
  the line "the rest of what it read is not used yet ... does not check the design against them" stood beside the plot
  held against the house and the money against the price - it now names those two; "1 store (store room) (one: named
  once, with no number)" is one bracket. The phrase "the toilet a room of its own" was read as broken English and is now
  "the toilet as a room of its own, which no other room holds" (data).
- Still open after D, said in the account and not hidden: the store stands 5.85 m from the kitchen in the app (4.45 m on
  the saved answer in the test) - G places rooms by the brief's relations; parts of the house reach past the plot (the
  walls 12.44 m by 9.39 m on a plot of 18.29 m by 9.14 m, said as "NOT" in the reply) - G's fit; whether the toilet holds
  bathing is not asked yet (answer 6: a simple choice if it changes the design or cost - G and F); "accessible through" has
  no stored relation. Seen in the same run and belonging to later checkpoints: GST at 18% is still added to the price
  (F), "this change: nothing more by these rates" is still said of an added bedroom (F, answer 1), the rates are
  Odisha's while nobody said where the house is (E), and the doors are held against the UK's Approved Document M (E:
  a document of another country is not a rule here).

## E. Location-aware evidence (2026-10-30, from 23:20; mistake 112: D's report ended a turn, and E began only when the owner asked)

The owner's words for E: "Resolve local jurisdiction before claiming compliance or using local rates. Search official
sources, record issuer/title/date/page/URL/hash/applicability and exact relevant passages. Verify extracted numbers against
the source page. Missing, outdated or inapplicable sources remain unresolved." With answer 2: "Add a simple location field or
ask for the city once. Until it is known, build a draft if possible but mark local price and code checks unresolved," and
answer 3: "Model Building Bye-Laws are reference material, not automatically the legal rules for the site."

### What stood before E (read in the code and the app run of 22:49)

- E1. Nothing knew where the house is. `EstimateContext::place_said` existed and nothing set it; the rates (Odisha Works
  Department, 30 Jan 2024) priced every house, said only "you did not say where it is built".
- E2. The size rules NEXA holds against a design (`backend/libs/application/include/nexa/application/sourced_sizes.hpp`) are
  the requirements pack's six: all from the UK's Approved Documents A and M, each source saying "jurisdiction: England". They
  were applied to every house, wherever it is; the app's reply for the owner's example said "flagged: 2 sizes held against
  the documents NEXA read (Door clear width 0.9 m (meets at least 0.85 m, the rule for any door (Approved Document M Volume
  1, page 40)) ...)". The pack's Model Building Bye-Laws give no size rule. No protected journey had a size changed by a
  document ("so NEXA made it" appears in none of their replies), so the rules had only ever said "meets".

### E, as written (23:20 to 23:39)

- Data: `backend/assets/knowledge/vocabulary/places-v1.json` - India's 36 states and union territories as the Government's
  own web directory lists them (National Informatics Centre, `https://igod.gov.in/sg/states`, served from
  `https://www.india.gov.in/directory/web-directory`, fetched 2026-10-30 18:00 UTC, SHA-256 6357ba9c...1822, the page kept in
  `builds/knowledge-sources/fetched-states-20261030/igod-sg-states.html`; the Know India portal's host did not resolve and the
  Legislative Department's page builds its links in script), and England, the place the Approved Documents say they are
  for. `kPlacesFile` in `backend/libs/knowledge/include/nexa/knowledge/pack_location.hpp`.
- `backend/libs/application/include/nexa/application/place.hpp`: the places read; a listed place found in a sentence, in
  whole words, the longest first, with a town said just before it kept in the words; a document's own jurisdiction read
  from its notes; whether a source applies - the place itself or its country (applies), a model for rules (reference), another
  place (not here), no place said (unknown).
- The brief: a listed place is read as where it is built (never a word to learn) and said ("where it is built: Odisha,
  India"); kept on the typed record (`BriefPlace` in `graph.hpp`, saved and read back); the planner's re-reading of the brief
  keeps a place said later.
- Rules: `sizeRules` gives each rule its source's jurisdiction; `checkAgainstSources` holds a rule against a design only where
  it applies - otherwise `NotForThisPlace`, with why, and it sizes nothing and is said as nothing met; the reply's "no
  building rule was checked" now says why: nobody said where it is built, or NEXA has no rules of that place.
- Price: `estimateCost` sets the rate book's own place against where it is built; the estimate is complete only where the
  rates are the place's own, and otherwise says "local price unresolved: you did not say where it is built, and these are
  the only official rates NEXA has - Odisha, India's - used as a draft", or "these are Odisha, India's rates, not Kerala's
  ... a draft"; so "within budget" can never come from another place's rates.
- The question, asked once: the first proposal of a design, while nobody has said, ends "Where will it be built? Say the town
  and the state: the price and the building rules depend on it, and until then the price is a draft and no local rule is
  checked."
- The answer, in the CLI (`backend/cli/nexa_cli.cpp` `cmdConverse`) and the app (`NexaProjectionSubsystem.cpp`
  `AnswerPlace`): words that name a listed place and ask for no change (`placeAnswer` in `brief_programme.hpp`: the amendment
  reader, on a copy, applies nothing). On the open first design, it is planned and priced again for the place - a proposal,
  nothing built. On the design that stands, it is written into every kept version (`RevisionHistory::noteOnEvery`: a fact
  about the thing, no version, plan or world changes) and priced again - only when the place's rules size nothing that
  stands differently; when they would, NEXA says so and sets nothing.

### E, checked

- Native (log `third_party/ai_agent_debugging/logs/build/targets-20261030-233948.log`, then `targets-20261030-234556.log` and
  `targets-20261030-235102.log` after two wording fixes): `unit_brief` 105 of 105 (Z1 to Z8: the 36 of India's list with
  their source; a listed place read with its country and never a word to learn; a town kept in the words; "Tamil Nadu"
  read whole; no place said, none assumed - the owner's exact example names none; the line and the typed record; a
  document's jurisdiction from its own notes; applies, reference, not here, unknown); `unit_outcome_contract` 86 of 86
  (E1 to E4: the price with no place says "local price unresolved"; Odisha's rates apply in Odisha; Kerala's price is a
  draft and never complete; with nothing left out of the book, the place alone decides complete; X6: the exact example's
  reply says no building rule was checked because nobody said where; X7: "Bhubaneswar, Odisha" said to it is the place, "add
  a bedroom" is not); `unit_sourced_sizes` 24 of 24 (R1 to R6 now at a house in England, where the test rules are the rule;
  R9: no place said, a breaking rule sizes nothing - the foundation stays 0.12 m - and why is kept; R10: an English rule in
  Odisha sizes nothing, "a rule of England, not of Odisha"; R11: a model for rules is reference only; R9b: the same rule in
  England sets 0.15 m, so the place is what held it back); `unit_active_design` 18 of 18 (C2b: the first proposal asks where
  it is built and its price says the local price is unresolved; C2c: with the place said, nothing is asked);
  `unit_level_completion` and `unit_no_domain_literals` pass.
- The command line, the owner's exact example from the understanding the app saved at 22:50 (script
  `third_party/ai_agent_debugging/scratch/active-design/cli-place-journey.ps1`, output
  `third_party/ai_agent_debugging/scratch/active-design/place-20261030-235333/converse.txt`): the brief - a proposal, 0 pieces,
  "local price unresolved: you did not say where it is built, and these are the only official rates NEXA has - Odisha's -
  used as a draft", ending "Where will it be built? Say the town and the state ..."; "Bhubaneswar, Odisha" - "where it is
  built: Odisha, India - the proposal is planned and priced again for that place", the unresolved line gone, still 0 pieces;
  "approve" - built, 349 pieces, "no building rule was checked: NEXA has no building rules of Odisha - the documents it has
  are another place's, or a model for rules only" (the UK door rule no longer shown as a check); "Kerala" - "where it is
  built: Kerala, India ("Kerala") - the price and the building rules are now for that place", "nothing changed (checked)",
  "local price unresolved: these are Odisha's rates, not Kerala's, and NEXA has no official rates of Kerala; a draft".
- Everything as before (the runner with `-Label cpE`, 23:53 to 23:55): the six frozen scripts 72, 48, 138, 48, 13 of 13 and
  cli-conversation's 24 (A2) unchanged; the protected journeys' hashes identical step by step; the second-brief and budget
  journeys identical turn by turn. Their replies' words changed where E meant them to (the rates line, the rules line).
- Found while reading those replies and fixed the same minute: the price said "Odisha, India's rates" (now "Odisha's"); a
  place answered after approval was labelled "Kerala (a question)", and the place said to the proposal was not said under
  Requested (both now say "where it is built: ...").
- The app (the Studio built at 00:06 - the try at 23:59 stopped on mistake 113 - then the owner's exact example, "Bhubaneswar,
  Odisha", "approve", "Kerala", "explain", 00:06 to 00:11; script `third_party/ai_agent_debugging/scratch/active-design/
  pictures-place-journey.ps1`; logs `third_party/ai_agent_debugging/logs/app/place-journey-1200x572-20261031-000815.log` and
  `third_party/ai_agent_debugging/logs/app/place-journey-1920x1080-20261031-000945.log`, replies read out beside the first;
  pictures `third_party/ai_agent_debugging/pictures/live-verify/place-journey-1200x572-20261031-000815/` and
  `third_party/ai_agent_debugging/pictures/live-verify/place-journey-1920x1080-20261031-000945/`). A cached replay ("0 asked of
  the model"). The same replies as the command line, turn by turn; the pictures: the brief's glass proposal at 0.00 s with
  "Where will it be built? Say the town and the state ..." at the end of its reply (conversation-0); after "Bhubaneswar,
  Odisha" still glass at 0.00 s, the unresolved line and the question gone (conversation-1); after "Kerala" the built house,
  "Where it is built: Kerala, India. Nothing in the design changes", "local price unresolved: these are Odisha's rates, not
  Kerala's ..." (conversation-3, 1840 x 980). The app's log says each: "NexaPlace: ... read as Odisha, India, on the proposed
  design" and "... on the design that stands".
- Not done in E, and said: NEXA has no building rules of any Indian state on this machine - Odisha's own rules (the
  development authorities' planning and building standards) are not yet fetched and read, so a house in Odisha is said as
  checked against no rule; the GST line still comes from another state's order (F); a town is kept as said and not matched
  to its state when the state is not said.

## F. Estimate correctness (2026-10-31, from 00:12)

The owner's words: "Keep rough area estimates labelled preliminary. For approval-ready cost, derive quantity takeoffs from the
proposed plan and map them to dated local rate items and material/quality assumptions. Separate base work, services,
equipment, tax, fees and contingency. Do not apply a tax rate from another jurisdiction as universal. Make incomplete estimates
block a claim that the budget is satisfied." With answer 1: "Do not say a room or roof change costs nothing just because a
plinth-area rate does not change."

### What stood before F (the app run of 00:06, and the code)

- F1. GST at 18% was added to every price; the rate is from the Uttar Pradesh Public Works Department's order of 26 Oct 2023
  (`uppwd-dsr-2023-adoption` in `backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json`), while the rates are
  Odisha's and the Odisha memo itself says only "Prevailing GST on work proper is to be added extra to arrive the total
  project cost."
- F2. The price had two parts, the plinth-area cost and the tax, and a list of three things left out; no parts as the owner
  named them, no quantities.
- F3. A change that keeps the plinth area was said as "this change: nothing more by these rates", and its summary as
  "estimated INR 0 more".

### F, as written (00:06 to 00:12)

- Data (`plinth-area-rates-v1.json`): the six parts of a price as the owner named them (`categories`, citing the ruling),
  each left-out item of the Odisha memo with its part (services: E.I., P.H.; fees: centages), the part the plinth-area rate
  prices (`prices: base_work`), the tax's part and what the memo says of the tax (`rates_say`).
- `backend/libs/revision/include/nexa/revision/cost_estimate.hpp`: the tax is added only where its own source is the rule
  (the same test as E's: the order's place, Uttar Pradesh, against where it is built); elsewhere it is "not priced", with
  the memo's words and why. The price is in six parts (`CostPart`), each priced from a named source or said as not priced
  and why - equipment and contingency are not priced by any source NEXA has, and NEXA does not make a percentage up. The
  quantities a bill of quantities is made from are taken off the plan's own pieces, by the plan's own layers
  (`quantityTakeoff`), and given under "explain" with the plain statement that a bill of quantities is priced with the
  place's own schedule of rates, which NEXA does not have, so the price is a rough estimate by plinth area. With anything
  not priced the estimate is incomplete, so the budget line says "preliminary ... does not show the design fits".
- `backend/libs/revision/include/nexa/revision/proposal.hpp`: a change the rates cannot see is "this change: not priced -
  the rates price a building by its plinth area, which this change keeps at N m2, so they cannot see it; a bill of
  quantities would, and NEXA has no schedule of rates of the place to price one", "the total stays X, without this change in
  it"; its summary "not priced by these rates (the plinth area does not change)".

### F, checked

- Native (log `third_party/ai_agent_debugging/logs/build/targets-20261031-001216.log`): `unit_outcome_contract` 90 of 90 -
  Q2 (no place said, so the Uttar Pradesh rate is not added; the price is the base work alone, in six parts, five not priced),
  F1 (the tax is added only where its source is the rule: 18% in Uttar Pradesh, none in Odisha or with no place, the memo's
  own words and why said), F2 (the six parts in the owner's order, each priced or said why not), F3 (the quantities taken
  off the plan, and "NEXA has none on this machine" under explain), F4 (a change the rates cannot see: "not priced", never
  "nothing more" or "INR 0"); E3b now on a book with nothing left out. The other five suites pass.
- The command line (`third_party/ai_agent_debugging/scratch/active-design/place-20261031-001807/converse.txt`): the approved
  house in Odisha: "estimated INR 1,941,727 (19.42 lakh) ... by the plinth area of 116.88 m2" (was 22.91 lakh with another
  state's GST), "incomplete: not priced - services (electrical installation (E.I.), water supply and sanitary installation
  (P.H.)), equipment, tax (GST), fees (centages ...), contingency", the budget line "preliminary ... does not show the design
  fits". Read as the owner reads it: "estimated X: X by the plinth area" said the sum twice - now "estimated X, the base work
  alone, by the plinth area of A m2".
- Not done in F, and said in the account: an approval-ready price needs a bill of quantities priced with the place's own
  schedule of rates; the quantities are taken off the plan, and no schedule of rates is on the machine (for Odisha, the
  Works Department's Schedule of Rates 2022, which the memo names, is not yet fetched and read).

## G. A generic constraint and layout solver (2026-10-31, from 00:19)

The owner's words: "Replace fixed room-order decisions with a shared constraint model. Hard requirements cannot be silently
sacrificed. Generate and compare alternatives against fit, accessibility, circulation, adjacency, applicable rules, cost and
user preferences; explain the selected tradeoffs." With answer 7 ("verify it in the built layout") and 16 ("verify plot
bounds").

### What stood before G

- G1. The layout (`backend/libs/planning/include/nexa/planning/band_layout.hpp` `levelBands`) puts each room in the emptier of
  two bands, largest first, and slices each band in that order: nothing keeps two rooms together, so "store beside kitchen"
  came out 5.85 m apart in the app (4.45 m in the test).
- G2. The plan size comes from the model's estimates (the largest length and width of the storeys, the foundation and the
  walls - `storey_planner.hpp`), here 40 by 30 feet, the plot's own size: the walls, the foundation and the roof's eaves then
  reach past the 9.14 m plot (the reply said "NOT: parts of the house would reach past the plot").
- G3. Which floor a room stands on in a home of two floors or more is a fixed order of purposes (`floorsByUse`, mistake 105).

### G, as written (00:19 to 00:30)

- The brief's relations reach the layout: `RequestConstraints::KeepTogether` (the names of each kind, a shared wall asked,
  the words) filled by the semantic planner from the typed relations whose stored predicate is adjacent or attached
  (`planning_service.hpp`); `RequestedSpace::beside` set by the provider for the first room answering to each
  (`storey_envelope.hpp` `spaceProgramme`), the two kept on one floor (after `floorsByUse`); `BandSpaceCase::beside` and
  `levelBands` lay a pair out as one unit - one band, one after the other, so the cut between them is the wall they share.
  A level with no such ask is laid out exactly as before (every room a unit of its own, the same order).
- The plot: `BriefRead::site_m` (the role that holds the thing, by the vocabulary's own flag, saved and read back);
  `WorldPlanningService::fitThePlot` measures the plan's pieces long side against long side - the services NEXA runs to the
  street and the sewer left aside - and when they reach past the plot makes the storeys', the foundation's and the walls'
  plan sizes nobody stated smaller by as much, plans once more, and says it ("plan size: A m by B m, to stand inside the plot
  you gave ...; it reached ..."); a size the person stated is never changed; a plan the smaller sizes break keeps the one
  before. The placement helpers it measures with moved from creation to planning (`plan_frames` in
  `backend/libs/planning/include/nexa/planning/plan.hpp`), since the application layer may not include creation; creation's
  names forward to them - one implementation (the dependency check: 305 files, 0 violations).

### G, checked

- The full native build and every suite (00:23 to 01:01, log `third_party/ai_agent_debugging/logs/build/native-20261031-002334.log`,
  two compiles at a time): 79 of 80 suites passed. `unit_outcome_contract` 91 of 91: X4 - the store and the kitchen of the
  owner's exact example, laid out one after the other in one band, share a wall, measured on the built pieces (passed, where
  they stood 4.45 m apart before G); X8 - the house built from it stands inside the plot (no line of it reaching past), and
  what NEXA made smaller for it is said. The one red suite, `unit_plain_words`: five words of my new account lines ("house",
  "room", "rooms", "wall") are building words, which the account must take from the vocabulary so it serves any kind of thing
  - now "the <thing> is held against it", "inside another <room word>", "share a side, a partition apart", "does not yet
  place <room words> by it"; the check then finds none (01:03).
- A protected fingerprint changed, on purpose, and here is why (the command-line runner with `-Label cpH`, 01:11 to 01:13,
  against cpD): the first brief's house ("Make a house for a family of 4 on a 60 by 30 feet plot beside the road, budget 30
  lakh") was protected at 2741946145332477304, 289 pieces - a house whose foundation reached 18.69 m by 9.54 m on its 18.29 m
  by 9.14 m plot, which its own reply said ("NOT: parts of the house ... reach past the plot you gave"). G makes it stand
  inside the plot: now 5278078780848653065, 287 pieces, "the House (17.58 m by 7.45 m) stands inside the plot you gave (18.29 m
  by 9.14 m)". The same for the journeys that start from a brief with a plot (the second brief's two, the budget journey).
  The journeys with no plot - the frozen home's two - are identical step by step, and the six frozen scripts give the same
  counts (72, 48, 138, 48, 13 of 13; cli-conversation's 24, A2). And with no GST of another state, the first brief's plain
  "approve" now builds it (INR 19.4 lakh against its 30 lakh), where before it was refused over the budget.
- Found by reading that run's first reply as the owner reads it (mistake 114): the windows' and doors' lines said twice, and
  the fit's own line cut off in "and 4 more" - fixed (01:15), with `X9` (each choice said once); rebuilt and 92 of 92 at
  01:20 (log `third_party/ai_agent_debugging/logs/build/targets-20261031-011528.log`).
- Not done in G, and said here: alternatives are not generated and compared yet (one layout is made, its relations and fit
  measured); which floor a room stands on in a home of two floors or more is still `floorsByUse`'s fixed order of purposes
  (mistake 105) - a pair asked to stand beside each other is now kept on one floor, nothing more.

## H. Atomic approval and construction (2026-10-31, from 01:03)

The owner's words: "Approval must match the proposal's exact base version/hash and proposal ID. Re-run validation before
applying. Apply via the existing change-by-diff path; roll back fully on failure. Rejected/stale proposals do not change the
house."

- Already in place (B and C, with their tests): `approvalBlocked` refuses an approval when the version or the world's hash is
  not the one the proposal was made on (`unit_active_design` B, C5; the CLI journeys' stale approval); a change is applied
  through `changeByDiff`, which plans and admits it anew and undoes a failure part-way as one (`unit_outcome_contract`
  F1_a_change_the_world_fails_part_way...); a whole design's failed build brings back what stood (`ApproveNewDesign`);
  "approve" answers the one open proposal by its id, and a newer proposal replaces it (the replaced one can no longer be
  approved).
- Added (01:03): `revalidationBlocked` (`backend/libs/revision/include/nexa/revision/proposal.hpp`) - a whole design approved
  is checked again before anything is built: its understanding validated anew against what the request asks (the check
  admission runs on the current graph), its plan and trial build still whole; else it is refused with why, marked failed, and
  nothing is built. Called by the CLI (`cmdConverse`) and the app (`AnswerProposal`). Tests H1 to H3 in
  `qa/tests/unit/active_design_tests.cpp`.

## I. App proof with the live model (2026-10-31, from 01:30)

The owner's words: "Run the exact first prompt and change journey with the live model; clearly separate live runs from cached
replay. Inspect screenshots at the actual captured resolutions. Confirm UI, proposal, cost, geometry, world hash and log all
agree."

### LIVE run 1, 1200x572 (01:32 to 01:59; the answer cache off, `NEXA_ANSWER_CACHE=off`)

Script `third_party/ai_agent_debugging/scratch/active-design/pictures-live-acceptance.ps1`; log
`third_party/ai_agent_debugging/logs/app/live-acceptance-1200x572-20261031-013244.log`, replies
`...-013244.replies.txt`, pictures `third_party/ai_agent_debugging/pictures/live-verify/live-acceptance-1200x572-20261031-013244`.

- The exact example was read as checkpoint D says (every room, the toilet a room of its own, the store beside the kitchen,
  the plot, the money - each with whose meaning it is).
- The live model's answer, 1417 s of passes at about 2.4 tokens a second with 160 to 700 MB of memory free: "House", five
  systems (Foundation, Structural, Electrical, Plumbing, HVAC) and 15 parts, one of them "HVAC System" with the role of a
  mechanism. A system listed as a part is a fault the validator finds (`SYSTEM_AS_PART`); NEXA asked the model twice
  (`Asking the question again: 1 problem (attempt 1 of 2)`, `(attempt 2 of 2)`) and it kept it. The house builder provides 6
  of the 7 needs; the seventh, a moving joint for the "HVAC System", nothing provides. So nothing was proposed and nothing
  built - the refusal is right, and the frozen control `13_the_live_answer_is_still_refused_for_what_is_wrong_in_it`
  (`qa/tests/unit/level_completion_tests.cpp`) holds NEXA to it; the owner's rule forbids passing it by.
- Why yesterday's live run (16:57, the same sentence, `logs/app/budget-journey-1200x572-20261030-165703.log`) proposed
  and tonight's did not: the client samples at temperature 0.2 with no fixed seed
  (`machine-learning/models/include/nexa/models/llama_cpp_client.hpp:118`), so the first question - the sentence itself, sent as it
  was typed (`backend/libs/application/include/nexa/application/nexa_application.hpp:238`), 124 characters both times - drew "Residential House" with
  Interior Spaces and Utilities then, and "House" with Electrical, Plumbing and HVAC now. The answers parted at that first
  question; the second question was 752 characters then and 708 now, so later questions differ too.
- Wrong in the reply, and fixed (mistake 115): "the rooms and floors NEXA read from your words are built and checked below"
  over 0 pieces; "NEXA has 19 questions for you:;"; and "Bhubaneswar, Odisha" after the refusal answered "Its building rules
  would change the design that stands" when nothing stood. Now: nothing built says so; the questions follow the colon once;
  a place said when nothing stands or is proposed is kept for the next design and said so (`AnswerPlace` in
  `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp`; tests `I1` and `E5` in
  `qa/tests/unit/outcome_contract_tests.cpp`). The command line needs no change: a first brief it cannot propose ends its
  run (`backend/cli/nexa_cli.cpp`, `cmdConverse`).
- Not fixed, and said: the 19 questions lead with 14 sizes the house builder would have given had it been chosen; the reason
  that matters - the HVAC System listed as a part - is fifteenth. The order is the open-questions contract's
  (`docs/specifications/OPEN-QUESTIONS-INTERFACE-v2.md`).

### LIVE run 2, "1920x1080" (captured at 1840x980; 01:59 to 02:34, the answer cache off)

Log `third_party/ai_agent_debugging/logs/app/live-acceptance-1920x1080-20261031-015934.log`, pictures
`third_party/ai_agent_debugging/pictures/live-verify/live-acceptance-1920x1080-20261031-015934`.

- The live model's answer this time (1497 s of passes): "Residential House", 15 parts - Foundation, Structural Framework,
  the seven rooms asked, Roof, Wall, Floor (a solid part carrying the rooms), Window, Door, Utilities - and no floor of its
  own; NEXA added the Ground Floor. The house builder was chosen (8 of its 9 needs; the ninth, fitted precision, is soft).
- Refused, and the reply in the picture `conversation-0.png` said why: the Window and the Door "not said to open through a
  wall" - the model put both in the Wall and also said they open through the Kitchen, the Hall, the bedrooms and the
  Toilet; the Ground Floor "connected to nothing", with no chain of supports from it to the foundation.
- Reproduced off the app with the command line on the answer the app saved (`nexa build`, 02:36): the same three reasons
  and the same questions. The answer is frozen as
  `qa/tests/fixtures/owner-briefs-20261030/exact-example-live-answer-20261031-0232.json`.
- Fixed, generically (02:37): rule 1b of `backend/libs/application/include/nexa/application/derivations.hpp` - an opening
  the answer put in a solid part opens through it - now also holds when what the answer says it passes through are rooms
  or floors only (an opening opens onto a room, not through it); the statements about the rooms stay as given. The
  builder's own choice for the Ground Floor ("realised by the Floor") is then taken as before by the existing step that
  adopts such a choice only when the house can be built with it. Tests `F5`, `F5b` and `F6` in
  `qa/tests/unit/derivation_tests.cpp`; F6 plans the frozen live answer and finds it admitted with nothing asked.
- The command line on the same answer after the fix (02:42): the gate passed - "every opening hosted by a wall", "support
  path from the top storey to the foundation" - and it built. Reading its fittings found a shower in the Toilet (mistake
  117: the owner's answer 6 says bathing is not assumed). Fixed: a shower only in a room whose own words say bathing, and
  the account says "no shower in the Toilet: bathing there was not said" (02:52; test `S14` in
  `qa/tests/unit/service_planner_tests.cpp`).

### Checked so far (native, 02:38 to 02:58)

- `targets-20261031-024804.log`: `unit_derivation` 23 of 23, `unit_outcome_contract` 94 of 94 (I1, E5 new),
  `unit_level_completion` 67 of 67, `unit_active_design` 21 of 21, `unit_service_planner` 50 of 50, `unit_space_layout` 45
  of 45; `targets-20261031-025537.log`: `unit_service_planner` 52 of 52 with the toilet's two checks.

### The Studio built and tested in the engine (02:57 to 03:12)

- `third_party/ai_agent_debugging/logs/build/studio-build-and-tests-20261031-025723.log` (the company's
  `devops/build/ue-build-and-test.ps1 -SkipCapture`): built (469 s), and the in-engine run stopped in
  `P10_5_WordsAreUnderstoodOrRefusedHonestly` - "frobnicate the piston" on the engine on screen started the model, the test
  read a history line never written, and the engine stopped (`logs/build/tests-20261030-212726.log`; 32 passed before it).
  The cause was mine, of 2026-10-30, and the in-engine tests had not run since 2026-10-30 01:13 (mistake 118). Fixed in
  `BeginCreation`: a sentence names a thing to make only when "the" does not come before it.
- `third_party/ai_agent_debugging/logs/build/studio-build-and-tests-20261031-030940.log`: built, and **50 of 50 in-engine
  tests passed** (27 with no warning, 23 with logged warnings; 0 failed, 0 not run; report `builds/ue/automation/index.json`).

## J. Regression and closeout (2026-10-31, from 03:13)

The owner's words: "Run focused tests, full native/dependency chain, Studio build/tests and protected journeys. Report
failures and limitations accurately. Do not claim complete while exact room relations, site fit, approval flow or price
completeness remain unverified."

- Finding A2, done (03:14): `qa/tools/evaluate-world.py` (v2.1-2026-10-31) traces a piece NEXA assumed and hung on the thing
  itself - the water, the drains, the wiring - to the part its origin names; a piece with neither a part above it nor such
  an origin still fails (`qa/tests/unit/evaluate_world_tests.py`, 14 of 14, one new). `qa/tools/cli-conversation.ps1` now
  exits 3 when any world fails the evaluator, and its summary says how many.
- Finding A4, written (03:16): `P10_38_NothingIsBuiltUntilTheProposalIsApproved`
  (`frontend/studio/Source/NexaStudio/Tests/NexaExperienceTests.cpp`) - with approval the person's: the first design
  proposed and nothing built; approved and built; a change proposed with the house untouched; rejected and the house as it
  was; proposed again, approved and built as the next version.
- The full native build and every native suite (03:13 to 03:45, two compiles at a time, log
  `third_party/ai_agent_debugging/logs/build/native-20261031-031313.log`): **80 of 80 suites passed**; `models_smoke` is
  disabled (it needs the local model). With them `unit_evaluate_world` (the evaluator's v2.1) and every suite of D to H.
- The dependency check (`qa/tools/check-dependencies.ps1`, 03:45): 305 files, 0 violations.
- The two word checks (03:20): `qa/tools/check-plain-words.py` 0 building words in the reply's literals;
  `qa/tools/check-no-domain-literals.py` 0 violations.
- The Studio again with `P10_38` (03:45 to 03:50, `studio-build-and-tests-20261031-034530.log`): built; **51 of 51 in-engine
  tests passed** (26 with no warning, 25 with logged warnings; 0 failed). P10_38's own record: the first design proposed and
  nothing built, "make the roof flat" proposed with the house untouched, rejected, proposed again, "approved and built:
  version 1 became version 2".
- The command-line runner (`baseline-cli.ps1 -Label cpJ`, 03:50 to 03:52): the frozen scripts cli-asking 72 of 72,
  cli-modification 48 of 48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, cli-check 13 of 13, and
  **cli-conversation: every turn built and every world passed the world evaluator** (24 of 24 failed before A2's fix); the
  protected journeys (`scratch/spaces/protected-20261031-035209`), the second brief (`scratch/spaces/cli-20261031-035215`)
  and the budget journey (`scratch/budget/cli-20261031-035222`) identical step by step to cpH (01:13) by
  `compare-journeys.py` - the first brief's house 5278078780848653065, the approved home's journey 5061379996908704920 ->
  9790257410342765935 -> 5061379996908704920.
- The owner's exact example on the command line, no model (`cli-place-journey.ps1`, 03:53): on the model's answer of 22:49
  (`scratch/active-design/place-20261031-035334`) and on tonight's live answer frozen at 02:32
  (`scratch/active-design/live0232-20261031-035337`), the same journey - the brief proposed, 0 pieces, world 7666821461829363656
  (empty) unchanged; "Bhubaneswar, Odisha" planned and priced again for Odisha; "approve" built version 1. On the live answer:
  341 of 341 pieces stand (world 7256491618561969646); 1 kitchen, 1 hall, 3 bedrooms, 1 toilet, 1 store asked and standing;
  the Store and the Kitchen share a side, measured on the built pieces; the Toilet inside no other room; the house 12.19 m by
  7.45 m inside the 18.29 m by 9.14 m plot; INR 15.92 lakh for the base work alone, the five other parts not priced, "does
  not show the design fits"; "Kerala" afterwards: nothing in the design changes, Odisha's rates are a draft for Kerala.
- Found in that run and fixed (03:55): the Now line said "21 assumptions" after the build and "14" after "Kerala", which
  changed nothing - the brief's readings were counted only on a build. Every path now counts them (`composeOutcome`); test
  `X10` (`unit_outcome_contract` 95 of 95, `targets-20261031-035536.log`).

### LIVE run 3, 1200x572, on the code of 04:08 (04:12 to 04:33, the answer cache off)

Log `third_party/ai_agent_debugging/logs/app/live-acceptance-1200x572-20261031-041219.log`, replies `...-041219.replies.txt`
(read by `third_party/ai_agent_debugging/scratch/budget/replies-of.py`), pictures
`third_party/ai_agent_debugging/pictures/live-verify/live-acceptance-1200x572-20261031-041219` (read at 1200x572).

The live model's answer (865 s of passes): "Residential House", five systems (Foundation, Structural Frame, Exterior Walls,
Roof, Interior Walls and Ceilings), 12 parts; the rooms the brief asks were completed from it. The journey of answer 16,
each step in the reply, the log and the picture:

| said | reply | world (log) |
|---|---|---|
| the exact example | proposed, not built: 340 pieces planned; 1 kitchen, 1 hall, 3 bedrooms, 1 toilet, 1 store; INR 15.92 lakh for the base work alone, five parts not priced, "does not show the design fits"; where is it built? | empty, 8716573580807184884; the proposal drawn as glass (`conversation-0.png`) |
| Bhubaneswar, Odisha | the proposal planned and priced again for Odisha | empty |
| approve | approved and built: version 1 | 340 pieces, 11992104159198432727 (`conversation-2.png`) |
| add a bedroom | proposed; "this change: not priced - the rates price a building by its plinth area ... a bill of quantities would" | unchanged |
| approve | version 1 became version 2, 8 rooms | 369 pieces, 6762450149378817325 |
| remove the store | proposed, not priced | unchanged |
| reject | "Rejected ... the house stands as it was (version 2)" | 6762450149378817325, unchanged |
| add one more floor | proposed: INR 16.29 lakh more (95.85 m2 becomes 191.7 m2), revised total 32.21 lakh, "over it by INR 220,943 ... and more is not priced yet" | unchanged |
| make the first floor 3 m tall | changes the open proposal; "the First Floor: asked 3 m tall, planned 3 m in the proposal; not built" | unchanged |
| approve over budget | version 2 became version 3: 2 floors, a staircase; the budget line says over | 380 pieces, 67181537050296720 (`conversation-9.png`) |
| approve | no proposal to approve | unchanged |
| add a bedroom on the first floor | proposed on version 3, not priced | unchanged |
| take that back | "Taken back: add one more floor; make the first floor 3 m tall ... The open proposal was priced on the design before this, so it can no longer be approved" - the same content piece for piece (checked) | 369 pieces, 6762450149378817325 = version 2 exactly |
| approve | "That proposal was priced on version 3 ... version 2 stands now, so it was not built"; nothing built (checked) | unchanged |
| show inside | the roof and floors lifted away, 71 pieces of water, drains and wiring | `conversation-14.png` |

What this run does not show: the floor each room stands on in the two-floor house came from the fixed order of purposes
(G, answer 8, open); the log's own line for an unpriced change reads "estimated INR 0" while the reply says "not priced"
(the log line is for developers; the reply is right).

### LIVE run 4, "1920x1080" (captured at 1840x980), on the code of 04:08 (04:34 to 05:01, the answer cache off)

Log `third_party/ai_agent_debugging/logs/app/live-acceptance-1920x1080-20261031-043402.log`; the answer the app saved is
frozen as `qa/tests/fixtures/owner-briefs-20261030/exact-example-live-answer-20261031-0459.json`.

- The live model's answer (1449 s of passes, every check of the understanding passed): "Residential House", five systems
  (Foundation, Structure, Interior, Exterior, Utilities) and 17 parts - some named as their systems ("Structure",
  "Interior"), the rooms named "Bedroom1", "Bedroom2", "Bedroom3", the Window in the Wall, the Door put in the "Structure"
  and said to open through the "Interior", and no "supports" at all.
- Refused: "every opening hosted by a wall (not said to open through a wall: Door)" and no support path; every later
  sentence "Nothing is built yet to change". Reproduced with `nexa build` (05:03): the same, and NEXA asked "Is it in the
  Wall? Say: the Door is in the Wall" - the one answer it offered.
- Two gaps, both generic, fixed (05:04):
  - Rule 5 of `derivations.hpp` - an opening in a thing with one wall part is in that wall - now also takes an opening the
    answer put in no solid part (here the "Structure", a name `namesTheFloorStructure` also reads as the floor structure,
    so rule 1b does not take it) and said only to open through rooms; attachment alone is still never rewritten (N7R.1);
    the note says what the answer had said ("the answer put it in the Structure and said it opens through the Interior").
  - The brief's room count read "Bedroom1" as no bedroom, so NEXA added a fourth for the three asked (mistake 120):
    `holdsAll` (`backend/libs/planning/include/nexa/planning/vocabulary.hpp`) now reads a name with its number run on as
    holding the word before the number.
  - Tests `F7`, `F7b`, `F8` in `qa/tests/unit/derivation_tests.cpp` (F8 plans the frozen 04:59 answer: admitted, nothing
    asked, three bedrooms).
  - With the Door placed, the same answer was still refused for the support path: it says nothing of what carries what
    (only that the Structure is attached to the Foundation). The builder's provisional design
    (`propose` in `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp`) now also decides, when
    nothing carries the lowest storey and its foundation carries nothing, that the foundation carries what realises that
    storey - the arrangement it already builds (the solver's "Foundation lies under the lowest storey"); the existing step
    that adopts the builder's choices takes it only when the house can then be built, and says it. A stated "supports"
    wins; an answer that already builds is not touched (adoption runs only when the gate is not met). `F8` passes:
    admitted, nothing asked, three bedrooms (`targets-20261031-051027.log`, `unit_derivation` 27 of 27,
    `unit_level_completion` 67 of 67).
- The full native chain run again on these changes (05:14 to 05:44, `native-20261031-051401.log`): 77 of 80; three red,
  each read before anything was changed:
  - `unit_construction_gate` G3 and `unit_open_questions` Q9 hold an earlier decision (the owner's run of 2026-10-15): an
    opening the answer put on or in a floor says where it is, not what it is in, and stays a question. My rule 5 extension
    was wider than the live answer needed; narrowed (05:44) to an opening said to open through a room, or placed nowhere.
  - `unit_open_design` D5 ("a link that settles nothing is not kept") used a foundation with its links taken away; the
    builder now connects such a foundation, which settles it - the change itself. D5 now takes the home's door and
    windows away instead (an assumed one never counts, so nothing the builder chooses settles it), and D6 holds the new
    behaviour: a foundation left carrying nothing carries the lowest storey by the builder's choice, and the account says
    "supports: the ...". (`targets-20261031-054608.log`, `targets-20261031-055231.log`: construction gate, derivation,
    open questions, level completion and open design (9 of 9) pass.)
- The full native chain a third time, on the final code (05:54 to 06:19, `native-20261031-055426.log`): **79 of 80**. The
  one red, `unit_interaction` P7_28 ("the background refinement still finished"), drains background work in at most 2000
  ticks of 8 ms, so it depends on how fast the machine is while the chain runs suites side by side (mains power, the
  processor at 1.7 GHz); nothing changed tonight touches the interaction library or the kernel. It passed in the two
  earlier chains (03:13, 05:14) and 6 of 6 times run alone afterwards (06:19,
  `third_party/ai_agent_debugging/logs/build/interaction-rerun-*.txt`). Said as it is: it failed once under load.
- The CLI runner again (cpJ3, 06:28 to 06:30): the frozen scripts 72, 48, 138, 48 of the same, cli-check 13 of 13,
  every conversation world passing the evaluator; the protected journeys, the second brief and the budget journey
  identical step by step to cpH.
- The exact example on the command line on the three saved answers (06:30): the 02:32 answer as before (341 pieces, inside
  the plot). Two things read in it and said here:
  - On the 04:59 answer as the app saved it - holding the Bedroom NEXA had added for three when "Bedroom1" read as no
    bedroom - "3 bedrooms asked, 6 planned" (mistake 121: my F8 test had taken that Bedroom out by hand). Fixed in
    `completeSpaces`: a room NEXA itself added for the person's number is taken out first when the answer's own rooms now
    answer to it, and "Bedroom4" is a plain copy like "Bedroom 4"; test `F8b`. Run again (06:39,
    `scratch/active-design/live0459-20261031-063903`): "3 bedrooms asked, 3 planned: Bedroom1, Bedroom3, Bedroom2";
    the store and the kitchen share a side; the toilet inside no other room; the house 12.19 m by 7.45 m inside the plot;
    approved, version 1, 327 pieces.
  - On the 22:49 answer the house reaches past the plot - "NOT: parts of the house would reach past the plot you gave
    (18.29 m by 9.14 m): the Foundation (12.59 m by 9.54 m), the Exterior Wall (12.44 m by 9.39 m), the Roof (12.89 m by
    9.74 m)" - as it did at 03:53, before any change of this night. G's fit makes smaller only the sizes the answer gives
    the floors, foundation and walls; this answer gives none, and its size comes from its seven rooms. The reply says NOT;
    nothing is called fitted. **Site fit is not verified for every answer** (open, G).

### J, the final checks on the final code (06:39 to 07:15)

- The full native build and every suite (06:39 to 07:02, `native-20261031-063914.log`): **80 of 80** (`models_smoke`
  disabled; it needs the local model).
- The dependency check: 305 files, 0 violations; the plain-words check: 0; the domain-literals check: 0 (07:04).
- The Studio built and its in-engine tests (07:04 to 07:12, `studio-build-and-tests-20261031-070422.log`): **51 of 51**
  (27 with no warning, 24 with logged warnings, 0 failed, 0 not run).
- The command-line runner (cpJ4, 07:13 to 07:15): cli-asking 72 of 72, cli-modification 48 of 48, cli-owner-run-1851 138
  of 138, cli-timeline 48 of 48, cli-check 13 of 13, cli-conversation every turn built and every world passing the
  world evaluator; the protected journeys (`scratch/spaces/protected-20261031-071431`), the second brief
  (`scratch/spaces/cli-20261031-071437`) and the budget journey (`scratch/budget/cli-20261031-071444`) identical step by
  step to cpH.

### LIVE run 5, 1200x572, on the final code (07:16 to 07:35, the answer cache off)

Log `third_party/ai_agent_debugging/logs/app/live-acceptance-1200x572-20261031-071638.log`, replies `...-071638.replies.txt`,
pictures `third_party/ai_agent_debugging/pictures/live-verify/live-acceptance-1200x572-20261031-071638` (read at 1200x572).

The whole journey of answer 16, each step in the reply, the log and the picture agreeing:
- the exact example proposed, nothing built (world 8716573580807184884); 3 bedrooms, the store and the kitchen sharing a
  side, the toilet inside no other room, the house 12.19 m by 7.45 m inside the plot - planned and measured on the
  proposal's own build; INR 15.92 lakh for the base work alone, the rest not priced;
- "Bhubaneswar, Odisha" planned and priced again; "approve" built version 1, 340 pieces (5263913211256963493;
  `conversation-2.png`), the same checks now "measured on the built pieces";
- "add a bedroom" proposed, not priced ("a bill of quantities would"), approved: version 2, 369 pieces
  (2400817648167240218); "remove the store" proposed and rejected: the world's hash unchanged;
- "add one more floor" priced INR 16.29 lakh more, revised 32.21 lakh, over the budget and said so; "make the first floor
  3 m tall" changed the open proposal; "approve over budget": version 3, 2 floors, a staircase, 398 pieces
  (12604462062406922306);
- "add a bedroom on the first floor" proposed; "take that back" took back the floor ("the open proposal ... can no longer
  be approved"), and the world is version 2's 2400817648167240218 exactly; "approve" then refused as stale, nothing built;
- "show inside": the roof and floors lifted away, the services shown (`conversation-14.png`);
- what stands assumed is counted the same on every reply (18 on one floor, 19 on two).

### LIVE run 6, "1920x1080" (captured at 1840x980), on the final code (07:35 to 07:57, the answer cache off)

Log `third_party/ai_agent_debugging/logs/app/live-acceptance-1920x1080-20261031-073504.log`, replies `...-073504.replies.txt`;
the answer after the brief frozen as `qa/tests/fixtures/owner-briefs-20261030/exact-example-live-answer-20261031-0749.json`.

- The exact example proposed, nothing built (world 8716573580807184884), 341 pieces planned; re-planned for Odisha;
  approved: version 1, 341 pieces (15607075263529559150); "add a bedroom" approved: version 2 (7741186579552454136);
  "add one more floor" with "make the first floor 3 m tall", approved over budget: version 3 (13846531424068362404);
  "add a bedroom on the first floor" proposed; "take that back" returned the world to version 2's 7741186579552454136
  exactly; the stale "approve" refused, nothing built.
- **Not right:** "remove the store" was answered "This house has no part called 'store'. Its parts are: ..., Store Room,
  ..." - the model named the store "Store Room", and the change reader matched a said word only to the last word of a
  part's name; so "reject" had nothing to reject. Fixed (07:58): `partsCalled`
  (`backend/libs/application/include/nexa/application/understanding_amendment.hpp`) - when no name ends in the words
  said, a part whose name holds them all is that part (two such parts are asked about, as before); test `F9` in
  `qa/tests/unit/derivation_tests.cpp` on the frozen answer. This fix came after the live runs: it is checked on the
  frozen live answer through the command line, not live.
- Also read in it, and not changed tonight: the model gave its "Hall" the role of a way between rooms, so NEXA added the
  hall the brief asks for (a living room, by its definition) beside it, and the house has two parts named "Hall".
- Checked on the command line, no model, on the frozen 07:49 answer with the whole journey of answer 16
  (`scratch/active-design/journey0749-*`): the first form of the fix broke "add a bedroom" ("more than one part is called
  'bedroom' ... Which one did you mean?", mistake 122); narrowed to the ONE part whose name holds the words (test `F9b`).
  Run again (08:06): the brief proposed (empty world 7666821461829363656); approved, version 1, 341 pieces; "add a
  bedroom" approved, version 2, 370 pieces (18379920637021390762); "remove the store" proposed; "reject" - the world's
  hash unchanged; "add one more floor" and "make the first floor 3 m tall", over the budget, approved: version 3, 398
  pieces; "add a bedroom on the first floor" proposed; "take that back" returned to 18379920637021390762 exactly; the
  stale "approve" built nothing.

### The final code, checked once more after the change reader's fix (08:07 to 08:54)

- The full native chain (08:07 to 08:35, `native-20261031-080702.log`): **80 of 80**; the Studio built and **51 of 51
  in-engine tests** (08:36 to 08:45, `studio-build-and-tests-20261031-083605.log`; 23 with no warning, 28 with logged
  warnings - that count moved between 24 and 28 all night on the same code); the command-line runner (cpJ5, 08:45 to
  08:47): 72, 48, 138, 48 of the same, 13 of 13, every conversation world passing the evaluator, the protected journeys,
  the second brief and the budget journey identical step by step to cpH.
- **A replay in the app, not live** (08:48 to 08:54, `scratch/active-design/pictures-frozen-0749.ps1`, no model loaded):
  the live answer of 07:49 started with `-NexaUnderstanding`, at 1200x572 and "1920x1080" (1840x980), with the whole
  journey of answer 16. Logs `third_party/ai_agent_debugging/logs/app/frozen0749-*-20261031-0849*.log` /
  `-085140.log`, pictures `third_party/ai_agent_debugging/pictures/live-verify/frozen0749-*`. Both sizes: proposed, nothing
  built; approved, version 1, 341 pieces (11870946603268463201); "add a bedroom" approved, version 2, 370 pieces
  (15145753338448185856); "remove the store" proposed - "... and remove the Store Room on the Ground Floor (7 pieces).
  Nothing else", not priced, "the total stays INR 1,592,356 ... without this change in it" (`conversation-5.png`, read at
  both sizes); "reject": the world as it was (15145753338448185856); the floor at 3 m approved over budget, version 3;
  "take that back" returned to 15145753338448185856 exactly; the stale "approve" built nothing.

### What I and J leave open, said plainly (the owner's words: "Do not claim complete while exact room relations, site fit, approval flow or price completeness remain unverified")

- **The live model is not repeatable.** It samples at temperature 0.2 with no fixed seed. Of the six live runs of the
  exact example tonight, one was refused for a fault in the model's answer that NEXA rightly does not pass by (a system
  listed as a part); two were refused for gaps now closed (each answer frozen and planned in a test); three ran the whole
  journey, the last of them failing only "remove the store" (fixed after, shown above as a replay, not live). Another
  live run can draw an answer of a shape not seen yet.
- **Site fit is not verified for every answer.** The fit makes smaller only the sizes an answer gives the floors,
  foundation and walls; a house sized by its rooms (the answer of 22:49) reaches past the 9.14 m side, and the reply says
  NOT.
- **Room relations** are checked on the built world for the two the brief states (beside, a room of its own); a "Hall" the
  model calls a way between rooms stands beside the hall the brief asks for (two parts named Hall).
- **Price completeness:** base work only, from Odisha's plinth-area rates of 2024-01-30; services, equipment, tax, fees and
  contingency not priced; no schedule of rates or building rules of any Indian state on the machine; never called within
  the budget.
- **Not built:** alternatives under the budget (answer 13); which floor a room stands on in a two-floor house follows a
  fixed order of purposes (answer 8); the bathing choice for a toilet is not offered as a choice, only not assumed (answer
  6); "accessible through" has no stored relation (answer 12); the 19 questions of a refused brief lead with sizes the
  house builder would have given, and some show raw words ("opens_through", "role mechanism").
- `unit_interaction` P7_28 failed once under the chain's load (05:54) and passed in every other chain and 6 of 6 times
  alone.

## K. The owner's own run of the app (2026-10-31, 09:15 to 09:24) and the repair (from 09:30)

The owner ran the app (`logs/app/run-nexa-app-20261031-091452.log`; the binary built at 09:14 from this tree,
`logs/build/run-nexa-build-20261031-091452.log`; commit 427db8b with 65 files modified and 32 untracked, none reset or
committed) and sent eleven pictures. What they show, and the cause of each, read in the code before any change
(mistakes 123 to 128 in `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`):

| the owner saw | the cause |
|---|---|
| the proposed duplex as green glass, with Real View selected; Real View and Inside change nothing | `ViewDraw()` made any proposal mark glass in every view; a whole design's pieces are all "added"; the draft's actors are not in the set the Inside view walks ("see inside ON over 0 actors" in the log); the overlay switched Inside on by itself |
| Timeline at 0.00 s, nothing plays | the clock is the world's, and the world is empty until approval; the draft's trial world has a build schedule nobody used |
| "make house colour like real": "the home is not built yet, so there is nothing to change" | no reader of an appearance exists; the piece colours were constants in `templates.hpp` with no source |
| "take back", "undo": the same refusal | the undo words were read only once an approved version stood (`SayImpl`), and nothing kept the draft's history |
| the Steps tab: "Done - your 3 bhk duplex house is built" | the tab read "gate passed, no refusal", which a draft also satisfies |

The owner's instruction: fix these against the requirement, press the visible controls in the running app, read the
pictures, and never call tests or replays the acceptance.

### K, as written (09:35 to 10:04)

- `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaRenderModel.cpp` `BuildPlanItem`: a draft's
  piece is read from the plan as a built one is from the world - its material and colour, its layer, its outward side, its
  flow and turning - so it can be drawn solid and looked inside.
- `NexaEntityActor.cpp`: a proposal mark is glass only while looking inside; in Real View a marked piece is solid in its own
  material, leaning a third toward the mark's green or red (`ApplyColor`); the mark never overrides the view chosen.
- `NexaProjectionSubsystem.cpp`: a whole design is drawn solid in its own materials with no mark, and does not switch
  Inside on (a change to a standing house keeps its green and red and still looks inside first); the draft's pieces follow
  Inside, the viewpoint, the flow and the counts (`SetSeeInside`, `UpdateViewPoint`, `SetViewPoint`, `GlassPieces`,
  `LiftedPieces`, `Tick`). The draft's own clock (`DraftTimelineActive`, `DraftDuration`, `ApplyDraftState`): while nothing
  stands, `GetDuration`, `GetTime`, `SetTime`, `Play`, `Pause` and `IsPlaying` are the draft's trial world's build schedule,
  played over its pieces (`stateAt` on the trial world, `SetBuilt` on each ghost by its trial entity). The draft's history
  (`DraftHistory`, `DraftRedo`): every edit of a draft keeps the proposal it replaced; `UndoInstruction` on an open proposal
  undoes the last edit, or with none withdraws the draft (a whole design to nothing, a change to the house that stands);
  `RedoInstruction` puts an edit back; the undo and redo words are read whenever a proposal is open, not only once a version
  stands. `AnswerAppearance`: "make it look real" (any of colour/paint/look/finish with real/natural/proper) names the finishes
  the thing is drawn with, by layer, each as NEXA's rendering of its source's words, and changes nothing; "paint the walls
  white" / "make the roof grey" on a draft colours its matching pieces (by layer or name), keeps the draft before it for "take
  back", and says the price does not change because no finish is priced.
- `backend/libs/creation/include/nexa/creation/templates.hpp`: the finish catalogue (`Finish`, `loadFinishes`, `finishOf`),
  read from `backend/assets/knowledge/vocabulary/finishes-v1.json` by the composition root and the CLI; `colourFor` takes the
  catalogue's colour first. The file names its sources: the Asian Paints wall colour selection guide (fetched 2026-10-31;
  "terracotta and cream" for a plastered exterior, "classic white", trims to complement - a paint maker's inspiration, not a
  standard) and IS 654:2023 for the clay roofing tile (its listing only; its text was not read and names no colour as far as
  NEXA knows); every colour value is NEXA's own rendering of the words, labelled so, and the rest are NEXA's conventions with
  no source, labelled so. The second Asian Paints page the review named could not be fetched (the fetch layer refused it).
- `frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp`: the card names a draft "<name> - draft, not built"; the Steps tab
  says "Proposed - your house is drawn, not built; say approve to build it"; the Timeline button is a button only when
  there is a build to play, and otherwise says why ("Nothing to play yet ..."); framing includes the draft; the Take back and
  Put back buttons are shown for an understood thing too; `PressControl` presses a control by name through the handler its
  widget runs.
- `frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp`: a conversation line beginning "@" is a control pressed - a mode
  button is clicked through Slate at the place the panel says it stands (the pointer moved there, pressed and released, as
  the camera report clicks Inside), the slider, play, pause, take back and put back through the panel's handlers - and each
  settled step logs the version, the open proposal, the view, the clock and the draft's piece counts beside its picture.
- The journeys: `scratch/active-design/pictures-owner-journey.ps1` (the owner's duplex brief, a REPLAY of kept answers,
  every control and the owner's own sentences, then answer 16's journey) and `pictures-live-acceptance.ps1` (the exact
  example LIVE, the same controls and sentences).

### K, the first app run after the repair (10:10 to 10:18, a REPLAY of kept answers) and what it found

`logs/app/owner-journey-1200x572-20261031-101148.log` and `owner-journey-1920x1080-20261031-101509.log` (captured at
1840x980), pictures under `pictures/live-verify/owner-journey-*`. Every control worked (the settled lines: the draft drawn
solid as 316 pieces with a build schedule of 12.5 s; Real View clicked at (877,516) with inside off; Inside 58 glass and 5
lifted; Timeline playing from 0.00 s; the slider at half 6.25 s; "make the roof flat" a second draft; "take back" the first
again; "paint the walls white" 77 pieces; "undo", "put that back", the Take back button; approve version 1; the change
journey as in answer 16). Two things were wrong in the pictures and the replies, fixed before the next run:

- the duplex's walls drew grey, because the model named their material "metal" and "glass", and the roof "plaster": a colour
  by material follows the model's word for what a part is made of, which is not what a person sees. Fixed by finishing a
  piece by what it is FOR: `layer_finishes` in `finishes-v1.json` (an outer wall: painted plaster, cream, the Asian Paints
  guide's "terracotta and cream"; an inner wall: painted plaster, white, NEXA's convention; a roof: clay roofing tile,
  terracotta, IS 654:2023's tile, unless the roof's own material is its finish - tile, metal, slate, concrete, glass and so
  on), `LayerFinish`/`layerFinishOf`/`loadFinishes` in `templates.hpp`, applied in `NexaRenderModel.cpp` (`ApplyLayerFinish`
  at the end of `BaseItem` and `BuildPlanItem`, never over a colour the person chose).
- the finishes reply listed every fitting ("fitting: cloth ...") and said "NEXA's rendering of the words of NEXA's own
  rendering": rewritten to speak by layer in plain names (the outside walls, the roof, the inside walls, the floors, the
  doors and windows), "built of M, finished as F in S (NEXA's rendering of the words of SOURCE / NEXA's usual colour, no
  source)"; the contract tags it "(answered: what it is drawn with; nothing changed)".
- a draft's "take back" and "put back" said "not checked: the thing moved through its own log; its content was not
  compared", because the content to expect was looked up only in the approved history. Now (`NexaProjectionSubsystem.cpp`,
  the contract's inputs) a draft's take-back expects the content that stood before the sentence - the approved house's hash,
  or, with nothing built, the check passes on there being no built piece to change (`draft_open` in `outcome_contract.hpp`).

The Studio rebuilt at 10:19 (`logs/build/studio-build-and-tests-20261031-101931.log`: built; 51 of 51 in-engine tests)
for the first two, and again at 10:30 for the third (`studio-build-and-tests-20261031-103000.log`: built; 51 of 51).

### K, the second app run (10:37 to 10:44, a REPLAY on the 10:30 binary) and what it found

`logs/app/owner-journey-1200x572-20261031-103703.log` and `owner-journey-1920x1080-20261031-104039.log` (1840x980), 33
steps each, pictures `conversation-0..32` under `pictures/live-verify/owner-journey-*-2026103110{3703,4039}/`. The journey
now has the owner's whole list: brief, Real View, Inside, Timeline play and slider, "make house colour like real", "make
the roof flat", "take back", "paint the walls white", "undo", "put that back", the Take back button, the place, approve
(version 1, hash 3360976174613119898), the controls on the built house, "add a bedroom" (approve: version 2), "remove a
bedroom" (approve: version 3, hash 8679924622284526158), "add one more floor" (reject: hash unchanged), "make the first
floor 3 m tall" (approve over budget: version 4), "take that back" (version 3 again, same hash, "exactly as it was then,
piece for piece (checked)"), a stale "approve" refused, "add a bedroom 50 m wide", "explain". Read in the pictures: the
draft solid with cream walls and a terracotta roof in Real View (conversation-1), the roof lifted and the rooms seen in
Inside (-2, and the 1840x980 -2), the Timeline at 2.90 s with the walls rising (1840x980 -4), the approved house solid at
version 1 and 3 (-15, -24), the take-back reply "exactly as it was then" (-29). Three defects, read in the replies and
the pictures (mistakes 130 to 132):

- the finishes reply paired materials with finishes that cannot cover them: "the outside walls: built of glass, finished as
  painted plaster in cream" (a window's glass and a door's panel sit in the wall run's layer and were plastered on screen
  too). Fixed: a layer finish names the materials it covers (`over_materials`: masonry, concrete, plaster, render, a metal
  frame - never glass, timber, fabric); the reply groups the covered materials in one phrase ("built of concrete and metal,
  finished as painted plaster in cream (NEXA's rendering of the words of The Ultimate Guide to Picking Wall Colours for
  Your House)") and lists "the doors and windows in them" on their own.
- "add a bedroom 50 m wide" (the owner's "failed candidate") was PROPOSED: a part called "bedroom 50 m wide", 0.6 m by
  0.6 m, standing on the roof, every check passed (conversation-31: a small block on the ridge). Fixed in two readers: a
  size among the words of a thing added is lifted out and read by the size reader on the part just added
  (`splitSizeFromAdd` in `understanding_amendment.hpp`; "add a bedroom 4 m wide" is a bedroom 4 m wide, said); and a
  stated length or width no side of the plot can hold is refused by the plan (`fitThePlot` in `planning_service.hpp`,
  `PLOT_TOO_SMALL`: "the Bedroom you asked for is 50.00 m wide, and no side of the plot you gave (12.19 m by 9.14 m) is that
  long; say a size that fits, or a bigger plot"). Native test K1 in `active_design_tests.cpp` holds both.
- the in-engine test P10_39 (a draft looked inside, played, edited, taken back and withdrawn with nothing built) failed its
  "play advances it" check on the 10:53 build: `Tick` returned at `if (!Kernel) return;` before the draft clock; the app has
  a kernel from its first frame, the test does not. The clock now runs before that return.

Also found and fixed: the live-acceptance script said "take back" right after the finishes question, which would have
withdrawn the whole draft (nothing to undo); its order is now the owner-journey's. Both scripts end with the failed
candidate "add a bedroom 50 m wide" before "explain".

The third run (11:09 to 11:16, on the 11:03 binary: `studio-build-and-tests-20261031-110314.log`, built, 52 of 52
in-engine tests with P10_39) showed the windows as glass and the reply by layer, but "add a bedroom 50 m wide" was still
proposed: the add read "Added a bedroom", the size reader applied "The Bedrooms are now 50 m wide, as you said", and the
storey layout laid the rooms inside the floor as if 50 m had not been said, so the plan never reached past the plot and
the refusal, placed after the reach measurement, never ran. The hard rule now runs first: any stated length or width longer
than the plot's long side is refused before anything is measured (`fitThePlot`, head). Open, and said here: the band
layout keeps every room inside its floor whatever size was said, so a stated room size that WOULD fit the plot is not yet
honoured by the drawing, while the size reader says "as you said" - a stated room size is recorded, checked against the
plot, and not yet drawn to.

### K, checked: the fourth app run (11:36 to 11:44, a REPLAY on the 11:17 binary)

The binary: `logs/build/studio-build-and-tests-20261031-111747.log` (built; 52 of 52 in-engine tests). The runs:
`logs/app/owner-journey-1200x572-20261031-113613.log` (1200x572) and `owner-journey-1920x1080-20261031-114014.log`
(captured at 1840x980), "0 asked of the model" in both (a replay of kept answers, not a live-model pass); 33 steps each
with a picture after every one, under `pictures/live-verify/owner-journey-1200x572-20261031-113613/` and
`owner-journey-1920x1080-20261031-114014/`. What the log's settled lines and the pictures show, step by step:

| step | said / pressed | state after (the log) | the picture |
|---|---|---|---|
| 0 | the duplex brief | proposal #1 open (a whole design), 0 entities, hash 8716573580807184884, 316 draft pieces, clock 12.50 of 12.50 s | the draft solid: cream walls, glass windows, terracotta roof; card "3 BHK Duplex House - draft, not built" |
| 1, 3, 6 | Real View (clicked at 877,516 / 1517,924) | inside off, 0 glass, 0 lifted | as above |
| 2 | Inside (clicked) | inside on, 58 glass, 5 lifted | the roof and near walls glass, the rooms, beds and sofa seen |
| 4 | Timeline (clicked) | playing, 3.00 of 12.50 s | the walls rising from the slab |
| 5 | the slider at half | 6.25 s then 9.26 s playing | the upper floor rising |
| 7 | "make house colour like real" | answered, nothing changed, hash unchanged | the finishes by layer, each with its source's short title or "no source" |
| 8 | "make the roof flat" | proposal #2, 245 draft pieces | flat roof |
| 9 | "take back" | proposal #1 again, 316 pieces; "the thing is exactly as it was then: the same content, piece for piece (checked)" | the pitched roof again |
| 10 | "paint the walls white" | 77 pieces painted, proposal #1 edited | the walls white - barely told from cream on screen, and the WINDOWS whitened with them (a defect: a window sits in the wall's layer; fixed after this run - a piece is painted with its layer only when the layer's finish covers its material; the fifth run below shows it) |
| 11, 12, 13 | "undo", "put that back", the Take back button | taken back, put back, taken back; hash unchanged | cream, white, cream |
| 14 | "Bhubaneswar, Odisha" | proposal #3 (the place priced) | - |
| 15 | "approve" | version 1, 378 entities, hash 3360976174613119898, no proposal | the house, card "3 BHK Duplex House" |
| 16-20 | Inside, Real View, Timeline, slider, Real View on the built house | inside on 5 lifted; playing; 9.26 s | as for the draft |
| 21, 22 | "add a bedroom", "approve" | proposal #4 (a change, 45 draft pieces, inside on); version 2, 407 entities, hash 3732410632333596462 | the change green inside the house |
| 23, 24 | "remove a bedroom", "approve" | proposal #5 (22 pieces); version 3, 378 entities, hash 8679924622284526158 | - |
| 25, 26 | "add one more floor", "reject" | proposal #6 (238 pieces); rejected, version 3, hash 8679924622284526158 unchanged | - |
| 27, 28 | "make the first floor 3 m tall", "approve over budget" | proposal #7; version 4, hash 6177782079970926484 | - |
| 29 | "take that back" | version 3, hash 8679924622284526158, "exactly as it was then ... (checked)" | - |
| 30 | "approve" (stale) | refused "There is no proposal to approve or reject right now"; hash unchanged | - |
| 31 | "add a bedroom 50 m wide" (the failed candidate) | REFUSED: "NEXA cannot add that: the Bedrooms you asked for is 50.00 m wide, and no side of the plot you gave (12.19 m by 9.14 m) is that long; say a size that fits, or a bigger plot. Nothing has changed."; no proposal; hash 8679924622284526158 unchanged | the refusal in red, the house as it was |
| 32 | "explain" | no proposal, hash unchanged | - |

The approved world's hash changed only at steps 15, 22, 24, 28 and 29 (an approval, or an approved change taken back),
and at no other step - read in the settled lines of both runs. The in-engine test P10_39 holds the draft's controls with
nothing built and no kernel; native test K1 holds the add-with-size reading and the plot refusal.

### K, the regression on the code of 11:46 (12:18 onward)

- The native chain (`native-build-watched.ps1 -Parallel 2`, 11:44 to 12:17, `logs/build/native-20261031-114427.log`):
  built; **80 of 80 suites passed** (`models_smoke` disabled, as before); `unit_active_design` with K1 among them.
- The dependency check (`qa/tools/check-dependencies.ps1`, 12:18): 305 files, 0 violations. The word checks (12:18):
  `check-plain-words.py` 0 building words in the reply's literals; `check-no-domain-literals.py` 0 violations against 142
  words a brief can say.
- The command-line runner (`baseline-cli.ps1 -Label cpK`, 12:18 to 12:25, no model): cli-asking 72 of 72,
  cli-modification 48 of 48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, cli-check 13 of 13, cli-conversation
  exit 0 (it exits 3 on any failed world, since A2)
  (`scratch/cp0-baseline-20261030/frozen-cpK/`); the protected journeys (`scratch/spaces/protected-20261031-122416`), the
  second brief (`spaces/cli-20261031-122431`) and the budget journey (`budget/cli-20261031-122447`) identical step by step
  to cpJ5 (08:46) by `compare-journeys.py` - the same hashes at every turn (5061379996908704920 -> 9790257410342765935 ->
  5061379996908704920; 7666821461829363656 -> 4573337749703259679 ...). The finish catalogue changes nothing a hash sees:
  colours are the drawing's, not the world's.
- The Studio with the window-paint fix (12:18 to 12:32, `studio-build-and-tests-20261031-121804.log`): built; 50 of 52
  in-engine tests passed and the two timing tests failed - P3_8 (a projection tick over 100 ms while 3,000 parts generate)
  and P10_32 (the warm run's first build from the sizes milestone) - with the command-line runner's six scripts and three
  journeys running on the same machine from 12:19 to 12:25 and the processor at 1.7 GHz when read at 12:33 (on mains,
  battery 97%). The same two fail on battery at that clock with the code untouched (the record of 2026-10-29); they are run
  again alone, after the fifth app run, below.

### K, checked: the fifth app run (12:34 to 12:42, a REPLAY on the 12:18 binary, the window-paint fix)

`logs/app/owner-journey-1200x572-20261031-123445.log` and `owner-journey-1920x1080-20261031-123840.log` (1840x980), "0
asked of the model" in both; pictures under `pictures/live-verify/owner-journey-*-2026103112{3445,3840}/`. Every settled
line as in the fourth run (the same proposals, versions and hashes at every step: version 1 hash 3360976174613119898,
version 3 hash 8679924622284526158 standing at the end, unchanged through the stale approval and the refused 50 m
bedroom). The one difference, the fix: "paint the walls white" paints **69** pieces (77 in the fourth run - the eight
windows no longer among them), and conversation-10 at both sizes shows the walls white with the windows still blue-grey
glass. Conversation-31 at 1840x980: the refusal of the 50 m bedroom in red, the house as it was.

The in-engine tests again, alone, on the same binary (12:42 to 12:44, `studio-build-and-tests-20261031-124245.log`, an
incremental build with nothing to compile): **52 of 52 passed**, P3_8 and P10_32 among them - the two that failed at 12:32
beside the command-line runner.

### K, LIVE runs 7 and 8 of the exact example (12:44 to 13:34, the answer cache off, on the 12:18 binary)

`pictures-live-acceptance.ps1`: `NEXA_ANSWER_CACHE=off`, every question to the local model (the log: "0 from disk, 7/8 asked
of the model"), the same controls and sentences as the owner-journey plus "remove the store", "add a bedroom on the first
floor", "show inside", "real view".

**Run 7, 1200x572 (12:45 to 13:03, `logs/app/live-acceptance-1200x572-20261031-124517.log`): the brief REFUSED.** The
model answered in a shape none of the six earlier live runs had drawn: twelve parts - Foundation, Structure, Roofing,
Exterior, Interior and the seven rooms - no storey, no walls, no door or window, and every relation "attached_to"
(transcripts `logs/runs/20261031-124537/transcripts/`). NEXA's completion added a Ground Floor, walls, a door, windows
and - not knowing "Roofing" is the roof - a second roof related to nothing; the storey planner's builder's choices
(Foundation carries Structure; Ground Floor stands on Structure) made the gate pass, but the understanding then failed
its own isolated-part check for that stray roof, so the choices were not taken and the house was refused: "The answer
does not say what holds up the Ground Floor. What carries it?" and "Where is the roof?" (conversation-0: the model's parts
as grey stand-in blocks, the two questions with their "Say: ..." offers, the Timeline button greyed with "Nothing to play
yet"). Every later step had nothing to act on (refused "nothing on screen"). Mistake 134. Fixed after this run, in the code of 13:27:
"Roofing" answers to a roof in the completion and the gate (as the storey planner already read it); a roof NEXA adds
stands over the topmost storey (`above` on the slot, a `derived` relation it says). The answer is frozen as
`qa/tests/fixtures/owner-briefs-20261030/exact-example-live-answer-20261031-1245.json`; native test F10 plans it with
nothing asked, F10b the same answer with its roof called "Cover".

**Run 8, "1920x1080" (captured at 1840x980; 13:04 to 13:34, `logs/app/live-acceptance-1920x1080-20261031-130352.log`):
the whole journey, live.** The model's answer (8 asked of it) planned as the earlier full journeys did: proposal #1,
"Residential House", 340 pieces, INR 15.92 lakh preliminary against the 30 lakh budget, 95.85 m2 plinth, site 18.29 m by
9.14 m. Then, read in the settled lines and the pictures (`pictures/live-verify/live-acceptance-1920x1080-20261031-130352/`):

- conversation-0: the draft solid, cream walls, terracotta roof, a timber door, glass windows, card "Residential House -
  draft, not built"; Real View, Inside (49 glass, 4 lifted: conversation-2 shows the rooms, beds, the kitchen, the pipes
  and wiring), Timeline playing (2.92 s) and the slider (5.25 s) all through their buttons; "make house colour like real"
  answered by layer with the sources' short titles; "make the roof flat" proposal #2; "take back" #1 again; "paint the
  walls white"; "undo"; the Put back and Take back buttons; "Bhubaneswar, Odisha" #3.
- step 15 "approve": version 1, 340 entities, hash 17505782851896785887 (conversation-15: the house, card "Residential
  House", "version 1"); Inside, Real View, Timeline, slider on the built house.
- "add a bedroom" #4 (a change) -> approve: version 2, 369 entities, hash 1843596521611896540. "remove the store" #5
  (conversation-23: the change drawn red and green inside the house, the Store to go) -> "reject": version 2, the same
  hash, "the design that stands has the same content it had (checked)". "add one more floor" #6, "make the first floor
  3 m tall" #7 revising it -> "approve over budget": version 3, 379 entities, hash 4246860775105793739, "now INR 32.21
  lakh (was 15.92), over your budget by 2.21 lakh" (conversation-27: two floors). "approve" with nothing open refused.
  "add a bedroom on the first floor" #8 -> "take that back": the draft withdrawn, version 3 and its hash unchanged.
  "approve" refused again. "add a bedroom 50 m wide" REFUSED: "the bedroom you asked for is 50.00 m wide, and no side of
  the plot you gave (18.29 m by 9.14 m) is that long"; hash unchanged. "show inside" (51 glass, 5 lifted), "real view",
  "explain".

The approved world's hash moved at steps 15, 22 and 27 only - an approval each time - and at no other step. This run is
the live evidence of the final code's behaviour EXCEPT the roof fixes of 13:27, which came after it and did not touch its
path (its answer named a Roof); run 9 below is on the final binary.

### K, the roof fixes checked (13:35 to 14:40)

- The native chain on the code of 13:27 (`native-20261031-133453.log`, 13:35 to 14:17): 79 of 80 suites; `unit_derivation`
  failed on F10b alone - the test's own premise: it renamed the roof part's name but not its id, so "roofing_2" still
  answered to a roof and no roof was added. Renamed id, relations and sizes alike, the suite was rebuilt alone and run
  (14:40, `builds/tmp/deriv-f10.json`): **34 of 34**, F10 and F10b among them. The command line plans the same "Cover"
  answer (`scratch/active-design/make-cover-fixture.py` -> `builds/tmp/cover-1245.json`, `nexa build`): "added 'roof' ...
  over 'ground_floor', which it covers", "Builder's choice taken: Ground Floor stands on the Structure; Foundation
  supports the Structure", admitted. To read NEXA's own log lines from a native suite, `qa/tests/support/harness.hpp` now
  opens the log in the folder `NEXA_TEST_LOG_DIR` names (unset: as before). The full chain runs again after live run 9
  (every suite includes the harness).
- The Studio on the headers of 13:27 (14:34 to 14:41, `studio-build-and-tests-20261031-143438.log`): built; **52 of 52
  in-engine tests passed** (alone on the machine). Live run 9 (14:42) runs on it.

### K, LIVE run 9 at 1200x572 (14:43 to 14:58, on the 14:34 binary): the brief REFUSED, a third shape

`logs/app/live-acceptance-1200x572-20261031-144327.log`, 7 asked of the model (transcripts `logs/runs/20261031-144346/`).
The model named "foundation", "structural beams and columns", "walls", "roof", "floor", the five rooms, "window" and
"door", with the foundation supporting the walls, the beams and columns, the roof and the floor - and no storey. NEXA
added the Ground Floor; the realiser policy chose "structural beams and columns" to constitute it (its exclusion list held
the walls, the foundation and the roof, not the members); the storey planner laid the same part as the storey's members;
the plan held one key twice and refused itself - the owner's screen said "NEXA could not build it:
structural_beams_and_columns" (mistake 135). Fixed in `storey_envelope.hpp` `propose`: a member is never a candidate to
realise a storey. The answer is frozen as `exact-example-live-answer-20261031-1443.json`; native test F11 plans it: the
floor realises the storey, admitted with nothing asked (`unit_derivation` alone: 36 of 36, 15:18). The Studio is built
again on this fix after the 1840x980 half of run 9 ends, and live run 10 follows on that binary.

### K, LIVE run 9 at 1840x980 (14:59 to 15:29): the brief REFUSED, a fourth shape

`logs/app/live-acceptance-1920x1080-20261031-145900.log`, transcripts `logs/runs/20261031-145951/`. The model named a
Foundation, a Structure, an Exterior Wall, an Interior Wall, a Floor, a Roof, a Ceiling, the rooms, a Window and a Door;
the foundation supports the structure, the structure supports the walls, the roof and the floor, the floor supports the
rooms; the Window in the Exterior Wall, the Door in the "Structure" (a repair pass moved it there), and a "Utilities"
system with nothing in it; no storey. Three refusals, read in the log: "every opening hosted by a wall (not said to open
through a wall: Door)" - rule 5 placed an opening only in a thing with ONE wall part, and here were two, so NEXA asked
"Is it in the Exterior Wall?" (the one answer it could offer); "system 'Utilities' has no parts" - a validator fault
that failed structural_self_consistency, so the builder's choices (Ground Floor realised by the Floor) were thrown away
and the Ground Floor stayed connected to nothing; the support path with it (mistake 136). Fixed in the code of 15:40:
rule 5 (`derivations.hpp`) takes the OUTER wall among several - by its name (exterior, external, outer, outside,
perimeter), or else the wall the answer put the thing's other openings through - and reads an opening whose only place
is the frame as placed nowhere; `planAndComplete` (`planning_service.hpp`) leaves out a system nothing fills once
completion has had its chance to recover a part from it, and says so. The answer is frozen as
`exact-example-live-answer-20261031-1459.json`; native test F12 plans it: the Door in the Exterior Wall, Utilities left
out, admitted with nothing asked (`unit_derivation` alone: 38 of 38, 15:38).

Four live answers of the exact example in one afternoon, four shapes, each refused for a gap no earlier run had shown and
each fixed generically with its answer frozen and tested (F10, F11, F12; run 8 planned as it stood). That is the open
limitation of answer 14's local model as it stands, said plainly: it samples at temperature 0.2 with no fixed seed, and
every new shape is a new test of NEXA's completion. The fixes do not touch the owner's duplex brief (its kept answers
replay unchanged) nor the frozen journeys (the CLI runner is run again below).

- The Studio on the member fix (15:30 to 15:40, `studio-build-and-tests-20261031-153011.log`): built; 52 of 52 in-engine
  tests. The Studio on the final headers (door, empty system; 15:41 to 15:44, `studio-build-and-tests-20261031-154058.log`):
  built; **52 of 52**. This is the final binary; live run 10 (15:45) runs on it.

### K, LIVE run 10 at 1200x572 (15:46 to 16:06, the final binary, the answer cache off): the whole journey, live

`logs/app/live-acceptance-1200x572-20261031-154608.log`, "8 asked of the model, 0 from disk"; pictures
`pictures/live-verify/live-acceptance-1200x572-20261031-154608/`. The model's answer this time: "Residential House", five
systems (Foundation, Structural Framework, Interior Spaces, Exterior Spaces, Utilities), 15 parts, 21 connections; it
planned as it stood: proposal #1, 312 pieces, INR 19.82 lakh preliminary against the 30 lakh budget, site 18.29 m by
9.14 m. Then, read in the settled lines and the pictures:

- conversation-0: the draft solid - cream walls, terracotta roof, a timber door, a glass window; card "Residential House
  - draft, not built". Real View, Inside (51 glass, 4 lifted; conversation-2 the rooms and the pipes), Timeline playing
  (2.57 s; conversation-4 the slab and the walls' feet rising, the Pause button showing), the slider (8.26 s), Real View
  again; "make house colour like real" answered by layer ("the outside walls: built of brick, finished as painted plaster
  in cream (NEXA's rendering of the words of The Ultimate Guide to Picking Wall Colours for Your House)"); "make the roof
  flat" #2 (187 pieces); "take back" #1 again (264); "paint the walls white"; "undo"; the Put back and Take back buttons;
  "Bhubaneswar, Odisha" #3.
- step 15 "approve": version 1, 312 entities, hash 15198777639191535369 (conversation-15: the house, card "Residential
  House", "version 1"); Inside, Real View, Timeline and the slider on the built house.
- "add a bedroom" #4 -> approve: version 2, 341 entities, hash 2135676283640454775. "remove the store" #5 -> "reject":
  version 2, the same hash, "the design that stands has the same content it had (checked)". "add one more floor" #6,
  "make the first floor 3 m tall" #7 revising it -> "approve over budget": version 3, 352 entities, hash
  17044247798429634558, "now INR 40.10 lakh (was 19.82), over your budget by 10.10 lakh" (conversation-27: two floors).
  "approve" with nothing open refused. "add a bedroom on the first floor" #8 (108 draft pieces) -> "take that back": the
  draft withdrawn, version 3 and its hash unchanged. "approve" refused. "add a bedroom 50 m wide" REFUSED in red: "the
  bedroom you asked for is 50.00 m wide, and no side of the plot you gave (18.29 m by 9.14 m) is that long"; hash
  unchanged (conversation-32). "show inside" (53 glass, 5 lifted), "real view", "explain".

The approved world's hash moved at steps 15, 22 and 27 only - an approval each time. The 1840x980 half (from 16:07) is
read below.

### K, LIVE run 10 at 1840x980 (16:07 to 16:25): the brief refused for what is wrong in the answer, as run 1 was

`logs/app/live-acceptance-1920x1080-20261031-160705.log`, 8 asked of the model. The model's answer: "House" with the
systems Foundation, Structural, Electrical, Plumbing, HVAC and 12 parts - a foundation, a structural frame, the seven
rooms, and "electrical wiring", "plumbing pipes" and an "HVAC unit" as parts with no sizes - 7 relations, no floor, no
walls, no roof, "separate_toilet opens_through hall". NEXA refused it with its reasons (conversation-0: the grey
stand-in blocks, the Timeline greyed, seventeen lines: no size is known for the wiring, the pipes and the HVAC unit; the
HVAC unit names a group with nothing in it; rooms stand on a floor and the answer names none; a toilet opening through
the hall; parts with the role mechanism and flexible parts NEXA cannot build). This is the refusal of live run 1
(01:32, frozen control 13: an answer that lists the services as parts to be built, with nothing that could build them,
is refused for what is wrong in it) - right by the owner's rule that unsupported requests stay refused with a clear
reason, and said here as what it is: NEXA builds no mechanism or flexible part, and a brief the model answers that way
is answered with the list, not a house. Open, and said: seventeen lines is a long first minute; a shorter refusal
("the model's answer names the wiring, the pipes and an HVAC unit as parts to build, and NEXA cannot build those; say
the brief again") is not written.

Of the twelve live runs of the day on the exact example (six this morning in I and J, six this afternoon in K, each a
fresh answer of the model): five ran the whole journey (runs 3, 5 and 6 this morning on the code of then; run 8 and the
1200x572 half of run 10 this afternoon, the latter on the final binary); two were refused rightly for a services-as-parts
answer (run 1 and the 1840x980 half of run 10); five were refused for gaps each fixed the same hour with the answer
frozen and tested (runs 2, 4, 7 and both halves of run 9: F6 to F12).

### K, the final checks on the final code (16:25 to 17:20)

- The native chain on the final code (`native-20261031-162520.log`, 16:25 to 17:09, a full rebuild - the test harness
  header now opens NEXA's log when `NEXA_TEST_LOG_DIR` names a folder): built; **80 of 80 suites passed** (`models_smoke`
  disabled), `unit_derivation` with F10, F10b, F11 and F12 and `unit_active_design` with K1 among them.
- The dependency check (16:26): 305 files, 0 violations. The word checks: `check-plain-words.py` 0; `check-no-domain-literals.py`
  0 violations against 142 words a brief can say.
- The Studio on the final headers (15:41 to 15:44, `studio-build-and-tests-20261031-154058.log`): built; 52 of 52
  in-engine tests, P10_38 and P10_39 among them.
- The command-line runner on the final `nexa.exe` (`baseline-cli.ps1 -Label cpK2`, 17:10 to 17:11, no model): cli-asking
  72 of 72, cli-modification 48 of 48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, cli-check 13 of 13,
  cli-conversation exit 0 (`scratch/cp0-baseline-20261030/frozen-cpK2/`); the protected journeys
  (`scratch/spaces/protected-20261031-171113`), the second brief (`spaces/cli-20261031-171118`) and the budget journey
  (`budget/cli-20261031-171125`) identical file by file to cpK (12:24) and so to cpJ5 (08:46) by `compare-journeys.py`.

### K, closed for the owner's ruling (17:15)

Everything K was asked for is built, checked and on D:: the draft drawn solid in sourced finishes, every visible control
pressed through the UI with a picture after each step at both sizes, take back and put back on a draft, the failed
candidate refused with the plot named, the hash unchanged except on an approval; two full live journeys of the exact
example this afternoon (run 8, and run 10 at 1200x572 on the final binary) and five frozen live answers with their
tests. No commit is made. Open, as said above: the band layout does not draw a stated room size that would fit; the
local model's answers vary run to run and a new shape is a new test (five fixed today, one refused rightly); a
services-as-parts answer earns a seventeen-line refusal; the finish colours are NEXA's renderings of words; the second
Asian Paints page was not fetched and IS 654's text not read; and the items I and J left open stand.

## L. The owner's own run of 2026-10-31 17:24 (an hour after K was reported), its RCA, and the fixes (2026-11-04)

The owner ran the app with their own brief, "Make a house for a family of 4 on a 60 by 30 feet plot beside the road,
budget 25 lakh." (`logs/app/run-nexa-app-20261031-172302.log`), typed their own sentences, and sent nineteen pictures. The
RCA (read-only, 2026-11-04) is in the conversation; the mistakes are 137 to 149 in the mistakes file. What failed, the
cause read in the code, and what was changed:

| the owner saw | the cause | the change |
|---|---|---|
| 17 minutes of loose grey boxes, then nothing, and the timer past "5 to 13 minutes" | since checkpoint C the sizes-milestone build ran only in tests; the preview was planned without completion, and a part has no role until the model's sizes pass, so no house could be planned before it | `BuildFromUnderstanding(true)` plans the preview as the final is - completed by NEXA (`PlanWorldCompleting`, no model) on a copy - with each part's role from its name for the sketch alone (`roleOfWord(headWord(name))`); a plan with walls and a roof is drawn solid as "<thing> - sketch, still working" (`ShowSketchOverlay(Plan, bAsHouse)`, `SketchIsAHouse`), else the parts as glass |
| "why it is taking much time?" refused in red | every sentence while the model works was "not done ... wait" | a question while it works is answered (`ProgressAnswer`, `WhyItTakesThisLong`): the step, the time so far, the model's speed now against 3 to 3.6 tokens a second on this machine and the free memory, the answers asked for again (counted in the progress callback); the Steps line says the same reasons when a step runs long |
| "add 1floor more" built a block called "1floor more" on the roof, "intent verified", built on approval | the "Read as" readings ran only once a version stood (`SayRead`, `!Revisions.empty()`), and the add reader split no number from a glued word and read "more" after the thing as its name | `SayRead` reads slips on a draft too, against the draft's own understanding and sizes; `amendAddImpl` splits "1floor" into "1 floor" (an ordinal stays whole), drops "more"/"again"/"too" after the thing; a thing NEXA has no word for is still a plain block (the owner's "chimini" of 21-23 Oct) and the reply now says "NEXA does not know what a X is, so it is a plain block" |
| "i want to create one more floor , means total 2 floor" refused on the word "i" | the add reader knew only "add", "put", "there is" | a person's opening words ("i want to", "please", "can you", "we need") are skipped; "create / build / construct / make / include" with "one more", "another", "N more" adds; the restating clause after a comma ("means total 2 floor", "i.e.", "in total") is cut and its total is held against the result: "You said 2 floors in total; there are now 3. Say how many there should be to change it." |
| "add 2 windows": the house blurred | a rebuilt wall's old pieces (red) and new pieces (green) were drawn in one place, and the view went Inside for a change of the outside | `ShowProposalOverlay`: a new piece of the same part standing where a standing piece stands takes its place - the old one is not drawn (`ENexaProposalMark::Replaced`), the new one drawn plain; green only where nothing of the house stood (the two windows), red only what is taken away with nothing in its place; Inside only for a change seen from inside (rooms, fittings, inner walls, services, stairs) |
| (the live run of 02:35) a third floor and "a balcony on the Roof" turned the view Inside: the roof lifted away, the new floor and the block seen through the house | the Inside rule read what a piece is (not a wall, roof or slab), never where it stands; stairs and what stands on the roof share one layer | Inside only while every new piece stands within the house as it stands (`StandsOutside`, the standing world's bounds); P10_40 adds "add 1floor more" (view kept, floor green) and "add a toilet" (looked at from inside); mistake 147 |
| a draft's reply never said what the sentence did | the contract's Requested block for a proposal held the sentence and "This would build the house (300 pieces)" only | the reading's own lines are in it ("Added the Second Floor above the First Floor ...", "You said 2 floors in total; there are now 3") |

Also: `roleOfWord` reads the room nouns `roomPurposeOf` already knew (toilet, store, study, office, garage, porch, ...),
so "add a toilet" is a room on a floor, not a block on the roof.

### L, checked so far (2026-11-04, 00:15 to 01:24)

- Native: the add reader's syntax-checked; `unit_active_design` K2 holds the owner's sentences (the chain's result below).
- The Studio (`studio-build-and-tests-20261104-010621.log`): built; **53 of 53** in-engine tests, with P10_40 (new:
  "add 2 windows" on the approved house - nothing red, the windows green, the view kept, "take back" restores every piece)
  and P10_29 and P10_35 (the owner's chimini runs) passing again after mistake 145 was undone.
- The owner's own words in the app, a REPLAY (`scratch/active-design/pictures-owner-words.ps1`; 8 answers from disk and 1
  asked of the model - one pass of this brief was not kept; `logs/app/owner-words-1200x572-20261104-011358.log`,
  `owner-words-1920x1080-20261104-011849.log`, captured at 1840x980; a picture every 30 s of the wait): the sketch is a
  solid house from 30 s in, card "House - sketch, still working" (waiting-0-00 to -03 at both sizes, read); the draft
  304 pieces; Real View, Inside, Timeline, the slider; "make roof flat"; "add 1floor more" two storeys (conversation-10,
  read); "approve" refused over budget (46.16 lakh against 25), "approve over budget" version 1, 300 entities, hash
  6575539041740040032; "i want to create one more floor , means total 2 floor" proposed a third floor with "You said 2
  floors in total; there are now 3"; "reject" kept the hash; "add 2 windows" 2 green, 7 in their place, 0 red, inside
  off (conversation-17 at 1840x980, read: the two windows tinted, no blur); "take back" withdrew it; "add a toilet" a room
  on the First Floor seen inside; "add a balcony" a plain block, said so; "make another bedroom"; "take back" to the
  draft before it; "explain".
- The native chain (`native-20261104-012501.log`, 01:25 to 01:54): built; **80 of 80 suites passed**, `unit_active_design`
  with the six K2 checks of the owner's sentences. The dependency check: 305 files, 0 violations; the plain-words and
  domain-literals checks 0.
- The command-line runner (`baseline-cli.ps1 -Label cpL`, 01:54 to 01:56): cli-asking 72 of 72, cli-modification 48 of
  48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, cli-check 13 of 13, cli-conversation exit 0; the protected
  journeys, the second brief and the budget journey identical file by file to cpK2 (2026-10-31 17:11).
- The live run of the owner's words (`pictures-owner-words.ps1 -Live`, 01:56 to 02:37; the answer cache off, a picture
  every 30 s of the wait, "why it is taking much time?" said four minutes in), on the 01:06 binary:
  - 1200x572 (`owner-words-live-1200x572-20261104-015741.log`): nothing on screen for the first 3 minutes (the parts
    pass ran at 1.6 tokens a second, 402 MB free; the Steps line said so); from 196 s a solid sketch house of 214
    pieces, card "House - sketch, still working", growing to 250; the question at 4 min 5 s answered, not refused
    (waiting-0-07, read). **The final answer was REFUSED** at 13 min 36 s: "no chain of 'supports' leads from the top
    storey down to the foundation; ground_floor connected to nothing". Cause (mistake 146): the live answer had the
    Foundation carrying the Basement, and the builder's choice of a carrier for the lowest storey ran only when the
    foundation carried nothing at all. Fixed in `storey_envelope.hpp` `propose` (the choice is made when nothing carries
    the lowest storey, whatever else the foundation carries); the answer is kept as
    `qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0157.json` and planned in
    derivation test F13 (40 of 40 derivation checks).
  - 1840x980 (`owner-words-live-1920x1080-20261104-021418.log`): the whole journey, live. Sketch from 192 s (229
    pieces, solid); the question at 4 min 4 s answered (waiting-0-38, read: the reply names 1.9 tokens a second against
    3 to 3.6 and 603 MB free); the draft at 20 min (262 pieces, a pitched roof; Inside shows the rooms, conversation-2,
    read); "make roof flat" 177 pieces (the rafters gone) - **but Inside then drew no near wall as glass** ("0 glass",
    conversation-8: the rooms seen only from above), nor on the approved house (conversation-13: an empty top floor, the
    rooms below hidden); first written down here as "the rooms kept" (mistake 148); "add 1floor more" two
    floors, "Every room stays on the floor it is on; the new floor is open"; "approve" refused over budget; "approve
    over budget" version 1, 249 entities, hash 9669429626733124925 (conversation-12, read); "i want to create one more
    floor , means total 2 floor" a third floor proposed, green on top (conversation-15, read), "You said 2 floors in
    total; there are now 3"; "reject" kept the hash; "add 2 windows" 2 green, 7 in their place, 0 red, inside off;
    "take back"; "add a toilet" a room on the First Floor; "reject"; "add a balcony" a plain block on the roof, said so;
    "make another bedroom" a second bedroom on the Ground Floor; "take back" to the balcony draft; "explain".

### L, after the live run of 01:56 (2026-11-04, 02:37 to 04:2x)

- The Studio on the foundation fix (`studio-build-and-tests-20261104-023742.log`): **53 of 53**. On the view rule and P10_40's
  floor and toilet steps (`-024544.log`): **53 of 53**.
- The native chain on the foundation fix (`native-20261104-025019.log`, 02:50 to 03:16): built; **80 of 80 suites passed**.
- Inside drawing no glass (mistake 148), followed to its cause:
  - the plan replayed off the engine, the live answer rebuilt from its own recorded answers
    (`nexa cache-from-transcripts`, `nexa understand`, `nexa converse "make roof flat"`, and
    `scratch/active-design/flat-roof-layers/facing.py` with the camera's place from the log): 10 wall pieces face that
    viewer on the flat-roofed draft, as on the pitched one - the plan was right;
  - the same answers replayed in the app (`owner-words-1920x1080-20261104-033013.log`, `NEXA_ANSWER_CACHE_DIR` set to
    them): 10 glass on the flat-roofed draft, 12 on the built house, line for line the live journey otherwise
    (conversation-8 and -13 read: the near walls glass, the rooms behind them);
  - the live rerun on a binary that logs every wall the view holds (`owner-words-live-1920x1080-20261104-035414.log`): on the
    built house "outer walls: 27 pieces, 15 facing the viewer, 0 glass", each one `layer=wall facing=1 inside=1
    highlighted=0 coarse=0 mark=0 glass=0` - the rule said glass, and no glass was drawn (conversation-13 read: solid walls,
    an empty top floor). Cause: `GlassMaterial()` (NexaEntityActor.cpp) held the glass material weakly and tried to load it
    once; when every piece drawn as glass had gone (a draft redrawn, or approved and built), the engine's collector could
    take it in the app (run with -game; the editor the tests run in keeps loaded assets), and from then on no piece could be
    glass. When the collector ran decided which step failed: the flat-roofed draft at 02:35, the built house at 04:0x, none
    in a two-minute replay.
- The live rerun of the owner's words (`pictures-owner-words.ps1 -Live`, 03:36 to 04:13; the answer cache off):
  - 1200x572 (`owner-words-live-1200x572-20261104-033737.log`): **the brief admitted live** (the foundation fix), the draft
    at 13 min (248 pieces); the sketch a solid house from 125 s (waiting-0-03), the question at 4 min answered with the
    reasons (waiting-0-07, read); Inside glass at every step (13, 13, 15 walls); "add 1floor more" two floors; "approve"
    refused over budget, "approve over budget" version 1 (213 entities); the third floor green on top in Real View
    (conversation-15, read); "add 2 windows" 2 green, 0 red; "add a toilet" looked at from inside; "add a balcony" the block
    green on the roof, the view kept (conversation-22, read); "make another bedroom" on that draft: **the view kept outside,
    the bedroom not seen** (my first view rule; fixed below); "take back"; "explain".
  - 1840x980 (`owner-words-live-1920x1080-20261104-035414.log`): the whole journey; Inside on the built house and on the
    toilet draft drew no glass (the collector, above); conversation-23 read: the bedroom on the balcony draft not seen.
- Fixed since: the view looks inside when more of what is new stands within the house than outside it, and "within" is the
  plan's own `on_storey` - a piece on a storey that stands - not the house's bounding box (under a pitched roof a block on
  the roof and a whole new floor lie inside the box: P10_40 failed on it at 04:19). P10_40 adds "add a balcony" (view kept)
  and "make another bedroom" on it (looked at from inside). The glass material is rooted for the run and loaded again if
  it is ever gone; P10_41 (the live answer of 02:14 kept as
  `qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0214.json`; Inside on the draft, "make
  roof flat", Inside, "add 1floor more", "approve" refused over budget, "approve over budget", Inside on the built house)
  runs the collector as the app does - **red without the fix** (`studio-build-and-tests-20261104-042135.log`: "20 pieces,
  10 facing the viewer, 0 glass") - and with it green: the Studio **54 of 54** (`studio-build-and-tests-20261104-042539.log`).
- The command-line runner on the foundation fix (`baseline-cli.ps1 -Label cpM`, 04:26 to 04:28): cli-asking 72 of 72,
  cli-modification 48 of 48, cli-owner-run-1851 138 of 138, cli-timeline 48 of 48, every cli-conversation world passed
  the evaluator; every one of the 430 files identical to cpL (01:54) once run stamps, timings and the run's own folder
  name are taken out (`scratch/cp0-baseline-20261030/compare_runs.py`); the protected journeys, the second brief and the
  budget journey identical file by file.
- The live run of the owner's words on the 04:25 binary (04:28 to 05:09; the answer cache off):
  - 1200x572 (`owner-words-live-1200x572-20261104-042929.log`): the whole journey; Inside glass at every step (13, 13, 15,
    19, 15, 15 walls; conversation-13 read: the near walls glass, the rooms behind them); the bedroom said on the balcony
    draft looked at from inside (conversation-23 read: the bedroom green on the Ground Floor, the block above); the third
    floor looked at from inside this time (its new pipes and wiring through the floors that stand outnumbered its walls;
    conversation-15 read: the new floor green glass on top, the house seen through below it - no overlap).
  - 1840x980 (`owner-words-live-1920x1080-20261104-044601.log`): the whole journey; Inside glass at every step; the third
    floor seen from outside (109 new pieces on the new storey, 41 within the house). **Two new faults, from this answer's
    shape** (the model named the roof "Roofing"): "make roof flat" read as "make Living Room flat" and applied to it, and
    "add a balcony" asked where (mistake 149). Fixed in `partsCalled`, `nearestPart` and `namesTheTopCovering`; the answer
    kept as `owner-brief-25-lakh-live-answer-20261104-0446.json`, test K3 (`unit_active_design` 33 of 33 on a single-target
    build, `unit_derivation` 40 of 40).
- After K3: the Studio **54 of 54** (`studio-build-and-tests-20261104-051623.log`); the native chain
  (`native-20261104-052235.log`, 05:22 to 05:50) **80 of 80 suites passed**; the dependency check 305 files, 0
  violations; the plain-words and domain-literals checks 0; the command-line runner `-Label cpN` (05:50 to 05:52): asking
  72 of 72, modification 48 of 48, owner run 138 of 138, timeline 48 of 48, every conversation world passed, every file
  identical to cpM; the protected journeys and the second brief identical; the budget journey changed in one reply, for
  the better and by the same rule: "make the hall 5 m long" was read as "make the Walls 5 m long" ("hall" a letter from
  "wall", a room word taken for a wall) and is now answered "This house has no part called 'hall'" with the parts listed.
- The last live run of the owner's words, on the 05:16 binary (05:52 to 06:35; the answer cache off):
  - 1200x572 (`owner-words-live-1200x572-20261104-055402.log`): the whole journey; Inside glass at every step (13, 13, 15,
    19, 15, 15, 15, 15 walls; conversation-13 read); "add 2 windows" two green windows, no blur (conversation-17 read);
    this answer had a Balcony room of its own, so "add a balcony" added a second one on the Ground Floor.
  - 1840x980 (`owner-words-live-1920x1080-20261104-060914.log`): **the brief was refused after 23 minutes** (conversation-0
    read: 17 loose parts as glass and a list of reasons, among them "make the Kitchen 40 cm long"). The model's answer
    gave "Heating System", "Cooling System" and "Mechanical Ventilation" the role mechanism (attached to the wall, moving
    nothing); any mechanism requires the moving-joint capability (`planning_service.hpp` `deriveRequirements`), which no
    house builder provides, so no provider could build the house. Tried (06:35 to 06:40) and taken back: requiring the
    joint only for a mechanism something moves lets the house builder be chosen, and the answer then stops on three more
    things - nothing said to carry the Ground Floor NEXA adds, the heating and cooling "systems listed as parts", and a
    layout with "not enough depth either side of a corridor". Not fixed; the answer is kept as
    `owner-brief-25-lakh-live-answer-20261104-0609-refused.json` for that work. The binaries and the source are as verified
    (the command-line tool rebuilt from it at 06:40, the answer refused as before).
- Tally of the live runs of the owner's brief this night: 8 (01:57, 02:14, 03:37, 03:54, 04:29, 04:46, 05:54, 06:09);
  admitted 6, refused 2 (01:57 - fixed, F13; 06:09 - open, above). Each live answer is a new shape; the model's own
  answer time was 13 to 23 minutes against the "5 to 13 minutes" NEXA says, at 1.6 to 1.9 tokens a second.

## M. The look of a building: NEXA-3's look in NEXA-4 (the owner's request of 2026-11-04 evening; built 22:45 to 00:45)

**Asked.** With six pictures of the owner's NEXA-3 web viewer: "this time only ui improvement ... you need to add in this ui
name tag ... for each room ... also add the sunlight, night ... we have seprate way to see gorund floor and 1st floor ...
1) tag name is must 2) night, afternoon, morning 3) and you can see colour of the envineomot and house it look real ...
make sure don't edit any file folder from the nexa 3 folder". A plan was written in the conversation, the owner approved it
("yes start working now"): room tags with the size in feet, Morning / Afternoon / Evening (first) / Night and the day
passing, a real outdoor scene and house colours, a floor at a time inside; nothing NEXA-3 has that is not asked (no car,
water tank, dish, lamp posts, wires, compass, demo, tile grout or photo textures). NEXA-3 was read only; nothing in it changed.

**Built.** All of it is the view: nothing reaches the world, no revision is recorded, the content hash never moves (P10_42).
- The data, `backend/assets/knowledge/vocabulary/look-v1.json`: every number with the NEXA-3 file and line it came from
  (visual-bible.json presets, gl/scene.js light and haze, gl/architecture.js lawn, road, curb and trees, renderer.js
  colours); where NEXA-4 chose (the sun by the compass, the calibration), the file says so and why.
- Outdoors (`NexaStudioGameMode`): a building, a house being sketched or an empty world stands on grass to the horizon in
  NEXA-3's haze, with the plot the brief gave (60 by 30 feet here, long side along the house), the road the brief said
  (on the front when no side is said), NEXA-3's three trees and its distant tree line; the sun casts the house's shadow;
  NEXA-3's hemisphere light is five shadowless fills. Anything else keeps the white room. The ground is the lowest
  storey's elevation - the planner's own rule (`construction_schedule.hpp`).
- The times of day: chips in the top bar (Morning, Afternoon, Evening, Night, Day passing); a change eases in 2 s, the
  passing day 7 s and holds 2.5 s, in NEXA-3's order; at night the lamps glow and window panes glow warm.
- Room tags (`SNexaRoomTags` in the panel): each room's own name and its size in feet in NEXA-3's pill; NEXA-3's laws -
  the real view names the chosen room only, Inside names every room, a floor at a time names its own; the rooms where people
  live and cook, and the biggest bedroom of each storey, always speak; the others when the view gives them room; a room a
  solid wall of another storey hides is not named; a tag that would lie on another moves by its own height.
- A floor at a time: a chooser beside the tool rail while looking inside (Whole house, then each storey, top first); the
  storey's walls cut at NEXA-3's 1.4 m (outer) and 1.15 m (between rooms), the storeys above and the roof lifted away.
- House colours (`finishes-v1.json`): walls NEXA-3's cream #f3ecdd, inner walls its #f2ece0, the tiled roof a burnt-clay
  terracotta (the old value drew salmon pink outdoors).
- The tool rail, the timeline and the footer stand on glass, so their words read on grass and at night.

**Checked.**
- In-engine tests: 55 of 55 on the builds of 23:35 (54 + P10_42 failing - the test read one frame early; fixed), 23:58,
  00:17 and 00:28 (the last on the final source). P10_42: every room of the draft named with its size and storey; two
  storeys after "add 1floor more"; the ground floor alone lifts the floors above away and cuts its walls low; Real View ends
  it; the lamps lit at night and dark by day; only the envelope casts the sun's shadow; the times of day; the brief's plot
  (1828.8 by 914.4 cm) and road; the content hash never moves.
- Three picture runs of the owner's brief (the live answer of 01:57, started from the saved answer; every control pressed
  through its own handler), each at 1200x572 and 1920x1080, 21 steps: `third_party/ai_agent_debugging/pictures/live-verify/look-*`.
  Measured (`scratch/active-design/png-sample.py`): the first run's lawn (197, 206, 139) against NEXA-3's (147, 164, 104),
  the house on its 1.5 m foundation, the front in shade, a salmon roof, walls grey-green, the grey words on grass; the last
  run's lawn (167, 178, 103), the house on the ground, the front lit by the evening sun, a terracotta roof, cream walls,
  shadows of the house and the trees, the four rooms named on the ground floor, lamps and windows lit at night, 75 to 78
  frames a second at 1200x572.
- `check-plain-words.py` and `check-no-domain-literals.py`: 0 violations; `pack_location.hpp` compiled with the native g++.
- The owner's way of starting (mistakes 150 and 151): `run-nexa.cmd` at 00:32 and again at 00:33, each closed by its
  button, each pictured with the window itself (`pictures/owner-launch-look-1-003309.png`, `-2-003346.png`): the panel
  laid out in 1200x572 after 30 s and 23 s, the time of day chips, the tool rail on glass clear of the view buttons, the
  empty world outdoors.

**The mistakes of this work** are 154 to 156 of the mistakes file (light numbers from a half-remembered model of the
engines; the ground put at the foot of the foundation; a test that read one frame early).

**Open for the owner's ruling.** Not committed. Night is dark, as NEXA-3's is (its exposure x0.75 kept). The rooms' sizes
on the tags are what the planner laid out (here four rooms of 28 by 9 feet).

## N. The owner's visual-quality brief of 2026-11-05 ("Incremental 4D Visual Quality Improvement", strict preservation)

**Asked.** The owner's own run of 00:39 to 00:55 (`logs/app/run-nexa-app-20261105-003944.log`: "Create a small two-storey
family home with a ground floor and a first floor.", then "make roof flat", then the times of day, Inside and the floors -
on the draft, never approved) and 13 screenshots, with the brief: preserve the architecture, the conversation and proposal
workflow, the times of day, the camera, Real View and Inside, the floors, the timeline, selection and the separation of a
proposal from what is built; fix in order A layout and geometry, B walls and floors, C room labels, D furniture and
fixtures, E materials (subtly), F lighting ("Correct the excessive darkness in Night mode"), G camera ("Avoid showing the
underside of the building as the default view"); generic, never for this house; no requested size changed; no hard-coded
visual fix. Part way: NEXA-3 is not the source - fix in NEXA-4, from published sources.

**Baseline**, measured on the owner's own house (the answer of 00:43, `third_party/ai_agent_debugging/scratch/visual-quality/
owner-0043-understanding.json`, built by `nexa build`, measured by `scratch/visual-quality/measure-world.py` into
`owner-0043-measure.txt`):
- the stair one sloped plank 3.9 m long at 40 degrees, its top inside the first floor's slab;
- the sofa in the front door's swing, the table in the living room door's;
- every room's switch 6 cm inside its partition;
- the furniture as blocks: a sofa a seat and a back, a double bed with one small pillow, the kitchen counter one box with a
  box standing on it for the sink; every door leaf and window pane standing bare in its hole;
- night at about a sixth of the evening's light under a near-black sky (NEXA-3's numbers); the camera free to go under the
  ground (by design, for any thing); a floor seen alone with risers and the stair standing up through its cut; Inside on the
  whole house naming the ground floor's rooms through the first floor's floors.
- Not a defect: "the kitchen's light inside the stair", which my script read off the sloped plank's world-axis box
  (mistake 158).

**Built** (generic: rules over the plan, the layout and what is drawn; no house, room or size of this run in the code).
- A, the stair (`storey_planner.hpp`, `storey_envelope.hpp`): steps as built - risers of at most 190 mm and treads of at
  least 250 mm (NBC 2016's limits for a residence as the guides quote them; the code's own text was not read), the stair's
  run worked out from them; a waist under the steps; a handrail 0.9 m above the nosings on each side no wall stands beside,
  on posts about a metre apart, ending 5 cm under the slab above. The owner's house: 13 steps of 179 by 250 mm at 36 degrees.
- A, clear of the doors and the stairs (`service_planner.hpp`): a door keeps its leaf's sweep clear on both sides of its
  wall (as deep as the leaf is wide and 5 cm past each side; interior guides give 750 to 900 mm, no code sets a number); a
  stair its foot landing, its flight, its head landing and the ceiling over its flight; and the blocks drawn for parts with
  no layout (one rule for where they stand, `placedMarkerAt`, shared with the envelope). A piece against a wall moves along
  it to the nearest clear place, else to another wall of its room, turned to face out from it; a piece standing free moves
  any way; furniture with no place left is left out and anything else stays; every move is said in the assumptions. The
  owner's house: the table and Bedroom 2's bed moved along their rooms, the kitchen's light from over the stair, the sofa
  to the living room's east wall; all eight doors clear.
- A, a switch stands on its partition's face (`service_planner.hpp`).
- D, furniture as it is built (`storey_envelope.hpp`): a sofa's arms (0.62 m, the low end of the 0.61 to 0.81 m the
  furniture guides give); a bed's headboard to 1.0 m and a pillow for each sleeper (two on a bed 1.2 m or wider, 650 by
  420 mm); a counter's plinth 5 cm back, its cupboards, a 4 cm stone worktop and the sink's bowl set into it; a WC's
  cistern at its end against the wall - each on the side it stands against, read from its own axes, not the room's nearest
  wall.
- D, a frame in every door and window (60 mm members, as deep as the wall up to 100 mm, teak round a door and white round a
  window unless a material was said; a mullion in a window wider than 0.9 m), pieces of their wall, built with it.
- F, night (`look-v1.json` with its `night_note` and sources, the game mode): NEXA-4's own numbers - the exposure the
  day's, the fill 0.30 in a moonlit blue (a new `fill_tint`; the other times have none), the moon 1.6, a deep-blue sky -
  and a warm light (2,000 lm, 2700 K, reaching 4 m, no shadow) under each lamp while looking inside at night, in a draft as
  in a built house.
- G, the camera (`NexaCameraPawn`): outdoors, with a building on the ground, the eye stays 0.5 m above it - a tilt that
  would carry it lower is not taken (the turn of the same drag is), a zoom or a pan stops there. In the white room and with
  nothing built it goes anywhere, as before.
- C, the tags (`NexaStudioPanel.cpp`): a room's floor on another storey hides a tag as a wall of another storey does; a tag
  moved off another stays over its own room.
- The floor view (`NexaEntityActor.cpp`): the services and the structure are cut at its plane as the walls are - upright
  pieces up to it, a stair's waist and rails shortened from their upper end.
- The proposal's view (`NexaProjectionSubsystem.cpp`): what is new on the outer walls, the roof or a floor counts as seen
  from outside (the new frames and the furniture kept clear of a moved door had turned "add 2 windows" Inside; mistake 160).
- Tests: P10_43 (the eye above the ground tilted round both ways, a zoom and a pan; the white room still goes under; a floor
  alone cuts its pipes and its stair); D6 of the 11:28 run follows the words' own rule for a part named by its storey.

**Checked.**
- Native: the full build of 01:28 to 02:04, 78 of 80 suites (D6, the test's phrase; V9, my frames named "window"); fixed;
  the eight suites these headers touch 8 of 8 at 02:20 and at 02:31 after the last backend change; the full build again
  from 03:09 on the final source: 80 of 80 (`logs/build/native-20261105-030940.log`; plain words and no domain literals
  among them).
- The owner's way of starting: `run-nexa.cmd` at 03:31, the window itself pictured
  (`pictures/owner-launch-visual-quality-033212.png`): the panel laid out in 1200x572 after 66 s, the empty world outdoors,
  closed by its button; the log's only errors are the engine's own, the same four as in the owner's run of 00:39.
- The owner's house measured after (`owner-0043-measure-after3.txt`): no fitting meets a wall, a piece of structure or
  another fitting (seven did - every room's switch - and an eighth was my script's misreading, mistake 158); all eight
  door swings clear (two were blocked); the stair as above; the 70 slab-and-partition
  overlaps the same as before (walls standing up to the slab above).
- Studio: 56 of 56 in-engine tests on the build of 02:42 (P10_40 failed on 02:38's - the view rule, fixed) and again on
  02:54's (the harness's zoom control).
- Pictures, the owner's own sentences ("Create a small two-storey family home with a ground floor and a first floor.",
  "make roof flat", the times of day, Inside, the floors, then "approve"), each at 1200x572 and 1840x980:
  `third_party/ai_agent_debugging/pictures/live-verify/visual-*-20261105-0246*/0249*` and, close and with the camera
  tilted down, `visual2-*-20261105-0303*/0305*`; crops in `pictures/visual-quality/`. Seen: night readable - the sky deep
  blue (47, 69, 100), a moonlit wall (101, 117, 130) against the evening's (217, 206, 176), a wall in shade (37, 49, 45)
  against (171, 178, 109) (`scratch/active-design/png-sample.py`), the window panes lit in their frames; Inside at night
  every room in its own warm light; the ground floor alone with the stair's steps, posts and rails and the risers cut at
  its plane; the sofa with its arms, the bed with its headboard and two pillows, the WC's cistern at the wall, the counter
  with its worktop; doors and windows in their frames; two tilts downward stopped the eye at 3.5 m, looking level at the
  house on the ground ("eye=347 cm (kept above the ground)" in the run's log), where they would have gone under; in
  whole-house Inside from above, the ground floor's kitchen and bedroom, under the first floor's rooms, are not named (five
  rooms are, the ones the eye sees through the glass; which rule hid each of the two, the floor or a wall of the storey
  above, the run does not say).

**Not done, and why.**
- The opening in the floor above a stair: a slab is one piece per storey (Option A), and the realisation tests G2 and G3
  hold that the upper slab covers its storey whole. The stair's top steps stand inside that slab, out of sight from above,
  and its rails end under it. An opening needs that rule changed: the owner's ruling.
- The tags' sizes are the planner's (to the middle of a partition), as the room's card and NEXA's replies give them; wall
  face to wall face a room is 6 cm less for each partition.
- The gables' steps, a camera inside a wall, and materials beyond the frames, the worktop and the bowl: not changed.
- Found in the pictures, not changed: the stair stands where the planner always puts it (1 m from the west wall, 1.5 m in
  from the north), whatever room that is - here the kitchen, its flight 13 cm from the front of the counter, where a
  person stands to use the sink. The layout gives a stair no space of its own; giving it one changes the floor plan, which
  the brief rules out: the owner's ruling. Whole-house Inside names the rooms of both floors that the eye sees through the
  glass walls; at 1200x572 five pills crowd a small house.

**Open for the owner's ruling.** Not committed.
