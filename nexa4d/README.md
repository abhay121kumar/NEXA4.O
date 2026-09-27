# nexa4d

NEXA is a generic real-time 4D creation system: an ordinary person describes any physical
thing, sees it created immediately, explores every part, changes it conversationally, and
observes its behaviour and state through time.

Not a CAD application, not a 3D generator, not a governance product.

- Technical contract: `docs/specifications/NEXA-4D-CREATION-CONTRACT-v0.2.json`
- Directory and dependency contract: `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md` (team layout, 2026-09-26; v1 kept as history)
- Roadmap: the owner's checkpoint programme N0-N13 of 2026-09-13 and the roadmap of 2026-09-06, under `docs/roadmap/`
- Results: `docs/results/`

## Layout (by team)

| folder | team | holds |
|---|---|---|
| `backend/` | backend | `libs/` (the header-only C++ modules), `cli/`, `assets/` (knowledge packs, sample worlds), `schemas/`, knowledge-pack tools |
| `machine-learning/` | ML | `models/` (the llama.cpp adapter) and the bench, grammar, timing and prompt-leakage tools |
| `frontend/` | frontend | `studio/` (the Unreal application) and `rendering/unreal/` (the projection plugin) |
| `qa/` | QA | `tests/` (unit, fixtures, frozen prompts, reference truth, history), `tools/` (evaluators, checkers, phase gates), `profiling/` |
| `devops/` | DevOps | `build/`, `packaging/`, compatibility and licence inventory tools |
| `third_party/`, `docs/`, `builds/` | shared | vendored code and licences; records; generated output (git-ignored) |
| `third_party/ai_agent_debugging/` | AI agent | the agent's harness scripts and everything its test runs produce (pictures, harness logs, scratch, evidence); never mixed with `builds/` or `logs/` |
| `logs/` | shared | every log NEXA writes (format: `docs/specifications/DEBUG-LOG-FORMAT-v1.md`), by kind: `app/`, `build/`, `model/`, `runs/<stamp>/transcripts/`, `cli/`, `bench/`, `probe/`, `harness/` (git-ignored; `NEXA_LOG_DIR` overrides) |

Every `#include` is `nexa/<module>/...`; the folders above are resolved by `CMakeLists.txt` and the two `*.Build.cs` files.

## Build (D: only)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File devops\build\configure-and-build.ps1 -Preset windows-x64-release
```

Toolchain: the repository's own w64devkit (GCC 16.1, CMake 4.4, Ninja 1.13) under
`only_for_testing/future_testing/tools/w64devkit`. Build output goes to `builds/` only
(git-ignored). Compiler temporaries are redirected to `builds/tmp`.

## Rules

- Dependency direction is one-way (see the architecture contract); checked automatically.
- Tests are frozen before implementation, run once, recorded from the verdict.
- No source or build output outside D:. No git commit by machine.
