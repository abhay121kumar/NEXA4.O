# Inside the home - record, 2026-10-27

The owner's ask of 2026-10-27: see through the shell of the home to its rooms, what is in them (a fan, a sofa, a bed,
a person) and the water, drains and wiring from their source to every fitting, flowing; with one control; the 4D play
laying the services in their stage. Plan: `docs/roadmap/NEXA-INSIDE-THE-HOME-ENGINEERING-PLAN-2026-10-27.md`. Roadmap
line: "Before N11 - inside the home" in `ROADMAP-SIMPLE.md`.

## 0. State before

Commit 82d8a9b (the owner, 2026-10-27 morning): the fixes of the runs of 23-24 Oct, committed. The chain of 24 Oct
18:13 PASSED. Nothing in the code could see through a piece; the backend placed every equipment part as a 0.3 m marker
("services are not routed yet"); rooms were laid out only when the model named them.

## 1. What was built, and where

One generic mechanism in two places, and a view on top. Nothing was written into the understanding; the gate and the
part count are unchanged (an assumed room, pipe or fitting is a piece, never an understood part).

| where | what |
|---|---|
| `planning/construction_plan.hpp` | the contract: `ServiceSystem`, `ServiceRun` (with its path step and the storey it serves), `Fitting`; `RequestConstraints::words` (the person's own words) |
| `planning/vocabulary.hpp` | what a room is for (cook, wash, sleep, live, work, store, pass) and whether words say a place is lived in |
| `creation/procedural/service_planner.hpp` (new) | the usual rooms when the request says people live in it and none such is named; fittings by what each room is for; water, drains and wiring routed as collectors from a source to every fitting, every piece knowing its step along its path |
| `creation/procedural/storey_envelope.hpp` | the assumed rooms through the existing room layout, with a fallback to fewer; the fittings and runs raised as pieces; a `detail` layer tag on every drawn piece; origins: the container is the assumption, what hangs under it a generated piece, attributed to the storey it serves |
| `creation/construction_schedule.hpp` | a "services" band after the roof and before the finish; the mains laid with the foundation; stages named by the system |
| `world/component.hpp` | `detail` registered as a known component type (it had been written since the templates and never validated) |
| `intent/play_request.hpp` | "show inside" / "real view" read as a view, never a change |
| `NexaRenderModel`, `NexaEntityActor`, `NexaProjectionSubsystem` | the layer read from the world; the shell drawn as glass when looking inside; the flow pulsing along the services; the fans turning; nothing written to the world |
| `NexaStudioPanel`, `NexaIcon` | one mode button, "Inside", beside Real View, Explode and Timeline; no other control |
| `Content/M_NexaSurface`, `Content/M_NexaGlass` | the surface gained an Emissive input; the glass is new (translucent, Color and Opacity); authored by `Tools/make_surface_material.py` |
| `qa/tests/unit/service_planner_tests.cpp` (new, 42 checks) | rooms, fittings inside their rooms (whole footprint), three systems, every path connected and its steps consistent at every junction, directed reachability from the source to every fitting and from every fitting to the outfall, no two runs over one another, underground pieces below the foundation, origins, schedule bands, the shell alone with the services off, a 4 m home, an office block, a model-named home that the person called an office |
| `NexaExperienceTests.cpp` P10_36 | the owner's home of 23 Oct brought back: the rooms, the fittings, the three systems, the stages; Inside: 128 glass pieces of 238 actors, 53 service pieces, every shell piece glass and nothing else; a blade turns; the world unchanged; "real view" and "show inside" by sentence; a change while inside arrives as glass |

Every size is NEXA's convention with the standard its table follows named beside it: pipes after NBC 2016 Part 9 and
IS 1172 and IS 5329; wiring and heights after IS 732, IS 9537 and NBC Part 8; fans after IS 374; furniture and the
person's height after Neufert. The table was written from those standards and NOT fetched; nothing is labelled
"sourced", which in this codebase means a document NEXA read.

## 2. The owner's review, two rounds, and what each point became

| point | verdict | what changed |
|---|---|---|
| pointers into a vector that then grew | accepted | indices; the board added before the served fittings are collected |
| the dwelling default for any storeyed thing | accepted | only the person's words (home, house, family, ...) or a room they named with such a purpose; the model's word never; an office gets light and power and no bedroom, and says why |
| drainage step defined one way, used another; the check skipped drains | accepted | the contract defines a path's step for systems that flow in and out; every system checked by one rule; the stack built junction by junction |
| "sourced" claimed for a table not fetched | accepted | every value a convention; the standards named as what the table follows |
| the chamber a solid box | accepted in part | hollow, with openings in the walls the drain enters and the sewer leaves through; no internal channel, which the view would not show |
| routes unchecked against doors, windows, stairs | accepted as a limit | said in the plan's limitations; the view is schematic |
| the drawn bore inflates thin pipes | accepted | the bore NEXA planned is in each piece's name and state; the drawn size is said as a drawing choice |
| the fitting check tested only the centre | accepted | the whole footprint, turned as placed |
| directed reachability unproven | accepted | proven: from the source to every fitting, from every fitting to the outfall, no run off a path |
| the own-model question | agreed | this feature trains nothing; the learning and model tracks are separate and unfinished |

## 3. Evidence

- Native build and suites, run six on the final backend source (`third_party/ai_agent_debugging/logs/build/native-20261027-170858.log`): 76 of 76 suites passed.
- Studio build on the final source (`.../logs/build/studio-build.log`, 18:19): exit 0 at the first attempt; the one warning in a changed file is the pre-existing initializer-order one at the provider's constructor.
- Materials (`.../logs/build/materials-20261027-182449.log`): the surface completed with its Emissive input, the glass written.
- Chain of 18:25 (`logs/build/friday-chain-20261027-182512.md`): native 76 of 76, dependency 296 files 0 violations, Studio 48 of 49 - the one red was my own new test, which asserted "(assumed)" room names on a fixture whose model answer names its rooms itself.
- The corrected test alone (`.../logs/studio/one-test-20261027-202734.log`): PASSED.
- **Chain of 20:31 on the final source (`logs/build/friday-chain-20261027-203130.md`): PASSED** - native 76 of 76 suites,
  dependency contract 296 files 0 violations, Studio build exit 0 and automation 49 of 49.
- Pictures: see section 7.

## 4. Mistakes, recorded

Items 33 to 46 in `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`, each with its rule, and a section on why
they recurred (building everything before any suite ran; writing finished words before the evidence; copying a
shortcut as if it carried its own justification). The three mechanical rules set against them: one suite by hand
after each file; no provenance or completion word before the evidence exists; name the assumption behind any rule
copied.

## 5. Open, and the limits, plainly

- The routes are schematic: right-angled along the structure, not checked against doors, windows or stairs.
- A pipe or cable is drawn no thinner than 60 mm; the bore NEXA planned is in its name.
- The person is a figure (legs, body, head), not animated; the fans turn and the flow pulses only while looking inside.
- Translucent surfaces write no depth: two glass walls behind one another can sort oddly.
- A change that moves a pipe says "the Ground Floor (6 pieces)" - the storey it serves - never "the water supply".
- "make ground floor" (the owner's run of 23 Oct 11:28) carries no word that says people live in it, so it gets light and
  power and no assumed rooms; "make ground floor house" does.
- The account's "inside" layer is "calculated" (the routes are worked out from the rooms); its sizes are the table's.
- The material tool runs from a copy at `D:\nexa-scratch\make_surface_material.py`, because the commandlet cuts a
  script path at the space in "personal project"; the copy can be deleted after use.
- Build cost: every library is header-only and about 190 programs include them, so a one-line change in a shared header
  costs a 40 to 60 minute rebuild on this machine. Pre-compiling the libraries once would make that minutes.
  Recommended before N11; not done here.

## 7. The pictures, read by the agent (`third_party/ai_agent_debugging/pictures/live-verify/inside-1920x1080-20261027-203556/`
## and `inside-1200x572-20261027-203746/`; logs `logs/app/inside-*.log`)

The owner's "make ground floor house" (every answer from the cache: 2 from memory, 12 from disk, 0 asked of the model),
then "show inside", "only the water supply", "show all", "real view".

- **The build**: "Your Ground Floor House is built as a rough first version ... 9 parts, 283 pieces" (107 pieces on 24 Oct).
  The account says, under Worked out: "water from the mains at the front to 4 taps (20 and 15 mm pipes); drains from
  every tap to a stack, a chamber and a sewer at the back (40 and 100 mm pipes); wiring from a board at the front to 5
  lights, 2 fans, the switches and sockets; 3 pieces of furniture and 1 person by what each room is for"; and under
  NEXA's usual choice: "rooms: the usual four below, two bedrooms and a bathroom per floor above".
- **conversation-0** (after the build, 1920x1080): the house still in its coarse grey, because the shot is taken the moment
  the build settles and 283 pieces take longer to refine than 107 did; **conversation-4** (after "real view") shows the
  refined brick walls and white roof exactly as on 24 Oct, with the cable's and the drain's stubs leaving the plot.
- **conversation-1** ("show inside", both sizes): 114 glass pieces, 59 service pieces. The floor plates of the rooms, the
  sofa, the table, the bed, the kitchen counter, the basin and WC, the fans, the person and the orange ceiling conduits
  with their drops, the blue water pipes under the floor, are all seen at once. The shell itself is nearly invisible: a
  light grey glass at 24 percent against the white room reads as white, so the outline of the walls and the roof is
  lost. Honest verdict: see-through, yes; the shell still readable as a shell, no.
- **from-below** (1920x1080): under the house the foundation, the blue water main from the front, the drain to the
  chamber and the sewer leaving at the back - the underground work is there and visible.
- **1200x572**: the four mode buttons fit on one row, but the timeline slider is squeezed to about twenty pixels, which
  is too small to use. A regression of the fourth button at the owner's size.
- **"only the water supply"** was refused: "14 things could be meant by 'water supply'", because the system's container
  and its thirteen pipes all carry the words. The existing "only" resolver does not prefer the container. The plan
  claimed this sentence would work; it does not yet.

What the pictures ask for, each a small change costing one build cycle, left for the owner's word:

1. the glass tinted darker (or an edge drawn), so the shell reads as a shell while seen through;
2. at 1200 wide, shorter mode labels or icons alone, so the timeline keeps its width;
3. "only the water supply" resolved to the system when the words match a container and its children alike;
4. the rooms' sentence built from the number of floors ("the usual four" for one floor).

The copy of the material tool at `D:\nexa-scratch\make_surface_material.py` is still there: the agent's sandbox refused
to delete a folder at the root of D:. It is a copy of the committed tool and can be deleted by hand.

## 6. What the owner decides

- Whether the usual rooms are the right default for a place people live in, and whether "make ground floor" alone
  should count as one.
- Whether to approve fetching the standards named, so the table can be checked against them and labelled accordingly.
- Which systems next: ventilation and gas are not routed.

---

## 8. The second pass, 2026-10-28: the lived-in look (the owner's run of 09:47 and nine screenshots)

The owner's two findings: Explode shows nothing a person can use, so Inside takes its place; and inside, everything
was white, the parts could not be told apart, and it did not feel like an interior. Design: plan section 5.

### 8a. What was built, and where

| where | what |
|---|---|
| `creation/procedural/storey_envelope.hpp` | every drawn piece's layer is now `wall` (an exterior run and everything in it, with `outward`, the run's own direction, as the cladding has it), `partition`, `roof` (looking up; a gable looking out of its end), `slab` (the foundation included), `structure`, or what it said itself (room, fitting, person, service); the room's floor plate wears the finish of what the room is for; a light's plate is a lamp |
| `creation/procedural/service_planner.hpp` | `purposeOfRoom` (one reader for the fittings and the floors) and `floorFinishOf` (oak where people live, sleep, work or store; ceramic tile where they cook or wash; stone where they pass); the account names the floors |
| `creation/templates.hpp` | palette: ceramic, lamp |
| `NexaRenderModel` | `Outward` read from the detail |
| `NexaEntityActor` | the viewpoint and the facing rule with a band against flicker; `ViewDraw`: a slab, and the roof seen from above, are LIFTED AWAY (not drawn, not clickable); a wall or a gable on the viewer's side is one layer of glass at ten percent; the rest stays solid; the lamp glows while inside |
| `NexaProjectionSubsystem` | the viewpoint from the camera each frame while inside (a fixed point above the south-west corner in a world without one); `SetViewPoint` for the tests; `LiftedPieces`; the reply names the rule |
| `NexaStudioPanel`, `NexaStudioGameMode` | Explode gone from the interface (three modes); the run report's control click presses Inside where the panel says the button stands and reads the view back |
| `service_planner_tests.cpp` | S6 updated; S13 new: the finishes, the lamp, every exterior wall piece looks out of the footprint, partitions, slabs, the roof and the gables; 50 of 50 |
| `NexaExperienceTests.cpp` P10_36 | from two viewpoints: every piece drawn as the rule says (lifted, glass or solid), the walls change sides, the finishes, the lamps on and off, the sentences, a change while inside |
| `pictures-inside.ps1` | the owner's own two-storey sentence; the sentences show inside, real view, show inside |

The explode mechanism stays in the projection with its own test (P10_3) and the core suite; no control reaches it.

### 8b. Why it looked white, measured, and what each round found

Three rounds of pictures, each read and measured (`third_party/ai_agent_debugging/pictures/live-verify/inside-*-20261028-*`):

1. 11:49 (glass everywhere between the viewer and the rooms, tinted): the structure right - far walls solid, near walls and
   roof glass, beds, sofa, person, pipes - but washed towards white.
2. 11:59 (the white room's air pushed beyond the far corner while inside): pixel-identical to round 1 (mean difference 0.3
   of 255). The fog was not the cause; the change was taken out (mistake 52).
3. The cause, from the pixels: a sofa of albedo 0.30/0.42/0.62 measured (163, 201, 225) through one lit glass layer and
   (185, 210, 228) through four; a floor (189, 156, 140) from the front and (227, 213, 194) from above. Every lit glass
   layer adds about 17 levels of white, and from above a room was seen through the roof deck, its covering, a slab and
   the near wall.
4. 12:13 (the roof and the floors lifted away where they stand between the viewer and the inside; one glass layer at ten
   percent for the near walls): the sofa from above (146, 192, 222), the floors (224, 199, 152). The rooms read as rooms:
   oak floors tan against white walls, the kitchen tiled, the sofa blue, the doors grey, the lamps lit, the rafters over
   the first floor, the conduits orange and the water blue; from the front at eye height the roof is solid and the near
   wall glass with the person and the sofa behind it; from below the floors' undersides, the chamber and the drain.

### 8c. Evidence

- Native build and suites on the final backend (`third_party/ai_agent_debugging/logs/build/native-20261028-102158.log`): 76 of 76 suites passed (unit_service_planner 50 of 50).
- Studio builds: 11:29 failed on my own error (mistake 51); 11:31:59 exit 0; 11:56:19 exit 0; 12:12:13 exit 0 (the final source).
- P10_36 alone (`logs/studio/one-test-20261028-121238.log`): PASSED - from the south-west 54 glass pieces, 7 lifted away, of 238 actors; walls 23 glass, 20 solid.
- Pictures of the final source: `inside-1920x1080-20261028-121334`, `inside-1200x572-20261028-121459`; the view line of the log: "see inside ON over 313 actors (54 glass, 5 lifted away, 82 services)".
- **The full chain on the final source (`logs/build/friday-chain-20261028-121733.md`): PASSED** - native 76 of 76 suites,
  dependency contract 296 files 0 violations, Studio build exit 0 and automation 49 of 49.

### 8d. Mistakes recorded

Items 49 to 52 in the mistakes file: a python edit through a heredoc for the third time; the build launched with an
unquoted path; a method the game mode calls declared private (one Studio build lost); a visual fix built on a theory,
not on a measurement (one Studio build and one picture run lost).

### 8e. Open, and the limits

- The lighting rig and the exposure are untouched (the real view is what the owner has); the inside is readable, not
  dark and moody. The next lever, if the owner wants more, is a paint colour per room's walls and a lower fill; both
  are rig or palette changes, not view changes.
- At 1200x572 the timeline slider has the width the fourth button took (about 48 px); still short.
- The two items of section 7 not named today stand: "only the water supply", and the rooms sentence for one floor.
- The picture harness says the owner's sentence without its full stop, so five of its nine answers were asked of the
  model once (11:33, the watchdog ended that run); they are cached now.

### 8f. What the owner decides

- Whether lifting the roof and the floors away is the right reading of "transparent" (the alternative - glass for
  them too - was measured to bleach the rooms under this rig).
- Whether the walls should carry a paint colour per room, and whether the rig may be made less bright for the inside.
