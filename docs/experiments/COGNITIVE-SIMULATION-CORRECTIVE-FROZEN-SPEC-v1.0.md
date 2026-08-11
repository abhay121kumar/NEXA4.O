# Cognitive-simulation corrective frozen specification v1.0

**Frozen:** 8 August 2026, before implementation of the corrective harness  
**Status:** FROZEN SUPPLEMENTAL SPECIFICATION — Stage 4 remains open  
**Purpose:** audit the mathematical and logical content of eleven synthetic suites without treating simulated behavior as evidence about real people or products

## 1. Inputs preserved as failed/provisional history

| Source | SHA-256 at freeze |
|---|---|
| `experiments/cog_suite.py` | `0DD5AABE549F6A154E7F7761EF7CF5B3E4255EA92F0A703034CA76D872C0EB76` |
| `experiments/proj_suite.py` | `21E83B0D4036A0AF88C51E8624541A8AC61F141E3550D7F12ABCFCCA1CCF53FE` |
| `experiments/chan_suite.py` | `6445550F37DDCD16E8B206F04D2A9E7918E658A60A82E07B977FB1891398A121` |
| `experiments/intent_suite.py` | `3DBEE076ED725FB0FF636092BC46AF647E42415E8DC3749F98BECD300896D00A` |
| `experiments/traj_suite.py` | `0A986B23F0835707BA90461451BF0447BF236EB8B9E837BFD33A7D82F47A9E4A` |
| `experiments/judge_suite.py` | `D017BD77CCFCEF263902F9706CBD66A9CB4D8FF10282E2330971F79569E2FB6C` |
| `experiments/repr_suite.py` | `22706FC1229CC78CE051BCA3C336C0F1CA764C4533C88C4D1B97CA4E03CD285E` |
| `experiments/percept_suite.py` | `703A1EF67791CE1D60BBD6ABA56FBB0A7BFACB8E0EC153B58F9241C445ABD7DC` |
| `experiments/loop_suite.py` | `B4B35F5E16593E21A3FAFEFBC7FEF43D8558A9A8E159915C872F530DA53E3837` |
| `experiments/inventory_suite.py` | `D7B42B764F0A002CFB248D7DF761E46723A5067A5A8EB8B0054952AE6E353DEB` |
| `experiments/invert_suite.py` | `0A3E5E498B3F3A5470A97B0925996944081026B3C601ACC20F47ABE5BBB12EDD` |

The corrective harness must not import or edit these files because several execute measurements and overwrite outputs at import time. It may read them only for explicitly named source-structure checks.

## 2. Epistemic boundary

A synthetic run can establish:

- a mathematical consequence of declared equations;
- a counterexample to a universal claim;
- a reachability or identity property of a declared finite state machine;
- a defect or unused variable in source code;
- sensitivity of an output to an assumption.

It cannot establish human discrimination thresholds, cognitive load, intuitiveness, expertise effects, fatigue, trust, preference formation, ethical harm, or usability without observations from real participants and defined tasks. ISO 9241-210 treats understanding users, tasks and environments and user-centred evaluation as human-centred design activities; a simulated evaluator is not a substitute for that evidence.

## 3. Result vocabulary

- **FALSIFIED:** a constructive counterexample defeats the old universal claim.
- **CONDITIONAL:** the result follows only if the named model assumptions hold.
- **SOURCE DEFECT CONFIRMED:** the code contains the named defect.
- **NOT EMPIRICALLY TESTED:** the simulator assigns the human property rather than measuring it.
- **SURVIVES BOUNDED:** the narrow mathematical or representational property survives the corrective checks.

An all-green harness means only that the frozen audit questions were answered consistently. It cannot mean that the old theory or future product is accepted.

## 4. Frozen checks

### C1 — pairwise comparison is not structurally unable to converge above two dimensions

Use the old suite's own smooth target family:

`U(x) = -sum((x_i - target_i)^2)` on `[0,1]^d`.

Implement a pairwise coordinate ternary search. Each query compares two complete candidates differing in one coordinate. For each coordinate, shrink its interval by `2/3` per comparison. The interval after `m` comparisons is `(2/3)^m`; therefore `m = ceil(log(tolerance) / log(2/3))` comparisons per coordinate suffice for this separable unimodal fixture.

Run dimensions 1, 3, 8 and 12 over twenty deterministic targets. Pass the counterexample if maximum root-mean-square error is below `1e-4`. This falsifies only the universal non-convergence claim; it does not establish human performance.

Negative control: reproduce the qualitative stall of a geometrically shrinking random one-parent search in at least one high-dimensional case. If both algorithms behave the same, the audit cannot attribute the old result to the optimizer.

### C2 — the absolute-versus-delta advantage was encoded in the noise equations

The old suite assigns:

- `sigma_absolute = w * range / ln(3)`
- `sigma_delta = w * gap / ln(3)`

For zero-mean Gaussian error, expected absolute error is `sigma * sqrt(2/pi)`, so the expected ratio is exactly `range/gap`. Verify the analytic ratio against deterministic Monte Carlo within 3 percent for representative cases. Disposition: **CONDITIONAL**, not a measured perceptual advantage.

### C3 — prompt survival was encoded as repeated independent deletion

If every edit independently retains each commitment with probability `p`, expected survival after `n` edits is `p^n`. Verify simulation against that analytic value. Disposition: **CONDITIONAL**. No claim about real prompts, memory, or users may be made.

### C4 — uniform positive visibility guarantees eventual discovery in the declared model

For an undiscovered item independently visible with probability `v > 0` each round, non-discovery after `r` rounds is `(1-v)^r`, which tends to zero. Verify the analytic curve and show that adding a permanently invisible fraction `q` creates a ceiling `1-q`. Disposition: the convergence and ceiling are consequences of the proposal-visibility distribution, not discoveries about tacit intent.

### C5 — faithful goal-warning projection cannot have a constant bound independent of active obligations

Construct `q` independent violated goals, each with a unique necessary witness. Any projection that exposes all violations must contain at least `q` witnesses. Check `q = 1, 4, 16, 64`. Falsify the claim that projection size can remain bounded by a constant as the number of independently relevant obligations grows.

Also construct a dependency counterexample in which a bolt-diameter fact changes stress through a recorded dependency while the fact's direct parameter is not `stress`. A direct-parameter goal filter must miss it; dependency closure must find it.

### C6 — the blank-judge result is generated by the writing rule

Compare two declared models:

- stable judge: preference does not change when a candidate is shown;
- constructed judge: `preference_i = clip(candidate_i + alpha * tendency_i)` when first probed.

Show that the self/cross gap and steering appear only in the second model and disappear when `alpha = 0`. Also show that writing all unknown dimensions on the first evaluated candidate makes the result depend on candidate enumeration order. Disposition: **NOT EMPIRICALLY TESTED**.

### C7 — conflict is unidentifiable when the verdict generator never reads coupling

Construct two judges with identical preferences, weights and probe candidates but different conflict matrices. If the verdict equation omits the matrix, their logs must be identical while the conflict truth differs. Any method using only that log is therefore unable to identify the difference. This is an exact identifiability counterexample, not a statistical ranking.

### C8 — the perceptual safety check compared a formula with itself

Confirm that the old source assigns identical expressions to `true_v` and `pred_v`. Disposition: **SOURCE DEFECT CONFIRMED**. Separately state the valid information-theoretic boundary: if the cue distribution is identical for hard and soft states, no learner can infer hardness from that cue alone; if the simulator makes the distributions different, learnability is an input assumption.

### C9 — the architecture comparison did not match human-attention calls

For the old oracle architecture, count `judge.verdict` calls as `budget * pool`; compare with the declared `budget`. With the frozen default pool of 40, the ratio must be 40. Disposition: the reported oracle-versus-realistic inflation is not a matched-budget result.

### C10 — the seven-category task results were keyed to the answer predicates

Confirm by source inspection that, when the named category is retained, the solver repeats the corresponding truth predicate. The perfect cells establish fixture coverage, not human revision performance, completeness of seven categories, or effect magnitude.

Derive the break-even formula for assumed new-work overhead `h`, rework multiplier `a`, geometry score `F_g`, and retained score `F_r`:

`revision_share* = h / (h + a * (F_r - F_g))`.

Sweep plausible declared values to show that the break-even is assumption-sensitive. No single percentage survives without measured costs and task frequencies.

### C11 — separate-store coherence is `p^n` only under independence

For `n` stores each with marginal correctness `p`:

- independence gives `p^n`;
- without a dependence model, Frechet bounds give `max(0, n*p-(n-1)) <= P(all correct) <= p`.

Calculate the interval for `(p,n) = (0.88,7)` and `(0.96,7)`. Disposition: multiplication is a conditional model, not an exact property of organisations or stores.

### C12 — single-source derivation ensures internal coherence, not world truth

Construct a source and a deterministic but incorrect derivation. Source and output must remain mutually consistent while the output is wrong against an external reference. Disposition: the architecture removes one copy-divergence failure mode; it does not guarantee source correctness, derivation correctness, completeness, or physical validity.

## 5. Integrity requirements

1. New code and output use new versioned filenames; failed-history files remain byte-identical.
2. The harness uses only the Python standard library.
3. Random checks have fixed seeds and analytic expectations.
4. Every stochastic check reports sample size and tolerance.
5. Counterexamples report their exact witness.
6. No pass count is converted into a product, cognitive, ethical, or usability conclusion.
7. The run report records the specification, code, and output hashes.

## 6. Required output

The run must produce:

- `experiments/cross_stage_learning_gap_audit_v1.py`
- `docs/experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1-output.txt`
- `docs/experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`

The run is successful only if all frozen checks execute and the report preserves the distinction between mathematical result, source defect, conditional simulation, and untested human claim.

