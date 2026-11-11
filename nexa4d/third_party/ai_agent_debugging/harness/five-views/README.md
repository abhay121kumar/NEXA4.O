# five-views - the experiments of the five-views design (2026-11-05)

Design and checkpoints: `docs/roadmap/NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md`. Results record:
`docs/baseline/FIVE-VIEWS-EXPERIMENTS-RECORD-2026-11-05.md` (written as each experiment ends).

Everything runs on the installed Unreal 5.8 only, inside the NEXA-4 folder:

- scripts (kept in git): this folder
- the throwaway project, its caches and the result files (git-ignored): `third_party/ai_agent_debugging/scratch/five-views/`
  (`FiveViews/` the project, `ue-cache/` its DDC, Zen store, temp and profile, `results/<tag>/` logs, memory CSVs, reports,
  `house-495.world.json` the exact world of the pictured run of 2026-11-05 03:05)
- pictures: `third_party/ai_agent_debugging/pictures/five-views/<tag>/`

| File | What it is |
|---|---|
| `FiveViews.uproject.template`, `DefaultEngine.ini.template` | the throwaway project (content only; the Studio's renderer settings; caches pinned to D:) |
| `level_from_world.py` | editor-side Python: the exact world JSON -> a saved level of Static pieces, the Stationary baking sun of a time of day, the Studio's exposure, the ground, a viewpoint; writes a JSON report |
| `e1-bake.ps1` | E1: setup, level, the CPU Lightmass build from the command line with memory sampled each second, two pictures (baked indirect on and off); disk measured before and after; marker in `finally` |

Nothing here is product code; the product never reads this folder.
