# How a thing looks like what it is made of, 2026-09-07

A person said `paint the seat black` and the seat photographed mid-grey with a white top. That was not a mistake in
the words, the world, or the change: the world held `color = (0.03, 0.03, 0.03)` and the actor was asked for exactly
that colour. The picture was wrong, and it was wrong for two reasons, both found by measurement.

## What was wrong

1. **The material was the engine's.** `/Engine/BasicShapes/BasicShapeMaterial` exposes a colour and nothing else:
   no roughness, no metallic. Every surface was equally glossy, so every surface turned towards the key light
   carried the same white sheen, whatever it was made of. Wood, steel and black paint were the same material with
   three tints.
2. **The exposure was four times too high.** The key light was calibrated at 100 lux and −2 EV back when every
   surface was glossy, by counting how many pixels read as wood. At that exposure a face turned towards the key
   light lands far above white, and the film curve turns anything that bright towards white — which is why black
   paint came out grey and pale wood came out cream. The measurements that led to −2 EV were not wrong; they were
   measuring a picture whose faces were already saturated, so they could not see the fault.

Two false trails were followed first and are recorded because they cost time: a sky light with no cubemap to emit
from (it emitted nothing, and the numbers proved it: identical results with it on and off), and a wide light source
angle of 12°, which made matters worse by spreading the sheen across whole faces instead of a highlight.

## What was done

- The plugin now ships its own material, `NexaProjection/Content/M_NexaSurface`, with parameters `Color`,
  `Roughness`, `Metallic` and `Specular`. It is authored by
  `adapters/rendering/unreal/NexaProjection/Tools/make_surface_material.py`, which is run once through the editor's
  Python and whose result is committed with the plugin. The engine material remains the fallback when the asset is
  missing.
- `ANexaEntityActor::ApplyColor` now sets those parameters from the material's own name: metals are smooth and
  reflective (roughness 0.32, metallic 1), glass is polished, plastic is half matte, wood, stone, leather and paint
  are matte with almost no sheen. A part that is highlighted or still coarse is drawn matte, so it is its colour
  that marks it out and not a shine.
- A painted surface behaves like paint whatever it is made of underneath: `colour_name` on the material component
  makes the surface matte.
- The lighting rig keeps its three shadowless directional lights, but the fill and rim are now a much larger share
  of the key (0.80 and 0.50, from 0.33 and 0.13), and the exposure is −4.5 EV.

## The measurements that chose those numbers

Every row is a run of the whole product loop: a sentence makes a wooden stool, a second sentence paints its seat
black, and the frame is measured. `washed` is the share of the thing that has lost its colour, `dark` the share that
is genuinely dark — which is where a black seat belongs.

| key lux | fill share | rim share | exposure | pixels of the thing | washed | wood | dark |
|---|---|---|---|---|---|---|---|
| 100 | 0.33 | 0.13 | −2 (the old default) | 29 984 | 0.055 | 0.494 | 0.164 |
| 100 | 0.60 | 0.35 | −3 | 28 116 | 0.061 | 0.363 | 0.268 |
| 100 | 0.60 | 0.35 | −4 | 21 258 | 0.050 | 0.352 | 0.644 |
| **100** | **0.80** | **0.50** | **−4.5 (chosen)** | **21 266** | **0.044** | **0.359** | **0.645** |
| 100 | 1.00 | 0.70 | −5 | 14 012 | 0.054 | 0.553 | 0.467 |

Raw data: `builds/ue/rig-sweep.json`, `builds/ue/exposure-sweep.json`, `builds/ue/light-sweep.json`.
Frames: `builds/ue/rig-{a,b,c,d}/after.png`, and the chosen rig in `builds/ue/spoken-stool-2/`.

## What is still not right

- On the seat's top face, wood reads pale cream rather than mid-brown: that face is still somewhat brighter than a
  photograph would be. It is a matter of degree now, not of kind — a black seat reads black and a steel one reads
  like metal — but it is not corrected.
- With no environment to reflect, a metal surface has nothing to mirror, so `make it metal` renders very dark in an
  empty scene. That is physically honest and visually poor; a proper answer needs an environment for metals to
  reflect, which does not exist yet.
- There is one check on this in the plugin's tests (`P3_12`, every material slot of a part carries the part's own
  material, after a black seat photographed with a grey top). The rest of this is judged by measured frames, not by
  assertions.
