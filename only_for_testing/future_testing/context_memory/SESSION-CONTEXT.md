# Session Context / Working Memory

> All context, memory, and temp state for this research program lives HERE, inside
> `D:\personal project\NEXA-4\only_for_testing\future_testing\` — never on C-drive,
> never outside `only_for_testing`. (User rule, 2026-08-09.)

## Standing rules from the user (2026-08-09)
1. All testing/experiments/downloads/installs stay inside `only_for_testing` on D-drive. Never touch C-drive or other project dirs.
2. Scripts/programs go in `future_testing\testing_script\`.
3. Go slowly — one question at a time, in depth.
4. Deep open-source research BEFORE writing code for each question.
5. All code in C++.
6. **NEVER update .md files mid-work** — only after the code/modify/test cycle is fully complete (SD-12).
7. Report work in detail in the chat thread (SD-12).
8. Every program keeps a per-run debug log file + descriptive console output + function/class comments (SD-12).

## Program status
- Charter: `future_plan\intent-driven-creation-research-charter.md` — thesis finalized; RC-1..RC-5 open; anti-loop rules in force (no "CAD" vocabulary, no "spatial", kill numbers before data).
- Ladder: `future_plan\experiment-ladder.md` — 12 questions, Q1 first.
- **Current position: Q1 (verdict test-retest reliability) — research phase, no code written yet.**

## Q1 recap (from ladder, pre-registered)
- Program: viewer showing ~30 pre-generated variants of ONE parametric object; Session 1 = keep/reject + pairwise choices; Session 2 next day (shuffled order, slightly different camera) = same pool. Log everything to plain files, reproducible analysis from logs alone.
- Decision rule (fixed): pairwise agreement ≥ 80% → signal; 65–80% → probabilistic models + doubled sample sizes later; < 65% → stop, rethink verdict channel.
- Feeds forward: the judge's noise floor for Q3–Q12.

## Environment facts
- Windows 11, PowerShell primary.
- On PATH already (pre-existing, OK to use, installs nothing): g++ 6.3.0 MinGW.org 32-bit (`C:\MinGW`) — TOO OLD for modern libs; CMake 4.1.1; Python 3.13; Git.
- Plan: download a modern portable MinGW-w64 toolchain into `future_testing\tools\` (D-drive only).

## Directory layout (created 2026-08-09)
- `future_plan\` — charter + ladder (read-only reference)
- `testing_script\` — all C++ source / build files per question
- `research\Q1\` — deep-research docs for Q1
- `context_memory\` — this file + any session notes
- `tools\` — downloaded toolchains/libraries (portable, in-dir only)
- `logs\` — experiment raw logs (JSONL), the reproducibility source of truth

## Q1 research phase — DONE (2026-08-09)
Deep research completed and saved in `research\Q1\`:
- `00-Q1-DESIGN-PROPOSAL.md` — the synthesis + open decisions (READ THIS FIRST)
- `01-methodology-test-retest.md` — literature: real agreement rates cluster 70–80%; camera angles must NOT change between sessions; force choice (no tie); 120 fixed pairs = 97% power; within-session repeats added
- `02-cpp-stack.md` — chosen stack: w64devkit GCC 16.1 (portable, into tools\), Manifold v3.5.2 (mesh booleans, watertight), raylib 6.0 + raygui (viewer, split-screen A/B), nlohmann/json (JSONL), mt19937 + hand-rolled shuffles + materialized-order logging
- `03-prior-art-and-log-schema.md` — jsPsych/PsychoPy/pwcmp/BT.500 patterns; `nexa.q1.v1` JSONL schema (feeds choix/BradleyTerry2/GP/ASAP unchanged); BIDS-flavored file naming; 10 pre-registered analysis outputs

## USER DECISIONS 2026-08-09 (see STANDING-DECISIONS.md — read it every session)
1. **4D reframing (SD-1, permanent):** the unit is the object-through-time, not the 3D object. Proposal = {state(t), environment(t), interaction(t), consequence(t)}. Judge verdicts are about experienced consequences, not pictures.
2. **Q1 stimulus (SD-3):** identical 4D scenario playback both sessions (same scenario, same timing, same camera path); randomize only order + A/B side. Q1 = "same proposal-through-time twice → stable verdict?"
3. **Keep 4D cheap (SD-2):** scripted deterministic scenarios + baked animation curves; NO physics engine.
4. **Log where-in-time reactions (SD-4):** pause/scrub/replay events with playhead positions = first-class data.
5. **Object (SD-5):** phone stand as usage scenario (approach → insert → release → tap → disturbance → stays/moves → remove). Variants differ in form AND behavior.
6. **Build: NOT YET.** User reviewing docs first. Nothing downloaded, no code written. Do not start until user says go.

## Design doc status — v4 FINAL, BUILD APPROVED (2026-08-09)
- `research\Q1\00-Q1-DESIGN-PROPOSAL.md` is at **v4**. v3 core kept (pre-rendered deterministic playback artifacts, hashed frame sequences, frame-player session tool, pilot→contingency→freeze→run, 120 stratified fixed pairs, kill numbers 80/65 unchanged). v4 adds (user-required, see SD-8/9/10):
  1. Strata = **low/medium/high machine-separation** (never "difficulty"); secondary criterion ≥90% on high-separation stratum; S-vs-difficulty tested post-hoc only.
  2. Catch variants = **calibration/attention stimuli**, never proposals (not in preview/keep-reject/primary pairs); **failed gate → session invalid, NEVER re-run**; replacement = new never-exposed subject.
  3. **Confirmatory N = 1**, no generalization claim; extra people = per-person exploratory replications, never pooled; max 2 replacements.
- Schema `nexa.q1.v4` (subject_role, calibration trial_type, validity block in session_end).
- **User said GO.** Build in progress per v4 §10.

## Build progress (2026-08-09)
1. [DONE] Toolchain: w64devkit v2.9.0 extracted to `tools\w64devkit` (GCC 16.1.0 x86_64, CMake 4.4.0, Ninja 1.13.2). Smoke test passed (C++20 std::format chrono OK, mt19937 conformance OK). **LESSON: w64devkit bin MUST be first in PATH or the old C:\MinGW 32-bit assembler breaks the build — build.ps1 handles this; never call g++ by absolute path alone.** Also vendored: raylib-6.0 prebuilt (tools\raylib-6.0_win64_mingw-w64), json.hpp v3.12.0 + raygui.h 5.0 (q1_instrument\third_party). Space-in-path was NOT a problem with Ninja.
2. [DONE] `q1_session` skeleton at `testing_script\q1_instrument\` (build via build.ps1 → build\q1_session.exe). Split-screen synced A/B playback (30fps logical, 165 frames placeholder procedural cartoon), scrub bar + pause/replay, A/L verdicts, JSONL logger (nexa.q1.v4 envelope, flush/line), `--selftest` mode (auto-scrub → screenshot → auto-verdicts → exit 0). Verified: logs\skeleton\selftest_events.jsonl (all event types correct) + selftest_screenshot.png (visual OK).
   **LESSON: raylib caches CWD at InitWindow and prepends it to screenshot paths — set process CWD to the log dir BEFORE InitWindow.** (A stray screenshot once landed at repo root; deleted.)
2b. [DONE] Debug logging added to q1_session (per SD-12): `src/common/debug_log.hpp` — **one debug file per run**, name = `debug_q1_session_<UTCdate-time>_epoch<seconds>.log` (via `utc_run_stamp()` in iso_time.hpp), RUN START banner, UTC timestamps, console mirror, flush/line; raylib internal trace routed in via SetTraceLogCallback (installed BEFORE InitWindow); progress messages at every step (debug path, events path, chdir, JSONL open, window init, trial starts, verdicts, screenshot, session end + exit code). Verified with two consecutive selftest runs: two distinct correctly-named files, both exit 0, JSONL unchanged/pure, screenshot OK.
3. `q1_generator` — staged. **User confirmed scope (2026-08-09): keep Manifold + watertight topology (narrow interpretation) + STL export + ONE slicer sanity check as generator-integrity test only; behavior rules MUST derive from the same parameter state as geometry (lawfulness); no manufacturing expansion (no FEA/tolerancing/materials/slicer optimization). Geometry stays hidden disposable scaffolding.**
   3a. [DONE] Stage A: Manifold v3.5.2 via FetchContent (static, MANIFOLD_* extras OFF, BUILD_SHARED_LIBS OFF — first build made a DLL, forced static). Builds clean on GCC 16/MinGW. `src/common/stand.hpp`: StandParams (9 params) → build_stand() (base+support+lip−slot, cubes+booleans, watertight by construction) → mesh_volume_com() (signed-tetra volume+CoM from actual mesh) → compute_behavior() (tap-as-IMPULSE rock amplitude vs critical angle; static instability when margin ≤ 0 → tips; jolt rock; decay from footprint; slide from lip vs recline; classes tips/rocks_large/rocks_small/stable) → write_binary_stl(). `src/q1_generator/main.cpp` = self-test over dev-stable/dev-wobbly/dev-tippy with named PASS/FAIL checks; STLs in `stimuli\dev\`. **Tuning lesson: sustained-force tap model wrongly tipped everything; impulse model with TAP_ROCK_GAIN=300 fixed it. dev-tippy has NEGATIVE rear margin (falls at rest) — perfect calibration variant.** Self-test exit 0, all classes exact.
   3b. [DONE] Stage B (strict scope per user; SD-14): offline fixed-timestep renderer complete & tested.
       - New: `common/sha256.hpp` (dependency-free, FIPS vectors verified in self-test); `q1_generator/scenario.hpp` (pose_at_frame closed-form from SAME params/behavior — approach/insert/settle/tap/disturb/remove + fall/slide failure animations; meshgl→raylib flat-shaded model; minimal directional-light shader; fixed camera {170,-190,150}→{0,55,55} z-up, fovy 40; ART 640x720, 30 steps/s, 165 frames; render_variant→PNGs + per-frame & sequence SHA-256; contact sheet writer).
       - q1_generator renders dev-stable(×2)/wobbly/tippy → `stimuli\dev\<id>\frame_%04d.png` + hashes.json. ALL CHECKS PASS (exit 0): **repeat-render → IDENTICAL sequence hash (determinism proven on this machine)**; distinct hashes across variants; pixel-diff floors (stable-vs-wobbly@100 = 16.9; motion wobbly 4.5 > stable 2.8); contact sheet `stimuli\dev\contact_sheet_dev.png`.
       - q1_session 0.2.0: `--frames dirA dirB` FRAME PLAYER mode (streaming PNG decode on index change, single shared playhead, aspect-fit panes) + sync assertion. Selftest with real artifacts: **exit 0, sync violations = 0**, screenshot at rock peak (frame 93) `logs\skeleton\frames_selftest_screenshot.png` — stable vs wobbly visibly different in form AND behavior at same instant.
       - Perceptibility pilot check: PASS by inspection (tippy unmistakable; wobbly rock clearly visible at tap peak). User can verify: contact sheet + run `build\q1_session.exe --frames stimuli\dev\dev-stable stimuli\dev\dev-wobbly` interactively.
       - Outcome (SD-13): instrument check CONFIRMED within domain "this machine, this GPU/driver, dev variants"; open assumptions #4 (perceptibility for SUBTLER pairs) partially closed, #5 closed on this machine, #8 still open (slicer check = Stage C).
   3b2. [DONE] q1_session 0.3.0 — playback INSPECTION CONTROLS (user request: examine each event/edge case, not watch like a movie). Keyboard + clickable buttons: Pause/Play (SPACE), Stop→frame 0 held (X), Replay (R), frame step ±1 with auto-pause (←/→ or ,/.), slow motion 1x→0.5x→0.25x (S), jump to prev/next scenario event (B/N), scrub drag. Scrub bar shows labeled event markers (start/insert/settle/tap/jolt/remove). ALL actions logged as playback_event with new action values: stop, step_fwd, step_back, jump_event, speed (with speed field) — schema doc must add these at Stage C/pre-reg time. Confirmatory-protocol note: these are inspection affordances; the FINAL allowed interaction set is decided at freeze (all are native time-scrubbing acts per SD-4, so likely all allowed). Selftests exercise scrub/stop/play/step; both modes exit 0; screenshot verified UI. (Also fixed: PowerShell text replace mangled UTF-8 comments — repaired; lesson: use Edit tool, not PS -replace, on UTF-8 sources.)
   3b3. [DONE] **Stage B.1 — confirmatory-presentation hardening** (user-directed; rules = SD-15; design doc Addendum B.1). Implemented + ALL TESTS PASS:
       - `common/timeline.hpp`: shared timeline (orbit 60f + settle 15f + scenario 165f = 240f @30); `scenario_status()` participant-safe messages; TL_MARKS.
       - `scenario.hpp` v2: deterministic 360° orbit camera path baked into artifacts → returns exactly to canonical az38/el18; global envelope camera (make_scene_cam, dist ≈447, no per-variant zoom); neutral palette (COL_* constants); capsule fingertip (cylinder+sphere, approach/contact/push/retract); dedicated table slab. Artifacts REGENERATED (old sequence hashes obsolete): 240 frames/variant, hashes.json now carries segment + camera metadata.
       - `q1_session` **0.4.0**: `--mode inspect|confirm` (confirm: mandatory full first playback at 1×, then only Pause/Replay [+ Inspect shape if `--orbit ondemand`]; forced 1×; no scrub/step/speed/jump; unlabeled timeline dots; live status line; prompt "Which would you choose for your phone in this scenario?"); HARD GUARD confirm-without-frames → exit 2 (cartoon can never be confirmatory stimulus); `--orbit auto|ondemand` (loops always restart at scenario, orbit once/on request; inspect_shape logged with orbit_count); `--blind` (coin-flip side swap, seed in JSONL only, console silent).
       - Tests: inspect selftest 0; confirm selftest 0 incl. **early-verdict BLOCKED assertion**; guard exit 2 as expected; cartoon selftest 0; sync violations 0; confirm-UI screenshot verified (prompt, gate hint, status, dots, no tools).
       - **PERCEPTIBILITY STATUS CORRECTED: OPEN.** Pixel diffs are integrity floors only (SD-15 rule 8). Closes ONLY via human pilot: user + ideally a naive pilot run `--blind` comparisons and answer "did you notice any behavioral difference? what happened?". Current dev artifacts support stable-vs-wobbly and stable-vs-tippy; subtler contrasts (stable vs stable-like etc.) need extra dev variants — generate on request or at Stage C.
   3b4. [DONE] q1_session **0.5.0** — two inspect-mode additions (user request):
       - **Click-to-stop scrub**: clicking/dragging the timeline now STOPS exactly where released (was: resumed playing). Resume with SPACE. Logged as scrub.
       - **Free view (V key / button)**: live rotate/tilt to ANY angle + wheel zoom over the variants' actual STL solids (read back via new `common/stl_read.hpp`; shading via new shared `common/presentation.hpp`, also used by the generator — palette/shader now single-source). SAME az/el/dist pose applied to BOTH panes (per-pane target = own solid center) → comparability + real size differences preserved. Auto-pauses playback, restores on exit. Logged: free_view_start/end with az/el + count ("where they looked" evidence). **INSPECT-MODE ONLY** per SD-15 (confirm mode keeps the deterministic orbit; fv not even initialized in confirm). Selftest exercises rotate+screenshot; all 3 selftests exit 0.
   3b5. [DONE] q1_session **0.6.0** — three user-requested improvements, all tested (exit 0 across engineer/production selftests + guard):
       - **Stop = hold in place** (no rewind to start). Resume with SPACE; Replay still restarts.
       - **Full-scene free view**: generator now writes `poses.json` per variant (schema nexa.q1.poses.v1: per-frame rock/shake/phone pose/finger + base_d, from the SAME pose_at_frame the artifact renderer used). Free view (V) reconstructs the ENTIRE paused moment — phone on stand, rock angle, fingertip — live, rotatable to any az/tilt with wheel zoom, same camera pose both panes. Phone dims single-sourced via new `common/phone.hpp` (stand.hpp + session share). Falls back to bare solids if poses.json absent. Verified by screenshot at frame 177 (post-tap, phone seated, az79/el30).
       - **Run profiles, one exe**: `--production` (= confirm UI: clean product view, mandatory full playback, Pause/Replay only) and `--engineer` (= inspect UI: all tools incl. free view). `--mode` kept as legacy alias; `--help` added. Guard still refuses production without artifacts (exit 2).
       - **LESSON (workflow):** a chained test script MUST abort when the build fails — ninja failed once (missing include), old exes ran and produced meaningless "passes", and an old exe ignored the new flag and hung an interactive window. build.ps1 callers now check $LASTEXITCODE before running anything; guard tests must use --selftest.
   3c. [DONE] **Stage C — full stimulus set generated & validated** (user said go; perceptibility pilot still gates the FREEZE, not this build).
       - New code: `common/det_rng.hpp` (portable det sampling on raw mt19937: det_bounded/det_unit/det_shuffle — NEVER std distributions); `q1_generator/stimset.hpp` (param ranges, class quotas ≥9/9/9, rejection sampling excluding tips/slides from primaries; 3 fixed calibration variants w/ DISTINCT failure modes: cal-1 static fall, cal-2 slides, cal-3 tap-tip; S-score = 0.5·outcome_dist + 0.5·normalized param dist; tercile strata; 120-pair greedy w/ GLOBAL shuffled pass + per-stratum quotas (sequential-stratum fill fails!) + degree cap 8 + connectivity + seeded restarts; side balancing; 18 repeats 6/6/6; 8 cal trials); generator `--stimset [--seed N] [--no-render]` mode (main.cpp: run_stimset + write_variant_artifacts + write_pool_sheet).
       - Result: `stimuli\stimset-seed20260809\` — 33 variant dirs (240 frames + hashes.json + poses.json each) + 33 STLs + manifest.json (schema nexa.q1.manifest.v1, **stimset-a76d61878edc**, content sha + manifest.sha256) + stimset_sheet.png. 164 MB. Class mix 9/12/9; degrees ALL exactly 8; camera frozen over pool (dist 473.5). ALL design checks PASS incl. byte-for-byte determinism from seed.
       - **Slicer integrity check DONE (assumption #8 closed for representative)**: PrusaSlicer 2.9.6 portable → `tools\PrusaSlicer\` (101.7 MB zip); v001.stl: `manifold = yes`, 1 part, 58.9 cm³, full default-profile G-code export OK (1 MB). Scope kept narrow per SD — no manufacturing expansion.
       - Session tool plays these directly: `q1_session --engineer|--production --frames <root>\vNNN <root>\vMMM` (STL + poses lookups work).
       - **Fix worth remembering:** pair design must fill strata from ONE globally shuffled list with per-stratum quotas; filling stratum-by-stratum exhausts degree budgets before the last stratum.
   3d. [DONE] **Pilot observation PO-1** (see `research\Q1\pilot-observations.md`): user viewed 3 pairs (med/high/low separation). HIGH-sep pair v017/v027: spontaneously and EXACTLY perceived both form (support 130 vs 91mm) and consequence (tap movement 2.6° vs 8.2°) differences. LOW-sep v004/v008: correctly read as near-tie. MED-sep v001/v014: read as same — base-DEPTH difference hidden from canonical view (design insight; possible pre-freeze mitigations: camera elevation, visibility-weighted S). SD-13 outcome: perceptibility CONFIRMED within "unblinded builder-observer" domain; formal closure still needs blind runs + naive observer (SD-15 r8).
   4. [NEXT] Full trial engine in q1_session: manifest-driven session plan (preview reel → practice → keep/reject 30 → pairwise 120+18+8 w/ counterbalancing + repeats side-swap + spacing ≥20), seeded per-session order, nexa.q1.v4 full schema. Then 5. q1_analysis. Then pilot → freeze → confirmatory (gates: perceptibility pilot + timing pilot).
4. [ ] Full trial engine (preview/practice/keep-reject/pairwise+calibration, manifest-driven, seeded plan). 5. [ ] `q1_analysis`. 6. [ ] Pilot → freeze → confirmatory run.
