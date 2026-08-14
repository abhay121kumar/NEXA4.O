# Standing Decisions Ledger

> Permanent decisions for the whole research program. Each entry: what was decided, when, and why. These are NOT revisited by argument — only by a new experiment (per charter discipline).

## SD-1 (2026-08-09) — The mental unit is the object-through-time, not the 3D object

User decision, verbatim core:
> "We do not design around objects. We design around objects-in-scenarios-through-time."
> "4D does not mean 'a 3D object with a moving camera.' It means **state + change + consequences over time**."

A **proposal** is formally redefined for all future work:

```
Proposal = object + context + time + interaction + consequences
P = { state(t), environment(t), interaction(t), consequence(t) }
```

Geometry is one state-dependent projection. The human experiences "what happens if I use this?" — the **event** is the thing being judged, not the frozen shape.

For experiments: do not ask only "which object do you want?" — ask implicitly, through controlled playback, "which unfolding consequence do you prefer?"

## SD-2 (2026-08-09) — 4D stays cheap until the human loop is validated

Do NOT build a physics simulator for the early ladder questions. Early 4D = parametric candidate + scripted deterministic scenario + simple animation (scripted movement, simple rigid-body-style behavior, precomputed states, simple approximations). The question under test is the human judge, not simulation software. (Charter discipline: never solve the expensive representation problem before the risky human loop.)

## SD-3 (2026-08-09) — Q1 camera/stimulus policy

**Identical 4D playback across both sessions**: same candidate + same scenario + same temporal playback + same camera path in Session 1 and Session 2. Randomize ONLY trial ordering and A/B screen placement. (Supersedes the ladder's "slightly different camera angles" — literature showed that confounds viewpoint with judge instability; user upgraded the fix from identical stills to identical playback.)

Q1's question is now: **"When a person experiences the same proposal-through-time twice, is their verdict stable?"**

## SD-4 (2026-08-09) — Record WHERE in time the human reacts

Playback interaction (pauses, scrubs, replays, and their timestamps on the scenario timeline) is first-class data in every experiment. A pause at t=2.4s is a native act becoming machine-readable evidence — no representation literacy required. Log it always.

## SD-5 (2026-08-09) — Q1 test object: phone stand, as a usage scenario

Phone stand chosen (most independent, perceptually meaningful parameters → variants span a real preference range; hook/cable-holder risk near-ties). Refinement (user, verbatim):
> "30 variants should differ in both visible form and consequential behavior under one fixed, repeatable usage scenario."

Fixed scenario skeleton: phone approaches → inserted → released → tapped/swiped → small disturbance → remains stable or moves → phone removed.

## SD-6 (2026-08-09) — Q1 decision rule unchanged

Pairwise test-retest agreement ≥ 80% → signal; 65–80% → signal with noise; < 65% → stop. (Pre-registered in the ladder; untouched by the 4D reframing.)

## SD-8 (2026-08-09) — Machine-separation naming honesty

Pair strata are named **low / medium / high machine-separation** (S-score = machine-visible behavior/parameter distance). NEVER call them easy/medium/hard and never claim S measures subjective difficulty in a pre-registration. Whether separation tracks human difficulty is tested post-hoc (RT, scrubbing, disagreement correlations); only after that may S be treated as a difficulty proxy. Secondary Q1 criterion: ≥ 90% agreement on the high-separation stratum.

## SD-9 (2026-08-09) — Calibration trials are not proposals; no session re-runs

Defective "catch" variants are **calibration/attention stimuli**, internally typed `calibration` end-to-end, never mixed with the proposal population (not in primary pairs, preview, or keep/reject). Charter jurisdiction rule: infeasible candidates are never presented as buildable proposals. **Failure policy: a failed calibration gate (or replay check, or abort) invalidates the session for confirmatory analysis — the session is NEVER simply re-run** (re-exposure contaminates test–retest). Replacement = new never-exposed subject under the same frozen protocol, per pre-registered rule.

## SD-10 (2026-08-09) — Confirmatory Q1 is N = 1, stated before software exists

Confirmatory Q1: **N = 1 subject** — the ladder's smallest existence test. The 120 repeated pairs estimate that person's verdict stability; no population-generalization claim. The 80/65 rule applies to that one subject's rate, never to a mean/median/proportion over subjects. Additional people = exploratory replications, analyzed per-person, reported individually, never pooled, never altering the confirmatory decision. Max 2 replacement subjects before the instrument is declared at fault and revised.

## SD-11 (2026-08-09) — Build approved

User approved the Q1 build ("GO") after v4 edits were incorporated into `research\Q1\00-Q1-DESIGN-PROPOSAL.md`. Build proceeds per v4 §10.

## SD-12 (2026-08-09) — Workflow rules (user-mandated, permanent)

1. **Never update .md status/design/memory files mid-work.** Write code → modify → test → verify; ONLY after everything in the chunk is complete and tested, update the .md files. Mid-work updates can become false when the ongoing experiment/test changes the outcome.
2. **Report work in detail in the chat thread** — the chat message must describe in detail what was done, not just point at files.
3. **Every program maintains a debug log file** (separate from the experiment JSONL, which stays analysis-pure): **one file per run**, filename carries UTC date-time + epoch seconds (`debug_<app>_YYYYMMDD-HHMMSS_epoch<secs>.log`, via `utc_run_stamp()`), RUN START banner, UTC-timestamped lines, mirrored to console, flushed per line — so any failed run is separately identifiable and diagnosable from its own file. All code carries descriptive console output and comments stating what each function/class does. Implemented as `common/debug_log.hpp` (also captures raylib's internal trace via SetTraceLogCallback installed before InitWindow).

## SD-13 (2026-08-09) — Every experiment ends in exactly one of three outcomes

1. **Confirmed** — the hypothesis survived the test *within its stated validity domain* (the domain is part of the result, not a footnote).
2. **Refuted** — the hypothesis failed. Record exactly why; the same assumption is never re-used unexamined.
3. **Underdetermined** — the experiment could not distinguish between competing explanations. The next experiment is designed *specifically* to separate them — never a blind re-run.

Every logbook entry closes with: outcome ∈ {confirmed, refuted, underdetermined}, the validity domain, and the follow-up it forces. Applies to instrument-level checks (pilots, integrity tests) as well as the ladder questions. Corollary discipline: after each result, explicitly restate (a) what fact is now proven, (b) what assumptions remain unproven — so proven facts and working assumptions never blur.

**Amendment (user correction, 2026-08-09): formal outcome classifications come ONLY from the pre-registered rule.** For Q1: ≥80% = signal; 65–80% = *signal with noise* (that is the formal outcome, as pre-registered); <65% = stop. Per-stratum and other diagnostics EXPLAIN a result; they never redefine or reclassify it after the fact.

## SD-14 (2026-08-09) — Presentation & tuning discipline (Stage B rules, permanent)

- Behavior/presentation constants are tuned ONLY before the freeze, using dev/pilot data. **Never tuned from confirmatory subjects.**
- Presentation stays plain and fixed: one camera, one light, plain background, flat shading. No cinematic polish, no materials/effects that could become preference signals themselves.
- Claim discipline: the rendering pipeline provides **deterministic, inspectable presentation of the scaffolded consequences** — it proves nothing about realism, and no realism claim is ever made from it.

## SD-15 (2026-08-09) — Confirmatory presentation rules (Stage B.1, permanent)

The debug instrument must never silently become the scientific instrument.

1. **Two UI modes, hard-separated.** `inspect` (dev/pilot: pause/stop/replay, frame-step, slow motion, event jumps, scrub, labeled markers, debug readouts) vs `confirm` (the experiment): **mandatory complete first playback at 1×**, then ONLY Pause/Play and Replay (+ synchronized "Inspect shape" orbit if enabled). No stepping, no slow motion, no event jumps, no scrubbing, always 1×.
2. **No technical event labels for the participant.** Confirmatory timeline = plain progress bar with small UNLABELED dots. Labels (tap/jolt/...) exist only in inspect mode and logs.
3. **Live status line says WHAT, never what it MEANS.** Allowed: "Inspecting stand / Phone approaching / Phone placed / Phone released / Screen tapped / Table disturbed / Phone removed" (derived only from the scenario script). Forbidden on screen, always: stability, wobble, quality, risk, class, stratum, calibration status, any machine interpretation. Machine consequences (amplitudes, classes) live in logs/manifest only.
4. **No appearance ever encodes a machine attribute.** Neutral identical palette for all candidates (phone dark gray, stand medium gray, background light gray, contact proxy neutral tone). The class-colored procedural cartoon is **hard-guarded in code**: confirm mode refuses to run without frozen artifacts (exit 2).
5. **One global camera framing** computed from the envelope of ALL candidates with margin; NO per-variant zoom (perceived size differences are data). Camera path — controlled 360° orbit → exact canonical three-quarter view (az≈38°, el≈18°), fixed during behavior — is part of the frozen, hashed artifact and identical for both panes and all variants. No free camera in confirmatory mode; A/B always share azimuth/elevation/zoom/frame index.
6. **Prompt wording:** "Which would you choose for your phone in this scenario?" Never criterion-collapsing wording ("which is more stable?").
7. **Orbit policy** (auto every trial vs logged on-demand "Inspect shape") is decided by the pilot BEFORE freeze; on-demand requests are logged evidence (`inspect_shape`, orbit_count).
8. **Pixel differences never close perceptibility.** Automated diffs are integrity floors only. The perceptibility assumption is closed exclusively by a human check.
   **Amendment (user decision, 2026-08-12): the user is the SOLE human verifier for this project — no external/naive observers, no blind requirement.** Wherever "human verification" is needed, the user decides and verifies personally. PO-1 (user's three-pair check) therefore stands as the perceptibility closure. Recorded as the user's explicit call as project decision-maker.

## SD-7 (from user session rules, 2026-08-09) — Environment discipline

Everything (code, tools, downloads, logs, memory, temp files) lives inside `D:\personal project\NEXA-4\only_for_testing\` on D-drive. Scripts in `future_testing\testing_script\`. Deep open-source research before code, every question. All code in C++. One question at a time, slowly, in depth.
