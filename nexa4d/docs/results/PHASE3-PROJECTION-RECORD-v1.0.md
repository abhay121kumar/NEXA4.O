> **CORRECTED 2026-09-07: PARTIAL. Projection plumbing and measured rendering hold; the product checkpoint (a recognizable created object and a real interface) is not passed. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 3 record: real-time projection into Unreal — VERDICT PASS

Gate: `docs/results/PHASE3-VERIFICATION-20260907-015544.json` (verdict `PHASE 3 PASS`, 8 of 8 checkpoints).
Source run: `docs/results/PHASE3-UE-RUN-20260907-015421.json`.
Machine: minimum profile, i7-1355U, 15.7 GB, Intel UHD (2 GB shared). Unreal Engine 5.8, `NexaStudioEditor` Development, D3D12 SM5.

Nothing in this record is asserted from reading code. Every number below was produced by
`tools/build/ue-build-and-test.ps1` and re-read from the JSON it wrote.

## What the phase had to show

| Checkpoint | Verdict | Evidence |
|---|---|---|
| CP1 core carries no Unreal data | PASS | dependency checker clean over 39 files; in-engine test P3_1 |
| CP2 every visible part maps to a persistent entity | PASS | P3_2 bijection test |
| CP3 timeline movement visibly changes the world | PASS | P3_3, plus two measured evidence frames with different content |
| CP4 renderer restart does not destroy world state | PASS | P3_4 in-process rebuild, plus process restart reloading the autosave |
| CP5 RT-1 frame p95 within 33.3 ms | PASS | p95 29.05 ms over 143 measured frames while 5,000 parts generated |
| CP6 RT-3 no projection stall over 100 ms | PASS | projection tick max 33.04 ms |
| CP7 progressive replacement completed | PASS | 5,014 actors, 0 coarse, 0 pending spawns, 0 pending refinements |
| CP8 build and tests exit clean | PASS | build exit 0, tests exit 0, 8 of 8 in-engine tests |

## Measured performance, capture 1

| Quantity | Value |
|---|---|
| frames measured | 143 |
| frame time p50 | 18.93 ms |
| frame time p95 | 29.05 ms |
| frame time max | 43.78 ms |
| projection tick p95 | 21.57 ms |
| projection tick max | 33.04 ms |
| entities at end | 5,015 |
| actors at end | 5,014 |

The contract limit RT-1 is p95 at or under 33.3 ms, and RT-3 forbids a projection stall over 100 ms. Both hold.
The single 43.78 ms frame is above the 33.3 ms target but the checkpoint is a p95, and the projection tick that
frame was 33.04 ms, so no stall approached the RT-3 limit.

## Restart proof

Capture 1 saves the loaded world before the synthetic generation load, then capture 2 is a separate process that
loads that file. Content hash at autosave and content hash at load are both 103246430479947863. The world survives
the renderer dying.

## Evidence frames

Screenshots are measured before they are written, so the gate asserts the image rather than the file size.

| Frame | non-black | mean luminance | clipped | spatial variation | signature |
|---|---|---|---|---|---|
| t0.png | 0.174 | 0.082 | 0.018 | 0.228 | 17301463050667995572 |
| t0p10.png | 0.173 | 0.082 | 0.018 | 0.228 | 7359579374192955081 |

Both frames were accepted on the first attempt. The signatures differ, so the timeline seek changed the picture and
not only the transforms in memory.

## Defects found and fixed in this phase

Five separate causes were found. Each was confirmed by a probe run before the fix, not inferred.

1. **Dependency checker exhausted memory.** It scanned Unreal's generated `Intermediate`, `Binaries` and `Saved`
   trees. Fixed by excluding generated directories.
2. **Generated parts carried no geometry.** The capture workload created entities and their components in separate
   change sets, so the projection saw entities with nothing to draw. Added inline components to entity creation
   (`ops::addEntityWith`), applied in one transaction.
3. **Spawning blocked the frame.** Every entity added by a delta was turned into an actor inside the same tick, so
   integrating 5,000 parts cost 270.8 ms at p95. Additions are now queued and drained under a per-tick budget with a
   guaranteed minimum, which took p95 to 29.05 ms. Measured before and after:

   | | p50 | p95 | max |
   |---|---|---|---|
   | before | 67.29 ms | 270.81 ms | 299.38 ms |
   | after | 18.93 ms | 29.05 ms | 43.78 ms |

4. **Evidence frames were black.** Three independent causes, found in order:
   - The presented window backbuffer returned all-zero pixels in a headless process. Replaced by an explicit scene
     capture into a render target, measured and retried until a real frame lands.
   - Camera framing used the horizontal field of view on a 16:9 frame, so on a small world the camera sat inside the
     bounding sphere. Now fitted to the vertical field with a 25 % margin.
   - The scene was unlit. A shadow-casting movable directional light contributed nothing in this configuration, and
     with auto exposure disabled at project level the image was either black or clipped. The rig is now three
     shadowless directional lights at 3,000 lux with manual exposure at -2 EV, calibrated by measurement:
     0 EV clipped 7.7 % of pixels, -8 EV was black.
5. **Every part rendered as a one-metre cube.** This one mattered most and it predated Phase 3. Geometry dimensions
   were applied to the mesh component as a relative scale, then immediately overwritten by `SetActorTransform`,
   which carries the entity transform's own scale. So dimensions never reached the renderer. The scale is now folded
   into the actor transform. Verified by dumping actor bounds: the engine block is 25 x 15 x 17.5 cm half-extent
   where it previously reported 50 x 50 x 50 cm, and a valve stem is 0.8 x 0.8 x 4.5 cm.

## Runs preserved

Failed runs are kept, not overwritten: `PHASE3-VERIFICATION-20260906-185641.json`,
`PHASE3-VERIFICATION-20260906-190501.json` (both HOLD), and the run records
`PHASE3-UE-RUN-20260906-185014/185519/191150/192052/192739/193141/200445.json`.

## Honest limits

- Part colour is not visible in the evidence frames. Surfaces render near-white rather than the material colour
  carried by the world. No checkpoint covers colour, so this is recorded as an open cosmetic defect, not a pass.
- The visual difference between t0 and t0p10 is small, because piston travel over 0.1 s at this scale is small. The
  measured content signatures differ and P3_3 asserts the transforms differ; the pictures are not dramatic.
- Shadows are off, deliberately. Shadow casting is presentation only and cost more than it gave on this hardware.
- The generation workload is synthetic: 5,000 uniform 5 cm boxes. It measures integration cost, not authoring
  quality, and no screenshot of it is offered as product evidence.
- Unreal's own tooling writes `Trace.uba` under `C:\Users\...\AppData\Local\UnrealBuildTool`. That is the installed
  toolchain's own file, which the owner has accepted. No project storage and no assistant context is on C:.
