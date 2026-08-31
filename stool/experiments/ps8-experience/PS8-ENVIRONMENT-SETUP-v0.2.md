# PS8 environment — current state v0.2

**Status:** `PROVISIONED` — machine-verified 31 August 2026.  
Supersedes PS8-ENVIRONMENT-SETUP-v0.1.md, whose body mixed the 30-Aug
pre-provisioning table with a later resolution banner (review 2026-08-31 #7).
v0.1 remains history; THIS file is the current record.

| Item | Verified state (31 Aug 2026) |
|---|---|
| Unreal Engine | **5.8.2 installed**, `E:\dekstop application\software\UE_5.8` (29.9 GiB, no debug symbols, no extra platforms) |
| Visual Studio | 2022 Community 17.14 at `E:\VS2022`, workloads: Desktop dev with C++, **Game development with C++** (incl. VS Tools for Unreal, Unreal debugger tools, HLSL Tools) |
| Prerequisites | VC++ x64 redist v14.50; Microsoft GameInput 10.1 |
| Toolchain proof | `NexaStool4D` module compiled and linked (UnrealEditor-NexaStool4D.dll; 7/7 build actions) — retained receipts: `build-receipts/first-build-console-2026-08-31.log`, `build-receipts/UBT-first-build-2026-08-31.log` |
| Epic Launcher | installed (E:), account NEXA4.O; **office WiFi blocks Epic servers** (HTTPS timeout while Google/GitHub pass) — launcher online only via mobile hotspot; the engine itself works fully offline |
| Known residual | two enabled Windows-firewall BLOCK rules for EpicGamesLauncher (admin needed to remove; harmless for engine use); UE's build tool writes an internal trace to its own C: app-data folder (UE behavior, not an authored file) |
| Drive rule | all authored files, logs and receipts on D: (`D:\.tmp` for scratch); `run_in_background` shell commands are banned in this project (their logs land on C:) |

## PS8 consumption contract

PS8 consumes EXACTLY the artifacts listed in `PS8-INPUT-MANIFEST-v1.0.json`
(aggregate `D394DE8D45122B4A5687359F421DD7C99EBC7C400E53526F98A2DF75ADD3629F`),
verifying each file's SHA-256 before showing anything, and refusing with a red
banner (no scene) on any mismatch. The visual layer is projection and
interaction only; the verdict source is the frozen v1.2 kernel outputs.
