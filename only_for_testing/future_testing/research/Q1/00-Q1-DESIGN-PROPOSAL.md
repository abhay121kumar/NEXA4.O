# Q1 Design Proposal — v4 (FINAL, build approved)

> Status: v4, 2026-08-09. User approved build ("GO") conditional on the three v4 edits below, now incorporated. Build in progress per §10.
>
> **v3 → v4 changes (user-required):**
> 1. Pair strata renamed **low / medium / high machine-separation**. The S-score measures machine-visible design-space separation, NOT subjective difficulty; whether separation tracks human difficulty is a post-hoc empirical question (tested via RT, scrubbing, disagreement). Secondary criterion now: **≥ 90% agreement on the high-separation stratum**.
> 2. Catch variants redefined as **calibration/attention stimuli** — never members of the proposal population (charter: infeasibility belongs to physics, not the judge; infeasible candidates are never presented as proposals). Failure policy changed: **calibration-gate failure invalidates the session for confirmatory analysis; the session is never simply re-run** (added exposure contaminates test–retest). Replacement follows a pre-registered rule.
> 3. **Confirmatory subject count stated explicitly: N = 1** (§6), with the aggregation rule for any additional people fixed before software exists.
>
> Research inputs: [01-methodology-test-retest.md](01-methodology-test-retest.md) · [02-cpp-stack.md](02-cpp-stack.md) · [03-prior-art-and-log-schema.md](03-prior-art-and-log-schema.md) · Standing decisions: [STANDING-DECISIONS.md](../../context_memory/STANDING-DECISIONS.md)

---

## 1. Q1, restated

> **When a person experiences the same proposal-through-time twice (next day, reshuffled, sides swapped), is their verdict stable?**

Stimulus = deterministic scenario playback of a candidate phone stand being used. Decision rule (pre-registered, unchanged): pairwise repeat-agreement ≥ 80% → signal · 65–80% → signal with noise · < 65% → stop.

## 2. Stimulus: pre-rendered deterministic playback artifact (unchanged from v3)

- Parametric phone stand, 8–10 parameters. Fixed ~5–6 s usage scenario: approach → insert → release/settle → tap → small disturbance → stays/oscillates/tips → remove.
- Behavior from closed-form rules on parameters (no physics engine, SD-2).
- Offline **fixed-timestep render** (30 steps/s, wall clock irrelevant), fixed camera path → **frozen frame-sequence artifact** per variant (~150–180 PNG frames), SHA-256-hashed (per-frame + sequence) into the manifest.
- Session instrument is a **frame player**: playback = frames at 30 fps, scrub = frame-index seek, loop = wraparound. Both sessions load the same files, hash-verified at startup; mismatch → refuse to run.
- Precise claim: stimulus *content* identical across sessions by construction; presentation environment held constant (same machine + display both sessions, logged).
- Fallback only: fixed-timestep live render, if pre-rendering proves impractical at build step 3.
- Storage ~2–3 GB; per-trial preload with brief interstitial; A/B panes share one frame index (synchronized by construction).

## 3. Proposal population and pair design

**Proposal population: 30 primary variants. Nothing else is ever presented as a proposal.**
Primaries span the quality range in form and behavior; all are plausible, feasible stands.

**Pre-declared machine-separation score.** S(a,b) = w₁ · behavior-outcome distance (ordinal: tips < rocks-large < rocks-small < stable) + w₂ · normalized parameter distance. Weights fixed in generator config before any human data, hash-pinned.

**What S is and is not.** S measures **machine-visible design-space separation only**. It is NOT a measure of subjective difficulty, and the pre-registration makes no claim that it is. Whether separation tracks human difficulty is a **post-hoc empirical question**, tested after the experiment by correlating stratum with RT, scrub/replay activity, within-session repeat disagreement, and between-session agreement. Only if those correlations hold may later ladder questions treat S as a difficulty proxy.

**Stratification.** The 435 possible primary pairs are cut at S terciles into **low-separation / medium-separation / high-separation** strata. The 120 primary pairs are drawn **40/40/40** (connected graph; each variant ~8 appearances; balanced sides). Two-thirds of the primary set is low- or medium-separation by construction — Q1 cannot pass mainly on trivial comparisons.

- Within-session repeats stratified: **18 repeats, 6 per stratum**, ≥ 20 trials apart, sides swapped.
- The 80/65 rule applies to the full 120; per-stratum agreement reported alongside with CIs.
- Secondary interpretability criterion (pre-registered): **≥ 90% agreement on the high-separation stratum**.

## 4. Calibration/attention trials (not proposals)

- **3 calibration variants**: deliberately defective stands (drops the phone; tips at the disturbance). Internally typed `calibration` end-to-end. They are **not proposals**: excluded from the proposal population, from all 120 primary pairs, from the preview reel, and from the keep/reject block. Consistent with the charter's jurisdiction rule — infeasible candidates are never presented as buildable proposals; these exist purely as instrument calibration.
- **8 calibration trials per session**: calibration variant vs a mid-range primary, same on-screen format, interleaved randomly in the pairwise block. A calibration trial is **passed** when the subject chooses the non-defective side — this is an attention/engagement check on the instrument, not a preference measurement, and it never enters any preference or agreement statistic.
- **Calibration gate:** ≥ 7 of 8 passed, per session.
- **Failure policy (changed in v4):** a failed gate (or failed replay check, or abort) makes the session **invalid for confirmatory analysis. The session is never re-run** — re-exposure to the stimuli contaminates test–retest measurement for that person. See §6 for the replacement rule.

## 5. Trial design and statistics

| Element | Design |
|---|---|
| Pairwise trial (primary) | Side-by-side synchronized frame playback; loops until verdict; pause/scrub/replay logged (SD-4); forced choice, no tie; RT logged |
| Keep/reject trial (secondary) | Single variant, same playback; **30 primary variants only** |
| Calibration trials | 8/session, embedded in pairwise block; gate ≥ 7/8; excluded from all statistics |
| Session structure | Preview reel of the **30 primary variants** (~3 min) → ~5 practice trials (discarded, `phase: practice`) → keep/reject (30) → pairwise block (120 primary + 18 repeats + 8 calibration) with one mid-session break |
| Pair set | 120 fixed pairs, 40/40/40 low/medium/high-separation; pre-registered; identical both sessions; never adaptive |
| Counterbalancing | Random order per session; random L/R per trial; deterministic side-swap on every repeated presentation |
| Session gap | 24–48 h |

**Statistics (per pre-registration):**
- Primary: raw agreement on the 120 primary pairs across sessions + Wilson 95% CI + exact binomial test vs 0.65 (one-sided α = .05); ~97% power for 80 vs 65.
- Secondary: per-stratum agreement with CIs; **≥ 90% on high-separation stratum**; κ = 2p̂ − 1; McNemar exact (session drift); within-session repeat agreement per stratum (noise ceiling); Kendall–Smith circular triads; cross-session Spearman ρ of Bradley-Terry scores; position-bias exact binomial.
- Post-hoc S-validation (exploratory, pre-declared): correlation of stratum/S with RT, scrub-replay counts, repeat disagreement, and between-session agreement. Claims that S tracks subjective difficulty are permitted **only** if these hold.
- Exploratory: pause/scrub density along the scenario timeline; agreement vs scrub activity; agreement vs serial position.
- Validity gates per session: replay check (logs re-derive the session) AND calibration gate. Either fails → session invalid for confirmatory analysis (no re-run; §6).

**Session-time estimate** (pilot-validated per §8): preview ~3 min + practice ~1 min + keep/reject 30 × ~9 s ≈ 4.5 min + 146 pairwise-format trials × ~10 s ≈ 24 min ≈ **~33 min**. Estimate only — protocol numbers are fixed by the pilot.

## 6. Confirmatory subject count and aggregation rule (explicit)

> **Confirmatory Q1: N = 1 subject.** Q1 is the ladder's smallest existence test. The 120 repeated pairs estimate *that person's* verdict stability. **Generalization across people is not claimed by Q1.** The 80/65 decision rule applies to this one subject's agreement rate — not to a mean, median, or proportion over subjects.

- **Additional people (optional):** exploratory replications only. Each is analyzed per-person with the identical metrics and reported individually; agreement rates are **never pooled or averaged**, and replications do not alter the confirmatory Q1 decision. (A multi-person claim would be a new pre-registration with its own aggregation rule.)
- **Replacement rule (pre-registered):** if either session of the confirmatory subject is invalidated (calibration gate, replay check, abort) or the subject withdraws, the entire confirmatory attempt for that subject is **void**; the same subject is never reused for confirmatory Q1 (acquired exposure). Replacement = a new subject with zero prior exposure to the stimulus set, run under the same frozen protocol. Maximum 2 replacements before the instrument itself is declared at fault and revised (which restarts §8). Void-attempt logs are retained and labeled, never analyzed as confirmatory.
- Subject criterion (from the charter's invariant): no design-tool experience; pilot persons excluded.

## 7. Software stack (unchanged)

**w64devkit** (GCC 16.1, portable → `tools\`) · **Manifold v3.5.2** · **raylib 6.0 + raygui 5.0** · **nlohmann/json** · `std::mt19937` + hand-rolled shuffles + materialized-order logging. Three programs: `q1_generator` (geometry + behavior + offline renderer + manifest + STL), `q1_session` (frame player + trial engine + logger + hash verification), `q1_analysis` (all §5 statistics, cross-checked against published reference implementations). Downloads ~100 MB into `future_testing\tools\`; artifacts ~2–3 GB generated locally.

## 8. Log schema — `nexa.q1.v4`

Base per [03-prior-art-and-log-schema.md](03-prior-art-and-log-schema.md). Deltas:
1. `session_start`: artifact info (per-variant `sequence_sha256`, `scenario_id/sha256`, `fps`, `n_frames`), `machine_display_lock`, and `subject_role` ∈ {confirmatory, exploratory, pilot}.
2. `stimulus_shown`: `frames_sha256` per stim, `playback_duration_ms`, `sync: true`.
3. `pairwise_verdict`: `stratum` ∈ {`low_sep`,`med_sep`,`high_sep`} (null on calibration), `s_score`, `frame_at_verdict`, `loops_watched`.
4. Calibration trials: `trial_type: "calibration"` (not `pairwise`), plus `calibration_variant`, `passed` — a distinct event vocabulary so no calibration row can ever be mistaken for a preference verdict.
5. `playback_event`: `action` ∈ {play, pause, scrub, replay, loop}, `playhead_frame_before/after`, `loop_count`.
6. `session_end`: gains `validity` {replay_check, calibration_gate, completed} so invalidation is machine-readable.

## 9. Pilot → freeze → run pipeline

1. **Pilot** (experimenter or convenience person; logs `phase: "pilot"`, excluded from all analysis forever; pilot persons excluded as subjects).
2. **Contingency resolution — pilot-only data, before pre-registration:** if the pilot session exceeds ~35 min → shorten scenario to ~4 s and/or reduce primary pairs 120 → 90 (power stays > 90%). Only adjustment the pilot may trigger.
3. **Freeze** (one commit, hashed, in the pre-registration document): protocol numbers, exact pair list with strata/repeat/calibration assignments, scenario definition, full artifact set + manifest SHA-256s, analysis code, N = 1 statement + replacement rule (§6), invalidation policy (§4), and all if-then contingencies. Nothing changes afterward.
4. **Run:** confirmatory subject after the freeze. Post-freeze deviations → transparent-changes note + affected session invalid for the confirmatory rule.

## 10. Build order (APPROVED — in progress)

1. Toolchain into `tools\`; smoke-test (GCC 16.1 x86_64, Ninja, CMake, space-in-path check).
2. `q1_session` skeleton in `testing_script\q1_instrument\`: window, split-screen synchronized playback of placeholder frame sequences, scrub bar, keyboard verdicts, JSONL logger (session header, verdicts, playback events), hash verification stub.
3. `q1_generator`: parametric phone stand → variants; behavior rules; S-score + strata; offline fixed-timestep renderer → frame artifacts; manifest with hashes; one STL sanity-checked in a slicer.
4. Full trial engine: preview reel → practice → keep/reject → pairwise (primary + repeats + calibration); counterbalancing.
5. `q1_analysis`: replay check, agreement/CI/binomial, per-stratum, κ, McNemar, triads, BT + cross-session ρ, position bias, RT QC, calibration gate, S-validation correlations, playback descriptives.
6. **Pilot → contingency → freeze → confirmatory run** per §9.

## 11. Scope guard (unchanged)

No physics engine · no free camera for the subject (scrub bar only, logged) · no adaptive pair selection · no learning code — Q1 is a pure instrument.

---

## Addendum B.1 (2026-08-09) — Confirmatory-presentation hardening (user-directed, implemented & tested)

Full rules in [STANDING-DECISIONS.md](../../context_memory/STANDING-DECISIONS.md) SD-15. Summary of what changed relative to the body above:

1. **Timeline extended**: each artifact = controlled 360° geometry orbit (2.0 s) → settle (0.5 s) → usage scenario (5.5 s) = 240 frames @ 30 steps/s. Camera path is part of the frozen, hashed artifact; fixed canonical three-quarter view (az 38°, el 18°) during all behavior; one global envelope framing for every candidate, no per-variant zoom.
2. **Two UI modes**: `inspect` (all developer tools) vs `confirm` (mandatory complete first playback at 1×, then Pause/Replay only, + optional synchronized logged "Inspect shape" orbit). Orbit auto-vs-ondemand: pilot decides before freeze. §5's "scrub bar only" is superseded for confirmatory subjects by SD-15 rule 1 (pause/replay/orbit; no scrub); the final allowed interaction set is frozen at §9 step 3.
3. **Participant-safe surface**: unlabeled timeline dots; live status line describing WHAT happens (never meaning); prompt = "Which would you choose for your phone in this scenario?"; neutral identical palette; class-colored dev cartoon hard-guarded out of confirm mode.
4. **Schema deltas** (`nexa.q1.v4` + B.1): `session_start` gains `ui_mode`, `orbit_mode`, `has_orbit`, `blind{enabled,seed,swapped}`; `playback_event.action` adds stop/step_fwd/step_back/jump_event/speed/inspect_shape/inspect_shape_end; `pairwise_verdict` gains `orbits_requested`; `app_event: verdict_blocked_before_first_loop`; `session_end.validity` gains `sync_violations`, `verdicts_blocked`. Inspect-only actions can never appear in confirmatory logs (controls absent by construction).
5. **Perceptibility status corrected**: pixel-level diffs are integrity floors only. The assumption "humans reliably perceive the intended behavioral distinctions" is **OPEN** until the human pilot (blind side assignment, neutral question) is run — a `--blind` mode exists for this.
6. **Session-time note**: artifact is now 8.0 s (was 5.5 s); with orbit-ondemand it stays ~5.5 s per loop. The §8 pilot resolves total session time; orbit length/policy are pilot-tunable before freeze.
