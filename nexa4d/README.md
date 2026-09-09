# nexa4d

NEXA is a generic real-time 4D creation system: an ordinary person describes any physical
thing, sees it created immediately, explores every part, changes it conversationally, and
observes its behaviour and state through time.

Not a CAD application, not a 3D generator, not a governance product.

- Technical contract: `docs/specifications/NEXA-4D-CREATION-CONTRACT-v0.2.json`
- Directory and dependency contract: `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT.md`
- Roadmap: owner's roadmap of 2026-09-06 (PF-0 → Phase 11), recorded under `docs/roadmap/`
- Results: `docs/results/`

## Build (D: only)

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build\configure-and-build.ps1 -Preset windows-x64-release
```

Toolchain: the repository's own w64devkit (GCC 16.1, CMake 4.4, Ninja 1.13) under
`only_for_testing/future_testing/tools/w64devkit`. Build output goes to `builds/` only
(git-ignored). Compiler temporaries are redirected to `builds/tmp`.

## Rules

- Dependency direction is one-way (see the architecture contract); checked automatically.
- Tests are frozen before implementation, run once, recorded from the verdict.
- No source or build output outside D:. No git commit by machine.
