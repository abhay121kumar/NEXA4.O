# N9 engineering plan: the home through time (Cycle 2, started 2026-10-18)

**Status, 2026-10-19: N9 APPROVED by the owner ("N9 approve") after their run of 19 Oct 07:29-07:47 and the two edge fixes of record section 8.** Before that: steps 1-5 built and closed with evidence (record `docs/baseline/N9-THE-HOME-THROUGH-TIME-RECORD-2026-10-18.md`); step 6, the owner's own run and ruling, is open.** One change to section 3 made while building: every piece of a stage rises over the whole stage span, not a share of it, because a per-piece share made two added windows move every other piece's slot and N8's "nothing else" test caught it. (Earlier, 2026-10-18: plan written.)

Owner, 2026-10-18: "start working on N9 and first make the plan and then start executing; stop only when you completed
all the development of N9; then in last I will verify." The rules of `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` apply,
including the new ones of 14 and 18 October: every "the same function" sentence in a plan is a test; a flag that routes
behaviour is tested through the product's own path; a step is closed against the plan's prose, not only its table.

## 1. Done when (roadmap and checkpoint programme)

Roadmap: "show the home being built from foundation to roof" plays in order and can be scrubbed back and forth. Its
three items: building stages worked out from what supports what; a timeline scrubber on screen; changing a height also
changes the later stages.

Programme (N9, Meaningful 4D home proof), frozen instruction: "Show the home being constructed from foundation to roof."
Required states: site/preparation, foundation, ground-floor structure, first-floor structure, roof enclosure,
openings/finish. Each stage has participating parts, prerequisites, state transitions, a timeline interval, persistent
identity and deterministic scrubbing. Exit gate: scrubbing changes world state correctly; the dependency order is valid;
returning to an earlier time restores the correct state; a change of the first-floor height changes future construction
states; a static, zero-behaviour output cannot pass the 4D gate.

What practice says (checked before this plan, not assumed): 4D building models tie every model element to a schedule
activity and derive the order from the elements' topological relations - what carries what, what is inside what, the
hierarchy of parts ([4D BIM method](https://www.novatr.com/blog/what-is-4d-bim-a-complete-guide-to-construction-planning-using-bim),
[automated 4D from spatial reasoning](https://repository.lsu.edu/mechanical_engineering_pubs/1482)); a house goes up
site and foundation, ground-floor structure, upper-floor structure, roof, then openings and finishes
([7 construction phases](https://www.carlislehomes.com.au/blog/home-guides/7-construction-phases-of-a-house/),
[construction sequence explorer](https://engineersuniverse.com/webapps/house-construction-sequence-explorer)). That is
the programme's state list, and it is derivable from relations and elevation, so no house words are needed in the code.

## 2. What exists (the starting point)

- The world has a timeline: duration, keyframes (a variable's values over time, interpolated between numeric keys), named
  states (events of type "state"), behaviours. `behaviour::stateAt(w, t)` is pure and deterministic; the kernel's clock
  seeks, plays and pauses; the Studio's slider calls `SetTime`, which applies `dynamicStateAt(t)` to the drawn pieces
  as offsets (`*_deg` turns, `*_m` lifts). Tests P3_3, P3_10, P3_11 prove it on the engine fixture.
- The home's plan carries one named state, "as understood" at t = 0, and a 1 s duration: nothing changes over time. The
  Studio's "Show how it works" refuses it ("This does not move yet").
- The synthesiser's time-model stage writes the plan's `timeline` (duration, states, keys) into the world through
  transactions; a restricted build (a regeneration, N8) writes keys only for added pieces and leaves the duration.
- Plans carry the understanding's relations by part key (supports, contains, opens_through, connects, above), every
  drawn piece carries its storey (`on_storey`) and its understood part (`origin.semantic_entity_id`), and the storey
  entities carry their elevation.

## 3. The mechanism (one design)

- **A construction schedule is derived from the plan, by one generic function** (`creation/construction_schedule.hpp`):
  prerequisites from the plan's relations (a part is built after what supports it, what contains it, the wall it opens
  through, the storeys it connects or stands above); the order of pieces from the bottom up by the world height of each
  piece's base, ties broken by prerequisite depth and then by key, so it is deterministic. Stages are bands of that
  order: the parts nothing carries (the foundation), each storey's structure in elevation order, the parts above the top
  storey (the roof), then the openings and the parts laid out nowhere (finish). Stage names come from the plan's own
  part names and the plain role words already used for people ("openings and finish"); no building word is written in
  the code. Each drawn piece gets a `construction` component {stage, stage_name, start_s, end_s} and two keyframes of
  the variable `built` (0 at its start, 1 at its end); the plan's timeline gets the duration (one span per stage) and a
  named state per stage, plus "site" at t = 0.
- **Where it runs:** once, for every plan a construction provider returns, through a decorator on the registry in
  creation (`standard_providers.hpp`), so no provider is edited and no provider is special. A plan that already moves
  (behaviours: the engine) keeps its own timeline; a static plan gets its construction story. That is the 4D gate: a
  built world whose timeline has no behaviour and no construction keys is static and is said so.
- **Changing a height changes the later stages:** the schedule is part of the plan, so a change by difference (N8)
  re-derives it; a piece whose `construction` component changed gets its keyframes replaced (remove, add) in the same
  regeneration; a new piece gets its keys in the stage it belongs to; the roof at its stage time stands where the taller
  walls put it, and a wall that is half built is half of its new height.
- **The Studio draws the build:** a piece with `built` = 0 is not drawn; between 0 and 1 it rises from its base to its
  full height; at 1 it stands. Scrubbing is `SetTime`: the same evaluation the engine's motion uses, so going back in
  time restores the earlier state exactly and the world's content hash never changes with time. The timeline strip
  shows the stage the time is in; "Show how it works" plays the build from t = 0.
- **The sentence:** "show the home being built from foundation to roof" (any thing, any wording with show/play and
  built/constructed/made/assembled or "over time") is read as a request to play, before the readers of changes; the
  reply names the stages and the span from the world's own named states. The CLI gets `nexa timeline <understanding>
  [t ...]`: the stages, and which pieces stand at each time, for the frozen acceptance.
- **Threads and state:** the schedule is pure and runs where the plan is made (the planning call); the world is written
  only through transactions on the game thread as before; `SetTime` touches no world state. No new locks. The Studio and
  the CLI read the same world functions (`namedStates`, `stateAt`), so the CLI's record proves what the Studio shows.

## 4. The steps (done in order, each closed with evidence)

| step | lane | deliverable | done means (tests) |
|---|---|---|---|
| 1 | BE | `construction_schedule.hpp`: stages from relations and elevation; `construction` component and `built` keyframes per drawn piece; named states and duration; the registry decorator so every static plan gets it; `hasConstructionStory(world)` (the 4D gate) | unit `construction_schedule_tests`: on the frozen home every drawn piece is scheduled; the order is valid (no piece before what carries, contains or hosts it; no storey's structure before the one below; the roof after the top storey; openings after their walls); the same plan gives the same schedule; the stage names are the plan's part names; a plan with behaviours is left alone; `stateAt` at t = 0 has nothing built, at the end everything, and `built` never decreases with t |
| 2 | BE | regeneration refreshes the keys of pieces whose `construction` component changed and sets a changed duration; new pieces get their keys | unit: after "Make the first floor 50 cm taller" through `changeByDiff`, the roof is 0.5 m higher at its stage time, the first-floor walls are half their NEW height half-way through their stage, the unchanged pieces keep their keyframes, take back restores the keys exactly (same hash); after "add 2 windows at the back" the new windows have keys inside the openings stage |
| 3 | FE | the Studio draws `built`: hidden at 0, rising between, standing at 1; the stage name beside the time; "Show how it works" plays the build | Studio automation P3_13: at t = 0 the foundation is drawn and the roof is not; at the end all are drawn; back to 0 the roof is gone again; the content hash does not change with time; the stage name follows the time; "Show how it works" starts playing. Pictures at 1200x572 and 1920x1080 at the start of every stage |
| 4 | BE+FE | the play sentence read before the change readers (intent); the Studio reply names the stages; `nexa timeline` in the CLI | unit intent: the frozen sentence and plain variants are read as play, "make the roof flat" is not; Studio P10_21: the frozen sentence plays and the reply names the stages; CLI: `nexa timeline` prints the stages and the pieces standing at the times given, exit 1 when a world has no construction story |
| 5 | QA/DO | frozen acceptance `ACCEPTANCE-TIMELINE-HOME-v1.json` with its hash; `qa/tools/cli-timeline.ps1` on the six frozen answers; the picture harness through the Studio; the chain green; the N9 record for the owner's ruling | CLI 6 of 6; Studio pictures read corner by corner; chain PASSED; record written |
| 6 | owner | the owner's own run and ruling | theirs |

Dependencies: 2 waits on 1; 3 waits on 1; 4 waits on 3; 5 waits on all.

## 5. What is not N9

Real durations in days or crew logic (the stage spans are equal and in seconds); scaffolding, services, finishes as
pieces of their own; a schedule the person edits by hand; the time it takes the model to answer (N10). A thing that
moves (the engine) keeps its own motion timeline and is not re-sequenced.

## 6. Checkpoints the owner sees

Build the home, say "show the home being built from foundation to roof": NEXA names the stages and plays; the slider
scrubs both ways and the picture follows; "Make the first floor 50 cm taller" then scrub again: the roof arrives higher,
the taller walls grow taller; take it back: the old build plays again. The record
`docs/baseline/N9-THE-HOME-THROUGH-TIME-RECORD-2026-10-18.md` lists the evidence.
