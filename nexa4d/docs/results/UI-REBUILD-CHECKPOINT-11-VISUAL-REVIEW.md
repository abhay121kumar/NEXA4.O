# Checkpoint 11 — visual review against the reference

2026-09-08. Stage A only. No backend integration was started after this review; that is Checkpoints 12 and 13.

Shots: `builds/ue/ui-review/{creating,resting,selected,assembled}.png`, taken by the engine itself at 1200×572
from the **installed** build, not from a source run.

## The root cause the rebuild uncovered

The reference could not have been reproduced without finding this first, and it also explains the original complaint.

**Unreal was laying the interface out in 2268×1081 units inside a 1200×572 window.** A game viewport scales its UI by a
curve on the shortest side; at 572 pixels tall that curve returned **0.53**, so Slate's layout space was 1.9× the
window. Two things followed:

- Everything pinned to the right or the bottom — the Live chip, the window buttons, the whole command bar, the
  timeline, the mode buttons, the footer — was placed past the edge of the window and never drawn.
- A fixed-width panel inside a filling slot was stretched to 2268 units, which **is** the full screen. This is the
  actual mechanism behind *"how bad ui it look, 1% not user friendly"*: the old left column was not badly written,
  it was being stretched by a scale nobody had set.

The fix is nine lines of `DefaultEngine.ini`: a flat UI scale curve of 1.0. One Slate unit is now one pixel at every
window size, which is what a desktop application wants. Proof, from the log: `NexaPanel: laid out in 1200x572,
scale 1.00` against `NexaViewport: viewport 1200x572, window client 1200x572`.

A second, unrelated bug was fixed on the way: the window size was computed from `GetPreferredWorkArea()`, which
answers about whatever window is active and before the game window exists returns the engine's 1280×720 default. It
now uses the display metrics, which describe the monitor.

## Checkpoint-by-checkpoint

| | Reference | Built | Note |
|---|---|---|---|
| 1 | Top bar: NEXA + tagline, ● Live \| 4D World ▾, — □ × | yes | the chip reads the loaded world's name ("Stool") |
| 2 | World-first viewport, nothing docked | yes | the middle is empty by construction |
| 3 | Left creation card, seven steps | yes | green check / blue current / hollow pending |
| 4 | Right contextual object card | yes | appears only when something is selected |
| 5 | Tool rail: Select Pan Orbit Zoom Measure | yes | Measure shown unavailable |
| 6 | Conversational command bar | yes | one surface for creating and changing |
| 7 | Timeline, bottom left | yes | 0.00s → 6.00s moves the world |
| 8 | Real View / Explode / Timeline | yes | one active, subtle emphasis |
| 9 | Footer, quiet | yes | NEXA \| A more human way… — Local \| Private \| Ready |
| 10 | Motion and micro-interaction | partial | hover and selected states only; no easing yet |

## Deliberate deviations, and why

1. **`4D World ▾` is a label, not a menu.** There is nothing to choose between, so a dropdown arrow would promise a
   choice that does not exist. It shows the loaded world's name instead.
2. **The microphone and picture buttons are drawn and disabled.** NEXA has no speech input and no image input. They
   are in the composition, dimmed, and say so on hover.
3. **Measure is disabled.** A grep across `libs/ adapters/ apps/` finds no measurement capability anywhere in the
   system. Per Checkpoint 5, it is shown honestly unavailable rather than faked.
4. **The parts explorer is a drawer, not a sidebar.** It opens from *Explore parts* and closes again, so the
   interface never settles back into a permanent technical panel. Search, the tree, isolation, the inventory, the
   edit history and Take back / Put back all live there — nothing the old interface could do was lost.
5. **Icons are drawn, not typed.** Roboto — Slate's default font — contains none of ✓ ● ○ ▶ □ →; every one renders
   as a blank box. `SNexaIcon` draws 26 icons as anti-aliased polylines. No asset, survives a cook, any size.

## What the shots show

- **creating.png** — "Creating your stool…", three steps checked, *Generating components* current, three pending,
  "This usually takes a few seconds." Footer reads *Working*. The world behind is the coarse bounding stage, which
  is the progressive pipeline being honest about what exists so far.
- **resting.png** — nothing selected. Top bar, tool rail, command bar, timeline, modes, footer. Calm, world-first.
- **selected.png** — Foot ring. *Foot ring, part of the stool.* Type **Furniture part**, Material **Wood**, Size
  **Torus, 0.153 m × 0.012 m**, then the three actions. No identifier anywhere on the card.
- **assembled.png** — the timeline at 6.00s. The stool is whole: seat, three legs, foot ring.

**Worth a decision from you:** this world *assembles itself over time*, so at t=0 the parts sit at their start
positions and the stool looks unfinished. That is correct 4D behaviour, and it is also the first thing a person
sees. Opening at the end of the assembly instead would show the finished thing. I have not changed it — it is a
product decision, not a layout one.

## What was not touched

- `libs/` — nothing. The one-way dependency contract: 78 files, 0 violations.
- The projection subsystem gained **two const accessors** (`CreationStagesDone`, `CreationStagesTotal`) so the
  creation card can report the real stage instead of parsing a sentence. They read; they do not drive.
- The player controller now routes a left-drag by the active tool. Right-drag still orbits, the wheel still zooms,
  and a click that wobbles is still a click. This is input routing, not world state.
- Every change enters the world through the same `Say` / `ApplyInstruction` path as before.

## Regression proof

| Check | Result |
|---|---|
| Native suites | 20 / 20 |
| In-engine checks | 21 / 21 |
| CLI check | 13 / 13 |
| Dependency contract | 82 files, 0 violations |
| Product gates | 8 / 8 — ALL PRODUCT GATES PASS |
| Spoken run, studio | `then_applied: true`, p95 33.57 ms |

## Shipped

Version **0.15.0**, packaged and installed over `builds/windows-x64/installed`. Running the installed
`NexaStudio.exe` now starts this interface.

The earlier 0.14.2 package carried the old interface. The module had been compiled and reviewed from screenshots,
but never packaged, so the executable on disk was a day old and running it showed yesterday's UI. That gap is
closed, and the shots above are taken from the installed build so the evidence matches what actually runs.

One layout fault was found by running that installed build, and fixed before shipping: on a 572-pixel-tall window
the object card's third action, *Make it bigger*, sat behind a scrollbar. The card region gained twenty pixels and
the card itself was tightened, so all three actions are reachable without scrolling at the smallest window the
product allows.

## Two faults the owner found by running it, and the fixes

**A create sentence was refused while a world was loaded.** Typing *"Make me a simple three-legged wooden stool
about 45 cm high."* into a session holding the engine fixture answered `nothing here is called "me simple
three-legged"`. `Say` tries the conversation layer first, and that layer read the sentence as an instruction to
change a part called "me a simple three-legged wooden stool". Having understood it, it returned its own failure
and the creation path was never reached. `Say` now checks the structured `TARGET_NOT_FOUND` code: a sentence
naming something that is not here is far more likely a request to make it, so creation is tried before refusing.
The planner is the judge, so an ordinary failed edit still refuses honestly - verified both ways against the
engine fixture: the stool sentence creates a stool, and *"make the seat wider"* still answers `nothing here is
called "seat"`.

**Minimise, maximise and close appeared twice.** The window carries a real title bar, and the top strip drew its
own three beside it. The reference has them because that design is borderless; this window is not. The drawn set
is gone and the real title bar is the only one. Escape still closes.

## The rebuild after the owner ran it: atmosphere, and taking hold of the world

The owner's verdict on the first attempt was that it read as "a dark Qt application with gray boxes placed on top",
and that being unable to turn the object round was a critical failure. Both were right, and both had causes worth
recording.

### 360 degrees: the camera was never broken

`ANexaCameraPawn` was already a correct pivot camera - unbounded yaw, pitch clamped to +/-89, eased, distance
clamped. Nothing about it needed rewriting. The input never arrived.

Mouse *axis* bindings on a player controller (`BindAxisKey(MouseX)`) only fire while the game viewport holds the
mouse capture, and with a cursor over a Slate interface it never takes it. Measured through the real event path
before any change: **a 240-pixel drag turned the camera by 0.0 degrees, and five wheel notches changed the distance
by 0.0 cm.**

The world now takes its input the way every other control does - as a Slate widget. `SNexaWorldSurface` fills the
viewport and sits at the bottom of the overlay. Slate offers each event to the topmost widget first, so a button, a
card or the command bar takes its own click and only what nobody above wanted falls through to the world. No
global click-through hack, and nothing else had to be weakened to allow it.

### The acceptance suite, and why it has a control

`-NexaCameraTest=<file>` drives synthetic pointer events through Slate and writes
`docs/results/CAMERA-ACCEPTANCE.json`. It is a product gate now.

| Test | Result |
|---|---|
| control: a synthetic click reaches the interface | explode factor 0.00 -> 0.55 after clicking Explode |
| horizontal orbit | yaw 45.0 -> 121.8, moved 76.8 degrees |
| 360 continuous | swept 576 degrees without stopping or snapping |
| vertical orbit | pitch -25.0 -> 39.0 |
| never flips | pitch held at the 89 degree clamp |
| wheel zoom | 97.9 -> 46.1 cm |
| the interface keeps its own input | dragging across the command bar moved the camera 0.000 degrees |
| orbit after selecting a part | yaw moved 57.6 degrees |

The control earns its place. An earlier run of the same suite reported 7 of 8 with every camera test failing at
exactly 0.0 degrees - and the cause was that the window was not focused, so **no** synthetic event was arriving.
Without a control that fails loudly when nothing is delivered, that run would have been read as proof of a broken
camera and sent the work in the wrong direction.

### The void: it was tuned for a measuring instrument

The product opened `/Engine/Maps/Entry`, an empty map, with reflections, global illumination and ambient occlusion
switched off and exposure pinned at -4.5 EV. Every one of those was chosen so an evidence screenshot could be
measured - so a seat painted black photographs black instead of grey. Correct for a measurement, and exactly why a
person saw a dead black field with panels apparently pasted over nothing.

What was added is the least that turns a void into a room, and every piece is an engine class or engine primitive,
so nothing new is loaded by path at run time and nothing can be quietly dropped from a cook:

- a ground the thing stands on, very dark and fully rough, sized far larger than the subject so fog closes before
  its edge rather than leaving a hard line across the picture;
- exponential height fog in deep blue, which is what turns distance into depth;
- a dim cool bounce from below, so undersides read as dark rather than as absent;
- a vignette, inside the shared exposure block so the evidence path and the product path stay identical.

**Colour honesty was the risk, and it was checked, not assumed.** With a seat painted black: every shot accepted,
bright fraction 0.000, dark fraction 0.56, mean luminance 0.03. The black seat still reads black and the wood still
reads as wood.

### Surfaces

The palette moved from cards on black to glass over an environment: panels at 0.72 alpha rather than 0.86, hairline
edges at 0.06 rather than 0.075, and blue spent in three places only - the active tool, the send button, and the
mark on the selection. The object card fades up and settles the last sixteen pixels into place rather than blinking
into existence. The answer NEXA gives back is a narrow dismissible remark, not a bar of text across the world.

One thing tried and reverted: re-framing the camera while creation runs. The first synthesis stage is a single
coarse block the size of the finished thing, so fitting to it filled the screen with a slab and put the eye on the
floor. The wide view the world loaded at is the better place to watch something appear from.

## The correction after the owner ran it again

The owner's judgement was blunt and correct: a code audit saying the camera is continuous means nothing if a person
cannot grab the object and turn it. Four faults, all of them real.

### 1. The camera test was green and the product was unusable

**The default tool was Select, and a left-drag under Select deliberately did nothing.** A person presses in the
middle of the world, drags, and nothing moves. My acceptance suite dragged with the *right* button only, so it
passed while the one gesture everybody makes was dead. The suite was measuring something nobody does.

Dragging now orbits, with no tool chosen first:

```text
drag                   orbit
middle-drag            pan
shift + drag           pan
wheel                  zoom
click, without moving  select
```

The rail still means something - choosing Pan or Zoom makes a plain drag do that instead - but nobody has to touch
it to look at their own object. The suite now opens with `plain_drag_orbits_with_no_tool_chosen`, which is the test
that should have existed first, and a `pan_is_independent_of_orbit` test that checks the pivot moved and the yaw
did not.

### 2. A stool on top of a cast-iron engine block

Creating into a loaded world put the requested stool inside the engine fixture. Everything the owner listed
followed from that one fault: the object card said **Block / Machine / Cast iron** because that is what was
selected; the parts list read **14 x Machine.part** because both worlds were in one inventory; the stool looked
tiny because the camera framed the bounds of engine *and* stool together.

A request to make something now makes it in a world of its own. Verified against the engine fixture: asking for a
stool logs `NexaCreated: 6 parts` - the stool alone.

### 3. The parts list was internal ontology

`14 x Machine.part`, `1 x Furniture.part.foot ring`. Categories are dotted machine paths and were being printed
raw. The last segment is the useful word, except where that word is just "part", where the one before it carries
the meaning: **Leg**, **Foot ring**, **Seat**, **Machine part**.

### 4. The interface was crowding the thing

Object card 340 -> 304, parts drawer 336 -> 300, command bar from 58% of the window to 46%, and the engineering
footnote capped at 92 pixels instead of 150. The bounce light went from 0.18 to 0.30 of the key so form reads in
the shadows - re-checked against a seat painted black: bright fraction 0.000, dark fraction 0.869, every shot
accepted. Black still reads black.

## Still open



- Motion: no easing or fade on panels appearing yet (Checkpoint 10 is only partly done).
- The environment is darker and flatter than the reference's cinematic lighting. That is renderer work, not layout.
- Undo / redo have no keyboard shortcut; they are buttons in the drawer.
- There is no way to start a fresh world from the interface. A create sentence adds to whatever is already
  loaded, so asking for a stool while the engine fixture is open leaves both in the world.
- The camera does not frame a world loaded at startup. The keys 1/2/3/4 (Home, Top, Side, Fit) do it, but
  the old interface's viewpoint buttons were not carried over, so nothing on screen says so.
