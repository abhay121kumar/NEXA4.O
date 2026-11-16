# Stage 0: what NEXA-4 has, uses and lacks (2026-11-11)

**Problem.** NEXA builds badly because it decides without the resources it needs, and nobody knew what the project
already holds. Stage 0 lists it before anything new is collected.

**How to read this.** For each item of the checkpoint (`docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md`)
there are three short lists:
- **Have, used:** NEXA reads it today. Keep it and build on it.
- **Have, not used:** it is on the machine but NEXA does not read it. Put it to use in that stage.
- **Missing:** it is not on the machine. Get it in that stage.

The code in brackets (A1, B6 ...) points to the details at the end: where the thing is and what reads it. When a stage
starts, its list here is its starting point, and it is closed one line at a time.

## 1a. What a home contains

**Have, used**
- 72 "a house has this part" statements from Wikidata, and 12 definitions of how spaces relate (A2)
- The words of a brief: room names, BHK, plot, budget (A4)
- Least room areas, copied from NEXA-3's table, still marked "to be checked" (A16)

**Have, not used**
- 20 parts read from the building documents: door, walls, roof, stairs, rooms and others (B3)
- A newer rule pack with the rooms, 162 statements, built but never switched on (B2)

**Missing**
- One catalogue of everything a home contains (parts, materials, equipment and fittings, outdoor), each with what it is
  made of and what it connects to
- The window: none of the 20 parts read from the documents is a window

## 1b. Shopping: every material from Indian stores

**Have, used**
- The price list: 37 items, one product type each, 254 store offers read on one day (2026-11-08); 31 kinds of work with
  CPWD 2023 quantities; 6 Odisha wages (A11)

**Have, not used**
- The research behind it: 11 official rate PDFs and store research covering 53 items; the price list holds 37 (B5)

**Missing**
- Every other material and product
- Several products for each material (for example aluminium, uPVC or wood window frames)
- Any price for steel
- The database the offers are kept in

## 1c. One card per material

**Have, used**
- Colours for 17 finishes (A5), textures for 2 materials (A6), store items for 37 (A11): three files, each for its own job

**Have, not used**
- 12 more texture sets, 3 of them real photos: Bricks104, Ground109, PaintedPlaster017 (B6)

**Missing**
- The card itself: grade, sizes sold, how it is counted, its photo set and real size, its reference pictures, its offers
- What people say about each material: no reviews on the machine

## 1d. The reference library

**Have, used**
- 71 statements read from the documents: 44 from England's rules, 16 from India's Model Building Bye-Laws, 11 from two
  old books. None sets a size for a house in India (A3)

**Have, not used**
- 9 rule PDFs and 2 old books, as text page by page with a search index (B1). India's window rule (Bye-Laws pages
  84-85) is in them and never reached NEXA
- The 162-statement pack (B2)
- 2 official cost PDFs, read only by hand into the cost table (B4)

**Missing**
- The National Building Code and the IS codes
- Indian house plans and sizes, and architects' examples
- Product catalogues and people's reviews
- The statements organised by material and by part

## 1e. The picture library

**Have, used**
- 2 texture sets, both computer-made, not photos (A6)
- 3 Unreal surface materials: flat colour, glass, texture (A14)

**Have, not used**
- 12 more texture sets, 3 of them photos (B6)
- Your 4 reference pictures (B7) and the 39 part frames of reference 3 (B8)
- Unreal's architecture template, with sun and sky (B10)
- A picture-reading model, Qwen3-VL-8B-Instruct, on the machine since 2026-11-12: it writes what is inside a picture
  and gives a box for each thing; nothing in NEXA reads it yet (B14)

**Missing**
- The folders thing → material → style, each with 6 angles by day and at night, and an information file per picture
  (since 2026-11-12 the owner's rules fix the layout, `docs/architecture/RESOURCES-FOLDER-RULES.md`: one resources
  folder and one central record in place of a file per picture; the folder is not made yet)
- A photographed set for every material
- Model files of furniture, fittings, plants and trees: NEXA-4 has none

## 2. The prompt and the database

**Have, used**
- The model's remembered answers: 282 files; the same request is answered from them (A13)
- What NEXA learned on this machine: taught words, brief words, room shares (A12)
- The local language model, now inside NEXA-4 (A1)
- Styles; the reference look is the default (A8)

**Have, not used**
- Language-model track data, 111 files (B11)

**Missing**
- The database: prompts, conversations, prices, material cards, decisions
- A default home stored in it

## 3. Deciding

**Have, used**
- Sizes from the documents: only England's rules apply; India's are skipped as a model law (A3)
- Least room areas (A16); India's 36 states and union territories (A9)

**Have, not used**
- India's window rule (B1) and the 162 statements (B2)

**Missing**
- Indian sources for size, count and place (the National Building Code)

## 4. Build and draw

**Have, used**
- The light, sky and ground around the house (A7); Unreal surface materials (A14)

**Have, not used**
- Unreal's architecture template (B10); 12 texture sets (B6); the reference pictures (B7, B8)

**Missing**
- Model files to draw doors, windows, equipment, furniture and plants as things people recognise
- A photo set at real size for every material

## 5. Quantities and prices

**Have, used**
- The price list, with CPWD 2023 quantities for 31 kinds of work (A11); cost per floor area (A10)

**Have, not used**
- CPWD's Analysis of Rates 2023 (both volumes) and 36 quantity norms from the research (B5)

**Missing**
- A price for steel
- A counting rule for every material, down to the brick, beyond the 31 kinds of work

## 6. Check in the app

**Have, used**
- The one test script and its two case files (`qa/tools/nexa-test-cases.ps1`, `qa/tests/prompts/ACCEPTANCE-JOURNEYS-v1.json`,
  `qa/tests/prompts/LOOK-REF3-v1.json`); saved model answers for the tests (B12)

**Missing**
- The script's own default case file, qa/tests/prompts/NEXA-TEST-CASES-v1.json, does not exist: the script runs only
  when a case file is named
- Reference pictures from every angle, by day and at night, to compare with (they come from 1e)

## Outside the NEXA-4 folder

- The model was in NEXA-3: moved into NEXA-4 on 2026-11-11. Closed (E1)
- `D:\nexa-scratch`: an old copy of one tool, used by nothing (E3)
- `D:\nexa4-heldout`: used only by old experiments, not by the app (E4)

---

# Details, for checking

**How it was made.** The D: and E: drives were scanned whole by
`third_party/ai_agent_debugging/scratch/stage0/scan_resources.py` (names and sizes only; both drives finished, 24 s), the
results grouped by folder (`third_party/ai_agent_debugging/scratch/stage0/summarize.py`), every model file (`.obj`,
`.fbx`, `.gltf`, `.glb` and the like) checked by its first bytes (`third_party/ai_agent_debugging/scratch/stage0/model_files.py`), and the counts below read from the files
themselves (`third_party/ai_agent_debugging/scratch/stage0/facts.py`,
`third_party/ai_agent_debugging/scratch/stage0/price_docs.py`). Every reader was found in the code by search.
Paths inside the project are written from `nexa4d/`; paths outside it are written in full.

**Not searched for building resources:** the C: drive. The owner's drive rule keeps the agent's work on D:, and the
owner's own files on C: are not opened without the owner's word (on 2026-11-11 C: was read only for disk space, at the
owner's request).

## A. What NEXA uses while it runs

| # | Resource | Where | Read by | What is in it |
|---|---|---|---|---|
| A1 | The language model and its server | `machine-learning/toolchain/models/` (the 7B the app uses, 4.36 GB, and a 3B the model tools use) and `machine-learning/toolchain/llama.cpp/` (`llama-server.exe` and its library files); kept out of git | `machine-learning/models/include/nexa/models/llama_cpp_config.hpp:78-86` | the model that reads a person's request. Until 2026-11-11 it lived in NEXA-3's folder; moved into NEXA-4 that day (part E) |
| A2 | What a house is made of (part names) | `backend/assets/knowledge/dwelling-candidates-20260913/` | `backend/libs/knowledge/include/nexa/knowledge/pack_location.hpp:27`; offered to the model in `backend/libs/application/include/nexa/application/nexa_application.hpp:219-251` | 72 "a house has this part" statements from Wikidata (2026-09-13) and 12 definitions of how spaces relate (BOT vocabulary) |
| A3 | What the building documents say | `backend/assets/knowledge/requirements/requirements-from-documents-v1.json` | `pack_location.hpp:101`, checked in `backend/libs/application/include/nexa/application/sourced_sizes.hpp` | 71 statements read on 2026-10-22: 44 from England's rules, 16 from India's Model Building Bye-Laws, 11 from two old books. None sets a size for a house in India: the Indian document is a model law, so NEXA skips it (`sourced_sizes.hpp:150-153`) |
| A4 | The words of a brief | `backend/assets/knowledge/vocabulary/brief-vocabulary-v1.json`, `backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json` | `backend/libs/application/include/nexa/application/brief.hpp` | room names, BHK, plot, budget words, with sources |
| A5 | Colours of materials | `backend/assets/knowledge/vocabulary/finishes-v1.json` | `backend/libs/creation/include/nexa/creation/templates.hpp:74` | 17 finishes (a flat colour each); sources: the owner's references, IS 654:2023, an Asian Paints guide, NEXA's own choices, NEXA-3's viewer |
| A6 | Textures of materials | `backend/assets/knowledge/vocabulary/textures-v1.json`, pictures in `third_party/ai_agent_debugging/scratch/five-views/materials/` | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaRenderModel.cpp:219-242` | 2 sets: Bricks034 (drawn as "ledge stone") and WoodSiding004. Both are made by a computer program ("PBRProcedural" in ambientCG's own record), not photographed. The app reads them from the agent's scratch folder (`textures-v1.json:5`) |
| A7 | The light and the ground around the house | `backend/assets/knowledge/vocabulary/look-v1.json` | `frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp:558` | times of day, sun, sky, lawn; numbers copied from NEXA-3's viewer |
| A8 | Styles | `backend/assets/knowledge/vocabulary/styles-v1.json` | `backend/libs/planning/include/nexa/planning/styles.hpp` | roof form, openings, which material words each style uses; the reference look is the default |
| A9 | Places | `backend/assets/knowledge/vocabulary/places-v1.json` | `backend/libs/application/include/nexa/application/place.hpp` | India's 36 states and union territories |
| A10 | Rough cost per floor area | `backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json` | `backend/libs/revision/include/nexa/revision/cost_estimate.hpp` | Odisha's uniform plinth-area rate (30 Jan 2024) and a UP office memorandum of 2023 adopting CPWD Delhi's Schedule of Rates |
| A11 | The price list | `backend/assets/knowledge/vocabulary/price-book-v1.json` | `backend/libs/revision/include/nexa/revision/bill_of_materials.hpp:115` | 31 kinds of work with CPWD 2023 quantities, 37 items, 254 store offers read on 2026-11-08, 6 wages of Odisha. Steel has no offer at all. One product type per item |
| A12 | What NEXA learned on this machine | `builds/learning/` (taught-words, brief-words, layout-model, ask-decider) and `backend/assets/learning/` | `backend/libs/application/include/nexa/application/sentence_reading.hpp:127`, `brief.hpp:313`, `backend/libs/application/include/nexa/application/layout_learning.hpp:147`, `backend/libs/application/include/nexa/application/ask_decider.hpp:82` | words taught, words of briefs, room-share model, ask-or-act parameters |
| A13 | The model's remembered answers | `builds/cache/answers/` (282 files) | `backend/libs/application/include/nexa/application/answer_cache.hpp:73-80` | what the model said for an exact request, reused next time |
| A14 | Unreal surface materials | `frontend/rendering/unreal/NexaProjection/Content/` (M_NexaSurface, M_NexaGlass, M_NexaTextured) | `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaEntityActor.cpp:44` | how a piece is painted: flat colour, see-through glass, or a texture |
| A15 | Sample worlds | `backend/assets/fixtures/v1/` (piston, room, skeleton, stool) | `NexaStudioGameMode.cpp:1136` and the tests | worlds the app and tests open |
| A16 | Least room areas | written in code: `backend/libs/planning/include/nexa/planning/vocabulary.hpp:211`, `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp:245` | the layout | "NBC 2016 Part 4 cl. 5.4" areas as NEXA-3's table carries them (`D:\personal project\NEXA-3\engine\nexa3\checks.py`), marked "to be checked against the BIS text". The National Building Code itself is not on the machine |

## B. On the machine, but NEXA does not use it while it runs

| # | Resource | Where | What it is | How it is used today |
|---|---|---|---|---|
| B1 | Building-rule PDFs | `builds/knowledge-sources/` (9 PDFs and 2 books as text, their text by page, passages, a word-match index) | 8 of England's Approved Documents (A, B, F1, J, K, L1, M1, O), India's Model Building Bye-Laws 2016, and two old books (Vitruvius; Downing) | read once on 2026-10-22 by `machine-learning/knowledge/tools/` into the 71 statements of A3. The Indian window rule (pages 84-85: windows at least 1/10 to 1/6 of the floor by climate; no part of a room more than 7.5 m from one) never reached NEXA |
| B2 | A newer rules pack | `builds/knowledge/packs/requirements-from-documents-v1.json` | 162 statements (2026-10-30), the rooms included | built, never shipped: NEXA still reads the 71 of A3 |
| B3 | Readings per part | `builds/knowledge/requirements/` | 20 parts read by NEXA's model (door, walls, roof, stairs, rooms ...); no window | inputs of B2 |
| B4 | Official cost PDFs | `builds/knowledge/costs/` (2 PDFs, page pictures, text) | UP PWD/CPWD plinth-area rates 2023; Odisha plinth-area rate, 30 Jan 2024 | typed by hand into A10 |
| B5 | Price research | `third_party/ai_agent_debugging/scratch/prices/` | 11 PDFs (CPWD Analysis of Rates for Delhi 2023, both volumes; Arunachal Pradesh analysis of rates 2021 and schedule of rates 2023; a Schedule of Rates 2022; 6 wage notifications of Odisha and of the Centre), their text (992 pages of the CPWD volume 1), store research (15 structure items, 17 finishes and openings, 21 services and furniture; 36 norms, 30 wages), the scripts | made A11 through `third_party/ai_agent_debugging/scratch/prices/build-price-book.py`, which is not in git |
| B6 | ambientCG texture sets | `third_party/ai_agent_debugging/scratch/five-views/materials/` | 14 sets, by ambientCG's own record (`creationMethod`). Photographed ("PBRPhotogrammetry"): Bricks104, Ground109, PaintedPlaster017. "PBRApproximated": Concrete034. Made by a program ("PBRProcedural"): Bricks034, Bricks109A, Grass005, Metal049A, PavingStones128, Plaster001, RoofingTiles012A, Tiles143, WoodFloor051, WoodSiding004. Also 29 saved catalogue answers (143 sets listed) | 2 of the 14 used (A6) |
| B7 | The owner's 4 reference pictures | `third_party/ai_agent_debugging/scratch/five-views/references/` | reference 3 is the house to build | named as the source of A5 and A7; not read by the app |
| B8 | Reference 3 divided into 39 parts | `third_party/ai_agent_debugging/pictures/modern-house-design/parts/` (39 frames and `third_party/ai_agent_debugging/pictures/modern-house-design/parts/parts.json`) | each part's own area marked; approved by the owner on 2026-11-08 | not read by the app |
| B9 | NEXA-3's assets (Poly Haven, CC0, `D:\personal project\NEXA-3\web\assets\LICENSES.txt`) | `D:\personal project\NEXA-3\web\assets\` | 8 texture sets (plastered wall, beige wall, marble, asphalt, leafy grass, concrete wall, dark wood, brick pavement), 2 skies (dawn, sunset), 1 model of a potted plant. How each texture was made is not recorded on the machine | **not NEXA-4's.** The owner, 2026-11-11: "NEXA-4 is my product ... NEXA-3 ... this are not my project". Listed only so nothing is missed; not a resource for Stage 1 |
| B10 | Unreal Engine 5.8 | `E:\dekstop application\software\UE_5.8\` | the architecture template `TP_AEC_ArchvisBP` (outside and inside levels, sun-and-sky for the equinox and both solstices, a hidden-line look); engine sample meshes (a sports car, demo shapes). No Starter Content pack is installed (`FeaturePacks` holds 9 game templates only) | the engine NEXA runs on; none of this content is used |
| B11 | Language-model track data | `machine-learning/language/data/` (111 files) | examples for a future NEXA language model | not read by the app (its README says so) |
| B12 | Test fixtures | `qa/tests/fixtures/` (148 files) | saved model answers and worlds | read by the tests only |
| B13 | Tools that read PDFs | `D:\personal project\NEXA-4\.tools\` (python-embed, pymupdf, pypdf, python-knowledge) | Python and the libraries that read PDFs and build the word-match index | used by the B1 pipeline |
| B14 | The picture-reading model (added to this list on 2026-11-12, the day it arrived) | `machine-learning/toolchain/models/qwen3-vl-8b-instruct/` (2 files, 5.03 GB and 1.16 GB; kept out of git); run by `machine-learning/toolchain/llama.cpp/llama-mtmd-cli.exe` or `machine-learning/toolchain/llama.cpp/llama-server.exe` | Qwen3-VL-8B-Instruct, a free model that reads a picture and writes what is in it; downloaded with the owner's approval; both files match the published SHA-256 (`third_party/ai_agent_debugging/scratch/vision-model/download-result.json`) | read by nothing in NEXA yet (a search of every file in git finds no code that names it). Tried by the agent's scripts in `third_party/ai_agent_debugging/scratch/vision-model/`: about 6.5 min to describe one picture, about 15 s for each thing's box; the owner checked the house-3 frame on 2026-11-12: "good model is working fine" |

**NEXA-4 has no model file of furniture, a fitting, a tree or a building part.** The only one on the whole machine is
the potted plant in NEXA-3's folder, which is not NEXA-4's. Every other model-type file is Unreal's own sample or system
file, or compiled program code with the same `.obj` extension (114 folders, checked by their first bytes).

## C. Found, but not building resources (listed so nothing is missed)

- The owner's office and work folders on D: and E: (cameras, VLC, ONVIF, matrix playback, OCR, Qt applications).
- `E:\previous_employee_data`: personal and work documents; not opened.
- `D:\personal project\NEXA` (the first NEXA): app screenshots and a hand-tracking model.
- `E:\personal_project_2.o` (NEXA2.O, baby_ai): speech-recognition models and compiled code.
- `D:\nexa4-heldout\stage7`: evaluation packets of an earlier stage (review panels, calibration, OCR parity).
- `D:\personal project\performance_engineering` and `D:\personal project\Retail Ai command center OS`: other projects.
- Two AI-made pictures and four app screens at the top of `D:\personal project` (one opened: a picture of a social-media
  post about a bank).
- In NEXA-4: the agent's test pictures (`third_party/ai_agent_debugging/pictures/live-verify`, 9,223 files, and the
  older picture folders), the run results (`docs/results`), Unreal's caches (`builds/ue`), the compilers' temporary
  folder (`builds/tmp`), the release staging (`builds/release`), the earlier stages' folders at the repository root
  (`experiments`, `only_for_testing`, `tmp`, `.tmp`), and the charter documents at the repository root (`docs`).
- `D:\nexa-scratch`: a copy of one agent tool.

## E. What NEXA-4 uses outside the NEXA-4 folder (added 2026-11-11, at the owner's questions)

The owner's rule of 2026-11-11: only NEXA-4 is the project; only Unreal Engine's installation and its logs may be
outside `D:\personal project\NEXA-4`, everything else inside it. Found by searching every file in git for other
projects' names and for drive paths, and by reading the app's own log. Nothing was moved or changed.

| # | Outside the folder | Used by | Evidence | Against the rule? |
|---|---|---|---|---|
| E1 | `D:\personal project\NEXA-3\.toolchain\`: the model `qwen2.5-7b-instruct-q4_k_m.gguf` (4.36 GB), and `llama-server.exe` with the library files (`.dll`) in its folder (`llama.dll`, `ggml*.dll` and others) | the app, every time NEXA's model reads a request; also 4 model tools and 1 agent script | `machine-learning/models/include/nexa/models/llama_cpp_config.hpp:72-74` (the path is fixed in code; no setting overrides it: no `NEXA_LLAMA_SERVER` or `NEXA_MODEL_GGUF` variable, no file named nexa-model.json in the project); the owner's run of today, `logs/app/run-nexa-app-20261111-114310.log` line 1569: "runtime D:\personal project\NEXA-3\.toolchain\llama.cpp\llama-server.exe ... via NEXA-3 toolchain default"; the tools `machine-learning/knowledge/tools/read_requirements.py:31`, `machine-learning/language/tools/eval_base_model.py:24`, `machine-learning/tools/grammar-probe.py:16`, `machine-learning/tools/local-model-bench.py:19`, `third_party/ai_agent_debugging/harness/model-thread-bench.ps1:6-7` | **yes - moved the same day, at the owner's word, into `machine-learning/toolchain/`; every check passed after it (`docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md`)** |
| E2 | Visual Studio 2022's compiler (`E:\VS2022\VC\Tools\MSVC\14.44.35207`) and the Windows SDK (`C:\Program Files (x86)\Windows Kits\10`) | Unreal, to compile the Studio's code; not used while the app runs | `logs/build/ubt-20261108-120645.log`: "Using Visual Studio 14.44.35228 toolchain (E:\VS2022\VC\Tools\MSVC\14.44.35207) and Windows 10.0.22621.0 SDK" | the owner's ruling: part of Unreal's installation or not |
| E3 | `D:\nexa-scratch\make_surface_material.py` | nothing; an older copy of the project's own `frontend/rendering/unreal/NexaProjection/Tools/make_surface_material.py` (the two differ), left there on 2026-10-27 (mistake 46) | sha256 of the two files differ; only that tool's comment names the folder | yes (a leftover) |
| E4 | `D:\nexa4-heldout\` | only the earlier stage's experiments at the repository root (`experiments/stage7/evaluation/human-protocol/calibration_interface.py` and its fixtures); not the app | search of every file in git | yes, for those experiments |

Already inside the folder, checked the same way: the compiler of NEXA's core
(`D:\personal project\NEXA-4\only_for_testing\future_testing\tools\w64devkit`, `CMakePresets.json:10`), Python and the
PDF readers (`D:\personal project\NEXA-4\.tools\`), and Unreal's caches and settings for NEXA's runs (sent to
`builds/ue/` by `devops/build/run-nexa.ps1:16-19`). NEXA-3's name appears in 12 other code files and 2 data files only
as a note of where a number was copied from (the look of 2026-11-04, the inner wall's colour, the least room areas); nothing
opens a NEXA-3 file for them (the app's log names NEXA-3 once, for the model). The installer script
(`devops/packaging/windows/build-package.ps1:68`) puts NEXA in a customer's own user folder on the customer's PC; that is
not this project's folder.
