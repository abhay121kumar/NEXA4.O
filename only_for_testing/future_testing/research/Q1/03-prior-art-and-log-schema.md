# Q1 Deep Research — Part 3: Prior-Art Experiment Software, Data Schemas, Analysis Plan

> Produced 2026-08-09 by deep open-source research (web-sourced, URLs inline). Status: RESEARCH INPUT — feeds the Q1 design doc. No code decisions final until synthesis.

---

## 1. Design patterns from mature open-source experiment software

### 1.1 jsPsych — the strongest source of conventions to copy

**Trial/block/timeline structure.** jsPsych organizes everything as a *timeline*: an ordered array of trial objects, where each trial declares a `type` (plugin) plus parameters. Timelines nest: a parent node with a `timeline` array applies shared parameters to all children (children can override). Repetition/variation is factored out into `timeline_variables` (an array of parameter dictionaries) referenced from trials via `jsPsych.timelineVariable()` ([jsPsych timeline docs](https://www.jspsych.org/7.0/overview/timeline/)). Control flow lives on the timeline node: `repetitions`, `loop_function`, `conditional_function`, `on_timeline_start/finish` (same page). **Takeaway for C++:** separate the *procedure* (a declarative trial list / block plan) from the *engine* that walks it; drive variation from a table of per-trial parameter dictionaries, not from code branches.

**Randomization/counterbalancing.** Randomization is declarative on the timeline node — `randomize_order: true` and a `sample` parameter with types `"with-replacement"`, `"without-replacement"`, `"fixed-repetitions"`, `"alternate-groups"`, `"custom"` ([timeline docs](https://www.jspsych.org/7.0/overview/timeline/)). A dedicated randomization module provides `shuffle`, `shuffleNoRepeats(array, equalityTest)`, `sampleWithReplacement` (with weights), `sampleWithoutReplacement`, `factorial(factors, repetitions)`, `randomID`, plus distribution samplers; crucially, `setSeed()` swaps `Math.random` for the seedable `seedrandom` PRNG and **returns the seed so you can save it into the data** — the docs literally show `jsPsych.data.addProperties({rng_seed: seed})` ([jsPsych randomization reference](https://www.jspsych.org/v8/reference/jspsych-randomization/)). True counterbalancing *across* participants requires external state; within-participant randomization is seeded sampling ([GitHub discussion #1532](https://github.com/jspsych/jsPsych/discussions/1532)).

**Trial-level data conventions.** Every trial automatically records: `trial_type` (plugin name), `trial_index` (0-based across the experiment), `time_elapsed` (ms from experiment start to trial end), `internal_node_id`; plugins add `rt` (ms), `stimulus`, `response` ([plugins docs](https://www.jspsych.org/7.0/overview/plugins/); [data reference](https://www.jspsych.org/7.0/reference/jspsych-data/)). Worth copying: per-trial `data` parameter (arbitrary key-values merged into the record) and `jsPsych.data.addProperties()` to stamp subject/session/condition IDs onto *every* row ([data overview](https://www.jspsych.org/7.0/overview/data/)). `save_trial_parameters` forces the *resolved* value of dynamic parameters to be saved — log what was actually shown, not the generator.

### 1.2 PsychoPy

Default "long-wide" CSV: **one row per trial, chronological**, "one column for every single piece of information available in the experiment" ([PsychoPy data outputs](https://psychopy.org/general/dataOutputs.html)). Also writes per-condition summaries, a pickled `.psydat` that can regenerate the CSVs, and chronological log files the docs admit are "rather difficult to use for data analysis" — a warning against relying on free-text logs. Default naming: `participant_experimentName_date`. `TrialHandler`/`ExperimentHandler` separate trial sequencing from data accumulation ([psychopy.data API](https://psychopy.org/api/data.html)). **Takeaway:** one-row-per-trial flat table with everything denormalized is the analysis-friendly format; free-text logs are debug-only.

### 1.3 OpenSesame

A `logger` item at the end of the trial sequence writes **one CSV row per trial**; default = log *all* scalar variables ([OpenSesame logging manual](https://osdoc.cogsci.nl/3.2/manual/logging/)). Runner prompts for `subject_nr`, derives `subject_parity` for rotation-based counterbalancing ([counterbalancing manual](https://osdoc.cogsci.nl/4.1/manual/counterbalancing/)). **Takeaway:** "log everything scalar, every trial" is a safe default; deterministic counterbalancing from subject number is standard for tiny-N.

### 1.4 lab.js

Long-form dataset, one row per component, with `sender`, `sender_type`, `sender_id`, `timestamp` in **ISO 8601**; timing columns `time_run`, `time_render` (frame content became visible), `time_end`, `time_commit`, derived `duration`; plus `response`, `correctResponse`, `correct`, and `ended_on` (`response`/`timeout`/`skipped`/`aborted`) ([lab.js data format reference](https://labjs.readthedocs.io/en/latest/reference/data%20format.html)). **Takeaway:** separate *render time* from *logical start*; record explicit `ended_on`; dual clocks (ISO 8601 wall + monotonic ms).

### 1.5 Psychtoolbox

No standard data layer — community cookbook: settle on a struct convention, save incrementally (crash loses at most a batch), make sessions "self-archiving" — store alongside the data everything needed to reproduce the experiment ([PTB cookbook](https://github.com/Psychtoolbox-3/Psychtoolbox-3/wiki/Cookbook:-saving-data); [ptb_experiment_template](https://github.com/JnsLns/ptb_experiment_template)). **Takeaway:** absence of a standard is the cautionary tale; "self-archiving" (app version, parameters, replay info in the data) is the piece to steal.

### Conventions to copy into the C++ tool (synthesis)

1. One self-contained record per trial event; flat keys.
2. Auto-fields on every record: `trial_index`, `trial_type`, monotonic clock, subject/session stamped on every row.
3. Declarative trial plan + seeded sampling; save the seed in the data.
4. Log resolved stimulus parameters, not references to code.
5. Dual clocks: ISO 8601 wall time + monotonic ms; separate render-time from trial-start.
6. Explicit trial termination reason (`ended_on`).
7. Incremental append-only writes; crash loses at most the current line.

---

## 2. Data format standards: BIDS (beh), Psych-DS, jsPsych JSON

- **BIDS events**: `_events.tsv` requires `onset` (s) and `duration` (s); optional standardized `trial_type`, `response_time` (seconds, not ms), `value`, `stim_file`, `HED`. Extra columns allowed, documented in JSON sidecar; missing = `n/a` ([BIDS events spec](https://bids-specification.readthedocs.io/en/stable/modality-agnostic-files/events.html)).
- **BIDS behavioral**: `sub-<label>/[ses-<label>/]beh/`, filename `sub-<label>[_ses-<label>]_task-<label>[_acq-<label>][_run-<index>]_<suffix>`; sidecar JSON carries `TaskName`, `TaskDescription`, `Instructions` ([BIDS beh spec](https://bids-specification.readthedocs.io/en/stable/modality-specific-files/behavioral-experiments.html)).
- **Sidecar data dictionary**: per-column `{"Description", "Units", "Levels"}` ([BIDS data summary files](https://bids-specification.readthedocs.io/en/stable/modality-agnostic-files/data-summary-files.html)).
- **Psych-DS**: `dataset_description.json` (JSON-LD, schema.org `Dataset`: `name`, `description`, `author`, `variableMeasured`) + `data/` CSVs named `([a-z]+-[a-zA-Z0-9]+)(_...)*_data.csv`; validator enforces columns match metadata ([Psych-DS](https://psych-ds.github.io/); [docs](https://psychds-docs.readthedocs.io/en/latest/)).
- **Verdict:** no standard mandates JSONL, but "BIDS-flavored JSONL" (BIDS field names/units + BIDS/Psych-DS file naming + JSON sidecars) is trivially convertible to `_events.tsv` or `_data.csv` and is the recommended pattern.

---

## 3. Bradley-Terry & GP preference-learning input requirements

### R `BradleyTerry2`
`BTm()` accepts (1) binomial counts `cbind(win1,win2), player1, player2`, or (2) binary per-contest `outcome=1, winner, loser` ([CRAN vignette](https://cran.r-project.org/web/packages/BradleyTerry2/vignettes/BradleyTerry.html); [BTm man](https://rdrr.io/cran/BradleyTerry2/man/BTm.html)).
- **No native ties** → Q1 UI should force choice (2AFC, no tie button); log still carries a `tie` field (always false) for forward compatibility.
- Item covariates join on item ID → log needs stable stim IDs; parameters live in a manifest keyed by ID.
- Contest-level covariates (the "home advantage" pattern) → **screen position (left/right) must be logged per side per trial** so an order-effect term is fittable.

### Python `choix`
Items = consecutive ints `0..n-1`; pairwise data = list of `(i, j)` = "i beat j" (winner first). Also consumes top-1 lists, rankings. No ties. `alpha` regularization matters for sparse small-N ([choix data types](https://choix.lum.li/en/latest/data.html); [API](https://choix.lum.li/en/latest/api.html)). → Deterministic `stim_id → int` mapping lives in the stimulus manifest.

### C++ implementations
No mature maintained C++ BT library exists ([GitHub topic](https://github.com/topics/bradley-terry-model)). Correct architecture: **C++ instrument only logs; model fitting happens in Python/R reading the JSONL** — which matches the pre-registered "analysis from logs alone" rule anyway.

### GP preference learning (Chu & Ghahramani 2005)
Consumes instances with **feature vectors** x ∈ R^d + pairwise preferences u ≻ v; probit on latent utility differences ([ICML 2005 PDF](https://icml.cc/Conferences/2005/proceedings/papers/018_Preference_ChuGhahramani.pdf)). → Every `stim_id` must resolve to the full parametric feature vector (inline in log or hash-pinned manifest). Keep/reject verdicts feed logistic/GP-classification `(x_i, y_i ∈ {0,1})`.

**A pairwise log row must contain:** stable `stim_id` both sides (+ manifest int index), explicit `winner`/`loser` (not just "left"), position of each side, `tie` flag, subject/session IDs, RT, hash-pointer to parameter vectors. Sufficient unchanged for BradleyTerry2, choix, and Chu-Ghahramani GP.

---

## 4. Test-retest agreement analysis: metrics, formulas, reference implementations

2×2 table of session-1 vs session-2 verdicts: a = keep/keep, b = keep→reject, c = reject→keep, d = reject/reject; n = a+b+c+d.

- **(a) Percent agreement**: p_o = (a+d)/n — simple but chance-inflated ([Cohen's kappa, Wikipedia](https://en.wikipedia.org/wiki/Cohen%27s_kappa)).
- **(b) Cohen's kappa**: κ = (p_o − p_e)/(1 − p_e), p_e = [(a+b)(a+c) + (c+d)(b+d)]/n². CI via Fleiss–Cohen–Everitt asymptotic SE or bootstrap. Landis–Koch benchmarks are opinion-based; beware the **prevalence problem** (if subject keeps almost everything, κ collapses despite high raw agreement). Report p_o AND κ AND marginals. Validate against R `psych::cohen.kappa` ([docs](https://personality-project.github.io/psych/reference/kappa.html)) and `sklearn.metrics.cohen_kappa_score` ([docs](https://scikit-learn.org/stable/modules/generated/sklearn.metrics.cohen_kappa_score.html)).
- **(c) McNemar's exact test** for systematic s1→s2 shift: statistic = min(b,c); p = two-sided binomial p=0.5 on b+c discordant pairs. Exact is right at n=30. Reference: `statsmodels mcnemar(exact=True)` ([docs](https://www.statsmodels.org/dev/generated/statsmodels.stats.contingency_tables.mcnemar.html)).
- **(d) ICC** — only if graded ratings are added later; `pingouin.intraclass_corr` gives all six forms; test-retest = ICC(A,1) ([pingouin docs](https://pingouin-stats.org/generated/pingouin.intraclass_corr.html)).
- **(e) Within-session consistency**: Kendall–Smith coefficient ζ = 1 − d/d_max, d = # circular triads; d_max = n(n²−1)/24 (n odd), n(n²−4)/24 (n even) ([consistency coefficient discussion](https://www.researchgate.net/publication/228455621_The_number_of_circular_triads_in_a_pairwise_comparison_matrix_and_a_consistency_test_in_the_AHP); applied in [arXiv:2008.05505](https://arxiv.org/pdf/2008.05505)). ITU-R BT.500 builds observer-reliability checks from **repeated presentations** inserted in random order ([BT.500-14 PDF](https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.500-14-201910-S!!PDF-E.pdf)).
- **(f) Score-level stability**: fit BT scores per session; Spearman ρ / Kendall τ between the two score vectors — the metric Q3+ actually cares about.

---

## 5. Randomization audit trail & deterministic replay

1. **Seed a named PRNG and log the seed in the data itself** (jsPsych `setSeed()` pattern). For C++: log engine name (`std::mt19937_64`), seed, AND a named draw protocol — identical seeds diverge if draw order changes between app versions.
2. **Log the materialized order too, not just the seed.** Write the fully-resolved planned trial order into `session_start`; emit per-trial `stimulus_shown` events. Third party verifies both directions: seed → re-derived order, and order → observed events (event-sourcing replay principle; PTB self-archiving).
3. **Pre-registration:** OSF Prereg has a dedicated randomization item — method specified, not just source ([OSF Prereg form v1](https://cran.r-project.org/web/packages/preregr/vignettes/form_OSFprereg_v1.html); [OSF preregistration](https://help.osf.io/article/145-preregistration)). Registered-report practice: commit seeds, scripts, decision rules, analysis code in one immutable timestamped record; deviations get a "Transparent Changes" doc ([COS guide](https://www.cos.io/blog/choosing-preregistration-template-guide-for-researchers)).
4. **Concrete replay check to pre-register for Q1:** a `replay_check` script that (i) reads `session_start.rng`, (ii) re-runs the documented shuffle protocol, (iii) asserts byte-equality with `planned_order`, (iv) asserts `stimulus_shown` sequence matches `planned_order` (modulo aborts visible via `ended_on`/`session_end`). PASS/FAIL is itself an analysis output.

---

## 6. Session/subject management for tiny-N studies

- **File naming:** BIDS entities — `sub-01/ses-01/beh/sub-01_ses-01_task-<label>_run-01_events.jsonl`. Date belongs *inside* the file; identity in the name.
- **Registries:** `participants.tsv` (+ `participants.json` dictionary); per-subject `sub-01_sessions.tsv` (`session_id`, `acq_time` ISO 8601) — records the retest interval.
- **Consent:** keep out of the data tree or restricted sidecar; minimize identifying metadata.
- **Instrument versioning:** stamp **app version + git commit + stimulus-set SHA-256 into every session's `session_start` event** so a stray file is self-describing (BIDS `GeneratedBy` for derivatives; PTB self-archiving).

---

## 7. Existing pairwise-preference + reliability tooling (patterns to steal)

- **`pwcmp` (Mantiuk, Cambridge)** — Thurstone Case V scaling of pairwise experiments; raw CSV is almost exactly our schema: `observer, session, scene, condition_A, condition_B, is_A_selected`; per-observer **outlier analysis via likelihood scoring** (flag at `dist_L > 1.5`); bootstrapped CIs (500–1000 resamples) ([GitHub](https://github.com/mantiuk/pwcmp)). Companion: [pwcmp_rating_unified](https://github.com/gfxdisp/pwcmp_rating_unified); [Perez-Ortiz et al. 2019](https://www.cl.cam.ac.uk/~rkm38/pdfs/perezortiz2019unified_quality_scale.pdf).
- **ASAP (gfxdisp)** — active sampling for pairwise comparisons via expected-information-gain; consumes a winner/loser count matrix. This is the reference algorithm for Q4/Q5 probe selection ([GitHub](https://github.com/gfxdisp/asap); [arXiv:2004.05691](https://arxiv.org/abs/2004.05691)). Related: [LBPS-EIC](https://github.com/shimamohammadi/LBPS-EIC).
- **Netflix `sureal`** — subjective score recovery; pairwise datasets as (subject, compared asset_id) tuples; `THURSTONE_MLE` and `BT_MLE` solvers; production-grade raw-judgments-vs-model separation ([GitHub](https://github.com/Netflix/sureal)).
- **ITU-R BT.500** protocol tricks: random presentation order, ~5 discarded warm-up ("dummy") presentations, sessions ≤ 30 min, repeated presentations embedded to measure intra-observer reliability ([BT.500-14](https://www.itu.int/dms_pubrec/itu-r/rec/bt/R-REC-BT.500-14-201910-S!!PDF-E.pdf)).

Patterns to steal: (1) pwcmp's row format + per-observer outlier likelihood; (2) sureal's raw-vs-model separation; (3) BT.500's warm-up trials + embedded repeat pairs within-session; (4) ASAP's count-matrix interface as the contract Q4/Q5's selector reads.

---

# Deliverables

## (a) Proposed JSONL log schema — `nexa.q1.v1`

One UTF-8 JSON object per line, append-only, flushed per line. **Every** line carries the envelope: `evt`, `seq` (0-based line counter), `t_iso` (ISO 8601 wall clock with offset), `t_ms` (monotonic ms since `session_start`), `subject_id`, `session_id`.

**`session_start`** — audit-trail anchor:

```json
{"evt":"session_start","seq":0,"t_iso":"2026-08-09T10:15:03.412+05:30","t_ms":0.0,
 "subject_id":"sub-01","session_id":"ses-01","task":"q1","run":1,
 "schema":"nexa.q1.v1","app_name":"nexa-q1","app_version":"0.3.1","app_git":"7f3c2e9d",
 "stimset_id":"stimset-9b1f","stimset_sha256":"9b1f4c…64hex","n_stimuli":30,
 "rng":{"engine":"std::mt19937_64","seed":8412396571,
        "protocol":"fisher_yates_v1: shuffle(stim_ids sorted asc) for keep_reject; shuffle(pair list sorted lex) then per-pair side coin-flip for pairwise"},
 "planned_order":{"keep_reject":["v017","v003","v025"],
                  "pairwise":[{"a":"v004","b":"v012"},{"a":"v009","b":"v001"}]},
 "display":{"w_px":2560,"h_px":1440,"refresh_hz":59.95,"fullscreen":true,
            "monitor":"...","gpu":"...","render_backend":"OpenGL 4.6"},
 "os":"Windows 11 Pro 10.0.26200","input_devices":["keyboard","mouse"]}
```

**`stimulus_shown`** — one per presentation; `stims` array has 1 entry (keep/reject) or 2 (pairwise); `params` = full parametric feature vector; `params_sha256` pins to manifest:

```json
{"evt":"stimulus_shown","seq":12,"t_iso":"...","t_ms":95012.4,
 "subject_id":"sub-01","session_id":"ses-01",
 "trial_index":5,"trial_type":"pairwise","phase":"main",
 "stims":[{"stim_id":"v017","pos":"left","params":{"twist":0.42,"taper":0.10,"lobes":5},"params_sha256":"c3a1…"},
          {"stim_id":"v022","pos":"right","params":{"twist":0.80,"taper":0.55,"lobes":3},"params_sha256":"88d0…"}],
 "onset_ms":95012.4,"first_frame_ms":95020.7,
 "camera":{"az_deg":30.0,"el_deg":15.0,"dist":2.5},"bg_rgb":[32,32,32]}
```

**`keep_reject_verdict`** — feeds logistic/GP-classification:

```json
{"evt":"keep_reject_verdict","seq":9,"t_iso":"...","t_ms":68601.2,
 "subject_id":"sub-01","session_id":"ses-01",
 "trial_index":4,"trial_type":"keep_reject","phase":"main",
 "stim_id":"v009","response":"keep","response_int":1,
 "rt_ms":2531.7,"onset_ms":66069.5,"ended_on":"response",
 "input":{"device":"keyboard","key":"F"}}
```

**`pairwise_verdict`** — feeds choix / BradleyTerry2 / GP / pwcmp:

```json
{"evt":"pairwise_verdict","seq":13,"t_iso":"...","t_ms":96886.6,
 "subject_id":"sub-01","session_id":"ses-01",
 "trial_index":5,"trial_type":"pairwise","phase":"main",
 "stim_a":"v017","stim_b":"v022","pos_a":"left","pos_b":"right",
 "choice_side":"left","winner":"v017","loser":"v022","tie":false,
 "rt_ms":1874.2,"onset_ms":95012.4,"ended_on":"response",
 "input":{"device":"mouse","button":"left","click_px":[412,700]},
 "is_repeat_pair":false,"repeat_of_trial":null}
```

(`is_repeat_pair`/`repeat_of_trial` implement BT.500-style embedded repeats for within-session reliability.)

**`session_end`** — completion + integrity:

```json
{"evt":"session_end","seq":63,"t_iso":"...","t_ms":848458.3,
 "subject_id":"sub-01","session_id":"ses-01",
 "n_trials_planned":60,"n_trials_completed":60,"completed":true,"abort_reason":null,
 "duration_s":848.46,"sha256_of_lines_0_to_62":"e4b7…"}
```

Rules: unknown fields ignored by readers; missing optional values = JSON `null`; `phase` ∈ {`practice`,`main`} so warm-up trials are excluded by filter, not deletion; enums documented in sidecar. Optional `app_event` lines (focus lost, pause).

**Model-fit mapping (no migration):**
- Q3 BT via choix: `pairs = [(idx[r["winner"]], idx[r["loser"]]) for r in pairwise_verdict]`; `choix.ilsr_pairwise(30, pairs, alpha=0.01)`.
- Q3 BT via R: `BTm(outcome=1, player1=winner, player2=loser)`; position effect via home-advantage pattern.
- Q4 GP: features = `manifest[stim_id].params`; preferences = (winner, loser) rows.
- Q5 active learning: ASAP count matrix `M[i][j] += 1` per winner/loser row.

## (b) Proposed file/dir naming convention

```
study-q1/
  dataset_description.json                  # name, authors, GeneratedBy:[{Name:"nexa-q1",Version,CodeURL}]
  participants.tsv  + participants.json
  stimuli/
    stimset-9b1f/
      manifest.json                         # ordered: stim_id -> int index, params vector, mesh/render hashes
      manifest.sha256                       # = stimset_sha256 logged in every session_start
  sub-01/
    sub-01_sessions.tsv                     # session_id, acq_time ISO 8601, interval_hours
    ses-01/beh/
      sub-01_ses-01_task-q1_run-01_events.jsonl
      sub-01_ses-01_task-q1_run-01_events.json    # sidecar: field dictionary, TaskName, Instructions, app version, seed
    ses-02/beh/
      ...
  derivatives/
    analysis-YYYYMMDD/                      # outputs only
```

Consent forms stay OUTSIDE `study-q1/` (separate restricted folder), referenced by `participant_id` only.

## (c) Exact Q1 analysis outputs (all from JSONL alone)

1. **Replay validation (gate):** re-derive `planned_order` from `rng.seed`+`rng.protocol`; assert equality with logged order and observed `stimulus_shown` sequence. PASS/FAIL per session.
2. **Keep/reject percent agreement:** p_o = (a+d)/n with exact Clopper-Pearson CI.
3. **Cohen's kappa** + 95% CI + session marginals (prevalence problem).
4. **McNemar exact test** (systematic shift): m = min(b,c); p = min(1, 2·Σ_{k=0}^{m} C(b+c,k)·0.5^{b+c}).
5. **Pairwise repeat-agreement between sessions:** fraction identical winner + exact binomial CI; κ on "chose lexicographically-smaller stim" coding; McNemar exact for drift.
6. **Within-session consistency:** (i) agreement on embedded repeat pairs; (ii) Kendall–Smith ζ over complete triads (or triad-violation rate if design incomplete).
7. **Score-level stability:** per-session BT strengths (choix, alpha=0.01); Spearman ρ + Kendall τ between score vectors; bootstrap 95% CIs (500–1000 resamples).
8. **Position-bias check:** P(chose left) vs 0.5, exact binomial.
9. **RT/QC:** median+IQR rt per trial_type per session; rt < 200 ms and > 10 s flagged not dropped; `ended_on != "response"` counts; practice excluded by `phase`.
10. **Cross-consistency:** point-biserial correlation between session BT score and keep/reject verdicts (both trial types measure one latent preference).

**Key architectural conclusion:** the C++ instrument only ever appends self-contained JSONL events; every model in Q3–Q5 (BradleyTerry2, choix, GP-preference, ASAP) consumes (winner, loser [, covariates]) rows or a count matrix — one pandas line away from this schema. No mature C++ BT library exists, and none is needed — analysis stays in Python/R against pinned reference implementations.
