# PS8 environment setup — verified machine state and install checklist

**Status:** `PROVISIONED` — blocker resolved 31 Aug 2026 (see resolution at
bottom)  
**Date:** 30 August 2026 · Blocker record: `stool/docs/PS8-BLOCKER-RECORD-2026-08-30.md`

> **RESOLUTION (31 Aug 2026, machine-verified):** UE **5.8.2** installed at
> `E:\dekstop application\software\UE_5.8` (29.9 GiB, no debug symbols);
> VS 2022 17.14 with Game development with C++ at `E:\VS2022`; VC++ redist
> v14.50 + Microsoft GameInput 10.1 present; `UnrealEditor.exe` launches.
> Owner installed via Epic launcher (Epic account NEXA4.O). Note: the office
> WiFi blocks Epic's servers (HTTPS timeout while Google/GitHub pass) — the
> launcher needs a mobile hotspot to be online, but the engine itself works
> fully offline. Two enabled Windows-firewall BLOCK rules for
> EpicGamesLauncher exist (admin needed to remove; harmless for engine use).

## Verified on this machine (30 Aug 2026, ~21:50 IST)

| Item | State |
|---|---|
| Visual Studio 2022 Community 17.14 | INSTALLED at `E:\VS2022` |
| C++ compiler toolset (MSVC x64) | INSTALLED |
| Windows 11 SDK 26100 | INSTALLED |
| Workload "Desktop development with C++" | INSTALLED |
| Workload "Game development with C++" | **missing — this is the ~2 GB add** |
| Unreal Engine (any version) | **NOT installed** |
| Epic Games Launcher | **NOT installed** |
| Free space | C: 16.5 GB (touch only with owner exception) · D: 11.7 GB · E: 36.4 GB |

## Install checklist (in order)

1. **Visual Studio Installer → Modify VS 2022 → tick "Game development with
   C++"** (~2 GB — correct and sufficient for this step because the compiler
   and Windows SDK are already present). Optional sub-component "Unreal Engine
   installer" may be ticked.
2. **Epic Games Launcher** — installs to C: by default (~1–2 GB).
   ⚠ Requires the owner's explicit exception to the no-C-drive rule.
3. **Unreal Engine 5.x via the launcher → install location on E:** —
   in Options UNTICK "Debug symbols" (saves ~25 GB) and untick extra target
   platforms (Android/iOS/Linux). Core engine then ≈ 25–30 GB. E: has 36.4 GB
   free — workable but tight; freeing more E: space first is safer.
4. The UE **project** (the PS8 4D experience) lives in this repo track on D:
   (small; heavy intermediate/DDC folders will be pointed at E:).

## Boundary (unchanged)

Unreal is projection and interaction only. Every number displayed must match
an independent recomputation against the frozen PS5/PS7 artifacts; the visual
layer can never be the verdict source.
