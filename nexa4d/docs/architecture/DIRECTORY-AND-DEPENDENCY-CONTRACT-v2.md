# nexa4d — directory and dependency contract v2 (team layout, 2026-09-26)

Owner instruction 2026-09-26: lay the repository out by team, the way a product company is staffed, so that frontend,
backend, machine learning, QA and DevOps are separate places with separate owners. v1 (PF-0, by layer) is kept
unchanged as history; this file supersedes its directory tree. The dependency rules are unchanged: only the folders
that hold each module moved, never a module's name, and no `#include` line changed (every include is
`nexa/<module>/...`, resolved by the build files).

## Directory contract

```text
nexa4d/
├── README.md · CMakeLists.txt · CMakePresets.json · run-nexa.cmd
├── backend/                 the C++ core and everything it runs on
│   ├── libs/                foundation · world · transactions · constraints · behaviour · runtime · intent · planning ·
│   │                        creation · interaction · knowledge · application   (header-only modules, one per folder)
│   ├── cli/                 the `nexa` command line (composition root, headless)
│   ├── assets/              knowledge packs (runtime data) and the v1 sample worlds
│   ├── schemas/             intent/ (the authoritative JSON schemas the model contracts embed) · world/ plan/ changeset/ (reserved)
│   └── tools/               knowledge-pack probes (source qualification, coverage) — build steps, not a data pipeline
├── machine-learning/        the local model and its protocol
│   ├── models/              llama.cpp adapter (process, client, config, identity), its smoke test
│   ├── toolchain/           llama.cpp/ (llama-server and its DLLs) · models/ (the .gguf weights): machine-local, git-ignored (2026-11-11)
│   └── tools/               local-model bench, grammar probe, pass timing, prompt-leakage scan
├── frontend/                the Unreal desktop application
│   ├── studio/              NexaStudio project (panel, game mode, player controller, world surface, automation tests)
│   ├── rendering/unreal/    the NexaProjection plugin (subsystem, entity actor, camera pawn, render model)
│   └── runtime-player/      reserved
├── qa/                      proof
│   ├── tests/               unit · integration · acceptance · performance · compatibility · history · fixtures ·
│   │                        prompts (frozen) · reference_truth · support
│   ├── tools/               evaluators (outcome, world), dependency / separation / geometry checkers, phase gates,
│   │                        failure provenance, self-test, frame and lighting measurement
│   └── profiling/           soak runner and diagnostics
├── devops/                  build, launch, release
│   ├── build/               configure-and-build, run-nexa, Unreal build-and-test, verify-* harnesses
│   ├── packaging/           windows/ release staging
│   ├── migration/           reserved
│   └── tools/               compatibility matrix, dependency inventory
├── third_party/             vendored header-only code, manifests, licences (shared by every team)
│   └── ai_agent_debugging/  the AI agent's own testing output - harness scripts, pictures, harness logs, scratch, evidence
│                            bundles (owner rule 2026-09-27: never under builds/ or logs/; the product never reads it)
├── resources/               PRODUCTION resources obtained from outside: documents/ · prices/ · pictures/ and their one
│                            record sources.json (owner rules 2026-11-12 and 2026-11-13, docs/architecture/RESOURCES-FOLDER-RULES.md).
│                            Every downloaded or made data file or picture gets its place from those rules first;
│                            nothing is stored anywhere else. PDFs and pictures are not committed
├── docs/                    product · architecture · decisions · specifications · roadmap · baseline · results
├── logs/                    GENERATED, git-ignored: EVERY log NEXA writes (owner rule 2026-09-27; backend/libs/foundation/log_paths.hpp)
│   ├── app/                 the running application (Unreal -abslog), one file per launch
│   ├── build/               native and Studio builds, packaging, build-tool test runs, their done-markers
│   ├── model/               nexa-llama-server.log, the local runtime's own output
│   ├── runs/<stamp>/transcripts/   every request and raw response of one understanding (CLI and Studio)
│   ├── cli/ · bench/ · probe/ · harness/   redirected CLI runs, model bench, knowledge-source probes, verification harnesses
│   └── (NEXA_LOG_DIR overrides the root for a run)
└── builds/                  GENERATED, git-ignored: compiled output, Unreal caches, evidence bundles (never logs)
```

Rules kept from v1: no checked-in binaries, no generated output in source directories, no duplicate folders, every
third-party component listed in `third_party/manifests/` with its licence in `third_party/licenses/`.

## Dependency direction (unchanged)

```text
frontend/studio · backend/cli                       (apps: compose modules and adapters)
  ↓
frontend/rendering · machine-learning/models        (adapters: implement a seam; never include another adapter)
  ↓
backend/libs  application · interaction · creation · planning · intent   (use cases)
              knowledge · runtime · behaviour · constraints · transactions · world   (domain)
              foundation                                                             (base)
qa/tests may include anything.
```

Allowed `#include` edges per module are exactly v1's table and are enforced by `qa/tools/check-dependencies.ps1`,
which now scans `backend/libs` for module edges and `backend/cli`, `machine-learning`, `frontend` for the adapter and
app rules. Forbidden anywhere in `backend/libs/`: Unreal headers, model SDK headers, adapter headers, app headers.

## Cross-team dependencies, stated

| from | to | why |
|---|---|---|
| backend/cli, frontend/rendering, frontend/studio | machine-learning/models | the composition roots inject the model adapter |
| frontend/studio, frontend/rendering | backend/libs | the projection draws the world the core owns |
| qa/tests | everything | tests prove every team's work |
| devops/build, devops/packaging | frontend/studio, backend/assets, qa/tests/prompts | launch and staging paths |

## Where paths are written down (the only places a move can break)

Root `CMakeLists.txt` (module include roots, subdirectory list); `qa/tests/*/CMakeLists.txt` (fixture, prompt, asset
and schema arguments); the two `*.Build.cs` files (include roots relative to the module directory); `NexaStudio.uproject`
(plugin path); `qa/tools/check-dependencies.ps1`, `check-separation.py`, `phase9-verify.ps1`;
`machine-learning/tools/scan-prompt-leakage.py`; `devops/build/*.ps1` and `devops/packaging/windows/stage-release.ps1`;
the parent `.gitignore`. A restructure is complete only when the native suites, the dependency checker, the Python
suites and the Studio editor build are all green from the new paths.
