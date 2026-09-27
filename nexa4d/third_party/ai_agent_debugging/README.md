# ai_agent_debugging — the AI agent's own testing output, kept apart from the product

Owner rule 2026-09-27: `builds/` is production output (compiled binaries, Unreal caches, release staging) and `logs/`
is what NEXA itself writes when it runs. Everything the AI agent (Claude) produces while verifying its work lives here
and nowhere else: the harness scripts it runs, the pictures those runs take, the logs those runs produce, the one-off
patch scripts, and the evidence bundles of earlier checkpoints.

```text
third_party/ai_agent_debugging/
├── harness/        the scripts the agent runs: native-build.ps1, verify-studio-build.ps1, verify-live-rooms.ps1,
│                   verify-app-construction.ps1, studio-shot.ps1, cli-understand-check.ps1
├── pictures/       live-verify/<stamp>/*.png (the application photographing its own screen during a run),
│                   ue-experiments/ (older lighting, exposure and material probes)
├── logs/           harness/ (the harness scripts' own logs and done-markers), app/ (the application's log of a
│                   harness-driven run), cli/, build/ (the build wrappers' logs and markers)
├── scratch/        one-off patch scripts and intermediate files; never rerun (they name paths that no longer exist)
└── evidence/       the bench runs and checkpoint bundles cited by docs/baseline (formerly builds/bench, builds/preserve,
                    builds/bridge-*, builds/levels-proof, builds/soak, builds/worlds, builds/runs); their hashes are
                    unchanged, only their location
```

Rules: the product never reads from here; `qa/tools/check-dependencies.ps1` and `check-separation.py` do not scan it;
`devops/tools/dependency-inventory.ps1` skips it (nothing here is vendored code). Git ignores everything here except
this file and `harness/`. When the owner runs NEXA, nothing lands here; when the agent runs NEXA through a harness,
the pictures and logs of that run land here and the application's daily log under `logs/` still records it.
