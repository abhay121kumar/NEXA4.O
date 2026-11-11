# Five-views experiments: the record (started 2026-11-05)

The results of the experiments of `docs/roadmap/NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md`, written as each
one ends. Every number here is a measurement with its file named, or it is labelled a guess. Machine: the owner's
laptop (Intel UHD, 128 MB dedicated and 8 GB shared video memory, 16 GB RAM, Unreal 5.8 at
`E:\dekstop application\software\UE_5.8`, the Studio at D3D12 SM5). Scripts:
`third_party/ai_agent_debugging/harness/five-views/`; results: `third_party/ai_agent_debugging/scratch/five-views/results/<tag>/`;
pictures: `third_party/ai_agent_debugging/pictures/five-views/<tag>/`.

## X0. The exact snapshot

- Input: `third_party/ai_agent_debugging/pictures/live-verify/visual2-1920x1080-20261105-030552/understanding-18.json`,
  the saved understanding of the pictured run of 2026-11-05 03:05 (495 pieces on screen; world hash
  8716573580807184884 in `third_party/ai_agent_debugging/logs/app/visual2-1920x1080-20261105-030552.log`).
- Command: `builds\windows-x64\release\bin\nexa.exe build <understanding-18.json> <house-495.world.json>` (0.5 s).
- Output: `third_party/ai_agent_debugging/scratch/five-views/house-495.world.json`, 1,210,080 bytes: 495 entities, 431
  with geometry (the other 64 are containers), 431 material components, 431 detail components.
- Identity: byte-identical (`cmp`) to `third_party/ai_agent_debugging/scratch/visual-quality/owner-0043-world-after3.json`,
  the harness's saved world of the same house. The command line has no command that prints the Studio's world hash, so
  identity rests on the deterministic build from the same understanding and the identical bytes; this is stated, not
  proven by the hash.

## E1. CPU Lightmass on the exact house

### E1.0 The pipeline, proved on a pilot (one 4 m cube on 80 m of ground), 2026-11-05 15:11 to 16:05

Initial conditions: Unreal 5.8 as installed; a content-only throwaway project
(`third_party/ai_agent_debugging/scratch/five-views/FiveViews`, Python Script plugin on, Niagara off, the Studio's renderer
settings, caches pinned to `scratch/five-views/ue-cache`); free memory 5.4 to 6.3 GB at each start with the owner's
browsers open; D: 15.5 GB free at the start.

Exact commands (from `results/pilot*/e1-all.log`):
- level: `UnrealEditor-Cmd.exe "<FiveViews.uproject>" -run=pythonscript -script=level_from_world.py -unattended -nullrhi -nosplash`
  with the NEXA_* environment of `harness/five-views/e1-bake.ps1` (the script copied into the project's Content/Python
  and named bare, because the commandlet cuts a script path at a space).
- bake: `UnrealEditor-Cmd.exe "<FiveViews.uproject>" -run=resavepackages -buildlighting -quality=Medium -AllowCommandletRendering -MapsOnly -Map=<LevelName> -unattended -nosplash`
- pictures: `UnrealEditor-Cmd.exe "<FiveViews.uproject>" /Game/Maps/<LevelName> -game -windowed -resx=1920 -resy=1080 -RenderOffScreen -unattended -nosplash -ExecCmds="r.HighResScreenshotDelay 600, HighResShot 1920x1080"`,
  and the same with `ShowFlag.GlobalIllumination 0` first; the process ended by the script after 120 s.

Measured (memory sampled each second, `results/pilot-1/memory-*.csv`):

| Step | Wall time | Peak editor | Peak Lightmass | Peak Swarm | Least free |
|---|---|---|---|---|---|
| level (pilot-1) | 20 s | 1,598 MB | - | - | 3,683 MB |
| bake, first ever (pilot-1): engine shaders compiled into the empty cache by 9 workers in parallel with Lightmass | 1,653 s; "Illumination: 22:06 min" | 2,789 MB | 638 MB | 155 MB | 453 MB |
| bake, shaders cached (pilot-2, same level) | 32 s; "Illumination: 19.4 sec" | 2,163 MB | 713 MB | 129 MB | 3,242 MB |
| bake, shaders cached (pilot-3) | 32 s; "Illumination: 19.0 sec" | - | - | - | - |
| bake with the importance volume and the 80 m ground at 256 (pilot-4, level Pilot_155821) | 20 s; "Illumination: 6.72 sec"; lightmaps 0.7 MB, shadowmaps 0.2 MB; BuiltData 219 KB | - | - | - | - |
| picture run, each | 106 to 137 s (ended by the script) | 2,652 to 2,688 MB | - | - | 3,118 MB |

Output: `Pilot.umap` 27 KB, `Pilot_BuiltData.uasset` 4,386 KB; "Lightmap texture memory: 10.1 MB (4 textures)",
"Shadowmap texture memory: 1.8 MB (2 textures)" for 2 meshes (the 200 m ground took a 1024 lightmap). Exit code of the
first bake 1 with "Failure - 4 error(s)": Niagara shader compile errors (X3507 in NiagaraSpriteVertexFactory.ush on
this SM5 target) and Swarm's two "connection refused" retries while the agent started; neither touched the lighting.
With Niagara disabled in the project the second bake exited 0, "Success - 0 error(s), 3 warning(s)". Disk: the
experiment's cache grew to 276 MB after the shader compile; scratch 714 MB with the 212 MB of material downloads.

Found by the pilot, before any claim:
1. The first bake's 22 minutes were contention: the illumination of the same level took 19 s once the shaders were
   cached. A fresh cache costs about 27 minutes of shader compiling once on this CPU.
2. Lightmass warned "No importance volume found and the scene is so large": the 200 m ground. The level now carries a
   Lightmass importance volume 3 m around the house and an 80 m ground at a 256 lightmap.
3. The pictures of pilot-1 and pilot-2 show the engine's checker material: the run log says "Material ... missing usage
   flag StaticLighting! Default Material will be used in game." A material under baked light needs that flag; the
   Studio's own surface material (`make_surface_material.py`) does not set it, which the implementation must. The
   script now sets `used_with_static_lighting` and `used_with_instanced_static_meshes` and saves the material every
   run; pilot-4's game runs (which ran before that save) still logged the warning twice each, and the house run of
   16:05 logged the flag as False before setting it. The house pictures are the check.
4. The editor refuses to create a level over an existing one even after `delete_asset` reports success (pilots 2 and
   3: "An asset already exists at this location"); every level step now makes a fresh, time-stamped level.
5. The first results folder could not be renamed while a watcher held it, so pilot-2's logs were overwritten by
   pilot-3; pilot-2's numbers above are those its watcher printed, and its pictures are in `pictures/five-views/pilot-2`.
6. Swarm's start-up: two refused connections about 10 s apart, then connected; harmless, logged as errors.

### E1.1 The exact house, lightmap base 64, Medium quality, evening sun (level House495_r64_evening_160513; results/house-r64-Medium-evening)

Initial conditions: shaders cached; free memory 6.1 GB at launch (browsers open); D: 14.79 GB free.

| Step | Wall time | Peak editor | Peak Lightmass | Peak Swarm | Together | Least free |
|---|---|---|---|---|---|---|
| level: 431 pieces placed, 204 with the Studio's layer finish, 7,666,304 lightmap texels, importance volume 19.4 x 20.1 x 15.0 m | 12 s | 1,612 MB | - | - | - | 4,296 MB |
| bake | 56 s; "Illumination: 41.0 sec" | 2,715 MB | 715 MB | 185 MB | 3,283 MB | 2,733 MB |
| picture, baked indirect on / off | 135 s each (ended by the script) | 2,664 / 2,660 MB | - | - | - | 3,344 MB |

Output: `House495_r64_evening_160513.umap` 765 KB, `..._BuiltData.uasset` 10,045 KB; "Lightmap texture memory: 36.6 MB
(30 textures)", "Shadowmap texture memory: 4.7 MB (3 textures)"; 0 lines matching overlapping or wrapping UVs; the
bake "Success - 0 error(s), 2 warning(s)"; the game runs no longer log the usage-flag warning. Disk after: scratch
737 MB, cache 287 MB, project 18 MB; D: 14.77 GB free.

Pictures (`pictures/five-views/house-r64-Medium-evening/gi-on.png`, `gi-off.png`, read): the exact house with its
cream plastered walls, clay roof, windows and door, on the ground's green, under the evening sun from the west-south-west;
with the baked indirect light the underside of the gable and the wall below the eaves are lit by bounce, without it
they are black; the house's cast shadow falls behind it from this viewpoint. The sky is black (the Studio's backdrop is
not in the throwaway project). Pixel difference between the two (`png-diff.ps1`, every third pixel): mean absolute
difference 1.64 of 255, 5.3 % of pixels differ by more than 8, mean brightness 77.9 with the bake against 76.1
without. Most of the frame is ground and black sky, which the bake does not change; the difference sits in the house.
(The pilot's cube: 1.51 of 255, 12.1 % of pixels over 8.)

### E1.2 The exact house, lightmap base 128, Medium quality, evening sun (level House495_r128_evening_161240; results/house-r128-Medium-evening)

Initial conditions: as E1.1; free memory 6.1 GB at launch.

| Step | Wall time | Peak editor | Peak Lightmass | Peak Swarm | Together | Least free |
|---|---|---|---|---|---|---|
| level: 431 pieces, 30,660,992 lightmap texels (4.0 times E1.1) | 12 s | 1,624 MB | - | - | - | 4,487 MB |
| bake | 229 s; "Illumination: 3:21 min" (4.9 times E1.1) | 3,313 MB | 2,290 MB (3.2 times E1.1) | 133 MB | 4,425 MB | 1,308 MB |
| picture, on / off | 135 s each | 2,649 / 2,700 MB | - | - | - | 3,404 MB |

Output: `..._BuiltData.uasset` 24,180 KB; "Lightmap texture memory: 141.6 MB (82 textures)", "Shadowmap texture
memory: 15.6 MB (10 textures)"; 0 UV warnings; 432 meshes in 63 lightmap clusters.

What the two bakes say about the third: Lightmass memory grew 3.2 times for 4 times the texels, and time 4.9 times.
The base-256 level has 122.6 million texels (16 times E1.1); by the same ratios Lightmass alone would want about 7 GB
and the editor beside it 3 to 4 GB, on a laptop with 16 GB and the owner's programs open, and about 16 minutes of
illumination. It is queued last, and its own measurement decides; the ratio is an extrapolation, not a measurement.

Pictures (`pictures/five-views/house-r128-Medium-evening/`): baked indirect on against off, mean absolute difference
1.77 of 255, 6.2 % of pixels over 8 (E1.1: 1.64 and 5.3 %). The base-128 bake against the base-64 bake, both with
indirect on: 0.39 of 255, 0.9 % of pixels over 8, so at this camera distance (the whole house in a 1920x1080 frame)
the finer lightmap is nearly invisible; where it would show is close to a wall and under the eaves, which these
pictures do not look at. A close-up comparison is listed as still to do.

Found at 16:27, by the first E7 run: the level script read the look file's list under a key that does not exist
(`times`; the file's is `times_of_day`) and fell back to built-in numbers. Those numbers equal the file's evening
preset (compass 245, elevation 30, strength 3.2, colour #ffd9a8), so E1.0 to E1.2, all evening, are unaffected; any
other preset would have been wrong. Fixed to read the file's key and to refuse an unknown preset; checked on a pilot
level step: "baking sun morning: compass 115 elevation 30", "movable sun mid-morning-afternoon: compass 147.5
elevation 46.0". Entered as mistake 175.

## E3. The material catalogue and texture memory

### E3.0 The downloads and the catalogue (done; results/e3-catalogue, scratch/five-views/materials)

Eleven CC0 sets from ambientCG, chosen from the API's answers and two preview sheets
(`scratch/five-views/materials/candidates-sheet.png`, `candidates-sheet-2.png`), fetched once with curl, 211.6 MB in all,
each zip's sha256 in `materials/downloads.json`: Bricks104 (brick), Concrete034, Plaster001 (cement plaster),
PaintedPlaster017 (interior paint), Tiles143 (floor tile), WoodFloor051, Metal049A, RoofingTiles012A, Ground109
(soil), Grass005, PavingStones128 (stone). Glass is a property entry (no texture). Each set holds colour, normal (DirectX
and OpenGL), roughness and displacement maps at 2048 px; five sets (concrete, cement plaster, paint, floor tile,
metal) ship no ambient-occlusion map, which the catalogue records. The physical size of a repeat is an estimate from
the colour map (`harness/five-views/materials-sizes.json`, basis beside each: 8 bricks across Bricks104's width, 6
tiles across Tiles143, about 13 planks across WoodFloor051, about 13 tiles across RoofingTiles012A; the featureless
ones guessed at 1 or 2 m).

Imported into the throwaway project by `catalogue_materials.py` in 14 s: 51 texture assets (colour sRGB, normal as a
normal map, roughness and ambient occlusion as linear masks), one world-aligned master material (colour, roughness and
ambient occlusion connect; the normal does not: the engine refuses both pin names tried, "XYZ Normal" and the asset's
own "World Space Normals XYZ"), one flat-UV control master (every input connects), and 22 instances. The catalogue:
`results/e3-catalogue/catalogue.json` (name, asset, instance, maps with sizes, metres per tile with its basis, source
page, licence, hash, fetched time).

### E3.1 What the textured house showed, and why (17:12 to 17:54)

Every picture of the house with the catalogue on it, whether from a level duplicated from the base-64 bake or from a
fresh level with the materials applied at placement, showed every textured surface as the engine's grey grid material
(mean brightness 20.6 to 37.1 against 77.9 to 101.5 for the same house in flat colours). A probe level of four cubes
came out black at its picture, with one frame of 19.2 s in its profile. Both are what the engine shows while a
material's shaders are still compiling: the default material stands in, and a 150 s run ends before the compile is
finished and cached, so every run started again. The derived-data cache did grow by 220 MB over these runs (the
textures' compressed mips), but the shaders did not land. The resolution is a lighting build of the textured level,
which compiles and waits (queue 7), then the measured runs. Frame times measured so far on these runs, steady state
(last half of 300 frames, `frames-summary.ps1`): flat colours 8.55 ms, textured with the grid stand-in 7.97 to 9.21 ms;
not the textured numbers, and not reported as such.

## E4. SSAO and shadows

### E4.1 On unbaked levels with the Movable evening sun alone (results/e4-*, 17:52 to 18:08)

Three fresh levels of the exact house (E4_ao0, E4_ao05, E4_ao10: the exposure volume's ambient occlusion intensity 0,
0.5, 1.0; no bake, the Movable sun only), each run 150 s in game mode at 1920x1080 off-screen, 300 frames profiled,
the statistics over the last 150 frames (`frames-summary.ps1`):

| Run | Average | Median | 95th percentile | Worst | Peak memory | Picture against AO 0 |
|---|---|---|---|---|---|---|
| AO 0 | 11.46 ms (87 fps) | 11.28 ms | 12.99 ms | 35 ms | 2,693 MB | - |
| AO 0.5 | 14.17 ms (71 fps) | 13.64 ms | 18.95 ms | 43 ms | 2,789 MB | 0.00 of 255, 0.0 % |
| AO 1.0 | 12.62 ms (79 fps) | 12.39 ms | 15.19 ms | 40 ms | 2,806 MB | 0.00 of 255, 0.0 % |
| AO 0.5, shadows high (4096 cascade resolution, 4 cascades, distance x2) | 20.23 ms (49 fps) | 19.55 ms | 23.20 ms | 94 ms | 3,099 MB | 0.16 of 255, 0.5 % against AO 0.5 |
| AO 0.5, shadows low (1024, 2 cascades) | 8.92 ms (112 fps) | 8.30 ms | 12.51 ms | 32 ms | 2,748 MB | 0.55 of 255, 1.0 % against AO 0.5 |

Finding: the three SSAO pictures are pixel-identical. SSAO darkens only ambient and indirect light, and these levels have
none (no sky light, no bake, the sun's direct light alone), so there was nothing for it to occlude; the Studio today is
in the same state (no sky light, no bake), which is why its SSAO intensity being 0 costs nothing visible. The pass itself
costs about 1 to 3 ms here (the AO runs against AO 0; the run-to-run noise is about 1.5 ms). The shadow settings
matter more: 20 ms at the high setting against 9 ms at the low one, for a difference the pictures barely show at this
distance (0.16 and 0.55 of 255). The SSAO comparison that means something is on a baked level, where indirect light
exists: queued as E4.2 (the E7.1 arrangement with intensity 0.5 and 1.0, against E7.1's own pictures).

## Stopped on the owner's word, 18:15

The owner ruled the pitched test house out ("I never want to see the previous triangular-roof house generated again
for this testing") and approved the modern-house proposal; the queue was stopped at the first brick layout. Not run:
E5 (the first layout failed in its Python at 18:09 and was not debugged), E6 (stills), E4.2 (SSAO on a baked level),
E3's rerun after a lighting build of the textured level, and the base-256 bake. Their scripts stay in
`harness/five-views/` for the modern house. Deleted at 18:20, as misleading: the picture folders of the runs whose
surfaces were the engine's stand-in material (e3-run-*, e3-fresh-flat, e3-fresh-cat-*, e3-probe-run) and pilot-2's
duplicate; their logs and memory files stay under `results/`.

## E5. Bricks as instances (ISM against HISM)

Not run (see above). The script `harness/five-views/bricks_level.py` lays the modular brick of IS 1077 (190 x 90 x 90 mm,
10 mm joints) in stretcher bond into the 34 plaster wall boxes of the exact house, with a lintel over each of the 9
heads; its first run found the 34 boxes and failed in the laying code before any instance was placed.

## E6. Offline stills

## E7. Lighting scenarios with the hidden Stationary baking sun

All runs: the exact house, lightmap base 64, Medium quality, the same viewpoint and exposure as E1; pictures compared
with `png-diff.ps1` at every third pixel. The reference is E1.1 (the visible Stationary evening sun alone, no Movable
sun): `pictures/five-views/house-r64-Medium-evening/gi-on.png`.

### E7.1 The design: the baking sun hidden at runtime, a Movable sun of the same direction and strength beside it (results/e7-evening-hidden-plus-movable, level House495_r64_evening_163107)

Bake 52 s wall, "Illumination: 37.8 sec", lightmaps 36.6 MB (30 textures): the hidden sun baked exactly what the
visible one did. Against the reference: mean absolute difference 0.49 of 255, 0.9 % of pixels over 8, mean brightness
77.9 against 77.9. So the hidden baking sun adds no direct light at runtime and the Movable sun gives the same direct
light the Stationary one gave: **no doubled light**, by measurement. Its own indirect on against off: 1.64 of 255, 5.3 %,
the same as the reference's 1.64 and 5.3 %: **the baked indirect light stays with the baking sun hidden**. The one
visible difference (read in `pictures/five-views/e7-evening-hidden-plus-movable/gi-on.png`): the Movable sun's dynamic
shadow of the house on the ground at the left, which the reference's picture does not show at this viewpoint; the 0.9 %
of differing pixels are there. Why the baked ground shadow is not visible in the reference is not known yet and is
listed as still to check (the ground's lightmap is 256 over 80 m, about 3 texels per metre, which would blur a sharp
shadow into the ground's tone).

### E7.2 The wrong arrangement on purpose: the baking sun left visible beside the Movable sun (results/e7-evening-visible-plus-movable)

Against the reference: mean absolute difference 25.14 of 255, 54.6 % of pixels over 8, mean brightness 102.6 against
77.9; against the design of E7.1: 25.13 and 54.4 %. The picture (`pictures/five-views/e7-evening-visible-plus-movable/gi-on.png`)
is washed out: the walls near white, the roof pale, the ground lifted. This is the doubled direct light the reviewer
warned of, measured; E7.1 is the arrangement that avoids it.

### E7.3 The jump at a scenario switch: the morning bake and the afternoon bake, each with the hidden baking sun, both seen under the same Movable sun half-way between them (compass 147.5, elevation 46.0, 96.2 lux)

| Run | Baking sun | Bake | Picture against its own indirect-off |
|---|---|---|---|
| e7-morning-bake-mid-sun (level House495_r64_morning_164418) | morning: compass 115, elevation 30, 83.2 lux | 82 s; "Illumination: 56.0 sec" | 1.21 of 255, 4.8 %, brightness 91.7 against 90.4 |
| e7-afternoon-bake-mid-sun (level House495_r64_afternoon_165109) | afternoon: compass 180, elevation 62, 109.2 lux | 84 s; "Illumination: 1:01 min" | 3.07 of 255, 6.2 %, brightness 93.7 against 90.4 |

The two pictures against each other, which is what the eye would see at the instant the scenario switches while the
sun stands half-way: **mean absolute difference 1.88 of 255, 5.7 % of pixels over 8, mean brightness 91.7 to 93.7**.
For scale: the doubled light of E7.2 was 25.14 and 54.6 %; each bake's whole indirect contribution is 1.21 and 3.07.
So the switch is a step of about the size of the indirect light itself, about 2 % of the frame's brightness at this
distance, concentrated on the walls facing the camera and under the eaves (read in both pictures: the afternoon bake's
walls carry more ground bounce). Not smooth, not large; whether a person notices it in the Studio at a wall's distance
is for the implementation to measure with the Studio's own fills, which these runs do not have. The Movable sun's
dynamic shadow is the same in both pictures, as it should be.

### E7.4 The four bakes, one per time of day, all at base 64 Medium (what four Lighting Scenarios would cost)

| Time of day | Baking sun | Bake wall | Illumination | Peak Lightmass | Peak editor | Together |
|---|---|---|---|---|---|---|
| evening (E7.1) | 245 / 30, 83.2 lux | 52 s | 37.8 s | - | - | - |
| morning | 115 / 30, 83.2 lux | 82 s | 56.0 s | - | - | - |
| afternoon | 180 / 62, 109.2 lux | 84 s | 61 s | - | - | - |
| night (the moon) | 300 / 35, 41.6 lux | 80 s | 56.3 s | 588 MB | 2,481 MB | 3,026 MB |

Four bakes of this house at this lightmap size: about 5 minutes of Lightmass in all, 36.6 MB of lightmaps each, a
10 MB built-data file each. (The morning, afternoon and night memory peaks were not printed by the queue's summary;
they are in each run's `memory-bake.csv`.)

## E2. Lumen

Withdrawn without a run. The run log of 03:05 says "Shader Model 6.6 atomic64 is not supported", "RHI does not have
support for 64 bit atomics" and "Using Highest Feature Level of D3D12: SM5"; Epic's Lumen Technical Details page says
software Lumen needs SM6; its Global Illumination page says Lumen hides every lightmap. Not supported on this laptop,
and exclusive with the bake in any case.

## Mistakes made during the experiments

Entries 172 and following in `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`.
