# R2a — THE BOTTOM-LEFT VIEWPORT BUTTONS — EXPECTED BEHAVIOUR

**Frozen 2026-09-05, BEFORE any code change.** Anti-infinite-loop rule 2.

Owner report, 2026-09-05: *"in the ui bottom left there the bottom is also
not working exmaple fit. so fix that also"* — the Home / Top / Side / Fit
buttons at the bottom-left of the viewport.

## Two separate defects, both diagnosed in the source

**Defect 1 — Fit is indistinguishable from Home, so it looks dead even
when it is clicked.**

`CameraPresetFit()` calls `OnFrameReset()`, which does:

```cpp
ReframeToFitVisible(false);      // recomputes the framing distance
DesiredYawDeg   = HomeYawDeg;    // ... then throws the current angle away
DesiredPitchDeg = HomePitchDeg;
DesiredDistanceUu = HomeDistanceUu;
```

`ReframeToFitVisible` already sets both `HomeDistanceUu` and
`DesiredDistanceUu` to the fitted distance, so the last three lines
change nothing about the distance — but they DO snap yaw and pitch back
to the startup pose. So after orbiting to any angle, Fit returns the
camera to the Home angle. From the human's side Fit *is* Home. There is
no button that means "frame the content from where I am standing now."

**Defect 2 — the toolbar sits UNDER the conversation panel in Z order.**

`CreateProductSurface` adds the panel at ZOrder **10** and the camera
toolbar at ZOrder **9**. The panel's root is an `SSplitter` that owns the
full viewport rectangle; only its left *slot* (an `SSpacer`) is
`HitTestInvisible`. The splitter itself is an ordinary visible widget, so
the bottom-left corner of the screen is covered by a higher-Z widget that
can take the click before the button under it ever sees it. A control the
human can see but cannot reliably press is a defect regardless of which
widget wins on any given frame, and the fix must remove the race, not
argue about it.

## Required behaviour

1. **Home** — return to the startup pose: home yaw, home pitch, home
   distance.
2. **Top** — look down from above (pitch about -82°), keeping yaw.
3. **Side** — look from the side (yaw 90°, pitch about -6°).
4. **Fit** — **frame whatever is currently visible FROM THE CURRENT
   ANGLE.** Yaw and pitch are NOT changed. Only the aim point and the
   distance change, and they are recomputed from the article's real
   bounds (plus the occupant's real joints when she is shown).
   Fit after orbiting must NOT return the camera to the home angle.
5. Every button must be **clickable**: the toolbar is never covered by
   another widget, and its own container never eats clicks meant for the
   scene behind it.
6. Every press **records what it did** in the run log, so a press is
   provable from evidence rather than from memory. This is also how the
   owner's next live run can show whether the click arrived.
7. Nothing about these buttons touches evidence, purpose, authority or
   proposal state. They are view controls only; the loop must be
   completely unaffected.

## Frozen assertions

| # | action | required |
|---|---|---|
| 1 | Fit from an orbited angle | yaw and pitch unchanged |
| 2 | Fit | aim/distance recomputed from the real bounds |
| 3 | Home after orbiting | yaw, pitch and distance all return to home |
| 4 | Top | pitch about -82°, yaw unchanged |
| 5 | Side | yaw 90°, pitch about -6° |
| 6 | any preset | no record is added to the accountable state (view only) |
| 7 | toolbar Z order | strictly above the conversation panel |
| 8 | toolbar container | hit-test invisible except the buttons themselves |

## Pass condition

- The frozen assertions above pass headlessly.
- A UI screenshot shows the four buttons unobstructed.
- **The owner clicks each of the four in a live run and confirms each one
  visibly does its own distinct thing** — machine tests cannot press a
  button, so they cannot close this. Rule 5.

## Failure ledger (append-only)

- 2026-09-05 FAILED, reported by the owner: the bottom-left buttons do not
  work, Fit named as the example. Two causes found (above). Recorded
  before the fix. The 91-test suite had no coverage of the camera presets
  at all — another instance of the same lesson as R1.

---

## Result of the fix (2026-09-05)

**Defect 1 fixed — Fit now means Fit.** The four preset rules were pulled
out of the actor into `Interaction/NexaViewPresets.h` as pure functions
over a pose, so they can be asserted without standing up a world - which
is exactly why they had never been tested and why Fit could be identical
to Home for as long as the buttons existed. `ApplyFit` changes ONLY the
distance; the angle the human chose is theirs to keep.

**Defect 2 fixed — the buttons cannot be covered.** Both Slate layers are
now declared facts (`ConversationPanelZOrder = 10`,
`ViewToolbarZOrder = 11`) instead of bare numbers at the call sites, the
toolbar is added above the panel, and the toolbar's container is
`SelfHitTestInvisible` so only the buttons themselves take clicks and the
scene behind them still receives drags.

**A third defect fixed while looking — the buttons ignored checkpoint B.**
They were Slate's default size (about a 20 px target with tiny text) in
the corner of the screen, while the panel beside them had been rebuilt to
a 44 px button floor and 16 px text. They now use the same
`NexaPanelStyle::MinButtonHeight` and `NormalTextSize`. A control that is
hard to read and hard to hit reads as broken even once it works.

**Live evidence, from the actor, drill r2a-drill:**

```text
R2a FIT from an orbited pose: angle kept = YES
    (yaw 213.0 -> 213.0, pitch -47.0 -> -47.0), distance 410.0 -> 203.3
R2a HOME returns the whole pose = YES
R2a TOP pitch now -82.0        (yaw kept at 45.0)
R2a SIDE yaw now 90.0
```

Fit kept the orbited angle and genuinely refit the distance. Each press
records itself under the `view` category, so a live click is provable
from the run log.

**Tests: 94/94 pass** (`r2a-run3.log`); render check PASSED; UI screenshot
shows all four buttons legible and unobstructed at the bottom-left. Three
new tests: `R2a.FitFramesFromTheCurrentAngle` (including the explicit
regression assertions that Fit is NOT Home),
`R2a.EachPresetDoesItsOwnDistinctThing` (no two presets collapse into each
other, and each is idempotent), and
`R2a.ToolbarSitsAboveThePanelAndOnlyButtonsTakeClicks`.

**One intermediate failure, recorded per rule 3:** the first version of the
Z-order test parsed the layer numbers out of the call sites and read the
toolbar's as 0 - a defect in the test, not the product. It was replaced by
named constants asserted directly, which is stronger: a future edit that
puts the toolbar back underneath the panel now fails the assertion instead
of fooling a text scan.

## Status

**R2a machine-side COMPLETE. NOT CLOSED.** A machine cannot press a
button, so the pass condition still requires the owner to click each of
the four in a live run and confirm each does its own distinct thing.
