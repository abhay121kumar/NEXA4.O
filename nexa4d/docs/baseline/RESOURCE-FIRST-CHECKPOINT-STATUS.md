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
| 1a | What a home contains | Not started; its scope proposed 2026-11-16, awaiting the owner's review; it starts after Stage 0 is closed | `docs/roadmap/CHECKPOINT-1A-SCOPE-PROPOSAL-2026-11-16.md` |
| 1b | Shopping: every material from Indian stores | Not started | |
| 1c | One card per material | Not started | |
| 1d | The reference library | Not started. Preparatory work only (the reading tool's stages 1 to 4), not counted as progress of 1d | the section "Preparatory work outside the checkpoint's order" below |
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
- `D:\nexa-scratch` and `D:\nexa4-heldout` (parts E3, E4): neither is used by the app. **Deleted on 2026-11-12, 23:41,
  at the owner's word ("delete this two folder"), into the Recycle Bin of D:, so both can still be restored.** Looked at
  first: `D:\nexa-scratch` held 1 file (the old copy of the material tool, 2026-10-27); `D:\nexa4-heldout` held the
  Stage 7 held-out review set (1,728 files, 123.5 MB, dated 11 to 14 Aug 2026: 1,157 text files, 350 pictures, 91 PDFs),
  kept outside git on purpose; no other copy was looked for. Still naming the deleted folders, not changed: six Stage 7
  documents under the repository's `docs/strategy/`, the Stage 7 experiment
  `experiments/stage7/evaluation/human-protocol/calibration_interface.py` with its fixtures, and a comment in
  `frontend/rendering/unreal/NexaProjection/Tools/make_surface_material.py`; this project's Stage 0 list still shows
  both folders under "Outside the NEXA-4 folder".
- My words corrected in the list: the wrong dimension word taken out (NEXA is 4D, mistake 227); NEXA-3's assets marked as not NEXA-4's and
  taken out of what Stage 1e has (mistake 229).

Not searched, and why: the C: drive (the owner's drive rule keeps the agent's work on D:; the owner's own files on C:
are not opened without the owner's word).

Checked again on 2026-11-12, at the owner's question "now what next stage 0 completed?":
- every path the list cites exists (137 cited, 0 missing, `third_party/ai_agent_debugging/harness/check-cited-paths.py`);
- the list gained the one resource that arrived after it was written, the picture-reading model (its section 1e and
  row B14);
- the owner's ruling on that model is written into `docs/architecture/RESOURCES-FOLDER-RULES.md` (rules 9 and 15 and
  its change table; 76 paths cited, 0 missing);
- no product code has changed since the owner's commit `e785397` (`git status`: only this file, the mistakes file,
  the list and the rules file).

Open at that check: `D:\nexa-scratch` (1 file) and `D:\nexa4-heldout` (1,728 files), outside the NEXA-4 folder. Both
were deleted at 23:41 the same day, at the owner's word (the line on parts E3 and E4 above). Still open: the owner's
word that the review is closed. Next in the checkpoint: 1a, not started.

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

## The owner's request of 2026-11-13: move the Stage 0 resources into `resources/`

The owner, after the folder was made: "have cut paste data what currently present in the nexa folder in other place
scatter which we done in stage 0 into the resource folder as per the structure? yes or no?" (No.) "okay good now move it".

| Step | Status | Evidence |
|---|---|---|
| 1. Every old place listed, file by file | Done | six places, 3,772 files in all (30, 18, 3,406, 4, 40 and 274; the listing of 2026-11-13) |
| 2. Every reader of the old places found | Done | `git grep` of every tracked file outside the docs folders: 10 files name the documents' folder, 1 the cost downloads, 1 the price research, 1 the house pictures, 7 the texture sets; the same files the rules file listed on 2026-11-12. The running app's only link: `backend/assets/knowledge/vocabulary/textures-v1.json` (`frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaRenderModel.cpp:234-244` joins its folder lines; no code names a folder) |
| 3. Each file's place decided by the rules | Done | `third_party/ai_agent_debugging/scratch/resources-move/move-map.json`; what was assumed is listed below |
| 4. Moved (cut and paste, same drive) | Done | 411 files, 836.9 MB, each renamed, its sha256 the same before and after; 34 emptied folders removed (`third_party/ai_agent_debugging/logs/harness/resources-move/move-record.json`, 2026-11-13 00:27; mover: `third_party/ai_agent_debugging/scratch/resources-move/move_resources.py`, dry run first: 0 problems) |
| 5. Paths updated | Done | data: `backend/assets/knowledge/vocabulary/textures-v1.json` (its three folder lines), and the source notes of `backend/assets/knowledge/vocabulary/finishes-v1.json`, `backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json`, `backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json`, `backend/assets/knowledge/vocabulary/places-v1.json`, `backend/assets/knowledge/vocabulary/price-book-v1.json` (line 5). The document reader: `machine-learning/knowledge/tools/fetch_sources.py`, `machine-learning/knowledge/tools/extract_text.py`, `machine-learning/knowledge/tools/build_passages.py`, `machine-learning/knowledge/tools/read_requirements.py`, `machine-learning/knowledge/tools/build_pack.py`, `machine-learning/knowledge/tools/review_page.py`, `machine-learning/knowledge/README.md`, `machine-learning/knowledge/sources-manifest.json` (each source now names its folder). The price-list script moved into the project's tools: `backend/tools/build-price-book.py`. The agent's texture scripts: `third_party/ai_agent_debugging/harness/five-views/e3-fetch.ps1` (a set is fetched only into its own family and kind folder), `third_party/ai_agent_debugging/harness/five-views/materials-list.txt`, `third_party/ai_agent_debugging/harness/five-views/catalogue_materials.py`, `third_party/ai_agent_debugging/harness/five-views/queue-1.txt`, `third_party/ai_agent_debugging/harness/five-views/queue-4.txt`. The parent `.gitignore`: everything under `resources/` stays out of git except its README and its one record |
| 6. Checked from the files | Done | 73 checks hold, 0 wrong (`third_party/ai_agent_debugging/logs/harness/resources-move/check-after-move.txt`, by `third_party/ai_agent_debugging/scratch/resources-move/check_after_move.py`): the texture list resolved the way the code resolves it; all 14 texture zips and all 11 documents have the sha256 recorded when each was fetched; each of the six document tools loaded and its paths looked at, and `extract_text.py` reads page 1 of the moved `in-mbbl.pdf` as the text kept from 2026-10-22; every path the data notes name is there; the price list built again by the moved script is byte for byte the one in the project |
| 7. In the app | Done, from a kept answer, on battery | the reference-3 look, the owner's brief, both sizes: 2 of 2 accepted (`docs/results/acceptance/journeys-20261113-004435/VERDICT.md`). The app's own log: "Textures : 2 material words have a picture on this machine" and "NexaTexture: read D:\personal project\NEXA-4\nexa4d\resources\pictures\materials\stone/ledge-stone/maps\Bricks034_2K-JPG_Color.jpg (2048 x 2048)" (`third_party/ai_agent_debugging/logs/app/accept-look-ref3-owner-brief-1920x1080-20261113-004616.log` lines 1542 and 1591; on 2026-11-11 the same line read the agent's scratch folder). Pictures read: `resting.png` at 1840x980 and at 1120x560 of this run, beside the one of 2026-11-11: the same house, the upper floor in wood boards with their grain, the stone at the roof, the same price list (Rs 19.78 lakh) |
| 8. Run everything | Run on mains, 00:53 to 01:53: all passed but **one journey, the owner's brief asked live** | `third_party/ai_agent_debugging/logs/harness/resources-move/run-all-20261113-004944.log` (by `third_party/ai_agent_debugging/scratch/resources-move/run-all.ps1`, which waited 3 min for the charger), each step read in its own result. The Friday chain PASSED (`logs/build/friday-chain-20261113-005307.md`: 82 of 82 native suites; 158 files, 0 violations; the Studio build and 56 of 56 in-engine tests). The six frozen CLI scripts as on 2026-11-11: asking 72 of 72, check 13 of 13, conversation 24 rows with no world-evaluator failure, modification 48 of 48, owner run 18:51 138 of 138, timeline 48 of 48. The reference-3 look 2 of 2 (`docs/results/acceptance/journeys-20261113-014923/VERDICT.md`). NEXA started the owner's way: laid out in 1200x572, 32 s to the panel (`third_party/ai_agent_debugging/pictures/owner-launch-resources-move-015317.png`, read). The six journeys: **5 of 6 accepted** (`docs/results/acceptance/journeys-20261113-005922/VERDICT.md`). Not accepted: the owner's brief asked of the LIVE model at 1200x572. Tonight's answer did not say what the door and the window are in, what carries the First Floor, or where the wall stands, and NEXA put four questions ("Is it in the wall?", "What carries it?", "Where is it?"), each with the one answer it could have taken itself; nothing was proposed, so there was no price list (picture `third_party/ai_agent_debugging/pictures/live-verify/accept-owner-brief-live-1200x572-20261113-005923/conversation-0.png`, read; `third_party/ai_agent_debugging/logs/app/accept-owner-brief-live-1200x572-20261113-005923.log` line 3064; the answer itself: `logs/runs/20261113-005947/transcripts/` and `understanding-0.json` beside the picture). Not from the move: the same brief, on the same code and data, from the answer kept on 2026-11-11, is accepted 88 of 88 in the same run, and the kept answers still match, so what the model is asked has not changed. The live model ran at 1.6 tokens a second with under 1 GB of memory free, the downloads running beside it at the owner's word. **Open, not changed: NEXA asks where it could assume (mistake 238); it waits for the owner's word.** Not in the run, and why: the model smoke test and the grammar probe read only `machine-learning/toolchain`, which this move did not touch |

**Where each thing went** (everything under `resources/`; a file keeps the name it was obtained with):

| What | From | To |
|---|---|---|
| 8 PDFs of England's building rules | `builds/knowledge-sources/` (gone) | `documents/building-rules/england/` |
| India's Model Building Bye-Laws | the same | `documents/building-rules/india/` |
| 2 books (Vitruvius, Downing) | the same | `documents/books/` |
| 3 saved pages of India's states | the same, `fetched-states-20261030/` | `documents/places/india/` |
| 2 plinth-area rate PDFs | `builds/knowledge/costs/downloads-20261030/` | `prices/official-rates/odisha/`, `prices/official-rates/cpwd/` |
| 11 rate and wage PDFs | the agent's `scratch/prices/sources/` (gone) | `prices/official-rates/cpwd/` (2), `arunachal/` (2), `odisha/` (1), `wages/odisha/` (3), `wages/central/` (3) |
| the store research of 2026-11-08: 4 research files, 153 saved store pages | the agent's `scratch/prices/` | `prices/shop-prices/2026-11-08/` and its `pages/` |
| the owner's 4 house pictures | the agent's `scratch/five-views/references/` (gone) | `pictures/buildings/villa/modern/house-1-...` to `house-4-...`, one folder a house |
| the 39 part frames of house 3 | the agent's `pictures/modern-house-design/parts/` (gone) | 29 kind folders under `pictures/parts/` (11), `pictures/outside/` (11), `pictures/equipment/` (4) and `pictures/furniture/` (3); the two room views in house 3's own folder |
| the 14 texture sets (zip and maps) | the agent's `scratch/five-views/materials/<set>/` | `pictures/materials/<family>/<kind>/` |
| made from the documents (rule 3): 11 page texts, the passages, their index; 2 lists read off the states pages | `builds/knowledge-sources/` | `builds/knowledge/document-text/`, `builds/knowledge/places/` |

**What was assumed, for the owner to correct** (each is a rename away):
1. A file keeps the name it was obtained with (a PDF's, a store page's, a texture map's, the owner's picture's); the folders follow rule 10.
2. The four houses are filed as `villa/modern`, the rules' own example; each folder is `house-N-` and the picture's own name.
3. "Schedule of Rates 2022" went to `odisha/`: its own research record names the Works Department, Government of Odisha. The rules file's example line shows it under `other/`; nothing went to `other/`.
4. The 14 sets' family and kind, from ambientCG's own category and tags: `stone/ledge-stone` Bricks034, `stone/natural-stone` Bricks109A, `stone/paving` PavingStones128, `brick/red-brick` Bricks104, `concrete/smooth` Concrete034, `grass/lawn` Grass005, `ground/dirt` Ground109, `metal/smooth-silver` Metal049A, `paint/painted-plaster` PaintedPlaster017, `plaster/cement-plaster` Plaster001, `roofing/clay-tiles` RoofingTiles012A, `tiles/floor` Tiles143, `wood/floor` WoodFloor051, `wood/siding` WoodSiding004.
5. The 39 frames, by the kind in each one's approved name: `parts/roofs/flat/modern` 1, 2, 10; `parts/chimneys/stone/modern` 3; `parts/walls/wood-boards/modern` 4, 17; `parts/windows/dark-frame/modern` 5, 6, 11; `parts/walls/stone-cladding/modern` 7, 14, 20; `parts/walls/glass/modern` 8, 13; `parts/balconies/terrace/modern` 9; `parts/walls/dark-band/modern` 12; `parts/doors/glass/modern` 15; `parts/stairs/entrance-steps/modern` 16; `parts/doors/glass-sliding/modern` 18; `equipment/lights/wall-lights` 19, `lamps` 25, `room-lights` 27; `equipment/fireplace` 24; `outside/paving/stone` 21; `furniture/sofa/fabric/modern` 23 ("fabric" is the picture model's word for it), `furniture/sofa/outdoor/modern` 29, `furniture/lounge-chair/outdoor/modern` 35; `outside/deck/wood` 28, `lanterns` 30, `string-lights` 31, `path/flagstone` 32, `path-lights` 33, `pool` 34, `plants` 36, `trees` 37, `sky` 38, `hills` 39; the living room and the bedroom seen through the glass (22, 26) in house 3's own folder. Least sure: 6 (its name does not say dark frame), 12, 19, 21, 22, 26, 27, 38, 39.
6. Three older records travel with their files until the resources tool writes `resources/sources.json`: `documents/fetched.json` (its 11 file paths rewritten), `pictures/materials/downloads.json`, and `parts.json` in house 3's folder.
7. India's states pages got a new kind folder, `documents/places/india/`.

**Left where it was, and why:** in the agent's `scratch/prices/`: the text and page pictures made from the PDFs, the scripts, the lists and two test outputs (made files and experiments, rules 3 and 14); in the agent's `scratch/five-views/materials/`: the catalogue answers, thumbnails, sheets, lists and the fetch log (the research behind the choice); two saved web pages in `builds/knowledge/costs/downloads-20261030/`; `checks/`, `compare/` and `selection/` in the agent's `pictures/modern-house-design/`.

**Still naming an old place, not changed:** the old `local_file` lines inside `resources/prices/shop-prices/2026-11-08/norms-and-wages.json` and the agent script that wrote them (the file is kept byte for byte as of 2026-11-08); the `_what` line of `parts.json`; the agent's picture-model scripts in `third_party/ai_agent_debugging/scratch/vision-model/` (they name the old pictures folder); the Stage 0 list and the older records in `docs/` (they describe the past).

**Found on the way, not caused by the move:** scikit-learn on D: (`D:\personal project\NEXA-4\.tools\python-knowledge`) does not import, with or without the move: a package named cloudpickle is not on the machine. `build_passages.py` and `read_requirements.py` cannot run until it is there; their paths are checked.

**Not done:** `resources/sources.json` (only the resources tool may write it, and the tool is not written); what is inside each picture's frame.

## The owner's request of 2026-11-13, 00:55: download the remaining resources, one by one, into their places

The owner: "when your script run in foreground till it complete, download from the open source the remaining resource,
data, image picture etc one by one and placed in the correct location"; and, while it ran: "don't only depend on the
official, sometime in unofficial content we also get good free resource, check reddit, twitter, etc read people post and
comment and then search and download and verify." With it, the rule for code: check every dependency before one line
changes, no unnecessary change, follow the existing structure (mistake 237). So no code was changed for these downloads:
both fetch tools already existed, and only their lists (data) grew.

| What | Where it is now | Evidence |
|---|---|---|
| Odisha Development Authorities (Planning and Building Standards) Rules, 2020 (Odisha Gazette No. 1043 of 12 Aug 2020; 145 pages) | `resources/documents/building-rules/india/in-od-pbs-2020.pdf` | 3,009,097 bytes, as its site's header said; sha256, time and link in `resources/documents/fetched.json`; first pages read |
| Unified Building Bye-Laws for Delhi 2016, with amendments up to 12 Feb 2020 (Delhi Development Authority; 222 pages) | `resources/documents/building-rules/india/in-dl-ubbl-2016.pdf` | 5,432,305 bytes; the same |
| Pahal, a compendium of rural housing typologies (UNDP India with the Ministry of Rural Development; 341 pages of house designs with plans and costs) | `resources/documents/house-plans/in-pahal.pdf` | 20,686,239 bytes; the same; the copy is the one CSIR-CBRI hosts |
| Technical housing standards: nationally described space standard (UK Government, March 2015; 5 pages; Open Government Licence) | `resources/documents/building-rules/england/uk-ndss.pdf` | 309,979 bytes; the same |
| 7 photographed texture sets (ambientCG, CC0; each the most downloaded photographed set whose own tags fit): Concrete025, WoodSiding009, Planks021, Wood092, Bricks089, Tiles073, CorrugatedSteel009 | `resources/pictures/materials/concrete/light-gray/`, `wood/siding-009/`, `wood/planks/`, `wood/smooth/`, `stone/random-wall/`, `tiles/bathroom/`, `metal/corrugated-steel/` | 132.5 MB; each zip's size, sha256, link and time in `resources/pictures/materials/downloads.json` (21 sets now); the script's log `third_party/ai_agent_debugging/scratch/five-views/materials/fetch.log`; the catalogue's answers and the list in `third_party/ai_agent_debugging/scratch/five-views/materials/photographed-20261113/` |

How they were fetched: the documents by `machine-learning/knowledge/tools/fetch_sources.py` from four new entries of
`machine-learning/knowledge/sources-manifest.json` (15 sources now; each entry's title and topic words were held against
the document's own pages by `third_party/ai_agent_debugging/scratch/resources-move/pdf_first_page.py`); the texture sets
by `third_party/ai_agent_debugging/harness/five-views/e3-fetch.ps1`, the first one alone as a test.

**Looked for and not downloaded, with the reason:**
- The National Building Code 2016: BIS sells it; the copies found online give no sign that BIS allows them.
- CPWD Specifications 2019: no official link found, and CPWD's own site refuses automated downloads; only uploads on document-sharing sites.
- BIS's handbook SP 41, on BIS's own server: the request is refused (403). The BEE handbook of house designs: the link found answers 404. The URDPFI guidelines: the server did not connect.
- Laurie Baker's booklets (the official site lists them for download) and the Ministry's own copy of Pahal: `lauriebaker.net` and `pmayg.nic.in` do not resolve from this PC.
- No photographed set exists in ambientCG for stucco or render, marble, granite, roofing tiles or smooth steel.

**What people recommend (forum threads and guide pages; Reddit answers 403 to this PC and to the search tool, Twitter
needs a login):** Poly Haven, ShareTextures, cgbookcase, 3DTextures.me and TextureCan for free CC0 textures; Poly Haven,
Kenney and Quaternius for free CC0 model files; FreePBR is not free for commercial use. Nothing was taken from them yet:
no fetch tool exists for them (the resources tool, rule 15), and the resources rules have no place for model files.

**Assumed, for the owner to correct:** where a kind folder already held a set, the new set's folder carries the
catalogue's number (`wood/siding-009`); Pahal went to `documents/house-plans/` and the UK standard to
`building-rules/england/`.

## The owner's request of 2026-11-13, morning: delete the downloaded pictures, `live-verify` and NEXA's logs on C:

The owner, on reading `resources/pictures/materials/concrete/light-gray/maps/`: the names are not meaningful, and the
pictures are "misleading and incorrect"; delete the pictures downloaded from open sources (not the PDFs), delete
`live-verify` "and current also", and NEXA's Unreal log files on C:, permanently, not to the Recycle Bin. Mistake 239.

**Deleted, permanently (counted before, checked gone after):**
- `resources/pictures/materials/`: all 21 ambientCG sets with their zips and `downloads.json`, 252 files, 836 MB.
- `third_party/ai_agent_debugging/scratch/five-views/materials/`: the 69 preview pictures (`thumbs/`, `thumbs2/`, two
  contact sheets); its query answers and lists are kept.
- `third_party/ai_agent_debugging/pictures/live-verify/`: 10,211 files, 4.1 GB. D: had 26 GB free before, 30 GB after.
- On C:, 41 log files, 1.2 MB: `AppData/Local/UnrealEngine/Common/UnrealTrace/Server_*.log`,
  `AppData/Local/UnrealEngine/5.8/Saved/Swarm/SwarmCache/Logs/`, `AppData/Local/CrashReportClient/Saved/Logs/`.

**Kept:** every PDF and document; the owner's own reference pictures and the 39 frames cut from them; the Epic
launcher's own logs (100 MB, not NEXA's); Unreal's lighting cache `AppData/Local/UnrealEngine/5.8/Saved/Swarm/`
(756 MB, a cache, not a log).

**What it changes (read from the code):** with the texture files gone, the app draws each material in its plain colour
(`NexaRenderModel.cpp` line 250 skips a set whose photo is missing), so the reference-3 look is without textures until
new ones are downloaded and named. The reference-look test reads one file from the deleted `live-verify` folder of
2026-11-08 (`qa/tests/prompts/LOOK-REF3-v1.json` line 8), so that test cannot run until it gets its input again.
The test scripts make `live-verify` again on their next run.

**The owner's naming choice:** material and what it is, e.g. `light-gray-concrete-photo.jpg`,
`light-gray-concrete-bumps.jpg`; and "directly you need to work", so every name that did not say what it is was
renamed the same morning, each name read from the file itself (its first page, its title, its address):
- 31 documents, rate books and wage orders, e.g. `uk-ada.pdf` → `england-structure-rules-2013.pdf`, `8393.pdf` →
  `odisha-dearness-allowance-from-2026-10-01.pdf` (a scanned Odia order, read from its page picture), `April-2006.pdf`
  → `central-agriculture-dearness-allowance-from-2026-04-01.pdf` (its old name was wrong);
- 153 saved store pages, now in `saved-store-pages/` as `<store>-<item>.html`; 18 the store refused end in
  `-not-loaded`.
- Every sha256 the same after; record `third_party/ai_agent_debugging/logs/harness/resources-move/rename-record.json`.

**Readers changed, each found and read first:** `fetch_sources.py` names a download by the manifest's new `"file"`
field instead of the id (2 lines; the id stays every document's key, so the 220 rule lines that cite ids, the text files
in `builds/knowledge/document-text/` and `build_pack.py` are unchanged); `sources-manifest.json` (a `"file"` for each
of the 15 sources); `resources/documents/fetched.json` (15 paths); one path line each in
`brief-word-definitions-v1.json` and `places-v1.json`; the 66 `local_file` lines of `norms-and-wages.json`, which still
named the agent's old folder; rule 10 and the example tree of `RESOURCES-FOLDER-RULES.md`; `resources/README.md`.
`extract_text.py` reads the record, so it needed nothing. **Checked:** the 15 documents are where the tools look and the
two data notes point at files that exist (`scratch/resources-move/check_after_rename.py`, 0 problems); the price book
built again is byte for byte `price-book-v1.json`.

## The owner's request of 2026-11-13, morning: "download for wall house building" (one material, to compare)

The owner will download pictures of the same material their own way and compare. 16 photos of house walls, 6 kinds,
from Wikimedia Commons (every photo free to use, with its licence and author; Unsplash, Pixabay and Pexels refuse
automated downloads from this PC, and Google's image page gives no file addresses). Each was picked by eye from the
searches, checked against its own Commons record (a word like "house" is in a name only where the record says it is a
house) and looked at again after download. Places by the resources rules (rule 5 kind, material, style; rule 10 the
name says what it is; rule 11 the angle and light in the name):
in `resources/pictures/parts/walls/`: red-brick/traditional (3), red-brick/modern (3), aac-block/modern (2),
concrete-block/modern (2), painted-plaster/traditional (3), stone-and-timber/traditional (2), rubble-stone/traditional
(1). Sizes: 7 whole originals, 1,600 to 6,000 px wide; 7 at 3,840 px, the largest size
Wikimedia allows for automated downloads (its originals answered "too many requests", wait 600 s, after the first 5).
Record (source page, address, licence, author, size, sha256 of each):
`third_party/ai_agent_debugging/logs/harness/wall-pictures/download-record.json`, until the resources tool writes
`resources/sources.json`. The previews and sheets used to choose were deleted after (270 pictures), and no empty folder
is left. Assumed: the style folders (`traditional` for old or village walls, `modern` for walls being built with today's
blocks and bricks); the close-up of red brick in `resources/pictures/parts/walls/red-brick/modern/` is a wall in Poland of unknown
age.

## The owner's request of 2026-11-14: "same like other remaining material stuff download and placed in the correct location and follow all the rules"

64 photos of the remaining materials and parts, from Wikimedia Commons, the same way as the walls above: every photo
free to use, with its licence and author; each picked by eye from category searches; its own Commons record read
before it was named ("house" is in a name only where the record says it is a house; the material comes from the record
or the picture); downloaded; then opened where it now sits and looked at again against its name. Places by the
resources rules (rule 5 kind, material, style; rule 10 the name says what it is; rule 11 the angle and light in the
name), under `resources/pictures/`:

- roofs, 17, in `resources/pictures/parts/roofs/`: mangalore-clay-tiles/traditional (4), half-round-clay-tiles/traditional
  (2), flat/modern (1), thatch/traditional (3), stone-slabs/traditional (4), corrugated-iron-sheets/traditional (2),
  profiled-steel-sheets/modern (1);
- floors, 11, in `resources/pictures/parts/floors/`: terrazzo/traditional (1), athangudi-tiles/traditional (1),
  wood-boards/modern (1), wood-boards/traditional (1), parquet/modern (1), marble/modern (2), ceramic-tiles/modern (3),
  granite/modern (1); and Kota stone slabs stacked for sale, as a material, in
  `resources/pictures/materials/stone/kota-stone/` (1);
- walls, 5, in `resources/pictures/parts/walls/`: ceramic-tiles/traditional (1), wood-boards/modern (1),
  wood-boards/traditional (3);
- doors, 5, in `resources/pictures/parts/doors/`: wood/modern (1), wood/traditional (3), metal/traditional (1);
- windows, 9, in `resources/pictures/parts/windows/`: wood/modern (2), wood/traditional (4), aluminium/modern (2),
  steel/traditional (1);
- stairs, 4, in `resources/pictures/parts/stairs/`: wood/traditional (2), wood/modern (1), stone/traditional (1);
- railings, 6, in `resources/pictures/parts/railings/`: cast-iron/traditional (1), wrought-iron/traditional (2),
  wood/traditional (1), glass/modern (2);
- outside, 6: `resources/pictures/outside/lawn/grass/` (3), `resources/pictures/outside/paving/concrete-paver-blocks/`
  (1), `resources/pictures/outside/paving/stone/` (1), `resources/pictures/outside/path/flagstone/` (1).

Sizes: 46 whole originals and 18 at 3,840 px wide, the largest standard size; about 192 MB. Record (source page,
address, licence, author, categories, size, sha256 of each):
`third_party/ai_agent_debugging/logs/harness/material-pictures/download-record.json`, until the resources tool writes
`resources/sources.json`. The previews and sheets used to choose and check (800 previews, 43 sheets) were deleted
after; the search answers, the picks and the scripts stay in `third_party/ai_agent_debugging/scratch/material-pictures/`,
and no empty folder is left.

Not found, so not placed (missing, never faked):
- uPVC windows: no photo of one in a house on Commons (one candidate's record said aluminium and vinyl; dropped);
- glass doors and glass sliding doors of a house: only office and university entrances;
- stainless-steel railings, exposed-concrete house walls, stone-cladding house walls: none usable;
- masonry stairs: the one candidate's material is not known from its record or its picture; dropped;
- marble and granite floors in an Indian home: the marble top view names no place, the marble close-up is a clubhouse
  lobby in Hong Kong, the granite floor is in the National Film and Sound Archive, Canberra;
- night photos: none. Each folder's angles, had and missing, are in
  `third_party/ai_agent_debugging/logs/harness/material-pictures/angles-missing.txt`; by day most folders have one or
  two of the six.

Six photos are stored lying on their side with the camera's note to turn them a quarter clockwise (EXIF orientation 6):
`parquet-floor-top-day.jpg`, `marble-floor-top-day.jpg`, `granite-floor-top-day.jpg`,
`himachal-wood-door-front-day.jpg` and both `wood-house-stairs-front-day.jpg`. Windows shows them upright; a reader that
ignores the note sees them on their side (the agent's own check sheet did, until it was made to read the note). The
files are left as Commons has them. To settle in the resources tool: whatever hands a photo to NEXA's picture model
applies the note.

Rules kept: searches one at a time, one every 6.5 s (Wikimedia's limit for a client with no contact address is 10 a
minute; the owner's email is never sent out); files one at a time, 30 s apart, originals or a standard size only;
Wikimedia's three "too many requests, wait 600 s" answers were waited out; nothing overwritten. Not kept: the speed cap
was set at 25.17 Mbps against the rule's 25 (mistake 243; the real speeds were about 16 to 20 Mbps, and the script now
says 23.8), and the rate-limit page was read only after the first refusals (mistake 241). Mistake 242: a
three-statement `python -c`.

Assumed: the style folders (`traditional` for old, village or hand-made things, `modern` for today's materials and new
buildings); "concrete" in `flat-concrete-roof-terrace-top-day.jpg` comes from the picture (its record says only "Roofs
in Tamil Nadu"), and "top" there is a photo taken standing on the roof. Time: started about 12:55 (the first rule page
saved 12:56); the download ran 14:09 to 15:13.

## The owner's request of 2026-11-14, afternoon: the resources tool and `resources/sources.json`, real photos only, and the outside of the house

The owner: "why this thing till yet not written ... whenever anything get download it should all the file"; "make sure
i want real picture, everything should be real ... no cartoon picture, already 3d model picture ... nexa will create
frame look like real"; "yes go download" (the outside of the house, "sky, road, tree, etc.").

1. **The resources tool**, `devops/tools/resources-tool.ps1` (rule 15; beside the project's other PowerShell tools).
   `add` downloads a file into its place and writes its record in the same step: one file at a time, under 23.8 Mbps,
   30 s apart, waiting as long as the site asks, never overwriting, leaving no empty folder. `register` records a file
   another tool put in place. `check` says whether every file has a record, every record has its file with the same
   checksum, no record lacks a field and every folder follows the README's layout; it lists the angles each picture
   folder has and lacks, and the pictures with no camera record. `list` writes `builds/resources/resources-list.md`.
   The layout is read from `resources/README.md` (rule 8). The tool measures by itself: size, sha256, pixels, the turn
   the camera wrote (EXIF orientation), the camera (EXIF make and model) and the colours; a saved page's own title and
   address. Checked with the parser, the script analyser's automatic-variable rule and a case check
   (`third_party/ai_agent_debugging/scratch/resources-tool/check_powershell_script.ps1`): nothing found. Registering all
   351 files again from their own records writes the same `resources/sources.json`, byte for byte.
2. **`resources/sources.json`** (in git, rule 12): 351 records, one line each, sorted by file. The 313 files already
   there were recorded from their older records (the two download records, the documents manifest
   `machine-learning/knowledge/sources-manifest.json` and `resources/documents/fetched.json`, the price research's links
   to its rate books, the move and rename records of 2026-11-13,
   `resources/pictures/buildings/villa/modern/house-3-wood-stone-sunset-pool/parts.json`); a fact that
   no record holds says "not known". What is inside each picture's frame says "not written yet": that step, NEXA's
   picture model run by the tool (rule 15), is not built; the model's first test took 376 to 400 s a picture on this PC.
3. **Real photos only.** The search keeps only photos whose own record names the camera that took them, and each pick
   was looked at by eye. Of the 80 photos of 2026-11-13 and this morning, 70 carry their camera and 10 carry none (they
   look like photos by eye; `check` lists them). The owner's 4 house pictures and the 39 frames cut from house 3 are PNG
   with no camera record; they are left as they are.
4. **The outside of the house: 38 camera photos**, downloaded and recorded by the tool from 16:45 to 17:06, none
   failed, each picked by eye and named from its own record or the photo:
   - sky, 6, in `resources/pictures/outside/sky/` (clear, clouds, overcast, sunset, starry night, evening with town
     lights);
   - roads, 6, in `resources/pictures/outside/roads/`: asphalt (2), concrete (2), dirt (2); a gravel path in
     `resources/pictures/outside/path/gravel/`;
   - ground, 2, in `resources/pictures/outside/ground/`: laterite, pebbles;
   - trees, 6, in `resources/pictures/outside/trees/`: coconut-palm, mango, neem, banyan, false-ashoka, gulmohar;
   - plants, 7, in `resources/pictures/outside/plants/`: bougainvillea (2), potted-plants, hedges (2), rock-banana (2);
   - gates, 3, in `resources/pictures/outside/gates/metal/`; compound walls, 2, in
     `resources/pictures/outside/compound-walls/painted-plaster/`;
   - a footpath in `resources/pictures/outside/footpaths/paver-tiles/`, street lights in
     `resources/pictures/outside/street-lights/`, lit lamp posts in `resources/pictures/outside/lamp-posts/`;
   - hills, 2, in `resources/pictures/outside/hills/`.

   Not found: a common banana plant (only the rock banana of a Kerala garden); a footpath whose material can be read
   (one dropped). Every folder still lacks most angles, and only the sky and lamp-post folders have a night view;
   `check` lists them all. Run log:
   `third_party/ai_agent_debugging/logs/harness/outside-pictures/add-run.log`; check:
   `third_party/ai_agent_debugging/logs/harness/outside-pictures/check.txt`.
5. **`resources/README.md`**: `places\india\` added to the documents' layout (the folder of the 2026-11-13 move), and
   the tool's lines under "How a file is added".
6. Open, for the owner's word: `resources/documents/fetched.json` sits outside the layout (the document fetcher writes it there,
   so `check` reports one problem); the rules file's opening still says the tool and `resources/sources.json` are "not made yet"
   (rule 13: it changes only by the owner's word).

Mistakes 244 to 248 (the outside left off the list; the tool not built before the downloads; a PowerShell name; four
code rules while building the tool; a cache delete wider than meant).

## The owner's request of 2026-11-14, evening: what the written rules decide is done, never asked

The owner, on the three things my hand-over had put "for the owner's word": "whenever thing rules and regulation written
... all the structure already written then why ... again you ask asking me question" (mistake 249). All three are
decided by the written rules, and were done:

1. **The two older records folded into `resources/sources.json` and removed** (`resources/README.md` kept them only until
   the tool wrote `resources/sources.json`):
   - resources/documents/fetched.json (removed): its 15 entries equal what `resources/sources.json` holds (0 differences, checked
     before it was removed). Its readers now use `machine-learning/knowledge/tools/document_records.py`, which reads the
     same facts from `resources/sources.json` through the manifest's ids: `machine-learning/knowledge/tools/extract_text.py`
     and `machine-learning/knowledge/tools/build_pack.py` (the knowledge pack it builds is the same as before, 162 claims
     from 9 sources, apart from its build time; the pack file was put back as it was). Its writer,
     `machine-learning/knowledge/tools/fetch_sources.py`, now hands what it fetches to the tool's `register`; tried on one
     document (`uk-adf1`, the same 879,866 bytes and sha256 as before), recorded with its new fetch time.
   - house 3's parts.json (removed): each of the 39 frames' records now carries its part's name, group and outline in reference
     3's pixels, and reference 3's record the house's outline (39 of 39 equal point for point, checked before it was
     removed). The outlines are marked as traced by the AI agent, as how each frame was made, never as what is inside it.
   - The tool gained `forget`, which takes away the record of a file removed on purpose. The check: 349 files, 349
     records, 0 problems.
2. **The rules file's opening corrected** (`docs/architecture/RESOURCES-FOLDER-RULES.md`): it said the tool and
   `resources/sources.json` were "not made yet"; a row in its change table gives the owner's words and says that no rule
   changed.
3. **NEXA's picture model writes what is inside each frame** (rules 9 and 15): the tool's new `describe` step loads
   Qwen3-VL-8B-Instruct once in llama-server (on this PC only, below normal priority) and asks it, the way the owner
   accepted on 2026-11-12, for the summary, the main thing with its box in percent, every other thing, how they sit
   together, the light, the camera and what is hidden; the record names the model and the date, and a part the model
   left out says "not written yet". Each picture is sent turned as viewers show it and no longer than 1200 px a side.
   Test on two pictures: 270 s and 248 s; it found one fault in my code (a list of things the model gave was stored as
   "not written yet", because PowerShell turns a list of objects into blank text), fixed and tested again (236 s). The
   run over the other 160 pictures started at 18:00 in its own window, about 4.2 minutes a picture: about 11 hours. The
   record is saved after every picture, so a stopped run carries on where it was. Its log:
   `builds/resources/picture-model/describe-run.log`; the model's own answers:
   `builds/resources/picture-model/answers.jsonl`.

   **The run ended on 2026-11-15 at 05:30:53** (the log's last line: "160 picture(s) described"; 11 h 30 min, 181 to
   357 s a picture). All 161 pictures in `resources/sources.json` now hold what NEXA's model wrote (160 from the run, 1
   from the test). 160 have a box for their main thing; the frame
   `resources/pictures/outside/string-lights/part-31-string-lights-on-posts.png` has none (asked to box the main thing it
   had named, the model answered `[]`, "not in the picture"). Three close-ups,
   `resources/pictures/outside/lawn/grass/grass-lawn-close-up-day.jpg`,
   `resources/pictures/parts/floors/marble/modern/marble-floor-top-day.jpg` and
   `resources/pictures/parts/floors/parquet/modern/parquet-floor-top-day.jpg`, have "other things" marked "not written
   yet (the model gave nothing for it)": the model's list of other things was empty. The model server's log has no error
   line. The tool's check after the run: 349 files, 349 records, 0 problems
   (`builds/resources/picture-model/check-after-describe.txt`). Not judged by anyone yet: whether each description is
   right. Two mistakes found at its end: the run's log showed no picture while it ran (250), and I had armed nothing to
   wake me at its end, so the owner told me it had finished, three hours after it did (251; its rule: starting a long run
   and arming its trigger are one step).

## The owner's request of 2026-11-15: the five open points, the plain colours first

The owner: "first fix you have listed 5 point this is the top most priority, most priority is plain colour fix first
... i want real we have everything model now nexa need to use for real photo frame generation and used in 4d ... don't
stop until you fix". The five points were my status answer of that morning. Where each stands (2026-11-15, evening):

**Point 2, the plain colours (the app did not use the photos): the app now draws with surface pictures cut from the
real camera photos. Seen in the app's own pictures at 1200x572 and 1920x1080; not every material has one yet.**

How it works, one way for every material (nothing per material in code):
1. `devops/tools/resources-tool.ps1 surfaces`: for every folder of the picture parts the texture list names
   (`backend/assets/knowledge/vocabulary/textures-v1.json`, its `drawn_from`), the tool measures from each camera
   photo's pixels its largest and its most even squares; NEXA's picture model (Qwen3-VL-8B-Instruct) is shown each cut
   square and says whether it shows only the material, then estimates how wide it is in real life. The first square it
   accepts is laid beside its mirror images, so it repeats with no seam and every pixel is the photo's. The pictures go
   to `builds/resources/surfaces/` (made files live in builds, rule 3), with `builds/resources/surfaces/surfaces.json`
   saying how each was made; the tool then writes the list's `sets`. `resources/sources.json` is not touched (a width
   the model estimated is not a measured size, rule 9).
2. The Studio matches a piece to a set by its layer (`drawn_from`: wall and partition from `parts/walls`, roof from
   `parts/roofs`, a room's floor from `parts/floors`, the ground and the plot from `outside/lawn`, the road from
   `outside/roads`) and its material words (the same words; one holding all of the other's; else the photo's own name
   holding the word). A piece with a finish shade or a paint keeps its own colour and takes the photo's light and dark.
   One function draws it for a piece of the house and for the lawn, the ground and the road
   (`ANexaEntityActor::SurfaceFor`); what the ground and the road are covered with is said in
   `backend/assets/knowledge/vocabulary/look-v1.json`.
3. Checked by the in-engine test `NexaStudio.Experience.P10_44` and by the look journey
   (`qa/tests/prompts/LOOK-REF3-v1.json`), which had lost its input when `live-verify` was deleted on 2026-11-13: the
   answer of 2026-11-08 16:20 was read again from that run's own kept exchanges (6 answers from the cache, 0 from the
   model) and kept as `qa/tests/fixtures/owner-briefs-20261108/owner-brief-46-lakh-live-answer-20261108-1620.json`.

What the app's log says the owner's 46-lakh house shows (journey of 16:40,
`docs/results/acceptance/journeys-20261115-163702/VERDICT.md`: accepted at both sizes): a photo on the plastered walls
and partitions, the wood siding, the concrete roof, the oak and the ceramic floors, the ground, the plot and the road.
Still in flat colour: the ledge stone (no close-up camera photo of it was found on Wikimedia Commons: its stone-veneer
categories hold whole houses), the dark band and the frames (charcoal, white: paints with no photo folder), walnut and
teak doors, glass, the slabs, the structure, furniture, pipes and people (layers drawn from no picture folder).

Seven camera photos were added for it through the tool's `add`, each picked by eye off its search's sheet and named
from its own Commons record (`third_party/ai_agent_debugging/scratch/material-pictures/surface-picks.json`): wood
clapboard siding, a red brick wall, a coursed marble stone wall, an asphalt road surface, short grass, natural oak
floor boards and white octagon ceramic floor tiles. The tool's check after: 356 files, 356 records, 0 problems.

Faults I saw in the app's pictures of 16:40, what was done, and what the pictures of 17:16 show
(`docs/results/acceptance/journeys-20261115-171317/VERDICT.md`, accepted at both sizes; pictures in
`third_party/ai_agent_debugging/pictures/live-verify/accept-look-ref3-owner-brief-1920x1080-20261115-171448/` and
`third_party/ai_agent_debugging/pictures/live-verify/accept-look-ref3-owner-brief-1200x572-20261115-171318/`):
- The lawn drew as stripes to the horizon: its photo was taken at a slant, lighter towards its far end, and a slope
  repeats as bands. The tool now tries a folder's most even photo first (measured), a photo of grass taken from above
  was added, and a cut's slow light-to-dark slope is taken out before it is repeated (the one pixel step that changes a
  photo's values; `builds/resources/surfaces/surfaces.json` records the slope taken out of each). At 17:16 the lawn is
  even grass with no stripes.
- The road's stones drew as large as rubble: the picture model had judged the close-up's width as "a typical road
  width", 3.5 m. The width question now says not to take the size of the whole thing; asked again it gave 1.5 m. At
  17:16 the road reads as a tarred road.
- The siding's planks did not meet from one panel to the next: the picture's start was taken from each panel's foot,
  and the engine's picture runs down from the top. At 17:16 the planks run on across the panels round the windows.
  What still shows: a straight joint every 2.4 m where the photo meets its own mirror image, and each plank draws about
  0.4 m high (the model's width for the photo, 2.4 m for about six planks; real clapboards are narrower).

Known and not yet dealt with: the mirror image shows as X shapes where the cut has a slant (Mangalore tiles, profiled
steel sheet); the ceramic floor's cut includes the floor's border strip; nine materials gave no surface (the picture
model saw something else in every square, or answered "false" naming nothing else: red brick, concrete block, rubble
stone, wood-board walls, corrugated iron, stone slabs, thatch, dirt roads, ceramic wall tiles); the reference's wood
cladding is of upright boards and the photo's boards lie level.

Everything was then run (`third_party/ai_agent_debugging/scratch/real-surfaces/run-all.ps1`, on mains). The first run, at 17:18, stopped at the
Friday chain: native 82 of 82 suites, 0 dependency violations, 56 of 57 in-engine tests - `NexaStudio.Experience.P10_32`
failed (the home was not built at the sizes milestone). The cause was mine (mistake 256): a surface picture on every
piece of every rough sketch NEXA redraws while the model works made the sketch slow enough for the next step to land
before it was drawn. Shown by setting the surface pictures aside for one run (the test passed) and by a log line added
where the milestone build is decided. Fixed: a sketch of an answer still coming keeps its flat colours, as before; the
built home and the draft keep their pictures. P10_32 and P10_44 then passed three times in a row, and the second run
(17:45 to 18:34, log `third_party/ai_agent_debugging/logs/harness/real-surfaces/run-all-20261115-174504.log`), each
step read in its own result:
- the Friday chain PASSED (`logs/build/friday-chain-20261115-174507.md`): 82 of 82 native suites, 158 files with 0
  dependency violations, the Studio built, 57 of 57 in-engine tests;
- the six frozen CLI scripts: asking 72 of 72, check 13 of 13, conversation done, modification 48 of 48, the owner's
  run of 18:51 138 of 138, timeline 48 of 48;
- the app's test cases, 6 of 6 accepted (`docs/results/acceptance/journeys-20261115-175101/VERDICT.md`), the owner's
  brief asked live among them (91 of 91 checks); the reference look 2 of 2
  (`docs/results/acceptance/journeys-20261115-183054/VERDICT.md`);
- NEXA started the owner's way reached its window in 26 s, laid out in 1200x572
  (`third_party/ai_agent_debugging/pictures/owner-launch-real-surfaces-183421.png`: the ground alone, now as grass).

The owner, 2026-11-15, after looking at the before, after and reference frames
(`third_party/ai_agent_debugging/pictures/real-surfaces-2026-11-15/`): "there is some improvment required but not for
now we need to complete all the checkpoints first then comeback to this one". So the look's improvements (the list
above) wait until the checkpoints are worked.

**Point 5, the two knowledge scripts: fixed.** joblib 1.6.0 needs cloudpickle as its own package;
`.tools/py313-knowledge-dl/add-wheel.py` added cloudpickle 3.1.2 (its sha256 checked against PyPI's record) to
`.tools/python-knowledge/site`. `machine-learning/knowledge/tools/build_passages.py` ran (4416 passages, the same
`passages.jsonl` as before); `machine-learning/knowledge/tools/read_requirements.py` starts. Not yet done: one real
`read_requirements.py --part` run with the 7B model.

**Point 4, nobody had judged the 161 descriptions: judged, all 161, by eye** (four reviewers, each picture beside its
description; `third_party/ai_agent_debugging/scratch/real-surfaces/description-review/`): right 31, small faults 113,
wrong 17. The commonest faults: in the marked part pictures the model described the whole house, not the marked part;
my question's sentence about a red tint made it report a tint on ordinary photos; the camera's angle and "not sure" for
a clear daytime. The question was rewritten in the tool (the subject from the picture's own folders, the marking note
only for a record that holds a part outline, fixed words for the camera and the time of day) and `describe -Items`
describes named pictures again.

**Point 4, second round, 2026-11-16: the 19 worst described again and judged again by eye.** NEXA's picture model
described the 19 again (run 11:19 to 12:43, 19 described, the tool's check 0 problems). I held each new description
against its picture (`third_party/ai_agent_debugging/scratch/real-surfaces/nineteen_for_judging.py` prints them; the
pictures are `third_party/ai_agent_debugging/scratch/real-surfaces/description-review/pictures/<number>.jpg`), and
measured each box against the marked part on the picture. Result: **right 6, small faults 12, wrong 1** (the 19 are
the ones picked for a second description after the first round's judging).

| Number | Picture | Verdict | What is right, what is not |
|---|---|---|---|
| 003 | living room through the glass (marked) | RIGHT | box 52.5,55 to 79.4,75.2; the mark measures 52.7,55.6 to 79.2,74.9 |
| 004 | bedroom through the left wing's glass (marked) | SMALL FAULT | box exact; camera said "straight on", the house is seen from a corner |
| 025 | hills in the distance (marked) | SMALL FAULT | "left and right" said rightly, but the box holds only the left piece of the two |
| 028 | lanterns on the deck (marked) | RIGHT | one box round all three groups of lanterns |
| 031 | grass lawn in a park | RIGHT | lawn, hedge, lamp posts, overcast; box 59.2 to 98.5 of the height, the lawn is 60 to 100 |
| 043 | plants and grasses in beds (marked) | SMALL FAULT | box right; "looks" says only "tinted red, varied shapes" - nothing of the plants themselves |
| 058 | sky at sunset (marked) | SMALL FAULT | box and colours right; camera said "straight on" |
| 066 | gulmohar tree in flower | RIGHT | tree, shop with sign, two-wheeler, tent, coconut tree, road - all there |
| 069 | trees: pines and a red maple (marked) | SMALL FAULT | box right; said "left", the trees stand on both sides; camera "straight on" |
| 089 | wood-board floor, close-up | WRONG | the main thing is given as the measuring tape; the floor boards are only under "other things" |
| 090 | cast-iron balcony railing | SMALL FAULT | railing and box right; called "close-up" and "close", it is seen from the street below; "building" twice |
| 100 | underside of the roof's overhang (marked) | SMALL FAULT | the box holds only the right piece of the two; the summary says the red "indicates warm light" (it is the mark) |
| 109 | stone-slab roof, close-up | SMALL FAULT | slabs right; "other things" is "stone slabs; stone slabs"; the wall below is not named |
| 116 | steps up to the entrance (marked) | SMALL FAULT | box exact, "concrete or stone" said as unsure; camera "straight on" |
| 125 | concrete-block wall, seen along it | SMALL FAULT | wall, joints, car, plank, cup all right; camera said "straight on", the wall is seen along its length |
| 152 | two big upper windows (marked) | RIGHT | box 64.4,31.2 to 73.4,43.8; the mark measures 65,31.3 to 73.3,43.7 |
| 153 | small upper window at the right end (marked) | RIGHT | box 79.5,37.7 to 81.7,43.7; the mark measures 79.8,37.7 to 81.3,43 |
| 124 | concrete-block house being built | SMALL FAULT | walls and box right; the red safety posts are called "scaffolding", the empty openings "windows" |
| 159 | Chettinad wood window | SMALL FAULT | two windows described rightly; the box holds only the left one |

What the second round shows, as facts: (1) the first round's main fault is gone - in all 11 marked pictures the model
now describes the marked part, and 9 of the 11 boxes sit on the mark within one or two hundredths; (2) a thing in two
separate pieces gets a box round one piece only (025, 100, 159); (3) the camera's angle is not reliable - the same
house picture is "from a corner" in 6 descriptions and "straight on" in 5; (4) in the marked pictures "red tint" is
still written as part of how the thing looks (true of the picture, not of the thing); (5) on a plain photo the model
takes the most eye-catching object as the main thing (the tape on the floor), not the thing its folder names.
Nothing was changed for these; they are small and wait with the other improvements.

**Point 1, the brief asked live (NEXA asked four questions): not fixed.** The facts are collected (the refusal's
words, the four questions, the run's ten exchanges in `logs/runs/20261113-005947/transcripts/`). In the run of
17:51 the same brief, asked live, was accepted (91 of 91 checks: NEXA proposed the house and asked nothing it should
not). Nothing was changed for it: the local model's answer differs from run to run, so the fault of 2026-11-13 can
come back, and its cause is still to be reproduced from that run's kept exchanges and fixed.

**Point 3, gaps in the photos: partly done.** Seven photos were added on 2026-11-15 (above). On 2026-11-16, 7 of the 10
photos with no camera record were replaced by a photo of the same kind and view whose Commons record names its camera,
each picked by eye off its search's sheet, named from its own record, downloaded by the tool's `add` and looked at:
Kota stone, a terrazzo floor, stone stairs, a red brick wall, a stone-and-timber wall (close-up and front) and a wall
of wood boards (`third_party/ai_agent_debugging/scratch/material-pictures/camera-replacement-picks.json` and
`third_party/ai_agent_debugging/scratch/material-pictures/camera-replacement-picks-2.json`). The seven they replace
were moved to the Recycle Bin of D: and their records taken away by the tool's `forget`; none was used by a surface.
The tool's check after: 356 files, 356 records, 0 problems. Still with no camera record, because no camera photo of the
kind was found on Wikimedia Commons in two rounds of searches: a modern ceramic tile floor (close-up), a granite floor
(from above) and a steel window (front). Not started: the missing angles (98 folders lack most of them) and the night
photos (Commons has almost none of a house's parts at night).

Mistakes found while doing it: 252 to 257 (`docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`).

**The owner's PC crashed and restarted at 18:37, and the cause was a job I started (mistake 257).** At 18:36 I started
the picture model on two pictures (the test for point 4) without reading the free memory; the model's files are 6.2 GB
and about 4 to 6.5 GB was free. The System log: the disk stopped answering twice (stornvme, event 129), then bugcheck
0x1A, 0x6001, status 0xC0000185. The owner: "debug this and next time don't repeat this mistake". Nothing of the project
was lost (the run had written nothing; `resources/sources.json` has the checksum of the copy made before it). Two checks
now refuse a heavy job when the memory it needs is not free, both tried with 3.5 GB free: the resources tool before it
starts the picture model (`devops/tools/resources-tool.ps1`), and a hook of the assistant tool before any command of the agent
that would start the language model, the app or a Studio build
(`third_party/ai_agent_debugging/harness/heavy-job-memory-guard.py`). With the programs open that evening (VS Code
4.6 GB, ChatGPT 1.5 GB, Edge, Teams) about 3.5 GB was free, so points 1, 4 and 5, which each need a model, wait until
6 to 8 GB is free.

## Preparatory work outside the checkpoint's order (2026-11-16): the knowledge foundation and the reading tool

**What it is, and what it is not.** Work done at the owner's rulings of 2026-11-16, outside the checkpoint's order. It
prepares checkpoint item 1d, its second and third lines (statements from the documents, each with its source and page;
rules, product details, design examples and reviews kept apart). **It does not complete 1d or any line of it**: 1d
stays "Not started" in the table above. NEXA does not read any of it while it runs. It is kept as it is: not deleted,
reverted or rewritten.

How it came about, in the owner's documents:
- `docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md`: the owner's requirements of 2026-11-16 (the knowledge
  foundation first; Requirement 13 approved the reading tool's corrections in eight stages, each reported before the
  next).
- `docs/baseline/KNOWLEDGE-FOUNDATION-AUDIT-2026-11-16.md` and `docs/baseline/KNOWLEDGE-DOMAIN-MAP-2026-11-16.md`: the
  audit of what NEXA knows, and the 16 knowledge domains.
- `docs/roadmap/KNOWLEDGE-READING-TOOL-CORRECTION-PROPOSAL-2026-11-16.md` and
  `docs/roadmap/KNOWLEDGE-READING-TOOL-TARGETED-CORRECTIONS-2026-11-16.md`: the reading tool's correction and its stages.

The reading tool's eight stages (each stage's changes, tests, evidence and checksums:
`docs/baseline/READING-TOOL-CORRECTIONS-STATUS-2026-11-16.md`):

| Stage | Status | What it made |
|---|---|---|
| 1. Structure tree | Done 2026-11-16 | one tree per document, 54 documents, 52,326 sentences, every character in exactly one unit; 28 tests |
| 2. Knowledge classification | Done 2026-11-16 | for every sentence its provision type, its role and its legal status kept apart, with each document's own drafting conventions; 45 tests |
| 3. Evidence attachment | Done 2026-11-16 | 43,468 claims and 24,703 qualifiers, each with its role, target and status; 43 tests |
| 4. Tables and cell-level ground truth | Done 2026-11-16 | 864 tables from 36 PDF documents, the printed cells kept apart from their reading; on 7 real tables 218 of 220 expected cells exact; 35 tests |
| 5. Pointer-based extraction, verification and performance logging | **Paused**, not begun | |
| 6 to 8 | Not started | |

Kept with it: the snapshots `builds/knowledge/snapshots/correction-stages-1-and-2-approved-2026-11-16/` and
`builds/knowledge/snapshots/correction-stage-3-approved-2026-11-16/`, stage 4's checksums in
`builds/knowledge/tables/STAGE-4-CHECKSUMS.json`. Open, found by stage 4: stage 3's claims inside tables are not
reliable as they stand (825 sentences in short table cells, 813 claims, often a table's row read across its cells as one
sentence).

**The owner's decision of 2026-11-16, about 20:50: pause the reading tool's stages and return to the checkpoint's
order.**
1. Stage 0 stays pending until the owner says its review is closed; it is not assumed.
2. Then 1a, what a home contains, with the part and material classification. Its scope is proposed
   (`docs/roadmap/CHECKPOINT-1A-SCOPE-PROPOSAL-2026-11-16.md`) and waits for the owner's review before any work.
3. The reading tool's eight stages and their work stay as they are; stage 5 stays paused.
4. After 1a is reviewed and approved, 1d: the reading tool's work is aligned with the approved part and material
   classification.
5. The checkpoint's order is kept: no jump to Stages 2 to 6.
6. No change to building generation or to NEXA's behaviour while it runs, and nothing of Problems 2 and 3, without the
   owner's separate approval.

## Changes made to the project while working this checkpoint

| When | File | Why |
|---|---|---|
| 2026-11-11 | `docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md` | the checkpoint, saved at the owner's request |
| 2026-11-11 | `docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md` | this status file, at the owner's request |
| 2026-11-11 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 218 to 226 recorded |
| 2026-11-11 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` | Stage 0's list |
| 2026-11-11 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md`, this file | after the owner's review: the problem statement, part E (outside the folder), the wrong dimension word and NEXA-3's assets corrected |
| 2026-11-11 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 227 to 229 recorded |
| 2026-11-11 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 230 and 231 recorded, while moving the model (in the owner's commit `221fe0b`) |
| 2026-11-12 | `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` | mistakes 232 to 234 recorded (this row first said "230 to 233": mistake 234) |
| 2026-11-12 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` | one resource added, the picture-reading model (section 1e, row B14), and a pointer from 1e to the owner's folder rules |
| 2026-11-12 | `docs/architecture/RESOURCES-FOLDER-RULES.md` | the owner's ruling on the picture model written in (rules 9 and 15, the change table): what is inside a frame is written by NEXA's own picture-reading model, never by the AI agent or a paid service |
| 2026-11-12 | `docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md` | laid out by checkpoint item at the owner's request (the old part D folded into it); A1 updated for the move |
| 2026-11-12 | `machine-learning/toolchain/models/qwen3-vl-8b-instruct/` (git-ignored) | the owner approved a free picture-reading model so NEXA can describe what is inside a picture (no agent, no paid service): Qwen3-VL-8B-Instruct, Apache-2.0, from Qwen's own page; both files (5.03 GB model, 1.16 GB picture part) match the published SHA-256 (`third_party/ai_agent_debugging/scratch/vision-model/download-result.json`). First timed test on 3 of the owner's house pictures (11:55 to 12:15, `third_party/ai_agent_debugging/scratch/vision-model/describe-test-20261112-115528/`): 400, 389 and 376 s a picture with 2.4 GB of memory free. Held against the pictures by eye: layout, materials, colours and light mostly right; wrong on house 3's board direction (said horizontal, they are vertical), its rail (said glass, it is metal), a person upstairs who is not there, and the person's posture; all three answers cut off at the 1,024-piece limit; the program's own warning asks for at least 1,024 image tokens for placing things. To set in the resources tool: a longer answer limit, `--image-min-tokens 1024`, descriptions marked as the model's, colours measured from the pixels |
| 2026-11-12 | `third_party/ai_agent_debugging/scratch/vision-model/ground-per-thing.ps1`, `third_party/ai_agent_debugging/scratch/vision-model/draw-boxes.ps1` (git-ignored) | the owner asked for one comparison frame of house 3: a box and a tag on every thing the model named, all from the model, nothing by hand. Try 1 (all boxes in one answer, `third_party/ai_agent_debugging/scratch/vision-model/ground-test-20261112-200628/answer.txt`): the model repeated the same 8 boxes, all tagged "Main House Structure", until the limit; its boxes do land on the right places on Qwen3-VL's 0..1000 scale. Try 2: the model lists the things in its own description (40), then one question per thing with the picture: 55 boxes, 6 things with no box, 17 min in all, about 15 s a question once the picture was read (the server reuses the picture's part of the prompt). Frame: `third_party/ai_agent_debugging/scratch/vision-model/ground-per-thing-20261112-203015/comparison-frame.png`; the model's answers: `third_party/ai_agent_debugging/scratch/vision-model/ground-per-thing-20261112-203015/answers.jsonl`, `third_party/ai_agent_debugging/scratch/vision-model/ground-per-thing-20261112-203015/boxes.json`. The owner checked the frame (2026-11-12): "good model is working fine" |
| 2026-11-12 | `docs/architecture/RESOURCES-FOLDER-RULES.md` | the owner approved one resources folder and its layout (kind, then material or type, then style; buildings by type); the 13 rules with their reasons are saved so the format does not drift. The folder is not made yet and nothing is moved. Open: whether the owner's own pictures go into git |
| 2026-11-13 | the 21 files named in step 5 of "The owner's request of 2026-11-13" above (by `git status`: 6 data files, 8 of the document reader, 5 agent scripts, the price-list script and `.gitignore`), `resources/README.md`, `docs/architecture/RESOURCES-FOLDER-RULES.md`, `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 235 and 236) | the owner: "okay good now move it". The Stage 0 resources moved into `resources/` and every path that named the old places updated; the whole account, with what was assumed, is in that section |
| 2026-11-13 | `resources/README.md` (new), `docs/architecture/RESOURCES-FOLDER-RULES.md`, `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md` | the owner: "good now create folder, and make sure whenever in future any data, picture we download or make ... we are going to follow this structure"; "blindly we can not store any other place". The folder `resources/` made with its README only (inner folders come with their first file, rule 7). The owner's word written into rule 1 and the change table of the rules file, and one line for the folder into the directory contract. Not done: the files NEXA already has are not moved (the rules file's two lists); `sources.json` is not made (only the resources tool writes it, and the tool is not written); the `.gitignore` line for the folder waits for the owner's ruling on their own pictures |
| 2026-11-11 | `machine-learning/models/include/nexa/models/llama_cpp_config.hpp`, `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaComposition.h`, `machine-learning/knowledge/tools/read_requirements.py`, `machine-learning/language/tools/eval_base_model.py`, `machine-learning/tools/grammar-probe.py`, `machine-learning/tools/local-model-bench.py`, `machine-learning/models/CMakeLists.txt` (comment), `third_party/ai_agent_debugging/harness/model-thread-bench.ps1`, the parent `.gitignore`, `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md`, `qa/tools/check-dependencies.ps1` (after mistake 231) | the model moved into `machine-learning/toolchain`, at the owner's request |
| 2026-11-14 | 64 photos under `resources/pictures/` (listed in "The owner's request of 2026-11-14" above), `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 241 to 243) | the owner: "same like other remaining material stuff download and placed in the correct location and follow all the rules" |
| 2026-11-14 | `devops/tools/resources-tool.ps1` (new), `resources/sources.json` (new, 351 records), `resources/README.md`, 38 photos under `resources/pictures/outside/`, `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 244 to 248) | the owner: "why this thing till yet not written ... whenever anything get download it should all the file"; "everything should be real"; "yes go download" (listed in "The owner's request of 2026-11-14, afternoon" above) |
| 2026-11-14 | `devops/tools/resources-tool.ps1` (`forget`, `describe`), `resources/sources.json`, `resources/README.md`, `machine-learning/knowledge/tools/document_records.py` (new), `machine-learning/knowledge/tools/fetch_sources.py`, `machine-learning/knowledge/tools/extract_text.py`, `machine-learning/knowledge/tools/build_pack.py`, `machine-learning/knowledge/README.md`, `docs/architecture/RESOURCES-FOLDER-RULES.md` (opening and change table), `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistake 249); removed: resources/documents/fetched.json and house 3's parts.json | the owner: "all the structure already written then why ... again you ask asking me question" (listed in "The owner's request of 2026-11-14, evening" above) |
| 2026-11-15 | `resources/sources.json` (what is inside the frame of 160 pictures, written by NEXA's picture model through the resources tool's `describe`), `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 250 and 251, and item 6 of its check before a hand-over), `third_party/ai_agent_debugging/harness/launch-trigger-reminder.py` (new: a hook of the assistant tool that reminds the agent to arm the trigger the moment a command starts a process without waiting for it; registered in the assistant tool's own settings file on D:, outside the project) | the picture-description run of 2026-11-14 ended at 05:30; the owner: "it is completed but you did not get trigger for that completion next time this mistake should not be happened" (step 3 of "The owner's request of 2026-11-14, evening" above) |
| 2026-11-15 | Product code: `devops/tools/resources-tool.ps1` (`surfaces`, `describe -Items`, the describe question), `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaRenderModel.h` and `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaRenderModel.cpp` (a piece's picture word, the sets' part and name, the matching), `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaEntityActor.h` and `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaEntityActor.cpp` (`SurfaceFor`, a flat picture for missing bumps, flat-lying pieces), `frontend/studio/Source/NexaStudio/NexaStudioGameMode.h` and `frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp` (the ground, the plot and the road take a surface). Product data: `backend/assets/knowledge/vocabulary/textures-v1.json` (header rewritten; its sets written by the tool), `backend/assets/knowledge/vocabulary/look-v1.json` (`covered_with` for the ground, the plot and the road). Tests: `frontend/studio/Source/NexaStudio/Tests/NexaExperienceTests.cpp` (P10_44), `qa/tests/prompts/LOOK-REF3-v1.json` (its input), `qa/tests/fixtures/owner-briefs-20261108/owner-brief-46-lakh-live-answer-20261108-1620.json` (new). Resources: 7 photos and their records in `resources/sources.json`. Tools kept out of git: cloudpickle 3.1.2 in `.tools/python-knowledge/site`. `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` (a sketch keeps its flat colours; a log line where the milestone build is decided). `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 252 to 256) | the owner: "first fix you have listed 5 point ... most priority is plain colour fix first" ("The owner's request of 2026-11-15" above) |
| 2026-11-16 | the knowledge foundation and the reading tool: the documents collected (listed in `docs/baseline/KNOWLEDGE-FOUNDATION-AUDIT-2026-11-16.md`), the reading tool's stages 1 to 4 (their files listed stage by stage in `docs/baseline/READING-TOOL-CORRECTIONS-STATUS-2026-11-16.md`), `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistakes 262 to 291; 258 to 261 of the same morning are about how jobs are run) | the owner's rulings of 2026-11-16 (the knowledge foundation first; Requirement 13): preparatory work, not checkpoint completion ("Preparatory work outside the checkpoint's order" above) |
| 2026-11-16 | this file (the stage table's rows 1a and 1d; the section "Preparatory work outside the checkpoint's order"), `docs/roadmap/CHECKPOINT-1A-SCOPE-PROPOSAL-2026-11-16.md` (new), `docs/baseline/READING-TOOL-CORRECTIONS-STATUS-2026-11-16.md` (its table: stage 4 kept as preparatory work, stage 5 paused), `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (mistake 292) | the owner's decision of 2026-11-16, about 20:50: pause the reading tool and return to the checkpoint's order |

No product code, data or test was changed by Stage 0. Product code, data and tests were changed for the owner's request
of 2026-11-15 (the row above; run through everything at 17:45, all passed). Product code was changed for the owner's request to bring the
model into NEXA-4 (the row above), and is held against the baseline by step 6 of that request.
