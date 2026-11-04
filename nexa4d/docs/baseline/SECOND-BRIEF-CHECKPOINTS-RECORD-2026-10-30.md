# The owner's second brief: checkpoints 0 to 10 (record, 2026-10-30)

Written for: the owner, and any AI agent that works on NEXA after this.

The owner's run of 08:29 to 08:41 ended with a second brief that built nothing ("I want a 3 BHK duplex house facing
east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh"). A review the owner pasted at 11:00 set eleven
checkpoints; this record follows them in order and holds the evidence of each. Every result says where it came from:
the app with the live model, the app from saved answers, the CLI from a saved understanding, a unit test.

## 0. The state protected before any edit

Taken 11:11. Nothing in the tree was reset, stashed, cleaned, overwritten or committed; git was only read.

- Branch `master`, commit `427db8b407c2ef4cd0f4f495096ac6e5ef335e9c`; 20 files changed and 14 untracked (the G1 brief
  reader and the work of 29 and 30 Oct, not yet committed).
- A copy of all of it on D:: `third_party/ai_agent_debugging/scratch/cp0-baseline-20261030` - `tracked.patch`
  (`git diff --binary HEAD`, 135,643 bytes), `untracked/` (the 14 files), `tree.txt` (the status and the SHA-256 of
  every changed and untracked file), `evidence.txt` (the SHA-256 of every artifact below), and
  `third_party/ai_agent_debugging/scratch/cp0-baseline-20261030/make-baseline.sh`, which made them.
- Tools: scripts run with the Python inside the repository on D: (`.tools/python-embed`, 3.13.0), not `C:\Python313`;
  hashes with w64devkit's `sha256sum` on D:. git, PowerShell and the shell itself are installed on C: and are only run.

### The evidence of the second brief, and where each piece came from

| artifact | what it is | made by |
|---|---|---|
| `logs/runs/20261030-082933/nexa-run.txt` | the app's log of the owner's run | the app; the first brief from saved answers, the second brief with the live 7B model, stopped by the owner at 527.9 s |
| `logs/app/run-nexa-app-20261030-082858.log`, `logs/app/nexa-studio30102026.txt` | the engine's log, and the day's NEXA log | the app |
| `logs/outcomes/outcomes-studio-20261030-082955.jsonl` | one record per sentence: what was said, the reply, the pieces before and after | the app |
| `logs/model/nexa-llama-server.log` | the model runtime: `qwen2.5-7b-instruct-q4_k_m.gguf`, 4 slots of 4,096 | the model runtime |
| `builds/cache/answers/e1ab2b89d1c6a7f1.json`, `415146a629d26f0f.json`, `6f310b16be484407.json`, `8c50aa0d9d5e239d.json` | the four answers the live model gave the second brief (08:33 to 08:39), kept | the live model |
| `third_party/ai_agent_debugging/pictures/live-verify/brief-1920x1080-20261029-202451/understanding-0.json` | the first brief's understanding (the model's answer of 29 Oct 20:24) | a saved understanding |
| `third_party/ai_agent_debugging/scratch/rca-0830/replay` | the owner's first four sentences replayed: 289, 202, 248, 248 pieces | the CLI from that saved understanding, no model |
| `third_party/ai_agent_debugging/scratch/rca-0830/control-east.json`, `control-roadside.json`, `control-noroad.json` and their folders | the same saved understanding with only its sentence and name replaced | the CLI, no model |
| the owner's eight screenshots, 08:30:37 to 08:41:31 | pasted into the conversation | they sit in the session's folder on C:, which is not touched; they are not hashed |

The hashes of all of these are in `third_party/ai_agent_debugging/scratch/cp0-baseline-20261030/evidence.txt`.

### What is protected, and the checks that guard it

- The approved two-storey home (the outcome contract and the Inside view, approved 2026-10-29 on commit `427db8b`):
  the frozen answer `qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json`; its journey ("make the first
  floor 50 cm taller", "explain", "take that back") gives world fingerprints 5061379996908704920, 9790257410342765935,
  5061379996908704920 through the CLI (28 Oct, again at 01:01 today:
  `third_party/ai_agent_debugging/scratch/brief/fix/journey-site-check`); the Studio test P10_37 holds the same
  journey on screen.
- The first brief's house (awaiting the owner's ruling): 289 pieces, CLI fingerprint 2741946145332477304.
- The full chain of 01:06 today: 79 of 79 native suites, the dependency contract 299 files and 0 violations, the
  Studio's 50 tests (`logs/build/friday-chain-20261030-010606.md`).
- The six frozen CLI scripts of `qa/tools`, which the chain does not run, run now as the baseline
  (`third_party/ai_agent_debugging/scratch/cp0-baseline-20261030/frozen-before`): cli-conversation, cli-modification,
  cli-owner-run-1851, cli-timeline and cli-check pass; **cli-asking fails, 66 of 72**.

### A failure already in the tree (F0)

cli-asking's turn "add windows 2" fails on all six frozen homes. NEXA adds the two windows and says where it chose, but
the reply says "Say another floor or side to move them" without its full stop, and the frozen script holds that
sentence whole. The reply contract of 28 Oct takes the end mark off the sentence that says what NEXA chose
(`withoutEnd` in the Assumed block of `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`); the last full
pass of the script was 24 Oct 18:58 (`docs/results/asking/cli-asking-20261024-185836`, 72 of 72). It is mistake 58
again, and it went unseen because nothing ran the frozen scripts after 28 Oct. It is corrected with the first code
change (section 2) and shown by the same script.

## The owner's direction of 12:10: one mechanism for every space, never the case pointed at

The owner, after checkpoint 3: "you are not making genrice for exmaple, dining room, haal, study room , vehical parking ,
store room etc. there are so many thing inside a house and also depednecy upon user/client which type of house ... firt
you need to gather the infromation after then make it into sturcutre way in the realtion form then you need to decide
everything". Checkpoints 4 and 5 had been planned around the words shown ("BHK", "duplex", "the bathroom inside the
bedroom"); that is mistake 87. They are replaced by one mechanism, in this order:

1. **Gather** - NEXA's own model reads the documents on this machine for every kind of space
   (`machine-learning/knowledge/tools/read_requirements.py`, unchanged since 22 Oct: any part name, every statement
   citing its passage, every number checked against it), and the statements become claims of the requirements pack
   (`machine-learning/knowledge/tools/build_pack.py`): what a space is for, what it needs, its sizes, and where it may
   stand towards others. The kinds read are not chosen by the agent: they are every space the Model Building Bye-Laws
   2016 define or set requirements for (its definitions, pages 18 to 34, and chapter 4, pages 69 to 72: habitable room,
   kitchen, bathroom, water-closet, store room, private garage, parking space, porch, balcony, lobby, corridor,
   courtyard, basement, loft, mezzanine floor, barsati, pantry, verandah), and every kind a person named in the
   owner's runs or examples (bedroom, living room, hall, dining room, study room, pooja room, utility room). Any other
   name a person says later is read the same way.
2. **Structure** - one programme of spaces with relations, each with who said it: inside, beside, entered from, on
   which floor, outside the house; from the person's brief and sentences, then the documents, then the model's answer.
3. **Decide** - the kind of house (rooms and floors from the person's words, the documents' kinds of dwelling and
   NEXA's stated conventions) and every relation, said as assumptions the person can change.
4. **Place** - one layout for any space: inside another (a region taken from its host, with its door to the host),
   beside, on a floor, with the documents' least sizes; refused in words when it cannot fit.
5. **Verify** - each relation and size checked on the built world.

The reading runs with `C:\Python313`, by the owner's choice of 12:40 (no Python on D: has scikit-learn; a D: copy was
being made at `.tools/python-knowledge` when the download of its last package was refused by the permission system).

## 1. Reproduced, through the CLI and the app, before any code change

The old binaries (the chain of 01:06). Folder: `third_party/ai_agent_debugging/scratch/cp1-reproduce`.

**The CLI, with the live model** (`understand-before.txt.out`, 11:17 to 11:30, 822 s; the four answers the app's
run of 08:33 had kept came back from the cache at once, the rest from the 7B):

- the sentence's head was "roadside": NEXA's own line says "the store knows nothing about 'roadside'", so the model
  answered with 0 of the knowledge pack's claims about houses (the first brief, read with the head "house", had 24);
- the model's name was "corrected" to itself ("removed: the model's name for it, '3 bhk duplex house facing east'; the
  name you asked for is kept") after two re-asks;
- the model's answer (`understand-before.json`, kept as the fixture
  `qa/tests/fixtures/owner-briefs-20261030/second-brief-answer-20261030-1130.json`): 18 parts - three bedrooms
  nested one inside another, three bathrooms the same way, a kitchen, a living room, a facade inside the windows that
  also contains them, and four supply systems listed as parts of the structure; no floor (the word "duplex" was not
  read);
- built with `nexa build` (`build-second-old.txt`): refused - the false subject check; four systems listed as parts;
  two systems with no parts; "a part contains itself through others". The last three are faults of the model's answer
  and are right to refuse.

**The app, from the same answers** (`third_party/ai_agent_debugging/logs/app/second-brief-before-1920x1080-20261030-113311.log`,
cache 0/12/0, no model loaded; pictures in
`third_party/ai_agent_debugging/pictures/live-verify/second-brief-before-1920x1080-20261030-113311`): the same
refusal word for word; conversation-0 lists the false subject line first, the Understood tab shows the nested bedrooms
and "Nothing is built yet". The same input took both paths to the same end.

**The controls** (`build-east-old.txt`, `build-roadside-old.txt`, `build-noroad-old.txt`; the answer that built the
first brief, with only the sentence and the name replaced):

| sentence | head read | knowledge offered | the floor's footing | result |
|---|---|---|---|---|
| "I want a 3 BHK duplex house facing east" | east | 0 claims | "realised by 'Structural Frame' (derived)" | built, 289 entities |
| the full second brief | roadside | 0 claims | "(provisional) ... alternatives: Interior Walls" | refused: support path; "about something else" |
| the full brief without "roadside" | on | 0 claims | the same provisional choice | refused: the same two reasons |

The knowledge offered was the same in all three, so it is not what decides the footing. What does: when a floor's
footing is open, the builder proposes one and `adoptOpenDesign`
(`backend/libs/application/include/nexa/application/planning_service.hpp`) takes it only when every check of the
understanding then passes - a rule of 22 Oct (a choice that leaves the build refused for another reason is not
written). With the false subject failure, the choice was held back, and the gate reported the support path missing as
a second reason. The CLI log at 11:24:24 holds "Builder's choices : the thing could still not be built with them";
it did not say why (`logs/cli/nexa-cli30102026.txt`). This is the support-path mismatch of the review: the saved
understanding with a `realized_by` edge that it cites is the first brief's replay, where the choice was taken.

## 2. The head is read from the name (checkpoint 2)

`backend/libs/application/include/nexa/application/request_anchor.hpp`: the head is now read from the same phrase as the
name (`anchor_detail::headOf`): the last word before what follows the noun (a preposition or a participle that ties the
thing to something else - "facing", "on", "near", "made" ...), with numbers ("3 bhk", "30 by 40") and closing fillers
passed over, made singular by the interpreter's own rule. The interpreter reads the head only when the sentence gives no
phrase at all. A sentence that opens with where or for whom ("For 5 people, I want ...") is read from the part that
begins as a request does. SUBJECT_DRIFT is unchanged: the controls in `qa/tests/unit/application_tests.cpp` (A0d) hold
it red for an answer about the plot ("Roadside plot"), about the view ("East facing garden") and for the packaged
engine fault ("Operating cycle").

Evidence (section 10): the native suites of 13:49; in the app at 15:17 to 15:39, the live answer named "3 BHK Duplex House"
was understood, admitted and built, with no subject failure.

## 3. The support path (checkpoint 3)

No change to what is decided: once the subject check no longer fails falsely, `adoptOpenDesign` takes the builder's
"the floor stands on ..." because every check of the understanding then passes. The log line now says which check held
a choice back. `qa/tests/unit/level_completion_tests.cpp` section 13 holds both: the answer that built the first brief,
given the second sentence, gets its support path and is admitted; the live answer of 11:30 is no longer called drift
and is still refused for the systems it lists as parts.

Evidence (section 10): `unit_level_completion` section 13 at 13:49; in the app at 15:39:30 the construction gate passed with
the support path from the top storey to the foundation present (9 present, 0 missing).

## 4 and 5. One mechanism for every space and every kind of house (the owner's direction of 12:10)

What was built, in the order of the direction:

1. **Gather.** NEXA's model read the documents on this machine for twelve kinds of space from 12:32
   (`third_party/ai_agent_debugging/logs/knowledge-read-20261030-123246.log`, `builds/knowledge/requirements/*.json`).
   The meanings of the brief's words come from published sources, each with its own sentence and link, in a shipped
   data file (`backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json`): "BHK" - bedroom, hall and kitchen,
   a hall being the living room (L&T Realty's guide page); "duplex" - two floors joined by a stair inside (L&T Realty),
   with the other meaning, two homes in one building (Kotak Mahindra Bank's guide page), kept and said. A source's
   meaning is read before the model's and is never asked of the model (`brief.hpp`, `LearnedWords::loadDefinitions`).
2. **Structure.** What a brief asks the design to hold is kept in the understanding, with who gave each meaning
   (`nexa::knowledge::BriefRead`, read by `application/brief_programme.hpp`): occupied spaces by kind and how many, with
   the other names a source gives the kind; how many floors a word means. A space the person puts inside another is a
   "contains" relation of theirs (the amendment path already wrote it so).
3. **Decide.** Person, then document, then convention, then model: the brief's numbers are demands the builder declares
   (`storey_envelope.hpp` `demands`) and completion settles (`completion.hpp` `completeSpaces`): too few rooms of a kind
   are added, too many plain copies the model alone named are taken out, never a room the person named; a floor count a
   word means is the request's when the sentence states none (`anchorFor(g)`), with where it came from said. A room the
   model alone nested in another is laid out as a room of its own, and that is said. Which floor each room is on, where
   nobody said, is NEXA's convention for a home, said as one: the rooms people live, cook and wash in on the floor they
   enter, the rooms they sleep in above.
4. **Place.** A room the person puts inside another is placed in its host's far corner, against the outer wall, with its
   way in from the host (`backend/libs/planning/include/nexa/planning/contained_spaces.hpp`); refused in words when the
   host cannot hold it and keep its own least side and area.
5. **Verify.** The reply measures on the built world: the rooms of each kind asked for against those standing, the floors
   a word meant, and each room asked to be inside another lying within it with its way in from it
   (`outcome_contract.hpp` `briefRoomsCheck`, `insideChecks`).

### What the reading of 12:32 to 13:48 found

NEXA's model (the 7B, `C:\Python313` by the owner's choice) read the documents on this machine for twelve kinds of
space, each statement checked against the passage it cites (`builds/knowledge/requirements/<kind>.json`; log
`third_party/ai_agent_debugging/logs/knowledge-read-20261030-123246.log`; table by
`third_party/ai_agent_debugging/scratch/spaces/reading-table.py`):

| kind of space | passages naming it | what it is, needs, relations (kept / set aside) | sizes and placement (kept / set aside) | documents cited |
|---|---|---|---|---|
| bedroom | 126 | 4 / 0 | 8 / 0 | Approved Document M Volume 1 (10); Approved Document F Volume 1 (1); Approved Document B Volume 1 (1) |
| living room | 84 | 6 / 0 | 5 / 0 | A. J. Downing (6); Approved Document M Volume 1 (3); Model Building Bye-Laws 2016 (2) |
| hall | 206 | 5 / 0 | 2 / 0 | Approved Document B Volume 1 (5); A. J. Downing (2) |
| dining room | 33 | not covered | 6 / 1 | Approved Document M Volume 1 (6) |
| kitchen | 174 | 6 / 0 | 1 / 1 | A. J. Downing (6); Approved Document B Volume 1 (1) |
| bathroom | 113 | 3 / 0 | 6 / 4 | Model Building Bye-Laws 2016 (6); Approved Document M Volume 1 (3) |
| water closet | 121 | 7 / 0 | 8 / 2 | Model Building Bye-Laws 2016 (15) |
| study room | 168 | not covered | not covered | none |
| store room | 106 | 7 / 0 | 2 / 0 | A. J. Downing (5); Model Building Bye-Laws 2016 (4) |
| pooja room | 0 | not covered | not covered | none |
| utility room | 110 | 3 / 0 | 0 / 0 | Approved Document F Volume 1 (2); Approved Document L Volume 1 (1) |
| parking space | 69 | 8 / 0 | 4 / 1 | Approved Document M Volume 1 (12) |

Right, and India's: a water closet at least 1.1 m2 and 0.9 m wide, a bath and water closet together at least 2.8 m2 and
1.2 m wide, each with a window or ventilator to the outside (Model Building Bye-Laws 2016, page 70-71); a store room at
least 3 m2 (page 72). A relation of the kind the owner asked for: the UK guidance puts the bathroom on the same storey as
the principal bedroom. Not right for this house: bedrooms are sized by the UK's Approved Document M (13.5 m2 for a
principal double bedroom), not by India's bye-laws; "hall" in the documents is an entrance hall; nothing covers a dining
room's purpose, a study, a pooja room or a utility room's size.

The pack built from all readings (`machine-learning/knowledge/tools/build_pack.py`, with the Python on D:) has 162
claims (72 relations, 44 sizes, 42 needs, 4 purposes); 19 are marked as rules to build from. Read one by one before any
use (`third_party/ai_agent_debugging/scratch/spaces/normative-rules.py`), several are wrong: both UK bedroom areas (13.5
and 12.5 m2) for every "bedroom"; clearances of a dining table read as the dining room's length; a fire travel distance
read as "kitchen inside entrance hall, about 9 m"; staircase clearances in millimetres where the document says metres;
the water closet's 1.2 m width without its condition (a bath and water closet together). **The pack is therefore not
shipped**: it stays in `builds/knowledge/packs/`, the app uses the pack of 22 Oct as before, and room sizes from
documents are not applied to the layout in this round. Which jurisdiction a size is for, and which statements are right,
are for the owner's review (the review page of 22 Oct marks statements right or wrong). Open, not hidden.

Evidence (section 10): the native suites of 13:49; the CLI at 14:53; the app from 15:17, where the second brief was designed
with three bedrooms, the Living Room as its hall, a kitchen and two floors joined by a staircase, and the bathroom asked
for inside the bedroom stood inside it with its way in from it.

## 6. The earlier house, named as that (checkpoint 6)

After a new request is refused, the world still shows the earlier thing (the code keeps it, as the review said). Two
places now say so in words:

- the reply's Now line (`outcome_contract.hpp`): "this request was not built; what stands is the earlier House, as it
  was (248 pieces)" - the earlier thing by its own name from the plan that stands, never the new request's parts
  counted against the old pieces (mistake 85); and while a new request is being worked on, "this request is being
  worked on; what stands is the earlier House, as it was (248 pieces)", where it said "248 pieces stand";
- the Understood tab's banner (`frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp`, from
  `UNexaProjectionSubsystem::EarlierThingStanding`): "Not built. What stands beside this card is the earlier House, kept
  as it was", where it said "A rough sketch, not built yet";
- the same tab's line under the checks: "Not built. The 248 pieces on screen are the earlier House, kept as it was",
  where it said "A rough sketch of 248 pieces; not built yet".

Every reason admission gives already reaches the reply (the Verified intent line joins them); unchanged.

Evidence: the two Now lines are held by `unit_outcome_contract` P5 (refused) and P7 (being worked on); in the app at
15:17:48 the second brief's first reply said "Now: this request is being worked on; what stands is the earlier House, as it
was (239 pieces)" (section 10). The two lines of the Understood tab show only after a NEW request is refused; no run today
refused one, so they have not been seen in a picture and no Studio test holds them. Said so, not claimed.

## 7. Adding a floor (checkpoint 7)

Not built as a feature. The refusal stands as it was, in plain words (`understanding_amendment.hpp`): "You asked to add
one more floor. This house has 2 floors: Ground Floor and First Floor. NEXA cannot add a whole floor yet; ask for a new
house with the floors you want." Open, labelled so.

Superseded the same afternoon (16:05 to 16:48) by checkpoint 6 of the owner's budget-aware design: "add one more floor"
adds the next floor on top, as a priced proposal built only when approved; the refusal above is gone. Evidence in
`docs/baseline/BUDGET-AWARE-DESIGN-RECORD-2026-10-30.md` (the app journeys of 16:55 to 18:18).

## 9. Commands and files on D: (checkpoint 9)

- `qa/tools/cli-conversation.ps1`, `third_party/ai_agent_debugging/harness/brief-exam-run.ps1` and
  `third_party/ai_agent_debugging/harness/lm-eval-watched.ps1` ran whatever `python` the PATH found first, or
  `C:\Python313` by name. Each now runs the Python inside the repository on D: (`.tools/python-embed`) unless `-Python`
  or `NEXA_PYTHON` names another, says which one ran, and keeps its temporary folder on D:.
- `third_party/ai_agent_debugging/harness/knowledge-read-watched.ps1` (changed after the reading ended at 13:48): the
  same rule; and since the reader needs scikit-learn, which no Python on D: has, a run with a Python without it says so in
  its log and reads nothing. The reading of 12:32 used `C:\Python313` by the owner's choice of 12:40, with its temporary
  folder on D: (`builds/tmp`); building the pack needs only Python's own library and ran with the Python on D:.
- Found and not changed (the review did not name them): `qa/tools/acceptance-live.ps1`, `qa/tools/product-gates.ps1`
  and `devops/build/after-bench-chain.ps1` still run `python` from the PATH; and the native suites' five Python checks
  (`qa/tests/unit/CMakeLists.txt`, `find_package(Python3)`) run with `C:/Python313/python.exe`, the interpreter CMake
  found and cached (`builds/windows-x64/release/CMakeCache.txt`, `_Python3_EXECUTABLE`). Moving the chain's own Python
  to D: is a change to the build scripts the owner runs; it is listed for the owner's ruling.

## 8. Where the time goes (checkpoint 8: measured, nothing optimised)

On this machine (no GPU, 16 GB; the 7B model on the processor), from the logs named:

| what | time | from |
|---|---|---|
| the owner's second brief, understood by the live 7B in the app (08:33) | stopped by the owner at 527.9 s | `logs/runs/20261030-082933/nexa-run.txt` |
| the same brief through the CLI with the live 7B (11:17) | 822 s; four of its answers came back from the cache at once | `third_party/ai_agent_debugging/scratch/cp1-reproduce/understand-before.txt.out` |
| NEXA's model reading the documents for twelve kinds of space | 4,489 s of model time, 75 min in all (12:32 to 13:48); 102 to 466 s a question | `third_party/ai_agent_debugging/logs/knowledge-read-20261030-123246.log` |
| the native build at two compiles at a time, after the shared headers changed | started 13:49, 277 steps; measured below (section 10) | `third_party/ai_agent_debugging/logs/build/native-20261030-134925.log` |
| a syntax check of one source | 9 s (a test) to 56 s (the CLI) | `third_party/ai_agent_debugging/logs/build/syntax-*.log` |

The second brief with the head read right, in the app: measured below (section 10).

## 10. The gate (checkpoint 10)

### The native build and every native suite, 13:49 to 14:38

`third_party/ai_agent_debugging/logs/build/native-20261030-134925.log` (232 steps, two compiles at a time): 77 of 79
suites passed. Every new check of checkpoints 2 to 9 passed, among them `unit_level_completion` sections 13 (the
support path), 14 (the second brief designed: two floors and a staircase joining them, three bedrooms laid out, the
Living Room as the hall, the floors decided by use and said, where each number came from said, the model's nesting
said, the first brief planned as before) and 15 (too many or too few of a kind); `unit_space_layout` C1 to C7 (a room
inside another, its way in from its host, refusal in words, the control without "inside"); `unit_brief` W1 to W7 (the
published definitions read first, never asked of the model, never saved as learned; the control without them).
Two failed, each read before any change:

- `unit_outcome_contract` P0: my test wrote "the bedroom contains the bathroom" by hand onto a bathroom the model had put
  in the living room, a state the product never makes, and planning refused it (two holders). The test now says "add
  bathroom in the bedroom" through the amendment and the change path the app takes (mistake 90).
- `unit_application` A0d: "Make three bookshelves" - name "three bookshelves", head "bookshelf" - failed "the name
  always holds its head": the subject check's plural rule reached +s and +es only, never "shelves". A fault older than
  today, of checkpoint 2's kind; the check now knows y to ies and f or fe to ves (`validator.hpp` `namesTheHead`).

The two suites and the CLI were built again on their own (`third_party/ai_agent_debugging/logs/build/targets-20261030-144506.log`);
the full chain, after every check below, builds everything again.

### The CLI on the second brief, with no model (14:53)

`third_party/ai_agent_debugging/scratch/spaces/cli-second-brief.ps1`, output
`third_party/ai_agent_debugging/scratch/spaces/cli-20261030-145312`: the answer that built the first brief, with only the
sentence and the name replaced by the second brief's (`scratch/rca-0830/control-roadside.json`), built and then talked to.

- Built, 377 pieces: completion's own lines - "3 bedrooms, as you asked (your "3 bhk", read by what "bhk" means, as L&T
  Realty defines it): the answer had 1 (Bedroom); NEXA made it 3"; "level 1 of 2: 2 floors from "duplex", as L&T Realty
  defines it"; a staircase worked out. Verified on the world: 3 bedrooms stand, the Living Room as the hall, 1 kitchen,
  2 floors with the other meaning of "duplex" said. The house is the borrowed answer's 18.29 m by 9.14 m, larger than this
  plot (12.19 m by 9.14 m): the line says so and fails, as it should - a live answer sizes it anew.
- "add bathroom in the bedroom": "the bathroom in the Bedroom is inside the Bedroom 1, and its way in is from the Bedroom
  1 (measured on the built pieces)". The same reply failed its piece-by-piece line ("32 said changed but found identical"):
  mistake 91, the check's definition now reads the build's timeline for a piece whose only change is its moment in it.
- "add one more floor": not done, in plain words (checkpoint 7).
- A wrong word older than today, shown by this run: the replies called the house "the east" ("This east has 2 floors",
  "the east (18.29 m by 9.14 m) is larger than the plot") - NEXA's word for the thing was the last word of its name,
  past "facing". It is now the head the request's own reader takes from the name
  (`understanding_amendment.hpp` `thingWord`).
- The controls of checkpoint 1, built again: the sentence cut after "east" and the brief without "roadside" both build
  (exit 0), where at 11:24 the second was refused for the false subject check.

### What the change check found, and the cause shown (15:02 to 15:11)

The new check `unit_outcome_contract` P8 named the 32 pieces "said changed but found identical" after "add bathroom in the
bedroom": four water pipes, 27 cables and a drain chamber's cover, each changed only in its construction slot. The two
worlds the CLI saved (`third_party/ai_agent_debugging/scratch/spaces/cli-20261030-145312/second-brief.world.json` and
`.../converse/converse.world.json`, read by `third_party/ai_agent_debugging/scratch/spaces/compare-story.py`) show the
same keyframes for them before and after (they rise from 8.5 s to 10.5 s, the build lasts 12.5 s both times): only the
services stage's name had changed - it joins the systems in the order of the stage's first pieces, and the new pipe
reordered them. The plan's difference now compares a piece's slot without the stage's name (`plan_diff.hpp` `sameSlot`);
the stage's name stays in the timeline, which the change writes again whole when it differs.

### The app: the owner's sequence, the second brief with the live model (15:17 to 15:41)

The Studio was built at 15:16 with every change above (`third_party/ai_agent_debugging/logs/build/studio-build.log`, 325 s,
exit 0). `third_party/ai_agent_debugging/scratch/spaces/pictures-owner-sequence.ps1` said the owner's sentences of 08:29 in
the app, in order, with the local model allowed; the app's log is
`third_party/ai_agent_debugging/logs/app/owner-sequence-1920x1080-20261030-151710.log`, the request's own log
`logs/runs/20261030-151727/nexa-run.txt`, one record per sentence in `logs/outcomes/outcomes-studio-20261030-151727.jsonl`,
and the pictures `third_party/ai_agent_debugging/pictures/live-verify/owner-sequence-1920x1080-20261030-151710` (each one
read: conversation-0 to 4, creating, resting, selected, assembled, from-above, from-below, from-front and the five tabs).

1. The first brief, from kept answers: 289 of 289 planned pieces stand, the count protected in section 0; the plot line fails
   as before ("parts of the house reach past the plot you gave"); one line is new: "rooms inside rooms: laid out as rooms
   of their own, each off the corridor: Bedroom (in Living Room), Kitchen (in Living Room), Bathroom (in Living Room)".
2. "make roof flat": the Roof's 88 pieces become 1, 201 untouched pieces identical; 202 pieces.
3. "add bathroom in the bedroom": "the bathroom in the Bedroom is inside the Bedroom, and its way in is from the Bedroom
   (measured on the built pieces)"; "Checked piece by piece: 47 changed, 37 added, 0 removed, 155 untouched pieces
   identical" - no piece said changed and found identical, so `sameSlot` holds in the app. The same reply says the
   Bathroom already on the floor changed (1 piece): the Bedroom takes the inner room's area, and the floor is shared again.
4. "add one more floor": not done, in plain words; "nothing changed: the thing has the same content it had"; 239 pieces.
5. The second brief, with the live 7B: at 15:17:48 the reply said "Now: this request is being worked on; what stands is
   the earlier House, as it was (239 pieces)" (checkpoint 6). The systems' answer of 08:33 came back from the cache; the
   rest was the model's, new. Built first at 15:31:04, completed at 15:39:30: the construction gate PASSED (9 present, 0
   missing) once completion added the second floor and the staircase and the floors' support path was taken; admitted;
   397 of 397 planned pieces stand. Requested: "2 floors ("duplex", as L&T Realty defines it)", 3 bedrooms, the site, the
   people, the money, facing east, a road. Assumed, first: ""3 bhk" read as 3 bedrooms, 1 hall (living room), 1 kitchen,
   as L&T Realty defines "bhk"; "duplex" read as 2 floors, as L&T Realty defines "duplex"; added staircase". Verified on
   the world: "3 bedrooms asked ("3 bhk"), 3 stand"; "1 hall asked ("3 bhk"), 1 stand: Living Room"; "1 kitchen asked
   ("3 bhk"), 1 stand: Kitchen"; "2 floors from "duplex", as L&T Realty defines it, 2 stand; "duplex" can also mean two
   homes in one building, each with its own entrance (Kotak Mahindra Bank), which NEXA does not build yet"; and "NOT:
   parts of the house reach past the plot you gave (12.19 m by 9.14 m): the Foundation (12.4 m by 9.54 m), the Walls
   (12.25 m by 9.39 m), the Roof (12.7 m by 9.74 m), the First Floor (12.3 m by 9.44 m)". Which floor each room is on, said
   as NEXA's convention: "Ground Floor: Interior Spaces, Kitchen, Bathroom, Living Room; First Floor: Bedrooms (3),
   Balcony".

Where the time went (checkpoint 8; the Steps tab and the log's pass lines): listing the parts 3 min 28 s (the outline,
176.7 s for 211 tokens), how they nest 2 min 30 s (109.4 s, then one question asked again), how they connect 4 min 2 s
(211.4 s, then one question asked again), sizes, materials and what each part is 11 min 42 s (194.9 s, then the materials
506.6 s for 671 tokens). First built at 13 min 16 s, finished at 21 min 42 s. The model ran at about 1.2 tokens a second,
with 42 to 1,100 MB of memory free (the log's `NexaRuntime` lines). The 1200x572 run (`owner-sequence-1200x572-20261030-154018`)
took its answers from the cache and settled each sentence within seconds.

What the pictures show that is wrong, and what was done:

- **A room called "Interior Spaces".** The Parts tab shows it on the Ground Floor with its own partition, door, light and
  switch, beside the kitchen; the account counts 8 rooms. The answer's systems are Foundation, Structural Framework,
  Interior Spaces, Exterior Facade and Utilities, and its part "Interior Spaces" (a space, with no rooms under it) has the
  name of the system that holds the bedrooms, the kitchen, the bathroom and the living room: the answer's name for those
  rooms together. Read over all 26 saved understandings the tests use
  (`third_party/ai_agent_debugging/scratch/spaces/group-parts.py`): among spaces, only this answer has such a part. One
  rule, naming no room: a space named as its own system is, by the word for a space itself ("space", "room"), in a system
  that holds other spaces, is not laid out and gets no marker; it stands as a part with nothing drawn of its own (no
  stand-in, as one "Floors" part standing for every floor already does), and the reply says so ("rooms named as a group").
  Never a room the person named or put inside another. `storey_envelope.hpp` (`groupsOfRooms`), `vocabulary.hpp`
  (`namesOnlyItsRole`), `construction_plan.hpp` (`groups`). Test: `unit_level_completion` section 16 on this answer, kept
  as `qa/tests/fixtures/owner-briefs-20261030/second-brief-answer-20261030-1539.json` (the app's understanding at that
  step), with two controls: the same answer with the system named otherwise, and with the part named by a kind of its own
  ("Family Lounge"), each laid out as a room as before.
- **The "1200x572" pictures are 1120x560** (mistake 92). The pictures harness now takes the owner's size first, after a
  warm-up at that size (`pictures-outcome.ps1 -SmallFirst`).

What the design of the second brief still does not do, each said in NEXA's reply or here:

- It reaches past the plot by up to 0.26 m a side: the model gave the walls the plot's own size (12 m by 9.14 m), and the
  foundation and the roof reach past the walls. The reply says NOT. NEXA does not yet size a house from its plot, and how
  much open ground a plot must keep is a city's rule NEXA does not have.
- "facing east" is read and not used: the door is at the front by NEXA's convention. 5 people and 45 lakh are read and not
  used.
- Every room is 5.75 m by 3.72 m: nobody gave a room size, so each floor is shared equally; the documents' sizes are not
  applied (section 4 and 5: the pack is not shipped).
- One bathroom, as the model gave; the brief says nothing of bathrooms and NEXA adds none.
- The bedrooms are named from the model's plural part: "Bedrooms 1", "Bedrooms 2", "Bedrooms 3".
- The model's "Utilities" stands as a small marker inside the Ground Floor, as any part NEXA has no layout for.
- A floor cannot be added to a built house (checkpoint 7).
