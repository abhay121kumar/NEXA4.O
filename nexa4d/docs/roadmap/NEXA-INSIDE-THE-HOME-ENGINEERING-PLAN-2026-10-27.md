# Inside the home: see through the shell, and everything that runs inside it - engineering plan, 2026-10-27

The owner's ask (2026-10-27): "the clear visibility of transparent view is missing. I cannot see the internal
structure of my home - fan, roof, floor, sofa, human inside the room. And add the pipeline of water, electricity, etc.:
whatever internal thing goes, everything should be there, so that it looks a proper home in 4D. Don't add unnecessary
buttons in the UI; the transparency should be visible; the water pipeline and the underground work should be crystal
clear, so a user or a client can see how everything is connected and flows and works."

This checkpoint sits before N11 (the packaged home), because packaging freezes what the application does. It changes
nothing the owner has approved in N7 to N10 (a home made and changed by talking, taken back, played through time, fast):
it ADDS a view and ADDS pieces, through the same generic path, and every added thing is said as an assumption the
person can change.

## 0. State read before any change

- Commit 82d8a9b (the owner, 2026-10-27): the fixes of the runs of 23-24 Oct, committed; the chain of 24 Oct 18:13 PASSED
  (native 75 of 75, 0 dependency violations, Studio 48 of 48).
- Nothing in the code can see through a piece: every piece is an opaque actor with the one surface material
  (`M_NexaSurface`); the camera orbits outside (Home, Top, Side, Fit); "only this" and "hide" exist for one part.
- The backend has the bones and no flesh: the physical plan carries a flow graph (`conducts_to`, `supplies`), a role
  `equipment` and `space`; the storey planner builds structure only (foundation, slabs, walls with openings, stairs,
  roof, layers, members) and places anything else as a 0.3 m marker block ("equipment; services are not routed yet").
  Rooms are laid out only when the understanding names them; nothing is placed in a room; nothing is routed.

## 1. Dependency check: every file on the path, and what each one may touch

| file | role on the path | may include | touched by this checkpoint |
|---|---|---|---|
| `planning/construction_plan.hpp` | the contract between layout and raising | foundation | ADD: `ServiceSystem`, `ServiceRun`, `Fitting`; three lists on the plan |
| `planning/vocabulary.hpp` | construction words (no category) | nothing | ADD: what a room is for (cook, wash, sleep, live, work), from its name |
| `creation/procedural/storey_planner.hpp` | roles and relations into levels, walls, openings | planning | unchanged |
| `creation/procedural/space_layout.hpp` | rooms off a spine on a storey | planning | unchanged |
| `creation/procedural/service_planner.hpp` | NEW: rooms assumed when none are named; fittings by what a room is for; water, drains and wiring routed from a source to every fitting | planning, creation | NEW |
| `creation/procedural/storey_envelope.hpp` | raises the construction plan as entities | planning, creation, world | ADD: the assumed rooms (with a fallback when they do not fit), the fittings and the service runs as pieces; a `detail` component on every drawn piece saying which layer it belongs to |
| `creation/construction_schedule.hpp` | the build order, stages, keyframes (N9) | planning, world | ADD: a "services" band after the structure and before the finish; fittings in the finish |
| `creation/standard_providers.hpp` | registration, schedule decorator | creation | unchanged |
| `rendering/.../NexaRenderModel.cpp` | world entity -> render item | runtime | ADD: layer, system, flow step, spin from the `detail` component |
| `rendering/.../NexaEntityActor.cpp` | one actor per piece | Unreal | ADD: see-inside (glass material on shell pieces), flow pulse on service pieces, ambient spin |
| `rendering/.../NexaProjectionSubsystem.cpp` | the projection, the sentences | all of the above | ADD: `SetSeeInside`; view sentences ("show inside", "real view"); applied to pieces as they arrive |
| `rendering/.../Content/M_NexaSurface` + NEW `M_NexaGlass` | the materials | editor Python | ADD: an `Emissive` parameter on the surface; a translucent glass with `Color`, `Opacity` |
| `studio/.../NexaStudioPanel.cpp` | the one card, the mode buttons | projection | ADD: one mode button "Inside" beside Real View / Explode / Timeline; nothing else |
| `studio/.../NexaIcon.cpp` | polyline icons | Slate | ADD: the Inside icon |
| `qa/tests/unit/service_planner_tests.cpp` | NEW native suite | creation | NEW |
| `studio/.../Tests/NexaExperienceTests.cpp` | the Studio automation | all | ADD: P10_36 (inside view and the services) |

The dependency contract (`qa/tools/check-dependencies.ps1`) is kept: the new planner lives in `creation/procedural`
(a concrete provider header, which only `creation` may include); nothing in `planning` includes `creation`; nothing in
the frontend plugin includes a concrete provider.

What is NOT changed, on purpose: the understanding (nothing new is written into what the model said), the gate (an
assumed room or pipe never counts as understood), the amendment reader (no new sentences about pipes yet), the CLI
commands, the answer cache, the learning units.

## 2. The design, in plain words

### 2a. Rooms when none are named

A place people live in has rooms. When the request's own words say people live in it (home, house, family, flat,
...) and the understanding names no room to live, cook, wash or sleep in (every run of the owner's so far), NEXA
assumes the usual rooms for the storeys it has: on the lowest floor a living room, a kitchen, a bathroom and a
bedroom; on every floor above, two bedrooms and a bathroom. An office, a school or a workshop gets none, and says why
(review of 2026-10-27). They go through the existing room layout (a spine, a band each side, a
partition and a door each). When the footprint cannot hold them, NEXA tries fewer (a living room and a bathroom; then
one room), and says which. They are PIECES, not parts: "Living room (assumed)", never understood, always said in the
assumptions, and the sentence "the home has three bedrooms and a kitchen" replaces them with what the person says (the
existing path: a named room is laid out instead).

### 2b. What is in a room, by what the room is for

From the room's name (construction vocabulary in `planning/vocabulary.hpp`): cook (kitchen), wash (bathroom, toilet,
WC, shower), sleep (bedroom), live (living room, lounge, hall, drawing room), work (study, office). Every room gets a
light at the ceiling, a switch by its door and a socket on a wall. A room to live or sleep in gets a ceiling fan. A
kitchen gets a sink on a counter. A room to wash in gets a basin, a WC and a shower. A bedroom gets a bed; a living
room a sofa, a table and a person standing in it (a scale figure, 1.7 m, not animated). Sizes are NEXA's reference
table with the standard each follows written beside it (Neufert for furniture; NBC 2016 Part 9 and IS 1172 for
pipes; IS 732 and NBC Part 8 for wiring and mounting heights; IS 374 for fans). Every one is a CONVENTION in the
assumed list, never "sourced": that word is for a document NEXA read, and the table was written from those
standards, not fetched (corrected after the review of 2026-10-27, mistake 40).

### 2c. Water, drains and wiring, routed from a source to every fitting

Three systems, one generic mechanism (a system is a source, carriers and the fittings it serves; the route is
right-angled along the structure):

- **Water supply**: the mains under the front boundary (0.75 m below ground, 3 m before the front wall), a 20 mm service
  pipe under the ground to a riser inside the front wall, a 15 mm branch under each storey's slab to every water
  fitting, dropping inside the wall to it. Blue.
- **Drainage**: a 40 mm waste from every basin, sink and shower and a 100 mm soil pipe from every WC, under the floor
  to a 100 mm stack on the back wall, down into an inspection chamber in the ground behind the house, and a 100 mm sewer
  falling 1 in 60 to the back boundary. Grey.
- **Electricity**: an overhead service cable from the front boundary to a meter and a distribution board inside the
  front wall at 1.5 m, a 25 mm conduit ring under each ceiling to every light and fan, and a 20 mm drop in the wall to
  every switch (1.2 m) and socket (0.3 m). Orange.

Every run knows how far along its path it is (`flow_step`): from the mains for water and wiring, from the fitting
for a drain, a junction taking the largest step reaching it, so the view shows water moving to the taps and waste
moving to the sewer. The electricity comes in underground too, in the water's trench (an overhead pole stood above a
flat roof). The routes are schematic: right-angled along the structure, not checked against doors, windows or
stairs; the plan says so in its limitations. Pipes are drawn no thinner than 60 mm so they can be seen at the size of
a house; the bore NEXA planned is in each piece's name.

### 2d. The view: see inside

One mode button, "Inside", beside Real View, Explode and Timeline. In it the shell (walls, roof, slabs, ceilings,
partitions, doors and windows) is glass; everything inside stays solid; the water, drains and wiring pulse from their
source along their routes; fans turn. Real View turns it off. Timeline keeps whatever view is on, so the pipes can be
watched going in. By sentence the same: "show inside", "see through the walls", "look inside"; "real view" or "show the
outside" turns it back. No new layer buttons: "only the water supply" and "hide the wiring" already work through the
existing "only"/"hide" sentences, because every system is a named part on the card.

Honest limits: Unreal's translucent surfaces do not write depth, so glass walls can sort oddly against each other;
the pictures are read before anything is claimed. The person is a figure, not a person. Nothing here is a plumbing or
electrical design: the routes are the usual ones for a small house, said as assumptions.

### 2e. The 4D story

The schedule gains one band after the roof: "water, drains and wiring", every run rising in it; the fittings join the
"openings and finish" stage. Underground pieces (the service pipe, the chamber, the sewer) are built with the
foundation, in the ground stage, which is where a builder lays them.

## 3. Build order and the checks after each step

1. Contract and vocabulary (planning) - the unit suite `unit_service_planner` reads them.
2. The service planner (creation/procedural) - routed on a scripted two-storey plan with rooms: every fitting is
   reached by its system; every route starts at the source; every underground piece is below the ground; the flow
   steps grow along every route; the sizes carry their source.
3. The envelope raises them; the schedule bands them - the existing suites (`unit_construction`, `unit_modification`,
   the owner-run suites) keep passing, with any pinned count that the new pieces change recorded here.
4. The native chain (`native-build-watched.ps1 -Parallel 2`).
5. The renderer: the `detail` component read, the glass and the pulse; the materials authored by the editor's Python
   (the same tool that made `M_NexaSurface`).
6. The Studio: the Inside button, the sentences, the test P10_36.
7. The full chain (`friday-chain.ps1`), pictures of the inside view at 1920x1080 and 1200x572 read by the agent.
8. The record, the roadmap line, the assumptions list for the owner.

## 4. What the owner decides after the build

- Whether the assumed rooms are the right default (a living room, a kitchen, a bathroom and a bedroom below; two
  bedrooms and a bathroom per floor above).
- Whether to approve fetching the standards named in section 2b, so the reference table can be checked against them.
- Which systems next: ventilation and gas are not routed.

---

## 5. Second pass, 2026-10-28: the lived-in look (the owner's run of 28 Oct 09:47)

The owner's two findings, from their own run and nine screenshots: (1) Explode shows nothing a person can use; replace
it in the interface with Inside. (2) Inside, everything is white and the parts cannot be told apart; it does not feel
like an interior; a person should be able to look into every corner of a real house with its interior.

### 5a. Why it looked white - read from the code, not guessed

- Every envelope piece between the camera and the rooms was glass at 24 percent light grey, and a room is seen through
  two or three of them (the roof, a slab, the near wall): each layer whitens what lies behind it, so the furniture
  keeps about half its colour and the rest is white.
- The rooms' floor plates are "plaster" (0.93, 0.90, 0.85): white floors under white walls.
- Lights, basins, the WC and pillows are white; the four-light shadowless rig (fill 0.8 of the key) gives the faces of
  a white box almost the same brightness, so nothing has depth of its own.
- Every wall was glass, the far ones included, so no room had a back to stand against.

### 5b. The design, one rule each

1. **The envelope knows which way it faces** (backend, the `detail` component every drawn piece carries). Layers:
   `wall` (an exterior run, its segments, heads, sills, door and window panels, cladding plates, gables) with
   `outward`, the direction that looks out of the home; `partition` (a room's wall and its door), solid always;
   `roof` (deck, slopes, flat top, coverings), outward up; `slab`, always glass when inside - it lies between the
   viewer and a storey from either side; `structure`, `room`, `fitting`, `person`, `service` as before. The outward of
   an exterior run is the run's own: runs are drawn counter-clockwise, so it is (sin yaw, -cos yaw), the rule the
   cladding already uses; a gable's is its end's; the roof's is up.
2. **Glass only where the envelope stands between the viewer and the inside** (renderer). A wall or roof piece is
   glass when outward · (viewpoint − piece) > 0, that is when the viewer is on its outside; solid otherwise, with a
   small band either side of zero so a wall seen edge-on does not flicker. A slab is glass. Nothing else is. Evaluated
   when the viewpoint has moved more than a centimetre: one dot product per envelope piece. The viewpoint is the
   camera's; a test world with no camera uses a fixed point above the south-west corner, so the rule is proven
   deterministically and from two sides. The far walls are therefore solid and painted - every room has a back - and
   the near walls and the roof are a faint tinted glass, so the shell's outline stays (the owner's first ask).
3. **Finishes by what a room is for** (backend): oak where people live, sleep, work or store; ceramic tile where they
   cook or wash; stone where they pass. A material the model named for the room still wins. Partitions stay plaster.
4. **The lights are on while looking inside** (renderer): a light's plate is "lamp" and glows warm while inside,
   black in the real view. View only.
5. **The glass**: a cool tint (0.58, 0.68, 0.80), 14 percent for walls, 10 percent for the roof and slabs. Three
   layers at 24 percent left 0.44 of a colour; at 14, 10 and 10 percent 0.70 is left.
6. **The interface**: the Explode button and mode removed; three modes. The run report's control click uses Inside
   and reads the view back. The reply to "show inside" says the rule in plain words.
7. **Not changed**: the light rig, the fog, the real view, the explode mechanism in the projection (kept with its own
   test, reachable by no control), the timeline, the services, the schedule; the two open items of the record not
   named today ("only the water supply", the rooms sentence for one floor).

### 5c. Where, and the checks

| where | what | check |
|---|---|---|
| `creation/templates.hpp` | palette: ceramic, lamp | S13 |
| `creation/procedural/service_planner.hpp` | `floorFinishOf(purpose)`; the account names the finishes | S13 |
| `creation/procedural/storey_envelope.hpp` | the layer tagging with outward; the room plate's finish; the light's lamp | S6, S13 |
| `NexaRenderModel` | `Outward` read from the detail | P10_36 |
| `NexaEntityActor` | viewpoint, facing with hysteresis, glass tint by layer, the lamp glow | P10_36 |
| `NexaProjectionSubsystem` | the viewpoint each frame while inside (camera or the fixed test point), `SetViewPoint` for tests, the reply | P10_36 |
| `NexaStudioPanel`, `NexaStudioGameMode` | Explode out; the control click on Inside | run report control line |
| `qa/tests/unit/service_planner_tests.cpp`, `NexaExperienceTests.cpp` | S6 updated, S13 new; P10_36 rewritten: facing from two viewpoints, slabs glass, nothing inside glass, finishes, lamp lit, the rest as before | chain |

Build order: backend first and the covering suite by hand; the native build (-Parallel 2); the renderer and the Studio;
the Studio build; P10_36 alone; the pictures at 1920x1080 and 1200x572 read by the agent; the full chain; the record.

### 5d. What the pictures measured, and the rule as it stands (2026-10-28, 12:13)

Rule 2 above said "glass" for every piece between the viewer and the inside. Measured on the pictures, a lit glass
layer in this rig adds about 17 levels of white to what lies behind it, and from above a room was seen through four
(the roof deck, its covering, a slab, the near wall); the fog of the white room was not the cause (a change to it was
pixel-identical and was taken out). The rule as built: a slab, and the roof seen from above, are LIFTED AWAY (not
drawn, not clickable; the rafters and the room floors stay); a wall or a gable on the viewer's side is one layer of
glass at ten percent; the far walls, the partitions and everything inside stay solid. Record section 8.
