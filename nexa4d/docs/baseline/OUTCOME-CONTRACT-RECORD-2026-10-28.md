# The outcome contract: record of the build (2026-10-28)

The owner's checkpoint of 2026-10-28 15:40, before any further roadmap item: every reply says what was requested,
what NEXA assumed, what is verified and what stands; a verifiable outcome contract; what "correct" means and who
decides; a complete failure policy; three levels of assumption; measurable first-minute targets; a stranger's whole
journey. Plan: `docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md`. Awaiting the owner's run and ruling.

## 1. What changed, file by file

| File | What |
|---|---|
| `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` (new) | The contract (Requested / Assumed with levels / Verified by kind / Now; attempted, changed, failed, restored), the fingerprints of every built piece (content and world pose), the composer, `asksForDetail`, the ledger and its six measures |
| `backend/libs/application/include/nexa/application/assumptions_account.hpp` | `AssumptionLevel` and `levelOf`: a part added, a place or count chosen, a room laid out, a model's estimate, or a value no sentence changes are visible; a convention or checked size with a change sentence is a safe default; ask first is the decider's question and the what-fits stop |
| `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaProjectionSubsystem.h`, `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` | `Say` fingerprints what stands, `SayRead` reads and does the sentence exactly as before, `ComposeOutcome` writes the reply; each path leaves its kind (view, answer, change, refusal, take back, ...), the amendment and the change outcome for the contract; `BuildAcknowledgement` is the first build's contract and its older words are `BuildAcknowledgementWords`, the detail; `LastOutcome`, `LastOutcomeDetail`, `OutcomeLedgerFile`; the world's content at every revision, so take back is checked exact; the ledger under `logs/outcomes` |
| `frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp` | The `NexaConversation: step k said ... -> reply` line joins a multi-line reply with " \| ", so the log judge reads the whole of it |
| `backend/cli/nexa_cli.cpp` | `nexa converse` composes the contract per turn (the same function), prints it, keeps it in the record, and "explain" prints the whole account |
| `qa/tests/unit/outcome_contract_tests.cpp` (new), `qa/tests/unit/CMakeLists.txt` | `unit_outcome_contract` |
| `frontend/studio/Source/NexaStudio/Tests/NexaExperienceTests.cpp` | P10_37 (the journey); the assertions that pinned the old wording (StartsWith "Read as", EndsWith "Nothing else.", the account's headings) read the blocks and the whole account |
| `qa/tools/cli-modification.ps1`, `qa/tools/judge-studio-modification.py` | "ends Nothing else." read as "contains Nothing else" (the reply ends with the Now line now); the frozen prompt files untouched |
| `qa/tools/check-plain-words.py` | the new header is person-facing and is scanned |
| `qa/tools/measure-outcomes.py` (new) | the six measures over every session's ledger on the machine, the cold start from the application logs; no target typed in |
| `third_party/ai_agent_debugging/harness/pictures-outcome.ps1` (new) | the journey photographed at 1920x1080 and 1200x572 |

## 2. What the reply looks like now (from the CLI replay on the frozen answer, `third_party/ai_agent_debugging/scratch/outcome/converse-journey/converse.txt`)

After "make the first floor 50 cm taller":

```
Requested:
- make the first floor 50 cm taller
- The First Floor is now 3.5 m tall (it was 3 m).
Assumed: nothing.
Verified:
- the First Floor: asked 3.5 m tall, built 3.5 m, its pieces span 3.5 m (measured)
- This changed the First Floor (45 pieces), the Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing else. Checked piece by piece: 62 changed, 0 added, 0 removed, 327 untouched pieces identical, 11 moved with their parent and stand where they stood
- fits: every hard rule of the arrangement holds (8 checked)
- flagged: 3 sizes still held against the documents NEXA read; a check, not an approval
- needs a professional: not checked for building: sizes are conventions and estimates; an architect or engineer must check before anything is built
Now: Two-Storey Family Home: 2 floors, 7 rooms, 9 openings; Foundation, Structural Frame, Roof, Walls, Floors, staircase; 400 pieces; 2 things not done yet; 16 assumptions (say "explain" for every detail)
```

After "take that back": Requested carries the words "Taken back: ... The home is as it was."; Verified says "the thing
is exactly as it was then: the same content, piece for piece (checked)" - the content hash went back to the one
before the change (5061379996908704920). "explain" printed the whole account and changed nothing.

The first build's reply (the unit suite's print) lists Requested from the request itself ("small two-storey family
home; with ground floor; with first floor; 2 floors"), Assumed in two levels ("assumed, check it: added staircase;
Foundation size: 0.5 m tall; ... door number and place: 1, at the front ...; Two-Storey Family Home rooms: the usual
four below ..." and "NEXA's usual rule, safe to change: Roof shape: pitched ...; Walls thickness: 0.25 m; door size
...; window size ..."), Verified in five kinds ("every part you named is in it, and what it needs to stand is there",
"400 of 400 planned pieces stand, counted in the built world; it reaches 10.7 m by 14.08 m by 10.35 m on its pieces",
"fits: every hard rule of the arrangement holds (8 checked)", "the parts, how they nest and connect, and their sizes
are consistent (5 checks)", "not checked: no building rule was checked", "needs a professional: ...").

## 3. What was measured, and what it decided

- A storey's pieces reach from z 2.75 to 6.5 with the storey's base at 3.0: its slab hangs 0.25 m below its base.
  The height of a part that is a frame for its pieces is therefore its pieces' rise above its own base, not their
  whole span; so measured, the First Floor asked at 3.5 m reads 3.5 m on its pieces.
- 11 pieces the plan lists as unchanged differ in their own content after the change: they are the plan's
  `repositioned` pieces (listed among `unchanged` too, by plan_diff.hpp's own design), whose local placement the
  regeneration rewrites so they stand where they stood. Such a piece is held by its place in the world; every other
  untouched piece by its content. The check is a detection control: a piece renamed behind the plan's back turns it
  red and is named.
- The measures tool over the one CLI session of this build (`third_party/ai_agent_debugging/evidence/outcomes/measures-cli-replay-20261028/MEASURES.md`):
  first useful response 0.04 s, first verified change 0.09 s, edit success 1 of 1, preservation 1 of 1, recovery
  "not measured: nothing to count", cold start 15.6 s (median of 47 application logs on this machine that started the
  model runtime). A harness session on one machine; not a customer's.

## 4. Evidence

- `unit_outcome_contract`: 31 of 31 checks, 3 detection controls red as expected (by hand first; then in the native
  run).
- The native build and every native suite, 2026-10-28 16:35 to 16:55: 77 of 77 passed
  (`third_party/ai_agent_debugging/logs/build/native-20261028-163542.log`).
- The CLI replay of the journey (section 2): built, changed with intent verified and all untouched pieces preserved,
  explained, taken back exact (`third_party/ai_agent_debugging/scratch/outcome/converse-journey/converse.json` carries each turn's contract).
- The Studio tests of the P10_3x group alone, 17:06 (`third_party/ai_agent_debugging/logs/studio/tests-20261028-170601.log`): 9 of 9,
  the journey P10_37 among them.
- The first chain, 17:07 (`logs/build/friday-chain-20261028-170710.md`): FAILED on one test, P10_25 "yes keeps what
  NEXA chose" - an answered sentence lost its full stop in the reply (mistake 58). Fixed: an answer enters the reply
  verbatim.
- The chain on the final source, 17:14 (`logs/build/friday-chain-20261028-171401.md`): **PASSED** - native 77 of 77
  suites, dependency contract 297 files 0 violations, Studio build exit 0 and automation 50 of 50.
- The pictures: see section 4a.

### 4a. The pictures (read corner by corner, both sizes)

`third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-172338/` and
`third_party/ai_agent_debugging/pictures/live-verify/outcome-1200x572-20261028-172454/`, the owner's two-storey
sentence from the cache, no model, then the three journey sentences; logs
`third_party/ai_agent_debugging/logs/app/outcome-1920x1080-20261028-172338.log` and
`third_party/ai_agent_debugging/logs/app/outcome-1200x572-20261028-172454.log`. Each picture below is named for the
1920x1080 folder; the 1200x572 folder holds the same names.

- `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-172338/conversation-0.png`: the first reply on the card is the four blocks. Assumed in two levels ("assumed, check it: ...
  door number and place: 1, at the front of the Ground Floor; and 3 more" / "NEXA's usual rule, safe to change: Roof
  shape: pitched at 30 degrees ...; and 4 more"); Verified in six lines ("every part you named is in it ...", "400 of
  400 planned pieces stand, counted in the built world; it reaches 10.7 m by 14.08 m by 9.35 m on its pieces", "fits:
  every hard rule ... (8 checked)", "... consistent (5 checks)", "flagged: 3 sizes held against the documents NEXA read
  (door clear width 0.9 m (meets at least 0.85 m ... page 40)) and 2 more); a check, not an approval", "needs a
  professional: ..."); Now: "Two-Storey Family Home: 2 floors, 7 rooms, 9 openings; Foundation, Structural Frame, Roof,
  Walls, Floors, staircase; 400 pieces; 3 things not done yet; 19 assumptions (say "explain" for every detail)". At
  1200x572 the same text, the card scrolled to its end, nothing cut.
- `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-172338/conversation-1.png`: after "make the first floor 50 cm taller": Requested (the sentence; "The First Floor is now
  3 m tall (it was 2.5 m)."), Assumed: nothing, Verified ("asked 3 m tall, built 3 m, its pieces span 3 m (measured)";
  "This changed the First Floor (45 pieces), the Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing
  else. Checked piece by piece: 62 changed, 0 added, 0 removed, 327 untouched pieces identical, 11 moved with their
  parent and stand where they stood"; fits; flagged; needs a professional), Now with 18 assumptions. The home on the
  right stands taller on its first floor. Both sizes.
- `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-172338/conversation-2.png`: after "explain": the whole account - every check with its kind and status, the Record line
  ("attempted ...; changed ...; failed nothing; restored nothing; 135 ms; pieces 400 -> 400; content ... -> ..."),
  "In full, as NEXA said it:" with the older words. Nothing changed on the right.
- `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-172338/conversation-3.png`: after "take that back": Requested carries "Taken back: "make the first floor 50 cm taller".
  The home is as it was."; Verified: "the thing is exactly as it was then: the same content, piece for piece
  (checked)"; the home on the right is back at its first height.
- The run logs carry each reply on one `NexaConversation: step k said ...` line (the blocks joined with " | ").

The first reply is long on the card (two levels of assumptions and six checks); it is point-wise, and shorter than
the paragraph it replaces, but whether the Assumed lines should be fewer on the card is for the owner (section 6).

## 5. Mistakes recorded (`docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`)

53 and 54 (the commit hand-over, earlier today), 55 (three wrong expectations of my own in the new suite), 56 (a
building word typed into the reply's code, caught by the plain-words check before the build), 57 (a member named
like four locals, refused by the Studio's compiler), 58 (an answered sentence lost its full stop; the first chain
found it in P10_25).

## 6. Open, for the owner

1. "Put the kitchen on the left" is not built. The room layout (`backend/libs/creation/include/nexa/creation/procedural/space_layout.hpp`, `backend/libs/planning/include/nexa/planning/band_layout.hpp`) has no
   notion of a side: rooms are slices of two bands either side of a spine. A stated side for a named room is a
   planner feature (a stated placement the layout honours and its hard checks judge) of about half a day; the
   journey here uses the corrections that exist.
2. The first reply's Assumed block is condensed (values only, capped); the reasons and the change sentences come on
   "explain". Whether the first reply should carry the change sentences too is the owner's call.
3. The ledger records every session under `logs/outcomes` (test runs labelled `studio-test`, one ledger per test
   world: the chain of 17:14 left about a hundred small files there); nothing prunes it yet, and the measures tool
   reads them all unless `--label studio` or `--label cli` is given. Whether test runs should write no ledger at all is
   the owner's call (P10_37 reads its own).
4. The three kinds the owner named that NEXA cannot verify itself are said every time: the documents as "a check, not
   an approval", construction as "needs a professional". Whether that sentence should be shorter on the card is the
   owner's call.
5. The two items from the inside-the-home record stand: "only the water supply", the rooms sentence for one floor.

## 7. The commit (the owner's)

Message: `nexa4d/third_party/ai_agent_debugging/scratch/outcome/commit-message.txt`. One line at a time, from the
repository root:

```
git add -A
git commit -F nexa4d/third_party/ai_agent_debugging/scratch/outcome/commit-message.txt
```

## 8. The owner's run of 18:36 and the three defects it showed (plan, then the fixes)

The owner ran the app (`logs/app/run-nexa-app-20261028-183635.log`: the home built as 400 pieces; "make roof flat"
left 335; "add two windows" left 343) and asked whether it works as discussed. Three defects, each read back to its
cause in the code before anything was changed; the plan was written here first (the owner, 18:5x: "check all the
dependency, don't make blind changes, first make plan then checkpoint then start modifying the code; if it is not
necessary don't touch that part").

| defect, as the owner saw it | cause, read in the code | the one edit | what guards it |
|---|---|---|---|
| The first reply said "flagged: 11 of 400 planned pieces stand ... so far" and never changed, though the home finished. | `frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp` Tick: the reply is written on the one transition "understanding ended", while the pieces are still drawn; `Acknowledge()` says a reply once, so the finished count never reached the conversation. The subsystem's own contract is composed again when the build stands (StepCreation), so the ledger was right and the screen was not. | The transition keeps ticking the steps and switching the tab; the reply itself waits (`bAcknowledgePending`) until the subsystem is idle: not understanding, not creating, no pieces pending, no final answer waiting (`FinalAnswerWaiting()`: after a milestone build the final answer is applied one tick later, and a reply in that gap would be the milestone's). | The pictures harness (`third_party/ai_agent_debugging/harness/pictures-outcome.ps1`) reads the conversation after the build; the game mode's "step settled" line already waits for the same idle state, so the two agree. No test constructs the panel; the subsystem's path is unchanged. |
| "They go on the Ground Floor, at the front. NEXA chose where ..." stood under Requested and again under Assumed. | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`, composeOutcome: Requested copies every line of the amendment's explanation; Assumed makes its line from the same "NEXA chose" sentence when the ask is open. | Under Requested, an explanation line that holds "NEXA chose" is skipped when `in.chose` is open (it is the Assumed line, where the owner's order puts it). | P10_25/P10_26 hold the sentence by Contains and still find it under Assumed; the unit suite's new section L checks it stands once. |
| "1 changed that the plan did not name (south wall, Ground Floor)" after "add two windows", though the wall was not touched. | `fingerprintsOf` hashes `entityCanonical`, which carries the entity's `children` list; hanging two new windows on the wall changed that list, so the wall's content hash moved while its own content did not. | The content fingerprint is the entity's record without `children` (`World::entityToJson` with the key erased) plus its components; what a piece is made of, never what hangs on it. A removed child is still seen: the removed piece is in the plan's difference, and the parent's own content is unchanged, as the plan says. | New unit section L: "add two windows at the front on the ground floor" through the shared change path: the wall under them stays an untouched piece, `overreached_pieces == 0`, `preserved_all`; the renamed-behind-the-back control (D1) still turns red. |

Not touched, on purpose: SayRead, the kinds, the ledger, the CLI, the tests' pinned sentences, the subsystem's
BuildAcknowledgement (it is right: it composes from what stands at the time it is asked).

### 8a. Evidence of the fixes

- The unit suite, hand-compiled and run on the frozen answer: 34 of 34, three detection controls red as expected
  (`third_party/ai_agent_debugging/scratch/outcome/run2.txt`). The new section L says "add two windows" through the
  shared change path: the reply has "NEXA chose" once, under Assumed; the geometric check passes with no piece
  "changed that the plan did not name". Compiled once more against the old hashing (the copy is deleted; the run is
  `third_party/ai_agent_debugging/scratch/outcome/run-oldhash.txt`): L1 goes red with the owner's exact words, "1
  changed that the plan did not name (south wall, Ground Floor)". So the check sees the defect and the fix removes it.
- The plain-words check: 3 files scanned, 0 building-word literals. The cited paths of the record and the plan: 0
  missing, 0 bare.

### 8b. The chain: twice FAILED on two timing tests, read back to the machine, not the code

| chain | native | contract | Studio automation |
|---|---|---|---|
| `logs/build/friday-chain-20261028-223531.md` | 77 of 77 (573 s) | 297 files, 0 violations | 48 of 50: P10_32, P3_8 failed |
| `logs/build/friday-chain-20261028-225731.md` | 77 of 77 (151 s) | 297 files, 0 violations | 48 of 50: the same two |

What the automation logs say (`logs/build/tests-20261028-171506.log`, `logs/build/tests-20261028-173005.log`,
against `logs/build/tests-20261028-114703.log` of the chain of 17:14 that passed 50 of 50 with the same subsystem):

- P3_8 "no projection tick over 100 ms while 3,000 parts generate": max tick 138.6 ms, then 101.0 ms, against 52.6 ms
  at 17:14 and 37 to 64 ms in every run since 2026-10-23. Run alone afterwards
  (`third_party/ai_agent_debugging/logs/studio/one-test-20261028-230540.log`): 152.6 ms. The test loads a world and
  generates parts; nothing of this round runs in it.
- P10_32 "a warm run whose answer lands while drawing says it is built": at 17:14 the sizes milestone was built 2.0 s
  into the understanding; in both evening runs no NexaMilestone line at all: the preview drawn after the relations
  pass was still being drawn when the sizes milestone landed (109 ms after the pass against 30 ms at 17:14), the
  milestone path requires no creation under way, so it was not tried and the home was built from the final answer
  instead; the test's first assertion ("built from the milestone while the model works") fails. This path is the
  subsystem's, untouched this round; the test has failed the same way before on a slow machine (chains of 2026-10-24
  00:03 and 00:36).
- The machine: at the time of both chains the laptop was on battery (Win32_Battery status 1, discharging, 70 then
  68 percent), the CPU at its 1.7 GHz base clock with no turbo (CurrentClockSpeed = MaxClockSpeed = 1700), Balanced
  plan. Everything that is timed runs about twice as slow as at 17:14; everything that is counted passes.

Not changed because of this: the two tests (their budgets are the owner's), the milestone path, the power plan (a
system setting; the owner's). The chain has to be run again on mains power; the three fixes do not depend on it.

Closed 2026-10-29 04:55, on the committed code (bdaa9eb), by the agent: `logs/build/friday-chain-20261029-045507.md`
PASSED - native 77 of 77, 297 files 0 violations, automation 50 of 50. Still on battery at 1.7 GHz, but with the
machine idle: P3_8's longest tick 82.7 ms (under 100), P10_32's home built at the sizes milestone 2.0 s into the
understanding, as at 17:14. The two evening failures were the machine's load on battery, not the code.

### 8c. The owner's run replayed through the app, read on the screen

`third_party/ai_agent_debugging/harness/pictures-outcome.ps1` took a `-Sentences` parameter (its default is the
journey's three sentences as before) and was run with the owner's own: `make roof flat|add two windows|explain`, at
1920x1080 (`third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-230650/`, log
`third_party/ai_agent_debugging/logs/app/outcome-1920x1080-20261028-230650.log`) and at the owner's 1200x572
(`third_party/ai_agent_debugging/pictures/live-verify/outcome-1200x572-20261028-230815/`, log
`third_party/ai_agent_debugging/logs/app/outcome-1200x572-20261028-230815.log`). Read picture by picture:

| defect | what the screen says now | picture |
|---|---|---|
| the first reply frozen at "11 of 400 ... so far" | "400 of 400 planned pieces stand, counted in the built world; it reaches 10.7 m by 14.08 m by 9.35 m on its pieces", then Now with "400 pieces", at both sizes | `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-230650/conversation-0.png` and the same name in the 1200x572 folder |
| "NEXA chose where" under Requested and Assumed | Requested: "add two windows" and "Added 2 windows in the Walls. There are now 10 windows."; Assumed: the one line "assumed, check it: They go on the Ground Floor, at the front. NEXA chose where ..." | `third_party/ai_agent_debugging/pictures/live-verify/outcome-1920x1080-20261028-230650/conversation-2.png` |
| the false "1 changed that the plan did not name (south wall)" | "Checked piece by piece: 8 changed, 8 added, 0 removed, 327 untouched pieces identical", and nothing after it; the world's hash and 343 pieces in the log as in the owner's run | the same picture; the log's "step 2 said" line |

"make roof flat" reads as in the owner's run (66 pieces become 1, 334 untouched identical, 335 pieces), and
"explain" gives the whole account of "add two windows" with the level `[visible]` and the checks by kind.
