# NEXA: one building, five connected views - design and experiments (2026-11-05)

Everything discussed with the owner on 2026-11-05, the design as it stands after two reviews, and the checkpoints
that follow. Nothing in this file is built yet. Every "verified" below names where it was read; every "experiment"
names what it measures. No number in this file is a measurement unless a results file is cited for it.

## 1. The owner's requirement, in order of what they said

1. After one prompt the person sees, in order and seamlessly ("like a Hollywood movie"), five views of the same
   building: the 2D floor plan; the structural skeleton (footings, columns, beams, slabs, reinforcement); the
   architectural shell (masonry with openings cut, partitions, roof); the services (water, drainage, electrical
   conduits, ventilation and air-conditioning ducts) with real clashes identified; the finished 4D building with real
   materials, light, furniture and surroundings.
2. The five views are a step bar in the UI. Each is clickable like a chat session; the person can go to any view and
   change things there.
3. One canonical building: a change at any view updates every affected view. The person never maintains five copies
   of one bedroom. After a change NEXA says, point-wise and short, the cost and the other side effects.
4. No toy colours: real material textures, downloaded once per material from free CC0 sources, stored locally, reused
   for every building. A reusable local material catalogue: brick, concrete, cement plaster, interior paint, floor
   tiles, wood, glass, metal, roof tiles, soil, grass, stone - each with its texture maps, physical scale, surface
   properties, source and licence.
5. Genuine geometry: bricks with real arrangement and mortar joints where it matters, not a flat brown surface;
   instanced or merged, never one heavyweight actor per brick.
6. **Unreal Engine only.** No Blender, 3ds Max, Maya, external CAD or BIM, external renderer, or a second
   application for any part of the pipeline. Never propose Blender again.
7. **Budget INR 0.** No GPU, no cloud GPU, no paid rendering or texture service, no new laptop. Time is acceptable:
   hours, or three to four days of CPU work. Never simplify geometry or materials to save time; never assume that
   time fixes a memory limit. Identify real RAM and GPU limits before promising anything.
8. Keep every existing feature: the rendering, the conversation, proposed versus built, approval, versions, the five
   time-of-day chips, Day passing, Real View and Inside, Whole House and the floor chooser, Select, Pan, Orbit, Zoom,
   the Timeline, the geometry generation, the material behaviour where correct. Improvement, not replacement.
9. Plan the complete five-stage architecture together before implementation; implement in controlled, verified
   changes. The structural model is provisional until an engineer verifies it. Everything lives inside the NEXA-4
   folder; nothing outside it.
10. The owner asked for: the complete architecture; the shared data model; what Unreal functionality is reused; what is
    missing per view; CPU Lightmass feasibility; dynamic-lighting compatibility; the PBR material implementation;
    SSAO and shadow quality; the highest Unreal-only quality; genuine detailed geometry; RAM and GPU limits; processing
    costs from representative tests; UI integration; regression risks and validation. Each proposal classified as
    verified in our engine / possible but needs an experiment / limited by our hardware / not supported.

## 2. What this laptop and this engine are (verified 2026-11-05)

| Fact | Where it was read |
|---|---|
| Unreal 5.8, build CL-56702186, at `E:\dekstop application\software\UE_5.8` | the editor binary's version; the run log's module paths |
| Ships UnrealLightmass.exe, SwarmAgent.exe, UnrealEditor-Cmd.exe, the GPU Lightmass plugin, the Movie Render Pipeline plugin, Hierarchical Instanced Static Mesh, Procedural Mesh, `bIsLightingScenario` in Level.h | Test-Path on the engine folder, 2026-11-05 |
| The Studio runs on the editor binaries in game mode; the Python Script plugin is enabled in the project | `frontend/studio/NexaStudio.uproject`; the run log |
| D3D12 at feature level SM5. Intel UHD, 128 MB dedicated, 8032 MB shared system memory, driver 32.0.101.7088. "Shader Model 6.6 atomic64 is not supported", "RHI does not have support for 64 bit atomics" - so no SM6, no Nanite, no Lumen | `third_party/ai_agent_debugging/logs/app/visual2-1920x1080-20261105-030552.log` |
| No ray-tracing hardware: GPU Lightmass and the Path Tracer are out | the adapter line in the same log |
| 495 pieces at 32 to 39 fps at 1920x1080 with dynamic shadows; the app at 2.5 GB with 2.7 GB free while browsers were open | the `NexaRuntime` lines of the same log |
| 16 GB physical memory; 1.36 GB free with Edge, Chrome and VS Code open; commit limit 32 GB | Win32_OperatingSystem, 2026-11-05 |
| D: 15.5 GB free of 130 GB (after the owner freed space); C: 3.8 GB; E: 20.9 GB | Win32_LogicalDisk, 2026-11-05 |
| Lumen off, virtual shadows off, SSAO enabled as a feature but its intensity set to 0 in the Studio's exposure settings; every light Movable; no sky light; every NEXA piece spawned at runtime as a Movable actor | `frontend/studio/Config/DefaultEngine.ini`; `NexaStudioGameMode.cpp` (`NexaExposure`, `ApplyLight`); `NexaEntityActor.cpp` line 16 |
| The projection subsystem is a world subsystem: opening another map destroys the kernel and the conversation | `NexaProjectionSubsystem.h` line 39 |
| A wall with an opening is built as left, right, head and sill pieces (real holes, collision per piece) | `storey_envelope.hpp` line 12 and 865 |
| A click finds the hit actor and asks the subsystem which entity it is (selection is by actor) | `NexaPlayerController.cpp` `PickAt` |
| The construction timeline already orders every piece: ground, each storey's structure, above, services, openings and finish | `construction_schedule.hpp` |
| A change is one plan, one world: plan difference by key, change words, proposal, approval, versions, cost by plinth area (incomplete by its own words) | `plan_diff.hpp`, `change_impact.hpp`, `proposal.hpp`, `cost_estimate.hpp` |
| The time of day: one Movable sun, five fills, fog tint, exposure and lamps interpolated, 2 s per chip change, 7 s per step of Day passing with 2.5 s held | `NexaStudioGameMode.h` line 62; `look-v1.json` |

Engine documentation read (2026-11-05): Lumen's software tracing requires SM6 and generated mesh distance fields, and
Lumen hides every lightmap (Lumen Technical Details; Lumen Global Illumination and Reflections). A Stationary light
bakes its indirect light into the lightmap and renders its direct light dynamically; its runtime brightness and colour
change only the direct part; a light with Visible off still bakes its indirect light; the post-process
IndirectLightingIntensity scales the baked light at runtime (Stationary Light Mobility). Lightmass has no memory
switch; forum records show builds failing at a maximum lightmap of 2048 and passing at 512.

## 3. The design

### 3.1 Five views, one plan

The `CreationPlan` stays the single source of truth: keyed entities with geometry, placement, material, detail (layer),
construction (stage), origin, and the relations. Each view is a filter on three things already on every piece - its
layer, its construction stage, and the time on the timeline - plus, for the plan view, a 2D drawing made from the same
data. Nothing is copied per view. Entity keys already survive a change, so the same bedroom is the same key in every view.

| View | Draws | Time |
|---|---|---|
| Plan | 2D from the plan: double-line walls, door swings, windows, room names and areas, plot, dimensions (Slate lines and text) | t = 0 |
| Frame | footings, columns, beams, slabs, reinforcement | ground and each storey's structure |
| Shell | the frame, masonry with openings cut, lintels, partitions, roof | to the end of the roof stage |
| Services | frame and shell as glass; water, drainage, conduits, ducts; the clash list | the services stage |
| Finished | everything, real materials, light, furniture, outdoors | the end of the timeline |

The existing timeline is not the five views by itself: two stages are missing (the frame separate from the storey; the
plan stage) and the order masonry -> services in the walls -> plaster is mapped piece by piece, with a test that every
drawn piece belongs to exactly the views it should.

### 3.2 Shared data model (additions to the plan; data only)

- `view` membership per piece, derived from layer and stage.
- `symbol` per piece for the plan drawing: wall run, door with hinge side, window, fixture.
- `masonry` per wall: brick size and joint (IS 1077, edition recorded when used), bond, courses, brick count, mortar
  volume = wall volume minus brick volume with openings subtracted (backend arithmetic, never read off a picture).
- `lintel` as its own conceptual structural piece over every opening, with its bearing on each side.
- `structural` per frame piece with `status` in {conceptual, user-specified, engineer-verified} - see 3.3.
- `material_ref` into the material catalogue; the finish catalogue's colour stays as a tint.
- `clash` list from a coordination check: a service's box against columns, beams, slabs and other services.
- The world's content hash never changes with lighting or textures. A lighting bake has its own cache key: the plan's
  geometry, transforms and relevant materials, the light configuration, the Lightmass settings and the engine version.

### 3.3 Structural model: three statuses, never "designed"

| Status | Meaning | How it is set |
|---|---|---|
| conceptual | placed by NEXA's named conventions (a grid from span limits; a footing drawn at a convention size); every number with a source id; no load calculated | NEXA |
| user-specified | a size the person stated; not verified (NEXA's existing "stated" provenance) | a sentence |
| engineer-verified | a named engineering source and a verification record (who, document, date) | never by a plain sentence; a verification record |

A conceptual footing is a drawing at a convention size, labelled "drawn, not calculated, not for construction". No
footing area is computed from a soil-bearing value, because that needs the load and NEXA has no load calculation
(mistake 77). The Frame view, the Understood tab, the reply and the cost line all show the status.

### 3.4 Lighting: the moving light stays; a bake adds only indirect light

- The existing Movable sun, fills, lamps, fog, exposure, chips and Day passing are untouched and give all direct light.
- Baked indirect light comes from a Stationary baking sun that is visible only during the bake and hidden at runtime
  (the docs: an invisible light still bakes its indirect light; hidden, it adds no direct light - so no doubling).
- Four Lighting Scenario sub-levels, one per Morning, Afternoon, Evening, Night; one visible at a time; switched at the
  midpoint of a chip change; Day passing keeps its continuous light and switches the scenario at the same midpoints.
  The size of the jump is measured (E7), never promised smooth. Night has no baked lamp light: the lamps stay Movable.
- Lumen is not an alternative here (not supported on this adapter) and would be exclusive with lightmaps anyway.

### 3.5 The baked level is a generated representation, and the actors NEXA draws cannot use it

Every NEXA piece is a Movable actor spawned at runtime, and a lightmap belongs to a Static actor in a saved level. So the
Finished view draws a second, static representation of the same plan, generated by NEXA from the approved version into a
level named by that version's hash, streamed into the running world as a sub-level (never opened as the map: the
projection subsystem is a world subsystem). The static pieces are registered in the same actor-to-entity table, so
Select, the Inside view's glass, the floor chooser, the proposal overlay and the timeline handle them; during timeline
play and in the other four views the runtime actors draw. A piece hidden at runtime leaves its bounced light in its
neighbours' lightmaps: a known limit, labelled. The level is never edited by hand and nothing is read back from it but
the lightmaps; a plan change makes a new level and the old one is only a cache.

### 3.6 Materials

A catalogue file per material: base colour, normal, roughness, ambient occlusion, height where useful, metres per
tile, source page, licence, fetched date. Maps imported as texture assets into the plugin's content; one material
instance per entry; the surface material already takes colour, roughness, metal and specular. Downloads only after the
owner approves the list; CC0 from ambientCG and Poly Haven; download once, reuse always. The streaming pool is a
budget, not memory the card owns: E3 measures what is really resident at the viewing distances the views use; textures
need not sit at full mips all at once.

### 3.7 Bricks

A wall stays one entity, one actor, one key. Its actor gets an instanced component (ISM or HISM, whichever E5 shows
better here) of a modular brick in stretcher bond laid by NEXA's masonry layout from the `masonry` record: courses from
length and height, half-brick returns at ends and corners, bricks omitted at openings, the lintel its own piece.
Collision stays on the wall's own pieces (which already leave the openings empty). A change regenerates one wall's
record and instances only. Quantities become real for cost.

### 3.8 Highest Unreal-only quality

Live: real textures, SSAO at a measured intensity, measured shadow settings, baked indirect light if E1 and E7 pass.
Stills: HighResShot at 2x to 4x and the Movie Render Pipeline through the deferred renderer (E6). Not available: the
Path Tracer, GPU Lightmass, Lumen, Nanite (hardware).

### 3.9 UI

Five step buttons above the timeline, one per view. A click sets the view and the time; the card's tabs stay. A change
said at any step is one plan change; the reply names the cost delta (or "not priced" where the plinth rates cannot see
it, never zero), what else moved, and what the change now needs. The existing mode buttons stay.

### 3.10 Regression risks and validation

Changing stages touches the plan difference, the change words, the proposal overlay and the piece-counting tests
(mistakes 91 and 160); each gets its equality test against the plan. Validation of every implementation checkpoint:
the unit suites per provider, the in-engine tests for every button, the six frozen CLI scripts, pictures at 1200x572
and 1920x1080, the owner's own sentences replayed, the full chain. The experiments run first, in a throwaway project,
with zero product files touched.

## 4. The reviews and what they changed

The owner's first review (2026-11-05) agreed the architecture and asked eight clarifications; the second review (with a
pasted reviewer) required: three structural statuses (a typed size is not engineer-given); no footing from a bearing
value without a load; the lighting coexistence proven, not promised; Lumen downgraded (SM6 required; exclusive with
lightmaps); texture memory measured, not the 8 GB assumed; ISM compared with HISM, with selection, identity,
collision, openings, lintel, arrangement, mortar quantity and single-wall regeneration tested; lightmap UVs validated
and the command-line build proven first; disk measured with a reserve; the exact 495-piece snapshot, never an
approximation; the bake cache key separate from the building hash; full evidence per experiment. All taken into
section 3. My own re-check added 3.5 (Movable actors cannot use lightmaps; a world subsystem forbids opening the baked
map; the exact snapshot must be produced from the pictured run's saved understanding; per-piece lightmap resolution
from surface area). The nine mistakes of the first design are entries 163 to 171 of the mistakes file.

## 5. Where the experiments live (all inside the NEXA-4 folder)

- Throwaway Unreal project: `nexa4d/builds/five-views/` (git-ignored, on D:), with its Zen cache and intermediate
  files under `nexa4d/builds/`, never on C:. It references the NexaProjection plugin by path for the surface material.
- Scripts and result files: `nexa4d/third_party/ai_agent_debugging/scratch/five-views/`.
- The record of results: `nexa4d/docs/baseline/FIVE-VIEWS-EXPERIMENTS-RECORD-2026-11-05.md`, written as each experiment
  ends, with initial conditions, exact commands and settings, measurements, before-and-after pictures, memory and
  disk, pass or fail, and known limits. No estimate is written as a measurement.
- Disk: measured before and after every experiment; 5 GB of D: kept as the reserve; a run that would cross it stops.
- Machine: experiments run only with the model not loaded and the machine as idle as it is; the free memory at the
  start of each run is recorded, and the owner's open programs are not closed by me.

## 6. The modern test house (the owner's four references and ruling of 2026-11-05, 18:15)

The owner's four references (a white plaster house by day, a raw-concrete house in the afternoon, a wood-and-stone
house at dusk, a white house at night) define the test house from now on: flat roof with a dark fascia, cubic volumes
with the upper one projecting, full-height dark-framed glazing on the ground floor, wood as an accent on one plane and
under soffits, warm rooms seen through the glass, plaster or concrete from white to grey, one stone pier at the
entrance. The pitched house is not generated again for this test. The owner approved the proposal of 18:05 and the two
downloads (a vertical wood siding set, a ledge-stone wall set).

### 6.1 The mechanism: a style is data, read like any brief word

Read from the code on 2026-11-05 (not from memory):
- A roof is `nexa::planning::Roof{kind "pitched"|"flat", pitch 30, overhang 0.3, thickness 0.2}`
  (`backend/libs/planning/include/nexa/planning/construction_plan.hpp` line 72); the storey planner makes it flat when the
  graph part's shape is "plate", which is what "make the roof flat" states (`storey_planner.hpp` line 249); the envelope
  builds one "roof deck" box for a flat roof (`storey_envelope.hpp` line 1030) and slopes, gables and edge boards for a
  pitched one (1035 to 1100). No parapet, fascia or soffit exists.
- A level has its own footprint (`Level::footprint`, zero means the envelope's); an upper slab covers the larger of its
  own and the storey's below, "where the storey below reaches out past this one, the slab over it is a flat terrace"
  (`storey_envelope.hpp` line 715). So different storey sizes exist; a projection of the upper storey does not.
- Walls are runs per level and side (`WallRun`); a run with openings is built as segment, head, sill pieces with the
  opening's leaf or pane and a 60 mm frame of real depth (`storey_envelope.hpp` 855 to 925). The assumed openings are a
  0.9 by 2.1 m door on the south ground floor and one 1.2 by 1.2 m window per exterior run with a 0.9 m sill (796 to
  800); the frame is teak for a door, white for a window (912).
- A cladding layer (`AttachedLayer`, host_kind "walls") gives its material to every run (`storey_envelope.hpp` 815, 838).
- The view's finish by layer: outer wall painted plaster cream, partition warm white, roof clay tile
  (`backend/assets/knowledge/vocabulary/finishes-v1.json` `layer_finishes`; `templates.hpp` `layerFinishOf`); window
  panes are "glass" and drawn opaque in Real View (the translucent glass material is the Inside view's only:
  `NexaEntityActor.cpp` `ApplyMaterialChoice`).
- A brief word gets its meaning from the person first, then a published source's definition
  (`brief-word-definitions-v1.json`: word, role, kind, count, written_out, same_as, source), then the model
  (`brief.hpp` lines 14 to 17).
- The outdoors (ground, plot, road, trees) are the Studio's own pieces from `look-v1.json` (`NexaStudioGameMode.cpp`
  `PlaceOutdoors`, 800 to 870), not plan pieces.

The style therefore enters as: (a) a new vocabulary file `backend/assets/knowledge/vocabulary/styles-v1.json`, one entry
per style (id, the words that name it, roof kind, parapet height, fascia depth, projection depth and side, balcony
rule, glazing rule per storey, frame material, cladding planes, stone pier, palette by layer, each number with its
source: the four references as the owner's instruction of 2026-11-05, and conventions named as such); (b) a brief word
definition for "modern", "contemporary", "minimalist", "flat roof" with role "style"; (c) a `Style` record on the
construction plan (`construction_plan.hpp`) filled by the storey planner from the understanding's style word, default
"usual" (today's choices); (d) the envelope planner reading the style where it reads its usual choices today. Nothing
in code names a style; the test house's brief says "modern".

### 6.2 What the modern style builds, piece by piece (approved 18:15)

| Element | Pieces (all real geometry, keyed under existing parts) | Reference |
|---|---|---|
| Roof | flat slab 0.15 m over the top storey and the projection; parapet 0.6 by 0.2 m on every edge (concrete top, plaster face); fascia band 0.35 m deep, dark charcoal, under the slab edge | 1, 3, 4 |
| Projection | the upper storey's roof slab and side walls extend 1.5 m beyond the ground-floor front wall; the zone is a recessed balcony in front of the upper bedrooms' existing outer wall (rooms unchanged); below it the covered entrance, ceiling a wood soffit | 1, 2, 4 |
| Balcony | floor in wood over the projection slab; glass panel 1.1 m high with a slim charcoal rail and posts; the two front upper windows become glass doors onto it | 1 |
| Glazing | ground floor front and garden sides: full height (sill 0, head 2.4 m) in 1.2 m panels, dark frames 0.06 wide and 0.10 deep, recessed 0.15 m; the plan's door a sliding glass door in the run; side windows 1.8 by 1.5 m; upper windows 1.8 by 1.5 m, sill 0.6 m | 1, 2, 3, 4 |
| Walls | upper volume warm white plaster; ground-floor side and back walls light grey concrete; wall thickness unchanged 0.25 m | 1, 4; 2 |
| Wood | vertical slats 0.08 by 0.04 m at 0.12 m pitch, instanced over a dark backing, on the entrance wall, the balcony's inner side walls and the soffit | 1, 2, 4 |
| Stone | one pier 0.6 m wide, ground-floor height, 0.10 m proud, beside the door, ledge-stone texture (colour, normal, roughness), not individual stones | 3 |
| Lights | the rooms' lamps as today; two downlights under the soffit | 4 |
| Outdoors | the look file's lawn and trees; a paved path to the entrance; a 0.6 m planting strip as green boxes (no plant model, said so); no pool, deck, boundary wall, string lights or planters | 1, 3 |

Counts unchanged: 2 floors, 1 door, 8 windows, every room its size. The reply names each style choice with the
sentence that changes it.

### 6.3 Readers of the plan that these pieces touch (each read before the change, each tested)

- `construction_schedule.hpp`: parapet, fascia and the projection's slab fall in the "above" and storey bands by base
  height; the balcony rail and slats are finish; the soffit downlights are services. A test asserts each new piece's
  stage.
- `plan_diff.hpp` and `change_impact.hpp`: new keys under the roof, the wall runs and the storey; a style change
  rebuilds the roof part (its pieces become others), which the change words already say as "rebuilt".
- `NexaRenderModel.cpp` `ApplyLayerFinish` and `finishes-v1.json`: the style's palette by layer replaces the cream
  plaster; the glass pane must draw translucent in Real View (today only in the Inside view): a change in
  `NexaEntityActor.cpp` `ViewDraw`, with the known sorting limit of translucency stated.
- `ShowProposalOverlay` (the proposal's view) and the floor chooser: the projection's pieces belong to the first
  storey; the Inside view's glass rule reads `outward` on the new wall pieces.
- Tests that pin the old choices (found by grep for "make roof flat", "pitched, over the", "a window on each side of
  each floor", "window size: 1.2 m"): `roof_shape_tests.cpp`, `modification_tests.cpp`, `active_design_tests.cpp`,
  `change_fit_tests.cpp`, `construction_schedule_tests.cpp`, `outcome_contract_tests.cpp`, `owner_run_1128/1744/2255_tests.cpp`,
  `relation_amendment_tests.cpp`, `removal_tests.cpp`, `NexaExperienceTests.cpp`. They stay green because the default
  style is "usual"; a new suite (`style_tests.cpp`) holds the modern house.
- The services planner lays conduits in walls by run: the projection's extended runs are runs like any other.

### 6.4 Checkpoints of the modern house (after the experiments' numbers; each with pictures from the Studio itself)

| Id | Checkpoint | Done means |
|---|---|---|
| M1 | styles file, the four style words defined, `Style` on the plan, read by the storey planner; the reply names the style's choices | unit suite; the brief "modern two-storey house ..." reads the style; the usual style unchanged (all old suites green) |
| M2 | roof: flat slab, parapet, fascia; the projection and the covered entrance; the balcony | envelope and schedule suites; the Studio's pictures at 1200x572 and 1920x1080 from front, side, above |
| M3 | glazing rule, dark frames of real depth, sliding glass door, upper windows, balcony doors; translucent panes in Real View | pictures; the Inside view and floor chooser unchanged (in-engine tests) |
| M4 | materials by style: plaster, concrete, wood slats (instanced), stone pier, charcoal metal; the two downloads into the catalogue; the catalogue's shaders compiled before the first picture (E3's lesson) | pictures with the real surfaces, read corner by corner |
| M5 | soffit downlights; the path and planting strip outdoors | evening and night pictures |
| M6 | the E1/E7 bake on the modern house; E3's memory numbers on it; E4.2 SSAO on the baked modern house; E5 bricks under the plaster; E6 stills | the record's sections filled with its numbers |
| M7 | the owner's own run of the app with their brief; the full chain; the frozen CLI scripts | the owner's ruling |

## 7. Checkpoints of the experiments (as run on 2026-11-05; the modern house's checkpoints are in 6.4)

| Id | Checkpoint | Done means |
|---|---|---|
| X0 | This document, the mistakes 163 to 171 recorded, the folders made, the exact 495-piece world produced from the pictured run's saved understanding through NEXA's own planner and matched to the log's world hash | the world file and the hash line cited |
| E1 | The exact house as Static pieces in the throwaway project; the command-line lighting build at per-piece resolutions scaled from surface area at three levels (64, 128, 256 base); streamed into a running world; UVs checked | build completes or not; peak memory of editor and Lightmass; time; lightmap bytes; artifacts per level; lightmaps present after streaming |
| E3 | The twelve-material catalogue (after the owner's download approval) under two pool sizes | streaming stats, working set, free memory, adapter memory, mips chosen, warnings |
| E4 | SSAO at intensities 0, 0.5, 1.0; shadows at two cascade settings | frame time; pictures |
| E5 | One wall, then all walls, as ISM and as HISM with openings and lintels | frame time with and without shadows; memory; wall selectable; identity kept; openings empty; collision respects them; one wall regenerated alone |
| E6 | HighResShot at 2x and 4x; Movie Render Pipeline stills on the E1 level | runs in game mode or not; time per still; memory |
| E7 | Four Lighting Scenario sub-levels with the hidden Stationary baking sun and the Movable sun | no doubled direct light (pixel difference against the unbaked frame); indirect stays with the baking light hidden; the jump at a switch; every chip and Day passing as before |
| E2 | Lumen | withdrawn: not supported, from the log and the docs |
| R | The results record, and this document's section 3 revised from the measurements, with the implementation plan per view and the files each will touch | handed to the owner for the ruling |

Implementation follows only after the owner's ruling on R.

## 8. The modern house, checkpoint by checkpoint (begun 2026-11-05, 18:20, after the owner's "yes i approve")

### M1 - style as data (18:20 to 21:50): built, tested, photographed; the full chain not yet re-run on it

**What changed (read whole, with every user of each symbol, before the change).**
- `backend/assets/knowledge/vocabulary/styles-v1.json` (new): two styles, "usual" (what NEXA built before, numbers as
  today's defaults) and "modern" (the owner's four references of 2026-11-05: flat roof 0.15 m, parapet 0.6 m, fascia
  0.35 m, projection 1.5 m at the front, balcony 1.5 m with a 1.1 m glass rail, door 1.2 by 2.4 m sliding glass, windows
  1.8 by 1.5 m at a 0.6 m sill, full-height glazing 2.4 m in 1.2 m panels front and back, charcoal frames recessed
  0.15 m, warm white plaster above, concrete below, wood cladding at the entrance, balcony sides and soffit, one stone
  pier 0.6 m wide and 0.1 m proud, charcoal trim). Every number is marked with its source (the owner's references, by
  person). Its `says` sentence names only what NEXA builds of it today - the flat roof - and lists the rest as the next
  checkpoints, so the reply never claims a parapet or glazing that is not built.
- `backend/libs/planning/include/nexa/planning/styles.hpp` (new): `Style`, `styleOf(id)` (the built-in usual when the
  file is not loaded), `styleOfWord(word)` (the catalogue's own word lists; nothing in code names a style), `loadStyles`.
- `brief-vocabulary-v1.json`: the role "style"; `brief-word-definitions-v1.json`: "modern", "contemporary",
  "minimalist" defined as the modern style, by person, with the owner's words quoted.
- `brief.hpp`: a style item per sentence; `brief_programme.hpp`: the item becomes `BriefRead.style` (with the word, the
  words it was read from, who gave the reading, the source); `graph.hpp`: the five fields and their JSON;
  `physical_system_plan.hpp`, `planning_service.hpp`: the request carries the style; `construction_plan.hpp`: `style_id`
  (in its JSON as "style"); `storey_planner.hpp`: the roof is flat when the style says so, the assumption "flat, 0.15 m
  thick, because the brief says modern", a limitation when the catalogue does not hold the style ("built as usual");
  `storey_envelope.hpp`: an assumed roof takes the style's flat form; `outcome_contract.hpp`: the Assumed line
  "\"modern\" read as the modern style, as the owner ruled \"modern\" means"; `nexa_cli.cpp`, `NexaComposition.h`:
  the catalogue loaded beside the finishes; `pack_location.hpp`: `kStylesFile`.
- `qa/tests/unit/style_tests.cpp` (new, `unit_style`): S1 to S8 - the role and the three words; one style item from
  "a modern two-storey house for four people"; the brief record; the catalogue (flat roof, 0.6 m parapet; an unknown id
  is usual; a word reaches a style only through data); the owner's two-floor house (fixture of 2026-10-23) with the
  brief's style "modern" builds one flat deck, nothing higher than it, and says why; the same house with no style builds
  the two slopes as before (the control); "baroque" is said as a limitation and built as usual; the JSON round trip.

**Checks, in the order run (every number from the named log).**
- Syntax check (g++ -fsyntax-only, -Wshadow) over the new suite, the CLI and the roof suite: 0 errors; the only
  shadowing warnings are two that are in committed code I did not touch (`logs/build/syntax-20261105-182753.log`).
- Native build and every suite at two compiles, 18:28 to 20:12 (a full rebuild, 233 steps, because the new header is
  included everywhere): 0 compile errors; 80 of 81 suites passed; the one failure was the new suite's own two wrong
  expectations (a pitched roof also has a deck under its slopes; "house" and "people" are unknown to the brief reader
  in every suite), fixed in the test, after which `unit_style` passes 18 of 18
  (`logs/build/native-20261105-182855.log`, `logs/build/one-suite-unit_style-20261105-204011.log`).
- The frozen CLI scripts, 20:42: asking 72 of 72, the owner's run of 18:51 138 of 138, conversation done, modification
  48 of 48, timeline 48 of 48 (`logs/harness/cli-scripts-20261105-204258.log`).
- Studio build (the owner's run-nexa.cmd target), 20:42 to 20:48: exit 0; the only shadowing warning is the committed
  one in brief_reply.hpp (`logs/build/studio-build.log`).
- In-engine tests P10_21 (built from foundation to roof), P10_31 (make roof flat flattens what lies on it), P10_38
  (nothing built until approved), P10_41 (Inside after a flat roof): all four Success
  (`logs/studio/tests-20261105-204833.log`).
- The app, the brief said LIVE: "I want a modern 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5
  people, budget 45 lakh", then "Bhubaneswar, Odisha", "approve", Real View, Inside, Real View, "explain"; 1200x572
  after a warm-up, then 1920x1080; 14 minutes in all; the 1200x572 run asked the model 6 answers, the 1920x1080 run
  replayed them from disk (`logs/app/modern-m1-1200x572-20261105-212026.log`, `modern-m1-1920x1080-20261105-213133.log`).
  The reply's Requested list carries "in a modern style"; its Assumed list says "Roof shape: flat, 0.15 m thick,
  because the brief says modern"; "Approved and built: version 1, 400 pieces"; 2 floors, 7 rooms, 9 openings.

**The pictures (read by me, both sizes).** `third_party/ai_agent_debugging/pictures/live-verify/modern-m1-1200x572-20261105-212026/`
and `modern-m1-1920x1080-20261105-213133/` (`conversation-2.png` the priced draft before approval, "draft, not built", already drawn with
the flat deck, since the draft and the build share one plan; `from-front.png`, `from-above.png`,
`assembled.png` the built house). The house stands with a flat deck, no ridge, no gables; the two floors, the door and
the eight windows as before; the road, the trees, the evening sun as before.

**What the pictures show that is not yet right (for M2 to M5, not hidden).**
- The flat deck wears the usual roof-tile colour (terracotta): the finish is still chosen by layer, not by style (M5).
- No parapet, fascia or soffit yet; the deck's edge is a bare 0.15 m lip (M2).
- The walls, frames and openings are the usual ones (M3, M4).

**Fixed after the first pictures.** The reply quoted the whole clause ("i want a modern 3 bhk duplex house ... for 5
people" read as the modern style); it now quotes the word, like the other readings ("3 bhk", "duplex"): the Studio and
the contract suite rebuilt, the pictures re-taken from the kept answers (paths below when done).

**Not done.** The full chain (friday-chain) has not been re-run on M1; it runs at the end of M2 together with M2's
changes, because a full native rebuild is 1 h 45 min on this laptop at two compiles. Mistake 178 (the watcher armed on
the wrong marker folder, 30 minutes lost) is in the mistakes file.

### The owner's process from 23:05 on 5 Nov: one reference, one component, build, compare, wait

The owner stopped the checkpoint order at 21:45 (mistakes 179, 180): no design document, no list of assumed sizes to
approve; one reference picture, one component of it, built as it is in the app, shown beside the reference, judged by
the owner before the next. The first section chosen (23:40): reference 3, the corner inside the red frame
(`pictures/modern-house-design/selection/selection-3-ref3-stone-pier-wood-wall-band-glass-*.png`): the stacked-stone
pier through both floors, the tall window in it, the vertical dark wood cladding of the upper wall, the dark band
between the floors, the ground-floor glass in two rows with dark frames, lit from inside. Two downloads approved
(WoodSiding004, Bricks109A: both CC0, recorded in `scratch/five-views/materials/downloads.json` with size, sha256 and
licence page; thirteen sets now).

**Built (23:40 to 01:35), everything data-driven, nothing else of the house touched.**
- `styles-v1.json`: the modern style's `facade` object holds the section's numbers, each read off the picture against
  the storey height (2.7 m = 138 px of the crop) and said so; `styles.hpp`: `FacadeSection`.
- `construction_plan.hpp`: `FacadeZone` (a stretch of a run whose pieces wear another material and stand proud),
  `FacadePiece` (the stone bay's top above the roof, the band, the dark backing, each board); `Opening` gained
  `frame_material`, `see_through`, `keeps_place`.
- `storey_planner.hpp`: the section on the front runs from the LEFT of the Studio's own picture of the front (the
  run's end: the Studio draws the plan mirrored, checked on the pictures of 00:01); the house's own door into the
  bay, its two front windows past the section; the tall window; three tall panels and three small panes above them;
  the zones; the pieces; the assumption line "reference 3's corner section: ...".
- `storey_envelope.hpp`: a run's pieces take the zone's material and stand proud of the face; the frames take the
  opening's own material; the panes carry `see_through`; openings that share a stretch of the run are built as one
  column (sill under the lowest, a transom between, the head above the highest, jambs beside a narrower one) - until
  00:35 each opening's head and sill covered the other, and the two rows of glass stood behind plain wall.
- `storey_solver.hpp`: two openings are in each other's way only when they share height as well as length; a run the
  section laid out is not spread again (until 00:16 the solver spread the panels evenly along the run).
- The Studio: `M_NexaTextured` (Tools/make_surface_material.py: colour, normal and roughness maps, tiling, a quarter
  turn, tint, desaturation; every sample of the Color kind, the normal unpacked in the graph, because a Normal or
  Linear sample node fails to compile against the engine's default texture and the engine then draws its dark default
  material - the first pictures of 23:50); `M_NexaGlass` gained Emissive; `textures-v1.json` names the sets a material
  word is drawn with (`ledge stone` -> Bricks109A greyed, `wood siding` -> WoodSiding004 turned a quarter); the actor
  reads the pictures from disk once, tiles by the piece's size, and draws a see-through pane with the glass in every
  view; the room lamps light at evening (`look-v1.json`, the reference is at sunset); the picture harness gained
  `@time:<id>` to press a time chip.
- Finishes: `ledge stone`, `wood siding`, `charcoal`, with the owner's references as their source.

**Checks.** `unit_style` 23 of 23 (S9: the section's pieces, the panels side by side with each pane above its panel,
the control house without a section); the full native build with every suite, 01:06 to 01:35, 81 of 81 passed
(`logs/build/native-20261106-010627.log`); the Studio built 4 times with 0 errors; in-engine P10_21, P10_31, P10_38,
P10_41 passed on the new build (`logs/studio/tests-20261105-234459.log`); the frozen CLI scripts run after the
rebuild (below); the app run of the brief, every time replayed from the kept answers (0 asked of the model).

**The pictures, both sizes, evening and night** (`pictures/live-verify/ref3-corner-1920x1080-20261106-010842/`,
`ref3-corner-1200x572-20261106-010828/`; the side-by-side `pictures/modern-house-design/compare/evening/` and `night/`).

**What still differs from the reference, read off the side-by-side.** The stone is a greyed tan set, not the
picture's blue-grey ledge stone (the catalogue has none; the nearest set was taken and greyed by data); the stone
courses are taller than the picture's thin ledges; the rooms behind the glass are lit warm only at night (at evening
the sun's exposure flattens the glow); the roof edge above the section is the house's own flat deck in its
terracotta finish, where the picture has a dark fascia with an overhang (the roof was not in the selection); the
reference's pier rises above the roof as a chimney does and ours by 0.3 m; the picture's glass reflects the sky and
ours does not (no ray tracing on this laptop); the sky and the hills are the look file's.

### The owner's review of the section (6 Nov, 02:10) and the corrections (12:10 to 12:50)

The owner compared the section against reference 3 and was not satisfied: the stone brown, repetitive and block-like;
the boards black poles; the upper window small and misplaced, the glass near opaque; the band a separate strip, the
orange roof edge; the evening flat, the night black; the parts separately assembled. Checked by me on the pictures and
by measurement (`scratch/five-views/mean-of-png.py`), root cause for each, the smallest correction:

| Mismatch | Root cause, verified | Correction |
|---|---|---|
| stone brown, block-like | the wrong set: Bricks109A (tan, irregular, courses 25 cm at the 1.5 m repeat) where the same catalogue answer held Bricks034 (dark grey, thin stacked courses); mistake 183 | Bricks034 fetched (CC0, recorded), 1.4 m repeat (courses about 7 cm), the courses continued across the bay's pieces by where each stands (`continuous`) |
| boards black poles, no grain | each 12 cm board showed a 6 percent strip of one 2 m plank; and every textured surface drew 3 to 4 times darker than the flat ones (measured; not the normal map - the same with it off) | 1 m repeat, one picture continued across the boards (an Offset on the material by the board's place), the tints calibrated by measurement against the reference's own pixels (stone 68,42,29 and wood 70,41,28 at sunset): now stone 75,52,36, wood 68,38,23; texture formats set outright (sRGB colour, normal map, mask) |
| upper window small, misplaced; glass opaque | the tall window 1.0 by 1.2 m at a 0.2 m sill; the house's own upper window stood in the clad wall; the panes a third opaque and flush | 1.0 by 1.4 m at 0.1 m with a transom at 1.05 m; the upper window past the section; the glass a fifth opaque, dark-tinted, set back 8 cm in its reveal, frames 8 cm; the material reflects the screen (its own screen-space reflections) |
| band a separate strip; orange roof edge | the band ran only along the clad wall, 5 cm proud; the deck kept the roof-tile finish | the band 0.38 m, 17 cm proud, from the bay to the wall's far end; the deck concrete; a 0.35 m dark band at the roof's edge along the front |
| evening flat, night black | the evening sun at 30 degrees and pale; the night fill 0.3 | the evening sun at 14 degrees, warmer (#ffb882); the night fill 0.6; the panes' glow three times, since a fifth shows through |
| parts separately assembled | flush glass, thin frames, no reveals, the backing's colour showing between boards | reveals, wider frames, a dark backing behind the boards, the stone bay 15 cm proud and continued across its pieces |

Checked after: `unit_style` 23 of 23; the Studio built 3 times, 0 errors; in-engine P10_21, P10_31, P10_38, P10_41
passed (`logs/studio/tests-20261106-124447.log`); the full native build with every suite, 12:44 to 14:11 (179 compile
steps, every planner and envelope header rebuilt), 0 compile errors, 81 of 81 suites passed
(`logs/build/native-20261106-124446.log`); the frozen CLI scripts NOT re-run after the last planner change; the app pictures `pictures/live-verify/ref3-corner-1920x1080-20261106-124554/` (evening
conversation-6, night conversation-7) and `-1200x572-`; the three-way comparisons
`pictures/modern-house-design/compare/corrected/ref3-corner-evening-three-way.png` and `-night-three-way.png`.

Still different from the reference, honestly: the reference's stone is bluer grey with more relief; ours is a grey set
warmed by the sunset and flat-lit (no bake); the boards show grain but less than the picture; the sunset sky and the hills
are the look file's; the glass shows the pale room, not the lamps, chairs and string lights of the picture (there is no
furniture in this house); the reference's roof overhangs with a soffit, ours is flush (the roof was not in the selection).
