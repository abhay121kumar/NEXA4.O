# N9 record: the home through time (built 2026-10-18/19, for the owner's ruling)

Status: APPROVED by the owner on 2026-10-19 ("N9 approve"), after their own run of 19 October 07:29-07:47 (section 8). Built out 2026-10-18/19. Plan: `docs/roadmap/N9-ENGINEERING-PLAN-2026-10-18.md`.
Programme checkpoint: N9, "Meaningful 4D home proof" (`OWNER-CHECKPOINT-PROGRAMME-2026-09-13.md`).

## 1. What N9 had to do

Frozen instruction: "Show the home being constructed from foundation to roof." Required states: site/preparation,
foundation, ground-floor structure, first-floor structure, roof enclosure, openings/finish. Each stage with its parts,
prerequisites, state transitions, a timeline interval, persistent identity and deterministic scrubbing. Exit gate:
scrubbing changes world state correctly; the dependency order is valid; returning to an earlier time restores the
correct state; a change of the first-floor height changes the later construction states; a static, zero-behaviour
output cannot pass the 4D gate. Roadmap: the sentence plays in order and can be scrubbed back and forth; stages worked
out from what supports what; a timeline scrubber on screen; changing a height also changes the later stages.

## 2. What a person can now do, in plain words

- Build the home as before (the three N7 turns). The home is built in stages and the clock rests at the end, so the
  whole home stands. The time strip reads the time and the stage it is in ("3.20s - Ground Floor structure").
- Say "Show the home being constructed from foundation to roof." (or "play the construction", "show it being made
  step by step", "watch the house assembled over time"). NEXA answers: "Playing: the Two-Storey Family Home built in 5
  stages over 11 s: Foundation, Ground Floor structure, First Floor structure, Roof, openings and finish. Move the
  timeline to look at any moment." and the build plays from the empty site. Pieces not yet built are not drawn; a piece
  being built rises from its base to its full height; a built piece stands.
- Drag the timeline back and forth: the picture follows exactly, both ways. Nothing in the world changes with time (the
  world's content hash is the same at every time); the pieces keep their identity.
- Say "Make the first floor 50 cm taller." and play again: the roof arrives 50 cm higher at its stage, the first-floor
  walls grow to their new height; "take that back" and the old build plays again.
- A thing that does not move and is not built in stages has no story over time: "This has no story over time yet:
  nothing in it moves, and it is not built in stages." (the 4D gate). The engine keeps its own motion and is not
  re-sequenced.

## 3. How (one design, kept small; no building word in the code)

- **Schedule derived from the plan** (`backend/libs/creation/include/nexa/creation/construction_schedule.hpp`):
  prerequisites from the plan's own relations (supports, contains, opens_through, connects, above, below); each
  drawn piece's base height through its parents; bands from the bottom up: what stands below the lowest storey
  (the foundation), each storey's structure in elevation order, what stands above the top storey (the roof), then the
  openings and the parts laid out nowhere ("openings and finish"). Stage names come from the plan's part and storey
  names plus the role word already used for people. "site" at t = 0 holds a quarter stage with nothing built; every
  stage then takes 2 s; every piece of a stage rises over that whole span (so adding two windows moves no other
  piece's slot). Written as a `construction` component {stage, stage_name, start_s, end_s} on every drawn piece and
  as the plan's timeline (duration, one named state per stage, three `built` keyframes per piece: 0 at t = 0, 0 at
  its start, 1 at its end). Pure: the same plan gives the same schedule.
- **Where it runs:** once, for every plan a construction provider returns, through one decorator on the standard
  provider list (`standard_providers.hpp`, `ScheduledConstruction`); a plan that already moves (behaviours) is left
  alone. `hasConstructionStory(world)` is the 4D gate: duration > 0, at least two named states, and either behaviours
  or `built` keys.
- **A change re-derives the schedule** (N8's path, unchanged in shape): `plan_diff.hpp` compares the `construction`
  component; `synthesis.hpp` regenerate replaces the `built` keys of a piece whose slot changed and writes keys for new
  pieces, and sets the duration when it changed; `change_impact.hpp` ignores changes that are only a slot, so the
  words to the person still name what really changed.
- **The Studio draws it** (`NexaRenderModel.cpp` `DynamicBuilt`, `NexaEntityActor.cpp` `SetBuilt`/`RefreshVisibility`,
  `NexaProjectionSubsystem.cpp`): at each tick the pieces take `built` from the same evaluation the engine's motion
  uses (`stateAt`); hidden at 0, scaled from the base between, whole at 1; isolation and "not built yet" never fight
  over hiding. After a build, a change or a load the clock rests at the end (`RestAtTheEndOfTheBuild`). The time strip
  shows the stage (`StageNameAt`). The play sentence is read first in `SayImpl` by `intent/play_request.hpp` (a verb of
  showing plus a word about building or time), so no part word in it is taken as a change; `PlayConstruction` answers
  from the world's own named states.
- **The CLI** gets `nexa timeline <understanding> [t ...]`: the stages with spans and pieces, what stands at each time
  asked, a hash line and a RECORD line; exit 1 when there is no story over time.
- **Harness** (agent's own, under `third_party/ai_agent_debugging/`): `-NexaStagePictures` in the game mode takes one
  picture at the start of every stage and at the end, each logged as `NexaTime: t=..., stage "...", N of M drawn
  pieces stand, R rising`; `pictures-n9-timeline.ps1`, `cli-timeline-watched.ps1`.

## 4. Tests (all green on 2026-10-19 unless stated)

| what | where | result |
|---|---|---|
| schedule on the frozen home: every drawn piece scheduled; order valid (nothing before what carries, contains or hosts it; no storey before the one below; roof after the top storey; openings after their walls); same plan same schedule; names are the plan's; a moving plan left alone; nothing built at 0, everything at the end, `built` never decreases; static world fails the 4D gate; the play sentence and its variants read as play, "make the roof flat" / "show only the roof" not | `qa/tests/unit/construction_schedule_tests.cpp` S0-S7 | unit_construction_schedule Passed |
| after "Make the first floor 50 cm taller." through `changeByDiff`: roof 0.5 m higher with the same keys; an upper wall half built half-way through its slot; story kept; take back restores keys and hash exactly; "add 2 window in first floor in back side of home": the windows get their slot in the last stage, the re-cut wall pieces in their storey's stage, every added piece has a slot | `qa/tests/unit/modification_tests.cpp` V9 | unit_modification Passed |
| N8's P2 still holds: adding two windows touches the back wall and nothing else (a stage's slot is not a share of the stage, so no other piece's slot moves) | modification_tests P2 | Passed |
| Studio: loaded and built, the clock rests at the end and everything stands; at t = 0 nothing stands and the stage is "site"; once the foundation's stage is over the foundation stands and the roof does not; back at 0 it is gone again; the content hash does not change with time; the stage name follows the time; the frozen sentence plays and the reply names the stages; "Make the first floor 50 cm taller." puts the roof 50 cm higher at the end of the build; the story is kept; the sentence before anything is built is refused in plain words and starts nothing; isolation and time hide for their own reasons and never fight | `NexaExperienceTests.cpp` P10_21 | Success (`logs/studio/one-test-20261019-075159`, after the owner's run; first green 00:08) |
| frozen acceptance through the CLI on the six frozen answers: 6 stages (site, Foundation, Ground Floor structure, First Floor structure, Roof, openings and finish) over 10.5 s; required states in order; every stage but the site has pieces; 0 standing at 0; all 112-114 standing at the end; standing never decreases and 0 again gives 0; the hash the same at every time; the same RECORD twice | `qa/tools/cli-timeline.ps1` on `ACCEPTANCE-TIMELINE-HOME-v1.json` (SHA256 recorded) | 48 of 48 (`docs/results/n9/cli-timeline-20261019-000827`) |
| all native suites | `native-build.ps1` | 53 of 54 run passed at 00:07 with one V9 check wrongly counting re-cut wall pieces as openings; the check corrected, unit_modification passed alone at 00:09; the full chain below is the gate |
| pictures through the real Studio, no model, 1200x572 and 1920x1080: the three N7 turns, the frozen N9 sentence, "Make the first floor 50 cm taller.", then one picture at the start of every stage and at the end | `pictures-n9-timeline.ps1` (`-NexaStagePictures`) | run of 00:14/00:16: 7 stage pictures at each size; the log says 0 of 136 drawn pieces stand at 0 s and 0.5 s (site, start of Foundation), 1 at 2.5 s, 38 at 4.5 s, 55 at 6.5 s, 122 at 8.5 s, 136 of 136 at 10.5 s, 0 rising at every start; the reply to the sentence is the one above; the pictures show the empty site, the foundation slab, the ground-floor walls with holes for the openings, the first floor, the roof, then the glazed windows and the door; the clock rests at 10.50 s. One defect found by the pictures: the stage name beside the time was clipped by the 48 px time box; it is now its own label after the duration (second run, section 6) |
| the full check chain | `devops/build/friday-chain.ps1` | PASSED 2026-10-19 00:20 (`logs/build/friday-chain-20261019-002004.md`): native 54 of 54 suites; dependency contract 150 files, 0 violations; Studio build exit 0, automation 34 of 34 |

## 5. What is not done (for the owner to decide)

- Stage spans are equal and in seconds (2 s each, a quarter for the site); no durations in days, no crews, no
  scaffolding or services as pieces of their own (plan, section 5).
- Within one stage every piece rises together; the order inside a stage (slab before walls of the same storey) is
  not drawn as a sequence. The order between stages is what the programme requires and what is tested.
- The staircase is laid out nowhere by the plan's relations when the answer does not say it connects two storeys
  (the gate warns, as before N9); it is then built in "openings and finish".
- Open from N8, untouched: I15, I16, I17.

## 6. Final evidence (2026-10-19)

- **Chain** `logs/build/friday-chain-20261019-075600.md`: PASSED on the final code (after the two fixes of section 8; the 00:37 chain passed on the code before them) - native 54 of 54 suites, dependency
  contract 150 files and 0 violations, Studio build exit 0 and automation 34 of 34 (P10_21 among them). The two earlier
  chains of the night (00:20, 00:34) also PASSED.
- **CLI, frozen script** `docs/results/n9/cli-timeline-20261019-000827`: 48 of 48 on the six frozen answers
  (SHA256SUMS beside it).
- **Pictures, final run** (`third_party/ai_agent_debugging/pictures/live-verify/n9-timeline-1200x572-20261019-004004`
  and `n9-timeline-1920x1080-20261019-004139`, 25 pictures each; the PNGs are 1200x572 and 1840x980, the engine's
  window for 1920x1080): the N7 turns, the frozen N9 sentence with its reply in the card, "Make the first floor 50 cm
  taller." with its reply, then the stage pictures. The strip reads the time, the stage over it ("Ground Floor
  structure", "First Floor structure", "Roof", "openings and finish") and the duration 10.5s; the pause glyph shows
  while it plays (conversation-4: 3.05 s, the ground-floor walls part-way up). Stage pictures: 0.00 s empty site;
  0.50 s start of Foundation (still empty); 2.50 s the foundation slab alone; 4.50 s the ground-floor walls with holes
  for the openings and the staircase; 6.50 s the first-floor walls; 8.50 s the roof and chimney; 10.50 s the glazed
  windows and the door, everything standing. The run's log (`logs/app/app-construction-20261019-004004.log`) says the
  same in numbers: 0, 0, 1, 38, 55, 122, 136 of 136 drawn pieces standing at those times, 0 rising at every stage
  start; hash 4891444968276021094 after the build, 7257300405955612145 after the kitchen, 6884354597723370637 after
  the taller first floor; the play sentence changed no hash.
- **Three picture rounds were needed for the strip** (00:14, 00:24/00:31, 00:40): the stage name was first clipped by
  the 48 px time box, then ran into the view buttons at 1200x572 beside the duration, then was cut to the slider's
  width over the slider; it is now a row over the whole strip and reads fully at both sizes. Each round was read from
  the PNGs, not assumed.

## 7. For the owner

Build the home as before; say **Show the home being constructed from foundation to roof.**; drag the slider both
ways; say **Make the first floor 50 cm taller.** and play again (the roof arrives higher); **take that back** and play
again. The commit message is in `third_party/ai_agent_debugging/scratch/n9/commit-message.txt`; nothing was committed.

## 8. The owner's run of 19 October, 07:29-07:47, compared with its log

Log `logs/app/run-nexa-app-20261019-072943.log` (window 1200x572). What the ten screenshots show and what the log says
agree line for line:

| time | screenshot | log |
|---|---|---|
| 07:40:28 | home built, 128 pieces, "Took 9 min 35 s"; strip at 10.50s, "openings and finish" | NexaBuild 128 planned entities; hash 1431337417119899222, revision 1 of 1, after the build |
| 07:42:05 | "Show the home being constructed from foundation to roof." -> "Playing: the Two-Storey Family Home built in 5 stages over 11 s: ..." | NexaPlay with the same words; no NexaWorld line follows: the play changed no hash |
| 07:44:13-38 | scrubbing: 1.92 s "Foundation" (slab alone), 5.34 s "First Floor structure" (ground floor stands, first-floor walls rising), 9.79 s "openings and finish" (glazed windows) | the same evaluation the CLI records: 1 standing at 2.5 s, 38 at 4.5 s, 55 at 6.5 s |
| 07:45:03 | "Make the first floor 50 cm taller." -> First Floor 3.5 m; the Part card of a first-floor wall segment reads 3.5 m tall | NexaChange 18 changed, 0 added, 0 removed, 8 repositioned, 110 unchanged; hash 3752245978938362438, revision 2 of 2 |
| 07:45:49-07:46:13 | with a part chosen, scrubbing still draws the build (3.84 s, 5.89 s: the chosen wall rises yellow); a ground-floor segment reads 3 m tall | no world line: scrubbing writes nothing |
| 07:46:52 | Explode at 10.50 s | view only, no world line |
| 07:47:06 | "remove the roof" refused; "why?" answered | Amendment refused: NEXA cannot take a part away yet |
| 07:47:36 | "i wanted intentionaly remove this and manage everything" -> "asking the local model ... nothing has changed" | NexaClosedReading started; the window was closed at 07:47:55, 19 s later, before the model's answer (it takes about 35 s on this machine, N8 record) |

**Easy cases:** build, play, scrub both ways, the stage name following the time, a height change with the roof arriving
higher, "take that back" (unit V9), explode and selection during the build. All held in the run.

**Edge cases checked after the run, and two gaps closed:**

- The card's "Show how it works" button used to play with the bare words "Playing. Move the timeline..."; it now goes
  through the same play as the sentence, so it names the stages, and a thing with no story is told so in the same
  words (one path, not two).
- The sentence said before anything is built used to answer "This has no story over time yet"; it now says "Nothing
  is built yet, so there is nothing to play. Say what to make first.", and while a build is still running "It is
  still being built. Once it stands, say this again and the build plays from the start." Nothing is started.
- "Only this" (isolation) and "not yet built" hide a piece for their own reasons and never fight: isolated and not
  built stays hidden, isolated and built shows, the rest stays hidden whatever the time, clearing the isolation gives
  time back (P10_21, new checks).
- A saved or recovered world rests at the end of its build on load (LoadWorldFile; recovery goes through it).
- The engine (a thing that moves) keeps its own timeline; the play sentence on it plays its motion without stage
  names; a world with neither motion nor stages fails the 4D gate (unit S6).
- Not an N9 matter: the model's reading of "i wanted intentionaly remove this and manage everything" (N8) needs
  about 35 s; the run was closed at 19 s. Nothing had changed, as the reply said.

