# PS8 — one production command, and smooth free-angle inspection

**Date:** 1 September 2026 · Presentation layer only: no physics, evidence,
verdict or custody rule was touched by anything in this note.

## The one command

From a terminal in `D:\personal project\NEXA-4\stool`:

```
nexa-stool.cmd            builds, then opens the viewer (High quality)
nexa-stool.cmd low        same, cheaper settings for a light GPU
nexa-stool.cmd epic       same, prettiest settings
nexa-stool.cmd verify     build + 22 tests + render check + performance
```

It is pure ASCII with CRLF endings — an earlier LF-only version made
cmd.exe eat the first character of every line.

## Controls (all in the window)

| Input | Action |
|---|---|
| drag mouse (either button) | orbit — eased, any angle |
| A / D / W / S | orbit by keyboard |
| mouse wheel | zoom (55–1400 uu, eased) |
| **F** | reframe to the home view |
| ← / → (or ↑ / ↓) | scrub scenario time |
| Space | play / pause the load |
| R | replay from zero load |
| Tab | baseline ↔ proposal |
| click a part | select it → evidence panel |
| E | explanation / evidence panel |
| PageUp / PageDown | scroll the evidence panel |
| F2 / F3 | request acceptance / rejection |
| Esc | quit |

## What changed for smoothness

- **Eased orbit.** Input writes a *desired* pose; the live camera eases
  toward it each frame (orbit rate 14/s, zoom 10/s), with shortest-path
  yaw so a full turn never unwinds the long way.
- **Any angle.** Pitch range −89°…+80° (fully overhead to below the seat);
  yaw unlimited. Previously pitch stopped at +5°.
- **Either mouse button drags**, so orbiting is the natural gesture; a
  click without motion still selects a part.
- **Settle dead-zone.** When the pose arrives, the camera stops being
  touched at all — nudging it every frame kept the renderer re-resolving
  dynamic shadows.
- **The spectator pawn's own WASD movement is disabled**, so it cannot
  fight the orbit rig.

## Two real defects this work exposed and fixed

1. **Evidence overlays were hidden by the new shell.** The cyan
   ARTICLE-ONLY COM and magenta ARTICLE+PERSON COM sit *inside* the
   upholstery and chrome, so the opaque presentation geometry occluded
   them and the render check failed on both markers. They (and the ring
   and load arrow) are now drawn in the foreground depth group: the
   positions are the true computed ones — only the draw order changed.
   **Presentation may never hide evidence.**
2. **The HUD was costing ~20 ms of game thread per frame.** It re-measured
   and re-wrapped every line of the 40-line evidence panel with font
   metrics *every frame*. Wrapping is now cached and recomputed only when
   the HUD model revision or the viewport width changes. Measured effect:
   average 57.6 → 69.7 fps, p99 24.0 → 43.9 fps.

Diagnosis method, for the record: an on-screen `stat unit` /
`stat scenerendering` capture showed GPU 15.07 ms against game thread
20.75 ms with only 189 draws — CPU-bound on the game thread, which pointed
straight at the per-frame font measurement. Renderer settings were also
moved off UE5's world-scale defaults (Lumen GI, virtual shadow maps, TSR)
because this is a single-article product viewer, and the point fill light
is now shadowless.

## Performance: honest result

`PS8-PERF-RECEIPT-v1.3-smoothcam-2026-09-01.json`

```
avg_fps            69.67
p99_frame_fps      43.90
min_frame_fps      28.35
frames_below_30fps 1  (of 1043 sampled)
budget_met         false
```

The frozen contract states a **minimum** interactive frame rate of 30 fps,
so `budget_met` is **false**: one single frame in the 15-second window came
in at 28.35 fps. Sustained interaction is comfortably above the budget
(99% of frames ≥ 43.9 fps), and the earlier sustained problem is gone — but
the strict rule as frozen is not met, and it is not being reinterpreted
after measurement. A percentile rule would have to be preregistered in a
new contract, never substituted now.

`frames_below_30fps` is recorded as information only; the verdict remains
computed from the minimum.
