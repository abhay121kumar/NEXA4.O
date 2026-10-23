# Record: the owner's run of 2026-10-23 00:11 ("make 2 floor house", then "make roof flat")

Written 2026-10-23 by the AI agent, checkpoint by checkpoint, as the owner's instruction of 2026-10-23 asks. Each
checkpoint is PASS, FAIL or OPEN with its evidence. Nothing here is approved until the owner says so. Nothing is
committed; the owner commits.

## 0. The exact state (PASS: recorded)

- Last commit: `d823383` of 2026-10-21 18:22 ("Ask, do not guess; take away and take back by talking; learning
  checkpoint L1 mechanism"). Everything since is uncommitted in the working tree: 33 modified files, about 30 new
  source and document files, and the result folders of 21 and 22 Oct. None of it was reset, discarded or cleaned.
- Processes at 01:05: one native build (cmake, ninja, two `cc1plus` at 1.3 and 1.7 GB), started 00:37, log
  `third_party/ai_agent_debugging/logs/build/native-20261023-003705.log`, marker `native.done` (written in `finally`).
  No model (`llama-server`) and no Unreal process. Free memory 2.4 GB of 16.4 GB.
- Markers: `targets.done` of 00:36 (`exit=8`: the targeted run of three suites, 1 failed, see checkpoint 7);
  `native-build.done` of 19 Oct and `studio-build.done` of 1 Oct are stale and belong to other harnesses.
- **The binaries the owner runs.** `run-nexa.cmd` builds the `NexaStudioEditor` target with Unreal's build tool and
  starts it as a game window; there is no packaged exe in use. The binaries are
  `frontend/studio/Binaries/Win64/UnrealEditor-NexaProjection.dll` (22 Oct 22:27) and `UnrealEditor-NexaStudio.dll`
  (22 Oct 22:29), both compiled by the chain of 22 Oct 22:25. The owner's build at 00:11 (`logs/build/run-nexa-build-
  20261023-001107.log`) said `Target is up to date`, `0 action(s)`: it compiled nothing, so the owner ran the 22:29
  binaries. Every source edit after 22:29 (the roof fix of 00:31 in `storey_envelope.hpp`, the Studio test of 01:20)
  is NOT in those binaries.
- The run itself: `logs/app/run-nexa-app-20261023-001107.log` (read to its last line, the window closed at 00:27).

## 1. The owner's request as outcome criteria (PASS: written)

For a home request, NEXA must: understand the intended outcome; consider the parts and what depends on what; keep what
the person said apart from what NEXA assumed; source or compute every number that matters; check that it can be built;
build only what is justified; and say the assumptions briefly. For this run:

- **"make 2 floor house"**: a home with two storeys stands, admitted, with the account of what was assumed.
- **"make roof flat"**: the roof becomes flat, and so does everything that takes the roof's shape: what is laid on it,
  what hangs under it, what stands on it. Nothing of the house stands higher than the deck and what lies on it. The
  reply names every part it rebuilt. A second "make roof flat" changes nothing and says so. "take back" gives the
  pitched home back. The foundation, the walls, the floors and the openings are untouched.
- **What is seen is what is built**: the actors on screen equal a fresh projection of the world.
- Where the evidence is thin, NEXA says so plainly rather than claiming certainty.

## 2. The baseline before any edit (PASS: written from the records)

The last proof of the whole product is the chain of 22 Oct 22:25 (`logs/build/friday-chain-20261022-222531.md`):
native 64 of 64 suites; dependency contract 288 files, 0 violations; Studio built and automation 43 of 43. The
frozen scripts of 22 Oct 22:24: asking v2 72 of 72, the owner's run of 18:51 126 of 126, conversation 8 of 8 on every
turn, changes 48 of 48, timeline 114 of 114. These must stay as they are. They cover: ordinary home creation from a
frozen answer; the floor count; openings, their count and placement by floor and side; amendments including "make
the Roof flat" on a home with nothing laid on the roof (P10_12, P10_16, P10_29); take back and put back (P10_17); refusals
that fit (P10_29); the point-wise account of assumptions (P10_30); the screen equal to a fresh projection after a
change (P10_16); selection and cards (P10_1 to P10_3, P10_13); CLI and Studio agreement (the shared change path,
`cli-modification` beside P10_15/P10_16).

What the baseline could NOT show: no frozen answer before 23 Oct had a part laid on the roof. The 21 Oct answer has
seven parts and no ceiling; the 23 Oct answer has twelve, with a Ceiling the model said carries the Roof. So every
"make roof flat" check passed on homes where the defect could not appear.

## 3. The dependency path of "make roof flat" (PASS: traced)

1. **Sentence** `NexaProjectionSubsystem::Say` -> `ChangeByDiff` (the Studio) and `nexa amend` (the CLI) both call
   `backend/libs/revision/include/nexa/revision/change_by_diff.hpp`, which calls
   `backend/libs/application/include/nexa/application/understanding_amendment.hpp`. "make roof flat"
   was read correctly in the run (`NexaRead` line, 00:25:54: the owner's complaint sentence was read as the same
   change). The reading is NOT the defect.
2. **Understanding**: the amendment sets the Roof part's `shape` to "plate" (provenance: the person).
3. **Planning**: `WorldPlanningService::planWithCompletion` -> `StoreyEnvelopeProvider` ->
   `storey_planner.hpp:241` turns a plate-shaped roof into `R.kind = "flat"`; the Ceiling, a surface the model said
   carries the Roof, becomes a layer with `host_kind = "roof"` (`storey_planner.hpp:434`, `touches(p, roof)`).
4. **Construction** (`storey_envelope.hpp`): the Roof's own pieces take `R.kind` into account (lines 717 to 725: 64
   pitched pieces become 1 deck). The layer laid on the roof (line 861) and the members under it (line 897) did NOT:
   both always built two slopes at `roofToBuild.pitch_deg`, which stays 30 degrees for a flat roof. **This is the
   first point where the flat result diverges.**
5. **Difference**: `backend/libs/creation/include/nexa/creation/plan_diff.hpp` and `change_impact.hpp` (same folder)
   compare plans: 64 Roof pieces removed, 1 added, the Ceiling's two slopes unchanged, so the reply said "This rebuilt the Roof (64 pieces become 1). Nothing else." The
   diff was right about the plan it was given.
6. **Projection**: `ChangeByDiff` redraws only entities whose data changed; the two slopes were unchanged, so they
   stayed on screen. The projection was right about the world it was given.
7. **Guards**: `unit_modification` (world after a difference equals a full build), P10_15 and P10_16 (actors equal a
   fresh projection), P10_12/P10_29 ("make roof flat" on homes with nothing on the roof), `unit_realisation` (the
   builder's choice never enters the understanding). None covers a part laid on the roof.

Every path that can produce a question, a refusal, an assumption or a "success" reply in this run: the sentence
reader's four "Did you mean ...?" sites (`understanding_amendment.hpp` lines 369, 1102, 1295, 1879), the construction
check's open questions (`open_questions.hpp`), admission refusals (`construction_admission.hpp`), the fit refusals
(`backend/libs/revision/include/nexa/revision/what_fits.hpp`), the assumption account (`assumptions_account.hpp`), and the change reply
(`change_impact.hpp`).

## 4. Capability gaps apart from defects (PASS: separated)

**Defect (the owner's visible failure).** The builder laid the roof's layers and members at the roof's pitch whatever
the roof's kind. Not the parsing, not the solver, not the renderer.

**Second defect in the same run, OPEN for the owner's decision.** "make roof flats" was answered with a question:
`I do not know the word "flats". Did you mean "flat"? Say: make roof flat.` The ruling of 22 Oct says NEXA never asks
first. The slip fixer already computes the corrected sentence; the generic alternative is to carry it out and say
"Read as: make roof flat", as the reader already does for a complaint sentence. The four sites are listed above. It is
not changed in this record because P10_12 (the owner's run of 2 Oct, "make the roop flat" must start nothing) fixes
the older behaviour, and changing it alters an owner-observed expectation. The owner decides which ruling wins.

**Capability gaps, not defects.** NEXA does not know what a ceiling is for, what it needs, or why it would or would not
take the roof's shape. The requirement store (M1) is read but not used for needs and placement (plan steps S4, S5).
The fixed numbers in `storey_envelope.hpp` (roof places 9/6, a block 0.6 by 0.6 by 1.5 m, windows 1.2 m, spacing 1.2 m)
are still the AI agent's guesses, labelled "NEXA's usual choice" in the account. They are not changed here: checkpoint
8 allows only the demonstrated root cause.

## 5. A generic, evidence-backed design mechanism (OPEN)

What exists: the requirement store and its checks (`machine-learning/knowledge`), the pack of 71 claims of which 8
size anything, `sourced_sizes.hpp` holding built sizes against them, `CreationPlan::assumed` recording every unsaid
value with its reason, and the point-wise account. What does not exist: purpose, dependencies and placement used in
building; derived values showing their calculation; a part's requirements read when a new kind of part first appears.
No claim of this checkpoint is made.

## 6. The local model's role and limits (OPEN, recorded)

The model proposes closed readings and extracts candidate statements; it approves nothing and changes nothing
(`closed_reading.hpp`, the validator and admission decide). LM0's baseline is 0 of 28 exact for both models, on labels
the owner has not reviewed; the 7B run took 18.7 minutes. Nothing was downloaded, installed or trained. With the model
unavailable, the rules read what they read and say honestly what they do not (P10_19, P10_20).

## 7. Acceptance checks written before the fix was proved (see below for results)

- Native `unit_roof_shape` (`qa/tests/unit/roof_shape_tests.cpp`), on the frozen answer of this run, through the
  one planning path into a built world: F1 as first built the layer on the pitched roof has two slopes; F2 "make roof
  flat" applied and admitted; F3 nothing stands higher than the deck and what lies on it; F4 what lies on the roof is
  one flat plate on the deck; F5 the reply names the Roof and the Ceiling and ends "Nothing else."; F6 members under
  the roof slope when pitched and lie flat under the deck. Checks inspect the built boxes, not the words, except F5.
- Studio `P10_31` (`NexaExperienceTests.cpp`), the product path: load the frozen answer, say "make roof flat", then:
  the kernel's boxes as F3/F4; on screen the Ceiling's tallest actor is flatter than before and no taller than the
  deck (actor bounds, scale-free); the screen equals a fresh projection; the foundation is untouched; the reply names
  both parts; a second "make roof flat" changes nothing and says so; "take back" gives the pitched home back.
- Detection control: the same `unit_roof_shape` compiled against the committed headers (HEAD, before the fix) must go
  red on F4 and F6. Result below.
- Unchanged behaviour: the 64 native suites, the frozen scripts, and the Studio automation 43 of 43 (now 44 with P10_31).

## 8. The change (PASS: the smallest for the demonstrated cause)

Two branches in `storey_envelope.hpp`, both in the construction of what is keyed to the roof:
- a layer on the roof (line 866): when the roof is flat, one plate the size of the deck, 1 cm above it, instead of two
  slopes;
- members under the roof (line 901): when the roof is flat, straight members across the plan under the deck.

Nothing else: no parsing change, no solver change, no renderer change, no refactor. Reread after editing; the diff is
in `git diff backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp`. Not edited while the native
build that includes it was running; the Studio test was added to an Unreal file the native build does not include.
Known small imperfection, not fixed here: a block standing on a flat roof sits on the deck, and the plate laid on the
deck passes through its lowest 5 cm.

**Results of checkpoint 7.**
- `unit_roof_shape` on the fixed builder: 10 of 10 (in the native run of 00:37, below).
- **Detection control (01:16).** The same test compiled against the current tree with only the two "flat" branches
  taken out (`third_party/ai_agent_debugging/scratch/control-roof/`, `run-control.ps1`, `control-result.json`): F3 red
  (deck top 5.60 m, the highest piece 8.05 m: the old slopes stood 2.45 m above the flat roof, which is what the owner
  saw), F4 red (2 pieces, not one plate), F5 red (the reply named the Roof only, as in the owner's run), F6 red for
  the members under a flat deck (top 7.68 m over a deck bottom of 5.40 m). 6 of 10 passed, 4 failed. The checks detect
  the defect.
- P10_31: result in checkpoint 9 (it needs the Studio build).

## 9. Verification in sequence

- **Native build + every suite, 00:37 to 01:15** (`third_party/ai_agent_debugging/logs/build/native-20261023-003705.log`,
  marker `native.done`: `exit=0`): 131 targets compiled, **65 of 65 suites passed** (64 of 22 Oct plus
  `unit_roof_shape`). No edit to any native header after it started; the only edits during it were to the Unreal test
  file (not included by the native build), the record, and scratch scripts.
- **Friday chain, launched 01:19** (`devops/build/friday-chain.ps1`, its own window, marker `logs/build/friday-chain.done`
  removed before the launch): native build + tests, the dependency contract, the Studio build and its automation
  (now 44 tests with P10_31). First launch at 01:19 never ran: the script path with a space was passed unquoted and
  PowerShell refused it at once (mistake 13 in the mistakes file).
- **Chain 01:49** (`logs/build/friday-chain-20261023-014952.md`): native 65 of 65; dependencies 288 files, 0
  violations; Studio built (216 s) and automation **43 of 44**. The one failure was P10_31's last check, my own: after a
  second "make roof flat" that changed nothing, "take back" took back that empty sentence (revision 3 to 2, "0
  transactions undone") and the home stayed flat. That is the product's revision rule since N8, not the roof defect.
  Every roof check passed through the product path: the Ceiling's tallest actor 252 units over 2 pieces when pitched,
  4 units over 1 piece when flat, the deck 20; nothing higher than the deck; the screen equal to a fresh projection;
  the reply "The Roof is now flat. This rebuilt the Roof (64 pieces become 1) and the Ceiling (2 pieces become 1).
  Nothing else."; the repeated sentence "Nothing that is built changed" with the same hash. The test's order was
  corrected ("take back" straight after the change, then the sentence again, then the repeat), with the reason in the
  test. Observed and left as is, for the owner: a sentence that changes nothing is still a revision, so "take back"
  after it takes back nothing and says "The home is as it was".
- **Chain 01:55** (`friday-chain-20261023-015519.md`): native 65 of 65, dependencies 0, automation 43 of 44. Again my
  own check: a change made again after "take back" has a different content hash, because the hash covers entity ids
  and the rebuilt pieces are fresh entities (P10_17 says so). NEXA's "take back" had restored the pitched hash exactly
  (revision 1 of 2, "5 transactions undone as one"). The check now compares the built boxes of the redone change and
  the hash only for the repeat that changes nothing (mistake 14 in the mistakes file).
- **Chain 01:58** (`logs/build/friday-chain-20261023-015818.md`): **PASSED**. Native 65 of 65 (35 s), dependency
  contract 288 files, 0 violations, Studio built and automation **44 of 44** (82 s). No edit after it started. The
  Studio binaries it produced: `UnrealEditor-NexaProjection.dll` 01:52 and `UnrealEditor-NexaStudio.dll` 01:59, both
  from this source state, which is the state `run-nexa.cmd` will now find up to date.

## 10. The product path (PASS on the owner's frozen answer, without the model)

The Studio the owner launches (`run-nexa.cmd` builds `NexaStudioEditor` and starts it as a game) was rebuilt by the
chain of 01:58 and run off-screen by `third_party/ai_agent_debugging/harness/pictures-owner1023-roof.ps1`
(`verify-app-construction.ps1`, `-NexaNoModel`): the owner's frozen answer brought back, then "make roof flat", "make
roof flat" again, and "take back", photographed after each, at the owner's 1200x572 (after a warm-up at that size) and
at 1920x1080 (which this machine lays out as 1840x980, as before).

- Pictures: `third_party/ai_agent_debugging/pictures/live-verify/owner1023-roof-1200x572-20261023-020141/` and
  `third_party/ai_agent_debugging/pictures/live-verify/owner1023-roof-1920x1080-20261023-020256/`, `conversation-0.png`
  (pitched, as first built) to `conversation-3.png` in each.
  Sizes read from the files: 1200x572 and 1840x980 exactly.
- Logs: `third_party/ai_agent_debugging/logs/app/app-construction-20261023-020141.log` and `-020256.log`, read to
  the last line. Both: brought back 15 parts, built 153 pieces, hash `17023173394500397654`; "make roof flat" applied
  as a difference, 2 added, 66 removed, 87 unchanged, 89 pieces, hash `6748724535527453166`, reply "The Roof is now
  flat. This rebuilt the Roof (64 pieces become 1) and the Ceiling (2 pieces become 1). Nothing else."; the repeat: 0
  changed, "Nothing that is built changed", the same hash.
- What the pictures show, read corner by corner at both sizes: before, a pitched roof with its ridge and eaves; after,
  a flat deck with one thin plate on it and no slope anywhere above the walls; the walls, floors, windows and door
  unchanged; the card's text, the Conversation, Understood and Parts tabs, the time strip, Real View, Explode,
  Timeline and the right-hand tools all inside the frame at 1200x572; nothing cut off.
- **Not done, said plainly:** the owner's own path with the model attached ("make 2 floor house" typed fresh, 6 to
  9 minutes of the 7B) was not rerun tonight; the frozen answer of that run was used, which is what the model gave at
  00:19. The construction after the answer is the same code either way.

## 11. Closing

| checkpoint | state | evidence |
|---|---|---|
| 0 exact state | PASS | section 0; nothing reset, discarded or committed |
| 1 outcome criteria | PASS | section 1 |
| 2 baseline | PASS | section 2; the chain of 22 Oct 22:25 and the frozen scripts |
| 3 dependency path | PASS | section 3; first divergence at the roof's layers and members in `storey_envelope.hpp` |
| 4 gaps apart from defects | PASS | section 4; one defect fixed, one defect OPEN for the owner ("flats" asked) |
| 5 generic design mechanism | OPEN | section 5; nothing claimed |
| 6 model role and limits | OPEN, recorded | section 6; nothing downloaded or trained |
| 7 acceptance checks | PASS | `unit_roof_shape` 10 of 10; the control red on F3 to F6 against the pre-fix builder; P10_31 green |
| 8 smallest change | PASS | two branches in one file; diff reread |
| 9 full chain, one source state | PASS | chain 01:58: native 65 of 65, dependencies 0 violations, automation 44 of 44 |
| 10 product path | PASS on the frozen answer | pictures and logs above; not rerun with the model |

**Preserved.** Every suite and script that passed on 22 Oct passes on this source state: 64 native suites plus the
new one, 43 Studio tests plus the new one, the dependency contract. "make roof flat" on the 21 Oct home (no layer on
the roof) is unchanged (P10_12, P10_16, P10_29 green).

**Changed.** `storey_envelope.hpp` (two branches); `NexaExperienceTests.cpp` (P10_31); `roof_shape_tests.cpp` and its
CMake entry (from 00:31); the fixture `qa/tests/fixtures/owner-20261023-two-floor-house` (the owner's answer, frozen);
this record; the mistakes file (items 12 to 14 and the owner's criticism of 01:00); two harness scripts.

**Source and binaries tested.** The working tree as it stood at 01:58 (no edit after the chain started):
`UnrealEditor-NexaProjection.dll` of 01:52 and `UnrealEditor-NexaStudio.dll` of 01:59.

**Limitations.** A block standing on a flat roof and the plate laid on the deck overlap by 5 cm. The requirement store
is not used for needs or placement. The invented sizes in the builder remain, labelled as NEXA's usual choice.

**For the owner to decide.**
1. "make roof flats" is answered with a question ("Did you mean 'flat'?"). The 22 Oct ruling says never ask; the 2 Oct
   run fixed that a typo must start nothing (P10_12). Carry the corrected sentence out and say "Read as ...", or keep
   asking?
2. "take back" after a sentence that changed nothing takes back that empty sentence and says "The home is as it was",
   while the roof stays flat (seen in `conversation-3.png`). Should "take back" skip sentences that changed nothing?
3. The words "fixed" and "built" are not used here for the roof: the owner's own run with the model is the one that
   closes it.
