# The owner's run of 2026-11-07 17:15 to 17:48, its review, and the work it opened

The owner ran NEXA (`run-nexa.cmd`, the Studio built 2026-11-07 00:39 from the one-brain source) with their own brief,
the live local model, and sent 15 screenshots, a review, and these instructions: read the log against the pictures;
understand why the agent keeps making mistakes and breaking what worked; preserve the tree; fix through ten checkpoints;
build a live test that runs NEXA with the user's inputs and decides pass or fail from the screen and the log (item 11);
the camera can no longer turn fully and the owner never asked for that (item 12).

Log: `logs/app/run-nexa-app-20261107-171541.log` (the owner's run). Source: HEAD `9e12d0b` plus the uncommitted work
listed in section 1.

## 1. The tree as it stands (nothing discarded, nothing reset)

HEAD `9e12d0b314fd3e64adfc1f9c4bc50622207bcb45` (the owner's commit of 2026-11-05 10:45). Uncommitted work, by the
requirement each file belongs to (read from each file's added lines, 2026-11-07):

| requirement | owner's state | files |
|---|---|---|
| Modern house M1: "build the house shown in my four references" (2026-11-05 evening), style as data | built, not ruled on | `backend/assets/knowledge/vocabulary/styles-v1.json` (new), `backend/libs/planning/include/nexa/planning/styles.hpp` (new), `qa/tests/unit/style_tests.cpp` (new), `qa/tests/unit/CMakeLists.txt`, `brief-vocabulary-v1.json`, `brief-word-definitions-v1.json`, `brief.hpp`, `brief_programme.hpp`, `planning_service.hpp`, `graph.hpp`, `construction_plan.hpp`, `physical_system_plan.hpp`, `outcome_contract.hpp`, parts of `storey_envelope.hpp` |
| Five views: design and experiments E1 to E3 (2026-11-05) | design discussed; experiments only | `docs/roadmap/NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md`, `docs/baseline/FIVE-VIEWS-EXPERIMENTS-RECORD-2026-11-05.md`, `third_party/ai_agent_debugging/harness/five-views/` |
| Reference-3 corner section (2026-11-06) | APPROVED 2026-11-06 14:40 | `textures-v1.json` (new), `finishes-v1.json`, `look-v1.json`, `pack_location.hpp`, `M_NexaSurface.uasset`, `M_NexaGlass.uasset`, `M_NexaTextured.uasset` (new), `make_surface_material.py`, `NexaRenderModel.cpp/.h`, `NexaEntityActor.cpp/.h`, `NexaComposition.h`, `NexaStudioPanel.cpp`, parts of `storey_planner.hpp`, `storey_envelope.hpp`, `storey_solver.hpp`, `construction_plan.hpp` |
| One brain (2026-11-06 ruling; step 1 accepted) | steps 2 and 3 reported 2026-11-07 01:00 | `backend/libs/dialogue/` (new), `backend/cli/nexa_cli.cpp`, `backend/cli/CMakeLists.txt`, the root `CMakeLists.txt`, `qa/tools/check-dependencies.ps1`, `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT.md`, `NexaProjection.Build.cs`, `NexaProjectionSubsystem.cpp/.h`, `third_party/ai_agent_debugging/harness/syntax-check.ps1`, `docs/roadmap/NEXA-ONE-BRAIN-DIALOGUE-LAYER-2026-11-06.md` |
| The mistakes file | kept by rule | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` |
| The owner's review of 2026-11-07 (this record), checkpoint 1: the request stands first in the conversation | code only (20:35), not yet run | `NexaStudioPanel.cpp` (AddLine), `NexaProjectionSubsystem.h` (GetUnderstandingPrompt) |
| checkpoint 3: the budget table, "remaining unknown", an unpriced change never zero | seen in the app 19:50 to 20:32 | `cost_estimate.hpp`, `outcome_contract.hpp`, `proposal.hpp`, `qa/tests/unit/outcome_contract_tests.cpp`, `qa/tests/unit/active_design_tests.cpp` |
| checkpoint 5: "remove 1st fllor" reads the First Floor and its rooms are laid out again below | reply seen 20:20; geometry not checked | `understanding_amendment.hpp` |
| checkpoint 7: thinking progress on the timeline strip; the house sketch never falls back to loose boxes (the owner's log, 17:33) | seen in the app 20:01 | `NexaStudioPanel.cpp/.h` (ThinkingWithNothingToPlay, TimelineWords), `NexaStudioGameMode.cpp` (the waiting line; the settled line's tags), `NexaProjectionSubsystem.cpp` (BuildPreview) |
| checkpoint 9: the CLI's "yes", with the world's hash unchanged | 138 of 138, 19:48 | `qa/tools/cli-owner-run-1851.ps1` |
| item 11: the live test of the owner's inputs | 3 journeys only; not yet the one script of every input | `qa/tests/prompts/ACCEPTANCE-JOURNEYS-v1.json`, `qa/tools/acceptance-journeys.ps1`, `qa/tools/judge-acceptance.py` (all new) |
| item 12: the person's camera turns and tilts freely again (mistake 195) | seen in the app 19:52 and 20:10 | `NexaCameraPawn.cpp/.h`, `Tests/NexaExperienceTests.cpp` (P10_43) |
| NOT the owner's words - my own reading of the owner's picture of 17:42 (every room tag 11'x16', a bathroom as big as a bedroom): rooms nobody sized share their floor by what each is for (mistake 204) | code only after mistakes 200 and 201; being re-checked | `vocabulary.hpp` (roomShareOf), `band_layout.hpp`, `space_layout.hpp`, `space_programme.hpp` (a comment), parts of `storey_envelope.hpp`, `qa/tests/unit/space_layout_tests.cpp` |

The camera's code had no uncommitted change when this table was first written (17:50); item 12's change is now in
`NexaCameraPawn.cpp/.h` (above). The list made by `third_party/ai_agent_debugging/scratch/owner-run-1715/change-provenance.py`
(every changed file with the dates its added lines carry) is `scratch/owner-run-1715/change-provenance.txt`, 2026-11-07 21:20.

## 2. The owner's run, picture by picture against the log

| owner's picture (clock) | log | what it shows |
|---|---|---|
| 17:17:19 | - | the brief typed; the box shows its end, as a text box does |
| 17:17:43 | 1634 `NexaPrompt` 17:17:34 | understanding started; the timeline strip reads 0.00 s while nothing is built |
| 17:18:29 | 1644 | the whole brief in the conversation; read: 3 bedrooms, 30 by 40 ft, 5 people, INR 46 lakh, east, 2 storeys, a road |
| 17:18:59, 17:19:29, 17:21:10, 17:27:11 | sketches | a house sketch while the model works; at 17:27 "1.9 tokens a second ... 1965 MB free" |
| 17:33:20 | sketches | **the house sketch became loose boxes** ("parts so far") for minutes |
| 17:38:25 | sketches | a house sketch again |
| 17:42:26, 17:43:08 | 2494 understood 17:42:14 (24 min 40 s); 2562 proposal #1, 561 pieces planned, 485 drawn | the draft, Inside, tags; every room tag 11'x16', a bathroom as big as a bedroom |
| 17:44:21 | 2633 "make roof flat": proposal #2, 423 drawn | the flat roof drawn |
| 17:44:54 | 2667 17:44:38 "take back": proposal #1 stands again; 2670 #1 drawn, 485 pieces | **the reply says taken back, the picture still shows the flat roof** (to be reproduced) |
| (none) | 2682 17:47:10 "remove 1st fllor" | **refused: "no part called '1st fllor'"** - a slip of "floor" not read |
| 17:47:33 | 2741 17:47:16 "remove 1st floor": proposal #3 | **took away the model's part "Floor", which held every room, 8 windows and the door; then "Bedroom (assumed)" etc. planned again**; the First Floor was not what was taken |
| 17:48:01 | 2782 | the draft of #3 from outside: still two storeys |
| (none) | 2797 17:48:18 | the window closed |

The owner's item 12 (the camera): `NexaCameraPawn::Orbit` refuses a tilt that would carry the eye under the ground, and
`UpdatePose` holds the eye 0.5 m above it, whenever a building stands outdoors. The owner's brief of 2026-11-05, item G,
said: "Avoid showing the underside of the building as the default view". I made that a limit on the person's own turning,
in every view, in HEAD `9e12d0b` - mistake 195.

## 3. Why the agent keeps making mistakes and breaking what worked (the agent's own account)

1. **I widen or narrow the owner's words, then write my reading into code and into a test.** "The default view" became
   "never"; the test P10_43 then defended my reading, so every later run called it green.
2. **I prove work with my journeys, not the owner's.** The one-brain proof was a two-storey house from answers kept on
   this machine and sentences I chose. The owner's brief went through the live model to an answer of another shape (one
   part "Floor" holding every room) and through sentences none of my runs used ("remove 1st floor", a typo, "take back"
   on a draft). Mistakes 137, 82 and 3 of 19 Oct say this; I did it again.
3. **I write the finished word before the evidence is the owner's.** "The journey works step by step" was true of my
   cached journey and read as true of NEXA.
4. **I pile up uncommitted work across features** (four requirements in one tree), so when something breaks the owner
   cannot tell which change did it, and neither can I without tracing.
5. **No gate runs the owner's kind of session before I hand over.** The owner is the first to run it live.
6. **I ask the owner for routine decisions** (the "yes" wording) that the evidence already settles.

The remedy the owner asked for is item 11: a live acceptance test that types the user's inputs into the running app,
photographs every step and judges it from the screen and the log; nothing is reported done until it passes.

## 4. The work, in order (each checkpoint judged by the live acceptance test, section 5)

1. The live acceptance test (owner's item 11), run first on the code as it is: it must reproduce the owner's failures.
2. The camera: the person turns and tilts freely again; only a view NEXA chooses avoids the underside (item G's words).
3. "remove 1st floor" names the First Floor storey; a slip of "floor" is read; what a removal takes is said before approval.
4. "take back" on a draft: reproduced, and fixed if the picture does not return.
5. The CLI's "yes": the shared dialogue's reply stands; the frozen script's expected words follow it, with a check that
   the world's hash does not change.
6. The timeline while NEXA is thinking says it is thinking, not 0.00 s of a build.
7. The budget: what is priced, what is not, and "remaining: unknown" until everything is priced; an unpriced change is
   never a zero cost.
8. The sketch never falls back to loose boxes once a house was drawn.
9. Room sizes and tags: a room is sized by what it is for; tags measured against their rooms.
10. The reference's design language on the requested home.

## 5. Results

(filled in as each checkpoint is run)
