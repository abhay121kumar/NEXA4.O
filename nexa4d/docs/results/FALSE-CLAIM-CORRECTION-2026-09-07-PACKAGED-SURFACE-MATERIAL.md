# A false claim, withdrawn: the package did not have the surface material in it

Written 2026-09-07, after the owner ran the installed application and found nothing happened.

## What I claimed

> "The packaged application paints the seat black correctly."

Shown with `builds/ue/packaged-run/after.png` from version 0.13.0.

## Why that was false

The material the fix depends on, `/NexaProjection/M_NexaSurface`, was never in the package. The renderer loads it
by its path at runtime, so nothing inside a cooked package references it, and Unreal's cooker cannot see a reference
that exists only as a string. It cooked nothing, staged nothing, and the application fell back to the engine's basic
material — the very material whose fixed glossy specular caused the original defect.

The application said so, in the log of the exact run I used as proof:

```
LogStreaming: Warning: SkipPackage: /NexaProjection/M_NexaSurface - The package to load does not exist
LogUObjectGlobals: Warning: Failed to find object 'MaterialInterface /NexaProjection/M_NexaSurface.M_NexaSurface'
```

The frame still looked plausible because in the same change I had lowered the exposure from −2 EV to −4.5 EV. The
seat was dark, so I read the picture as the fix working. It was a dark picture of the unfixed material.

The fault in method, which matters more than the fault in code: I judged a package by looking at a picture instead
of reading what the run said about itself, and the warning was in the file the whole time.

## What was wrong alongside it

The single command I gave the owner to run the product could not run at all:

```powershell
"D:\...\NexaStudio.exe"      # PowerShell evaluates a quoted string and prints it. Nothing starts.
& "D:\...\NexaStudio.exe"    # what it needed: the call operator
```

The Start-menu shortcut the installer creates was correct and would have worked.

## What was changed

1. `apps/studio/Config/DefaultGame.ini` — `+DirectoriesToAlwaysCook=(Path="/NexaProjection")`, so an asset referenced
   only by a runtime path string is cooked and staged.
2. The renderer names which material it got, and **warns** when it is the fallback:
   `NexaSurface: using the plugin's own material` / `NexaSurface: FALLBACK - ... is missing`.
3. Every run's `capture-report.json` now carries `own_surface_material`, true or false.
4. The product gates **fail** when either the studio run or the packaged run used the fallback. This was proven: the
   first gate run after the change failed phase 10 because the older report had no such field
   (`docs/results/PRODUCT-GATES-20260907-134130.json`), and passed only after a fresh run
   (`docs/results/PRODUCT-GATES-20260907-134212.json`).
5. `packaging/windows/build-package.ps1` refuses to start a cook with less than 6 GB free on D:, and names what to
   clear. The 0.13.1 cook first failed with `Failed to establish oplog on the ZenServer`, which is what a full disk
   looks like from inside Unreal: the drive had 1.07 GB left.

## The evidence that it is actually fixed now

- The asset is inside the package: `M_NexaSurface` appears in `NexaStudio-Windows.utoc` and `.ucas` of
  `NexaStudio-0.13.1`, and appears nowhere in 0.13.0.
- The installed application logs `NexaSurface: using the plugin's own material` (`builds/ue/logs/packaged-0131.log`).
- Its own report says `own_surface_material: true`, `then_applied: true`, reply `seat is now black.`
  (`builds/ue/packaged-run/capture-report.json`).
- Launched with no arguments at all, it opens a responding window titled `NexaStudio (64-bit Development PCD3D_SM5)`.

## Still true, and rough

The package is a Development build: it writes its log to the console when started from a terminal, and its window
title says so. A Shipping build would be quiet. That is not fixed.
