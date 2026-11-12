# Status of the resource-first checkpoint

The checkpoint: `docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md` (saved word for word, never edited).
This file is its status, kept up to date after every step, so the owner and the agent can both see that nothing was
missed and nothing was broken. Work goes one thing at a time, in the checkpoint's order (the owner, 2026-11-11).

Status words: **Not started** · **In progress** · **Done** (finished and checked, with its evidence named).

## What must not break (the baseline, taken before Stage 0)

| What | State on 2026-11-11 | How it was read |
|---|---|---|
| The code in git | commit `6051ff1` on `master`, pushed; working tree clean | `git status`, `git log`, `git rev-parse HEAD` = `@{u}` |
| The module rules | 0 violations in 310 files | `qa/tools/check-dependencies.ps1`, run read-only |

Any later stage that changes code is held against this baseline before it is called done.

## The stages

| Stage | What | Status | Evidence |
|---|---|---|---|
| 0 | Start from what the project already has: every resource, what NEXA uses, what is missing | **Done** (2026-11-11, 13:01 to 13:10), awaiting the owner's review | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` |
| 1a | What a home contains | Not started | |
| 1b | Shopping: every material from Indian stores | Not started | |
| 1c | One card per material | Not started | |
| 1d | The reference library | Not started | |
| 1e | The picture library | Not started | |
| 2 | The prompt and the database | Not started | |
| 3 | Deciding | Not started | |
| 4 | Build and draw | Not started | |
| 5 | Quantities and prices | Not started | |
| 6 | Check the whole result in the app | Not started | |

## Stage 0

**Problem statement.** NEXA builds badly because it decides without the resources it needs, and nobody knew what the
project already holds, what NEXA really reads, and what is missing. Stage 0 answers those three questions from the
files themselves, before anything new is collected.

| Step | Status | Evidence |
|---|---|---|
| 1. Read the folder rules before creating anything (mistake 172) | Done | `third_party/ai_agent_debugging/README.md`, `.gitignore`, `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md` |
| 2. Scan D: and E: for every building resource | Done | `third_party/ai_agent_debugging/scratch/stage0/scan_resources.py`: both drives finished in 24 s; grouped by `third_party/ai_agent_debugging/scratch/stage0/summarize.py`; every model file checked by its first bytes (`third_party/ai_agent_debugging/scratch/stage0/model_files.py`) |
| 3. For each resource, find what reads it | Done | every reader named with its file and line in the list's part A |
| 4. Write the list: what exists, what is used, what is missing | Done | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md`: since 2026-11-12, at the owner's request, one section per checkpoint item (1a to 6), each with "Have, used", "Have, not used" and "Missing", then the details (A, B, C, E); every cited path checked: 0 missing (`third_party/ai_agent_debugging/harness/check-cited-paths.py`) |

Checked after Stage 0 against the baseline: git shows only three documents changed (the mistakes file, this file, the
list); the module rules still give 0 violations in 310 files. Nothing in the product was touched.

Corrected while checking the list, before it was handed over: Concrete034 was first written "partly photographed"; its
own record says "PBRApproximated", and the list now quotes the record. Two old books (Vitruvius, Downing) were first left
out of B1. The rate books first thought to be Andhra Pradesh's are Arunachal Pradesh's, as their own record names them.
An early summary cut at 14 lines hid NEXA-3's plant model; every model file was then listed in full.

Found after the owner's review of Stage 0 (2026-11-11, 14:31; the owner's rules: only NEXA-4 is the project, and only
Unreal's installation and its logs may be outside `D:\personal project\NEXA-4`):
- NEXA-4 depends on NEXA-3 in one place: the language model and its server program run from
  `D:\personal project\NEXA-3\.toolchain\` (list, part E1). The reason on record is reuse of what was already on the
  machine, so nothing was downloaded again (`docs/results/LOCAL-MODEL-DECISION-2026-09-09.md:3-4`,
  `machine-learning/models/include/nexa/models/llama_cpp_config.hpp:72`). It was outside the folder. **Moved into
  `machine-learning/toolchain` at the owner's word, the same day (the section below).**
- Visual Studio's compiler (E:) and the Windows SDK (C:), which Unreal uses to compile the Studio (part E2). **Closed: the
  owner's rule means project code, log files and the model only.**
- `D:\nexa-scratch` and `D:\nexa4-heldout` (parts E3, E4): neither is used by the app. **Open: not touched.**
- My words corrected in the list: the wrong dimension word taken out (NEXA is 4D, mistake 227); NEXA-3's assets marked as not NEXA-4's and
  taken out of what Stage 1e has (mistake 229).

Not searched, and why: the C: drive (the owner's drive rule keeps the agent's work on D:; the owner's own files on C:
are not opened without the owner's word).

## The owner's request before Stage 0's review goes on (2026-11-11, about 14:50): bring the model into NEXA-4

The owner: "everything inside nexa-4 ... i means project code, log file and model that's it" (Visual Studio, the Windows
SDK and editor extensions are not meant); "whatever model only we are using nexa-3 cut paste into our nexa-4 folder ...
in nexa-3 check the code file dependency before doing this and then do update the path also in that code check and run
everything." Owner's answers to the two questions asked: the place is `machine-learning/toolchain`; NEXA-3 is left as it
is.

| Step | Status | Evidence |
|---|---|---|
| 1. NEXA-3's own use of the folder checked | Done | NEXA-3's server (`D:\personal project\NEXA-3\server\serve.py` lines 897-920) and 10 scripts in `D:\personal project\NEXA-3\dev\probe\` start the model from it (first said as 13, mistake 230); after the move NEXA-3's server has no local model: Gemini only while its key file is there, else the keyword parser. NEXA-3's code left as is, by the owner's answer; a note for whoever runs NEXA-3, with three ways to make it work again, is at `D:\personal project\NEXA-3\LOCAL-MODEL-MOVED-TO-NEXA-4-2026-11-11.md` (the owner's request; its link command tried on a scratch folder first) |
| 2. Every NEXA-4 user of the old path found | Done | the app's config `machine-learning/models/include/nexa/models/llama_cpp_config.hpp`, 4 model tools, 1 agent script; the Studio passes Unreal's own folder, so it also needed its project folder passed (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaComposition.h:90`) |
| 3. Moved (cut and paste, same drive) | Done | `machine-learning/toolchain/llama.cpp` 51 files, 46,264,672 bytes, and `models` 2 files, 6,788,007,008 bytes, the same before and after; now in `machine-learning/toolchain/`; only NEXA-3's own README is left in `D:\personal project\NEXA-3\.toolchain\` |
| 4. Paths updated, no drive path written | Done | the config finds the project folder and reads `machine-learning/toolchain` (project folder, then the executable's, then the working folder); the tools use their own project root; `.gitignore` keeps the folder out of git (`git check-ignore` confirms); one line in `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md` |
| 5. Quick checks | Done | syntax compile of the CLI and the model smoke test passed, no hidden-name warning in the changed file; each tool's path check found the runtime and both weights (`third_party/ai_agent_debugging/scratch/toolchain-move/check_tool_paths.py`) |
| 6a. First run (15:02) | **Stopped** | the chain's native step passed: 82 of 82 suites, the model smoke test left off as designed (`logs/build/friday-chain-20261111-150241-native.txt`, 39 min). Its next step, the dependency check, read the model files whole (its file filter is ignored by Windows PowerShell, mistake 231), the PC slowed, and the owner restarted it; the run died there |
| 6b. The dependency check fixed | Done | `qa/tools/check-dependencies.ps1` keeps source files by extension: 158 files, 0 violations, 1 s (before: 310 files, all of them, without the model folder) |
| 6. Run everything (restarted 17:18, ended 18:07) | **Done** | every step read in its own result, not its exit code (`third_party/ai_agent_debugging/logs/harness/toolchain-move/run-all-20261111-171859.log`): dependency check 158 files, 0 violations; Studio build and in-engine tests 56 of 56 (`logs/build/tests-20261111-114900.log`, same as the baseline); model smoke test, live 7B from `machine-learning/toolchain`, 5 of 5, ready in 22.5 s; grammar probe, live 3B, from the same folder, exit status 0 (`logs/probe/grammar-probe/20261111-172850/summary.json`); CLI scripts: asking 72 of 72, check 13 of 13, conversation 24 of 24 rows with the world evaluator passing, modification 48 of 48, owner run 18:51 138 of 138, timeline 48 of 48; the one test script in the app: journeys 6 of 6 accepted, the owner's brief live 91 of 91 checks (`docs/results/acceptance/journeys-20261111-173122/VERDICT.md`; baseline 2 of 6, both failures at "add 2 windows", fixed on 8 Nov after that run by mistake 214's fix), reference-3 look 2 of 2 (`docs/results/acceptance/journeys-20261111-180400/VERDICT.md`); NEXA started the owner's way (`run-nexa.cmd`): panel laid out in 1200x572 in 21 s, its log names the runtime in `machine-learning/toolchain` (`logs/app/run-nexa-app-20261111-180659.log`). Pictures read: the wait (the sketch growing), the live draft, step 20, the launch window | `third_party/ai_agent_debugging/scratch/toolchain-move/run-all.ps1`: the Friday chain (native suites, dependency rules, Studio build and in-engine tests), the model smoke test live (7B), the grammar probe live (3B), the six frozen CLI scripts, the one test script in the app (six journeys, the owner's brief live; the reference-3 look), NEXA started the owner's way. Baseline to hold against: in-engine 56 of 56 (`logs/build/tests-20261108-120645.log`); journeys 2 of 6 accepted, both failures at "add 2 windows" (`docs/results/acceptance/journeys-20261108-162007/VERDICT.md`); reference-3 look 2 of 2 (`docs/results/acceptance/journeys-20261108-174324/VERDICT.md`) |

## Changes made to the project while working this checkpoint

| When | File | Why |
|---|---|---|
| 2026-11-11 | `docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md` | the checkpoint, saved at the owner's request |
| 2026-11-11 | `docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md` | this status file, at the owner's request |
| 2026-11-11 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 218 to 226 recorded |
| 2026-11-11 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` | Stage 0's list |
| 2026-11-11 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md`, this file | after the owner's review: the problem statement, part E (outside the folder), the wrong dimension word and NEXA-3's assets corrected |
| 2026-11-11 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 227 to 229 recorded |
| 2026-11-12 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` | laid out by checkpoint item at the owner's request (the old part D folded into it); A1 updated for the move |
| 2026-11-11 | `machine-learning/models/include/nexa/models/llama_cpp_config.hpp`, `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaComposition.h`, `machine-learning/knowledge/tools/read_requirements.py`, `machine-learning/language/tools/eval_base_model.py`, `machine-learning/tools/grammar-probe.py`, `machine-learning/tools/local-model-bench.py`, `machine-learning/models/CMakeLists.txt` (comment), `third_party/ai_agent_debugging/harness/model-thread-bench.ps1`, the parent `.gitignore`, `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md`, `qa/tools/check-dependencies.ps1` (after mistake 231) | the model moved into `machine-learning/toolchain`, at the owner's request |

No product code, data or test was changed by Stage 0. Product code was changed for the owner's request to bring the
model into NEXA-4 (the row above), and is held against the baseline by step 6 of that request.
