# The resources folder: how it is laid out, and why

Approved by the owner on 2026-11-12. These rules change only by the owner's word, written into this file with the date
and the reason (rule 13; the changes are listed at the end). The folder was made on 2026-11-13, at the owner's word,
and the files of that day were moved into it the same night ("okay good now move it"): the two lists near the end,
"Where today's files go" and "What must change", are done, and the record of it is in
`docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md`. Made on 2026-11-14: the resources tool,
`devops\tools\resources-tool.ps1`, and `resources\sources.json`, which only it writes (rule 15); the two older records
of 2026-11-13 were folded into it.

**`nexa4d\resources\` means production use.** Only what the product uses, or learns from, lives there. Resources that only
a test or an experiment needs live elsewhere (rule 14).

## Why these rules exist

On 2026-11-12 NEXA's outside resources were spread over 7 folders in 3 places:
- the rule PDFs in `builds/knowledge-sources`, mixed with the text made from them;
- the cost PDFs in `builds/knowledge/costs`;
- the price research, the textures, the owner's house pictures and the 39 part frames in the AI agent's test folder
  (`third_party/ai_agent_debugging`);
- and the running app read its textures from that test folder.

Nobody chose this. Each piece of work saved its downloads wherever its own script wrote. Nobody could find a resource
without asking, and a clean-up of the test folder would have broken the app. These rules give every resource one home,
with the same layout every time.

## The one folder

```
nexa4d\resources\
   README.md        what goes where, and how a file is added (short; points here)
   sources.json     the ONE central record of every file (documents, prices, pictures, with what is inside each
                    picture's frame); written only by the resources tool (rule 15), never by hand
   documents\       what an architect or engineer reads
   prices\          what things cost
   pictures\        how things really look
```

## The rules, each with its reason

1. **Every outside resource the product uses or learns from lives in `nexa4d\resources\`, and nowhere else. The folder
   sits on its own at the top of `nexa4d\`, not inside `builds\` or `third_party\`.**
   Why: one place to look, and its name says "production uses this" (the owner, 2026-11-12). Every team, and every stage
   of the checkpoint, reads from the same place. Inside `builds\` it would be deleted with the build; inside
   `third_party\` it would sit beside vendored code and the AI agent's test folder.

   **Before any data or picture is downloaded or made, its place is found in these rules first. Nothing is stored
   anywhere else, not even for a while** (the owner, 2026-11-13: "whenever in future any data, picture we download or
   make ... we are going to follow this structure"; "blindly we can not store any other place").
   Why: every scattered folder of 2026-11-12 began as a download saved wherever its own script wrote.

2. **Nothing the running app or a production step uses lives in `third_party\ai_agent_debugging`.**
   Why: that folder is the AI agent's test output. The architecture says the product never reads it, and it can be
   cleaned at any time.

3. **Files made from a resource (the text of a PDF, a search index, a rule pack) live in `builds\`, never in
   `resources\`.**
   Why: `resources\` holds what was obtained; `builds\` holds what was made from it. When they are mixed, nobody can tell
   which file is the original.

4. **What NEXA reads while it runs stays in `backend\assets\` (in git).**
   Why: it is the product's own data, made from the resources and checked. The resources are its source, not its
   replacement.

5. **A folder holds one kind of thing: kind, then material (or type), then style. Never two kinds in one folder.**
   Why: NEXA picks a reference by what it is building. A folder that mixes kinds cannot be searched by kind (the
   checkpoint, item 1e).

6. **Whole buildings are filed by building type, then style, then one folder per building.**
   Why: houses vary (villa, bungalow, duplex, row house, apartment, farmhouse ...). A picture is useful only beside
   pictures of the same kind of building. "References" said nothing about which house was which.

7. **A folder is made only when its first file arrives.**
   Why: an empty folder looks like a resource we have, when we do not have it.

8. **The kinds come from the folders and from `resources\sources.json`, never from a list written in code.**
   Why: new kinds of building, part and material keep coming. Adding one must be a new folder and a record, never a
   change to code (the owner's rule: nothing hard-coded).

9. **Every file has one record, and every record is in one central place: `resources\sources.json`.** No separate
   information file is made beside a picture (the owner, 2026-11-12: "we are not create for each picture each file, it
   should be centralised"). For a document or a price file: what it is, where it came from, the date, its size and
   checksum. For a picture: what it shows (thing, material, style), its angle and light, where it came from and the
   date, its size and checksum, its real size if known, and which material photo set it uses.
   Why: a file whose source is not written down cannot be trusted or fetched again ("for each frame we store all the
   information", the owner, 2026-11-11); one central record is read in one place.

   **A picture's record also says what is inside the frame** (the owner, 2026-11-12: "inside frame what is present,
   how it is looking and detail inside the frame"):
   - a one-sentence summary;
   - the main thing: what it is, where it is in the frame (a box in percent of the picture), how it looks (colour,
     material, pattern, finish, details such as joints, edges and trims) and what it is fixed to;
   - every other thing visible: what, where, and a few words on how it looks;
   - how the things sit together;
   - the light (time of day, direction, warm or cool, lamps on or off) and the camera (angle, height, distance);
   - what is hidden or cut off;
   - who gave each fact: measured from the pixels, written by NEXA's picture-reading model (rule 15; the record names
     the model and the date), read by eye by the owner, or from a document. The AI agent never writes it (the owner,
     2026-11-12). A size is written only when measured or sourced; otherwise "not known". A colour the frame does not
     show truly (a marked or tinted area) is said as not readable, never guessed.

   Why: NEXA's model reads text only (`qwen2.5-7b-instruct`), so the written description is the only way NEXA can use a
   picture to decide; and NEXA's own picture is checked against it (checkpoint, stage 4).

10. **Names are lowercase words joined by `-`, with no spaces, using the checkpoint's own words** (`walls`, `wood-boards`,
    `stone-cladding`, `front-day`).
    Why: one spelling for each kind, so the same kind never ends up in two folders (`Wood Boards`, `wood_boards`).

    **Every file and folder name says what it is, to a person who has not opened it** (the owner, 2026-11-13: "each file
    folder name should be production grade and most important meaningful"). A file is named by its subject and what it
    is, e.g. `light-gray-concrete-photo.jpg`, `light-gray-concrete-bumps.jpg`, `odisha-schedule-of-rates-2022.pdf`,
    `amazon-search-flush-door-30mm.html`; never by a catalogue code, a download code, a bare number or a folder like
    `maps` (`Concrete025_2K-JPG_NormalGL.jpg`, `8393.pdf`, `aj_glass1.html`). The name a file came with is kept in its
    record only. A picture that is not a photo of the thing itself (a surface-bumps map for the engine) says so in its
    name. A saved page the site refused ends in `-not-loaded`.

11. **Each style folder of pictures holds the same angles, each by day and at night:** front, left, right, close-up,
    corner or edge, and top (top only for floors and roofs). A missing angle is listed as missing, never faked.
    Why: NEXA's own picture is compared with the reference from the same angle and in the same light (checkpoint,
    stage 4).

12. **PDFs and pictures are kept out of git; `resources\README.md` and `resources\sources.json` are in git.**
    Why: the architecture's rule is that no binary file goes into git; the records let anyone fetch the files again.
    **Open, for the owner's ruling:** the owner's own house pictures and the 39 part frames cannot be downloaded again,
    and today they are not in git.

13. **These rules change only by the owner's word**, written into this file with the date and the reason.
    Why: so the format never drifts.

14. **A resource that only a test or an experiment needs does not go into `resources\`.** Data for NEXA's own tests lives
    in `qa\tests\fixtures\` (in git, the directory contract's place for test data). The AI agent's experiments keep
    theirs in `third_party\ai_agent_debugging\`, which the running app never reads. When production starts to use one,
    it moves into `resources\` with its record.
    Why: `resources\` stays production only, so anyone can trust that everything in it is in use; test and experiment
    files can be changed or cleaned without touching production.

15. **Nothing in `resources\sources.json` is written by hand. One small script, the resources tool, does all of it.**
    (The owner, 2026-11-12: "this should never be a manual way, it should be automated by the small application
    script".) The tool:
    - puts a new file in its folder and writes its record;
    - fills in by itself everything it can read or measure: the kind, material and style from the folder; the angle
      and light from the file name; the size, checksum, picture size in pixels, measured colours and the date;
    - checks, every time it runs: every file has a record, every record has its file, every style folder has its
      angles (a missing one is listed as missing), and no record lacks a field;
    - writes the records sorted, one file per entry, so every change is easy to see in git;
    - makes the readable list of everything we have, from the records.

    It is a production tool, so it lives with the project's tools (`devops\tools\` when it is made), never in the AI
    agent's test folder (rule 2).

    **What is inside a picture's frame (rule 9) is written by NEXA's own picture-reading model**, never by hand, by the
    AI agent or by a paid service (the owner, 2026-11-12: "i want nexa can tell everything in detail what inside frame
    picture ... i don't want any ai agent or paid thing to do for that"; "everything come from the model"). The model
    is Qwen3-VL-8B-Instruct: free, run on this machine with no internet, kept in
    `machine-learning\toolchain\models\qwen3-vl-8b-instruct\` (downloaded 2026-11-12; the owner checked its boxes and
    tags on house 3 the same day: "good model is working fine"). The tool runs it and marks every description as the
    model's, with the model's name and the date. Where the model gives nothing for a part, the tool marks that part
    "not written yet"; it is never invented. (Until 2026-11-12 no picture-reading model was on this machine: the
    Stage 0 scan of 2026-11-11.)

    Why: records kept by hand drift from the files; a script keeps them true and says what is missing.

## The full layout, with examples

```
nexa4d\resources\
   README.md
   sources.json
   documents\
      building-rules\india\          india-model-building-bye-laws-2016.pdf, odisha-planning-and-building-rules-2020.pdf
      building-rules\england\        england-structure-rules-2013.pdf ... england-minimum-room-sizes-2015.pdf
      books\                         vitruvius-ten-books-on-architecture-1914.txt
      house-plans\                   india-rural-house-designs-pahal.pdf
   prices\
      official-rates\cpwd\           Analysis of Rates 2023, vol 1 and 2; plinth-area rates 2023
      official-rates\odisha\         plinth-area rate 2024
      official-rates\arunachal\      Analysis of Rates 2021; Schedule of Rates 2023
      official-rates\other\          Schedule of Rates 2022
      official-rates\wages\odisha\   official-rates\wages\central\
      shop-prices\<date>\            what shops sell it for, as found that day
   pictures\
      buildings\<type>\<style>\<one building>\     e.g. buildings\villa\modern\<house name>\
      parts\<part>\<material>\<style>\             e.g. parts\walls\wood-boards\modern\
      materials\<family>\<kind>\                   e.g. materials\wood\siding\, materials\stone\ledge-stone\
      equipment\<kind>\...                         e.g. equipment\kitchen\, equipment\plumbing\, equipment\ventilation\
      furniture\<kind>\<material>\<style>\         e.g. furniture\sofa\fabric\modern\
      outside\<kind>\...                           e.g. outside\pool\, outside\trees\, outside\deck\
```

Inside one style folder of pictures (only the pictures; their records are in `resources\sources.json`):

```
front-day.jpg   front-night.jpg
left-day.jpg    left-night.jpg
right-day.jpg   right-night.jpg
closeup-day.jpg closeup-night.jpg
corner-day.jpg  corner-night.jpg
top-day.jpg     top-night.jpg      (floors and roofs only)
```

## Where today's files go, when the folder is made

| Today | In the resources folder |
|---|---|
| the PDFs and the two books in `builds/knowledge-sources/` | `resources\documents\building-rules\...` and `resources\documents\books\` (the text made from them goes to `builds/knowledge/`) |
| the 2 PDFs in `builds/knowledge/costs/downloads-20261030/` | `resources\prices\official-rates\odisha\` and `resources\prices\official-rates\cpwd\` |
| the 11 PDFs in `third_party/ai_agent_debugging/scratch/prices/sources/` | `resources\prices\official-rates\...`, by issuer |
| the store research in `third_party/ai_agent_debugging/scratch/prices/` | `resources\prices\shop-prices\2026-11-08\` |
| `third_party/ai_agent_debugging/scratch/five-views/references/` (4 house pictures) | each in its own `resources\pictures\buildings\<type>\<style>\<house>\` |
| `third_party/ai_agent_debugging/pictures/modern-house-design/parts/` (39 frames) | each in its own kind's folder, its record naming house 3 |
| `third_party/ai_agent_debugging/scratch/five-views/materials/` (14 texture sets) | `resources\pictures\materials\<family>\<kind>\` |

## What must change when the folder is made (found by search, 2026-11-12)

- The running app's texture list, `backend/assets/knowledge/vocabulary/textures-v1.json` (its folder line). This is the
  only file the running app reads from these folders.
- The document reader: `machine-learning/knowledge/tools/fetch_sources.py`, `machine-learning/knowledge/tools/extract_text.py`,
  `machine-learning/knowledge/tools/build_passages.py`, `machine-learning/knowledge/tools/read_requirements.py`,
  `machine-learning/knowledge/tools/build_pack.py`, `machine-learning/knowledge/tools/review_page.py`,
  `machine-learning/knowledge/README.md` and `machine-learning/knowledge/sources-manifest.json`.
- Five data files that name a folder only as a source note: `backend/assets/knowledge/vocabulary/finishes-v1.json`,
  `backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json`, `backend/assets/knowledge/vocabulary/price-book-v1.json`,
  `backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json`, `backend/assets/knowledge/vocabulary/places-v1.json`.
- The AI agent's texture scripts in git (`third_party/ai_agent_debugging/harness/five-views/`).
- The script that makes the price list moves out of the agent's test folder into the project's tools.
- `docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT-v2.md` (one line for `resources\`) and the parent `.gitignore`
  (one line).
- Old records in `docs/` that name the old paths are not changed: they describe the past.

## Changes to these rules (rule 13)

| Date | The owner's word | What changed |
|---|---|---|
| 2026-11-12 | "yes your rules are correct ... save this ... in future no one change the format" | the rules written and approved |
| 2026-11-12 | "better that we have separate one resource folder ... this folder indicate production use case" (`builds\` and `third_party\` were both considered first) | the folder stays at the top of `nexa4d\`, production only (rule 1); test and experiment resources go elsewhere (rule 14) |
| 2026-11-12 | "inside frame what is present, how it is looking and detail inside the frame" | rule 9: a picture's record describes what is inside the frame, with who gave each fact |
| 2026-11-12 | "we are not create for each picture each file, it should be centralised ... never a manual way, it should be automated by the small application script" | rule 9: one central record (`resources\sources.json`), no file beside a picture; new rule 15: only the resources tool writes it, fills what it can measure, and checks |
| 2026-11-12 | "i want nexa can tell everything in detail what inside frame picture ... i don't want any ai agent or paid thing to do for that"; "yes this model we can Qwen3-VL-8B-Instruct"; "everything come from the model, never ever think about [the AI] or any ai agent"; after checking house 3's frame: "good model is working fine" | rule 15: what is inside a frame is written by NEXA's own picture-reading model (Qwen3-VL-8B-Instruct, on this machine), never by the AI agent or a paid service; rule 9: who gave each fact names the picture model, and the AI agent is taken out |
| 2026-11-13 | "good now create folder, and make sure whenever in future any data, picture we download or make ... we are going to follow this structure"; "blindly we can not store any other place" | the folder made: `nexa4d\resources\` with its `README.md` (inner folders come with their first file, rule 7; `sources.json` comes with the resources tool, rule 15; today's files not moved yet); rule 1: the place is found in these rules before anything is downloaded or made, and nothing is stored anywhere else |
| 2026-11-13 | "have cut paste data what currently present in the nexa folder in other place scatter ... into the resource folder as per the structure?"; "okay good now move it" | no rule changed. The files of 2026-11-12 were moved in (411 files, each with the same sha256 after) and every path that named the old places was updated. Where the examples above and the move differ: "Schedule of Rates 2022" is filed under `odisha\`, its issuer by its own record, and nothing is in `other\`; India's states pages got a kind folder of their own, `documents\places\india\`; three older records travel with their files until the resources tool exists (`documents\fetched.json`, `pictures\materials\downloads.json`, `parts.json` beside house 3) |
| 2026-11-13 | "each file folder name should be production grade and most important meaningful ... which don't had meaningful naming convention correct them"; the downloaded material pictures "totally misleading and incorrect", delete them; "Material + what it is" chosen for names | rule 10 gained its second paragraph: every name says what the file is. The 21 texture sets (with `pictures\materials\downloads.json`) were deleted; 184 files were renamed (31 documents, rate books and wage orders, and 153 saved store pages, whose folder `pages\` became `saved-store-pages\`), each with the same sha256 after; each document keeps its manifest id as its key and gets its name in the manifest's new `"file"` field. Record: `third_party\ai_agent_debugging\logs\harness\resources-move\rename-record.json` |
| 2026-11-14 | "whenever thing rules and regulation written ... all the structure already written then why ... again you ask asking me question" | no rule changed. The opening now says the resources tool and `resources\sources.json` were made (it said "not made yet"); `documents\fetched.json` and house 3's `parts.json` were folded into `sources.json` and removed, as `resources\README.md` said they would be once the tool wrote it |
