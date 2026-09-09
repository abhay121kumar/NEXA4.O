# Checkpoint 0 — implementation map before the premium UI rebuild

Written 2026-09-08, before any code was changed. Nothing in this document is a plan; it records what already exists.

## 1. Application and UI

| Thing | Where |
|---|---|
| Module entry | `apps/studio/Source/NexaStudio/NexaStudioModule.cpp` (4 lines, `IMPLEMENT_PRIMARY_GAME_MODULE`) |
| World/lifecycle owner | `ANexaStudioGameMode` — loads the world file, frames the camera, runs `-NexaCapture` evidence |
| Input + panel owner | `ANexaPlayerController::ShowPanel()` |
| The whole interface | `SNexaStudioPanel` (Slate `SCompoundWidget`), 543 lines |
| How it reaches the screen | `GEngine->GameViewport->AddViewportWidgetContent(SNew(SWeakWidget)..., ZOrder 10)` |
| Layout system | one `SOverlay`; four slots pinned Top / Left / Bottom / Fill |
| Styling | a local `namespace NexaLook` — 10 `FLinearColor` constants, a `Fill()` brush cache, a `Font()` helper |
| Modules available | Core, CoreUObject, Engine, InputCore, **Slate, SlateCore**, RenderCore, RHI, ImageCore, ImageWrapper, NexaProjection |

`FSlateRoundedBoxBrush` (SlateCore, `Brushes/SlateRoundedBoxBrush.h`) supports corner radius plus outline colour and
width, so rounded translucent surfaces with a hairline edge need no new module and no style asset.

## 2. World → renderer connection

```text
WorldKernel (truth, owned by UNexaProjectionSubsystem)
      |  deltaSince(generation) — deltas, never rescans
      v
SpawnQueue / RefineQueue — budgeted per tick
      v
ANexaEntityActor per entity — disposable projection
      v
visible world
```

**Where UI may safely change:** everything inside `SNexaStudioPanel`. It holds no world state; it reads through
const accessors and writes only through the subsystem's own verbs. The rebuild is therefore confined to the
presentation layer by construction, not by discipline.

## 3. Existing functionality — every control in the reference already has a real source

| Reference control | Existing backend | Exists? |
|---|---|---|
| Creation progress | `IsCreating()`, `ProgressLine()`, `CreationJustFinished()` | yes |
| Creation stages | `nexa::creation::allStages()` — Bounding, Systems, SemanticParts, Geometry, Materials, Constraints, Behaviour, TimeModel, Detail | yes, 9 real stages |
| Object card | `Select()`, `SelectedEntity()`, `Inspect(id, bTechnical)`, `DescribeEntity()` | yes |
| Explore parts | `ProjectedEntities()`, `Isolate()`, `ClearIsolation()`, `IsIsolating()` | yes |
| Show how it works | `Play()`, `Pause()`, `IsPlaying()`, `SetTime()`, `GetDuration()` | yes |
| Make it bigger | `Say()` → `nexa::interaction::Conversation` | yes |
| Command bar | `Say()` / `ApplyInstruction()` — native interpreter, no external model needed | yes |
| Timeline | `SetTime()`, `GetTime()`, `GetDuration()` | yes |
| Explode | `SetExplode(float)`, `ExplodeFactor()` | yes |
| Undo / redo | `UndoInstruction()`, `RedoInstruction()`, `HistoryLines()` | yes |
| Select tool | `Select()`, `EntityFor(actor)`, left-click trace in the controller | yes |
| Pan / Orbit / Zoom | `ANexaCameraPawn::Pan/Orbit/Zoom` + presets + `FrameEntity` | yes |
| **Measure** | **nothing** — grep over `libs/ adapters/ apps/` finds no measurement capability | **NO** |
| Search | `Search(query, limit)` → `FFound{Entity, Name, Kind, Score}` | yes |
| Inventory | `Inventory()` → `FInventoryRow{Kind, Count, Example}` | yes |
| Live/Ready status | `HasWorld()`, `EntityCount()`, `HasPendingProjectionWork()` | yes |

**Measure must be shown disabled.** Checkpoint 5 of the contract forbids faking it, so the rail will carry it
visibly unavailable rather than silently working or silently missing.

## 4. Dependencies and what is at risk

Who owns the panel: `ANexaPlayerController` holds the only `TSharedPtr<SNexaStudioPanel>` and refreshes it on a
timer (`LastPanelRefresh`). What depends on the panel: nothing else — no test, no gate, no other widget references
it. What the panel depends on: `UNexaProjectionSubsystem` and `ANexaCameraPawn` only, both by weak pointer.

Risk of replacing it: **contained**. The public surface the controller uses is five methods —
`RefreshHierarchy/RefreshDetails/RefreshInventory/RefreshHistory`, `FocusInstructionBox`, `IsTyping`. Keeping those
names keeps the controller compiling unchanged.

What must not move: the game mode's capture path writes `capture-report.json`, which the Phase 3 and Phase 10 gates
parse. Its keys (`own_surface_material`, `then_applied`, `frame_ms_p95`, …) are a contract with the gates.

## 5. The mapping the reference implies

The reference shows 7 progress steps; the engine runs 9 stages. The honest mapping, used by the rebuild:

| Reference step | Real stages |
|---|---|
| Understanding request | intent parse (before synthesis begins) |
| Planning structure | plan built + `Bounding` |
| Creating major assemblies | `Systems` |
| Generating components | `SemanticParts`, `Geometry` |
| Adding materials | `Materials` |
| Setting behaviour | `Constraints`, `Behaviour`, `TimeModel` |
| Finalizing | `Detail` + queue drain |

No stage is invented and none is hidden; several real stages are grouped under one plain-language step.


---

# Phase A — camera and environment audit

2026-09-08, after the owner reported that 360 degree exploration does not work and the background is a dead black
canvas. No code was changed to produce this section.

## The dependency map

```text
mouse / keys
      |
ANexaPlayerController          OnLeftPressed/Released, OnMouseX/Y, OnWheel, DragBy(tool)
      |                        reads the active tool from SNexaStudioPanel::ActiveTool()
      v
ANexaCameraPawn                Orbit(dYaw,dPitch)  Pan(dCm)  Zoom(factor)  FitTo(box)  FrameEntity(box)
      |                        target + yaw + pitch + distance, eased each Tick
      v
UCameraComponent               the view. The pawn never rotates the world; the camera moves around a pivot.

SNexaStudioPanel               draws only. Selection, timeline, explode and every change go through
      |                        UNexaProjectionSubsystem; the panel owns no world state.
      v
UNexaProjectionSubsystem  ->  WorldKernel (truth)  ->  ANexaEntityActor per entity (disposable projection)
```

## Finding 1 - the camera model is already correct; the input never reaches it

`ANexaCameraPawn` is a proper pivot camera and needs no rewrite:

| Requirement | State |
|---|---|
| Camera orbits a target, world is not rotated | already true - `UpdatePose()` places the camera on a sphere about `Target` |
| Horizontal yaw 0-360 continuous | already true - `WantedYawDeg += DeltaYawDeg`, never wrapped or clamped |
| Vertical orbit without gimbal flip | already true - pitch clamped to +/-89 degrees |
| Smooth, frame-rate independent | already true - exponential ease in `Tick`, cannot overshoot |
| Zoom limits | already true - distance clamped to 10 cm .. 1 km |
| Pan independent of orbit | already true - `Pan()` moves `Target` only |

So the fault is in delivery, not in the camera. The suspect is the panel's root widget: `SNexaStudioPanel`'s
`ChildSlot` holds an `SOverlay` at the default `EVisibility::Visible`, which makes the **entire viewport**
hit-testable by Slate. The input mode is `FInputModeGameAndUI` with the cursor shown, so mouse-move axis delivery to
the player controller depends on the game viewport taking the capture - which a full-screen hit-testable Slate
widget prevents. A click still selects, because an unhandled button-down falls through to the viewport; a *drag*
does not, because the movement axis is never routed.

This is a hypothesis with a decisive test, not a conclusion: the next step drives synthetic Slate pointer events
through the real path and reports the camera's yaw and pitch before and after.

## Finding 2 - the black canvas is deliberate, and it was tuned for a measuring instrument

Nothing is missing from the scene by accident. The product opens `/Engine/Maps/Entry`, which is an empty map: no
sky, no floor, no fog, no reflection capture. On top of that the studio rig deliberately removes everything that
would give the picture depth:

| Setting | Value | Why it was set |
|---|---|---|
| `ReflectionMethod` | `None` | the default reflections put flat grey on every upward face |
| `DynamicGlobalIlluminationMethod` | `None` | same reason |
| `AmbientOcclusionIntensity` | `0` | same reason |
| `AutoExposureBias` | `-4.5 EV` | so a seat painted black photographs black rather than mid-grey |
| Lights | 3 directional, shadowless, 100 lux key | shadows left every surface black; specular painted a white sheen |

Every one of those was chosen so an evidence screenshot could be *measured*, not so a person would enjoy looking at
it. That is why the result is a dead black field: the scene is a measuring instrument.

## What a background may not break

The shot acceptance test in `NexaStudioGameMode::TakeShot` will judge any new environment:

```text
NonBlackFraction >= 0.01     MeanLuminance in [0.01, 0.90]     BrightFraction <= 0.50     SpatialStdDev >= 0.015
```

A quiet dark environment moves all four the safe way: non-black up from a floor, mean luminance up but far below
the ceiling, bright fraction unchanged, spatial variation up. The product gates themselves read only `load_error`,
`then_applied`, `timeline_duration_s` and `own_surface_material` - no pixel thresholds - so the risk is confined to
that one acceptance test.

The one thing genuinely at risk is colour honesty: the black-seat measurement that drove the -4.5 EV bias. Any
environment light added must be checked against a painted-black part before it is kept.
