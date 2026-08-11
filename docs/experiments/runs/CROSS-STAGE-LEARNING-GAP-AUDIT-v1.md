# Cross-stage learning-gap audit v1

**Date:** 8 August 2026  
**Status:** VERIFIED CORRECTIVE AUDIT — synthetic and source-bounded; not human validation  
**Stage effect:** no charter change, no roadmap change, no amendment to approved Stages 1–3, and no support for Stage 4 closure

## Custody

- Frozen specification: [`../COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0.md`](../COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0.md)
- Pre-run correction: [`../COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0-A1.md`](../COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0-A1.md)
- Corrective code: [`../../../experiments/cross_stage_learning_gap_audit_v1.py`](../../../experiments/cross_stage_learning_gap_audit_v1.py)
- Raw output: [`CROSS-STAGE-LEARNING-GAP-AUDIT-v1-output.txt`](CROSS-STAGE-LEARNING-GAP-AUDIT-v1-output.txt)

The eleven old suite hashes matched the frozen registry. The corrective run was executed twice; its output was byte-identical.

| Artifact | SHA-256 |
|---|---|
| frozen specification v1.0 | `F9CE7D83BE9F4906A1D138DE3F0A6C0D490100FC0812AD97B799E1FE1512C045` |
| pre-run amendment A1 | `943FC0C64E4CF4D0EEE786FE87A7365C4DC624C47DEE59841BC550CA14131A03` |
| corrective code | `AC361DDE03A986BC3F6D1F8B3943FA5F621410B03EC230F311B970F5158C5777` |
| byte-identical output | `0D3C0EBB109DCA4CC9D9DBFEFF8382206DABB365C9095FC5BD8F4E6BAF15DC81` |

The audit executed twenty frozen integrity checks and all twenty passed. That means the audit calculations and counterexamples executed as specified. It does **not** mean the product theory, a cognitive theory, or a human-interface claim passed.

## Main findings

### 1. The reported pairwise wall was an optimizer failure

The old suite used one incumbent, one random mutation and an unconditional radius decay of `0.88` after every comparison. Once the radius collapsed, additional interactions could not search a new region.

The corrective harness used only two complete candidates per query on the same smooth target family. Coordinate-wise ternary comparison converged through twelve dimensions:

| dimensions | maximum RMS error, 20 targets | comparisons | old shrinking-random mean RMS at 640 |
|---:|---:|---:|---:|
| 1 | `1.53e-7` | 35 | approximately zero |
| 3 | `1.06e-7` | 105 | `0.029617` |
| 8 | `1.18e-7` | 280 | `0.151989` |
| 12 | `1.12e-7` | 420 | `0.214874` |

Therefore “two-choice interaction does not converge above two dimensions” is falsified for the old suite's own exact, separable, unimodal utility family. This does not show that real engineers will tolerate 420 comparisons or that the same method works on coupled, discontinuous or changing objectives. Research on high-dimensional dueling optimization likewise treats dimensional difficulty as an algorithm/model problem, not a proof of universal impossibility: [Zhang et al., AAAI 2023](https://ojs.aaai.org/index.php/AAAI/article/view/26335).

### 2. The Weber and comparison numbers were input assumptions

The old channel suite assigned Gaussian standard deviations proportional to full range for absolute judgment and to the local gap for delta judgment. For Gaussian error:

`E|error_absolute| / E|error_delta| = sigma_absolute / sigma_delta = range / gap`.

The corrective Monte Carlo reproduced ratios of approximately 997, 19.95 and 4.98 where the analytic values were 1000, 20 and 5. The run verified the algebra, not perception.

A universal `0.02` fraction is not admissible across properties or channels. Human experiments report materially different values and task effects—for example, approximately `0.11` for haptic edge sharpness and improved thresholds with freer exploration, while other haptic tasks vary with object size and shape: [Wijntjes et al.](https://pubmed.ncbi.nlm.nih.gov/24023852/), [Kahrimanovic et al.](https://pubmed.ncbi.nlm.nih.gov/21870206/). Any future threshold must name the property, reference stimulus, channel, task, population and procedure.

### 3. Several headline curves were closed-form consequences of the simulator

- Repeated prompt deletion gives expected survival `p^n`; the reported collapse follows from deleting every unrecalled commitment on every edit.
- Uniform positive visibility makes eventual discovery converge to one in a finite model; a permanently invisible share creates exactly that share as the ceiling.
- The delta advantage is `range/gap` because the two noise equations declare it.
- Seven-store coherence is `p^7` only when store failures are independent.
- Built-in provenance is perfect because the simulator returns the stored label; derived output is perfect because `run_derived()` returns `1.0`.

These are useful sensitivity models when labelled as assumptions. They are not observations.

### 4. Constant-size faithful projection is impossible in the general case

For `q` independent violated obligations, each with a unique necessary witness, any output that exposes every violation requires at least `q` witnesses. The audit constructed `q = 1, 4, 16, 64` and recovered the same lower bound.

The old direct-parameter filter also missed a minimal dependency case:

`bolt diameter -> washer fit -> stress goal`.

A fact about bolt diameter did not carry the direct parameter `stress`, so parameter matching omitted it; dependency closure found it. Goal-aware output therefore needs a declared dependency boundary, conflict handling, priority/aggregation policy, and an explicit count of suppressed obligations. It cannot promise a constant display independent of the number of active obligations.

### 5. The judge findings were written into the judge

The central rule created a blank preference from the first candidate:

`preference_i = clip(candidate_i + alpha * tendency_i)`.

The corrective run compared that model with a genuinely stable preference vector:

- stable model self/cross gap: `0.000000`;
- candidate-writing model at `alpha=.25`: `0.487500`;
- candidate-writing model at `alpha=0`: `0.650000`;
- written-state RMS change after candidate-order reversal: `0.649639`.

The pre-run amendment records an error caught in the first frozen specification: `alpha=0` does not remove anchoring because it still writes `preference=candidate`.

Preference construction is a serious empirical field; Slovic documents elicitation-dependent preference reversals and argues that preferences are often constructed during elicitation. That evidence does not validate this simulator's blank-dimension rule, its displacement equation, or its claimed ethical effect: [Slovic, 1995](https://scholarsbank.uoregon.edu/items/8bfbe1ef-a008-470a-a730-625bfc00c192).

### 6. Conflict recovery was mathematically unidentifiable

`repr_suite.py` created a conflict/coupling matrix, but the verdict generator never read it. The corrective audit generated two different conflict truths with identical preferences, candidates, weights and therefore identical verdict logs. No representation receiving only those logs can distinguish the two worlds.

The earlier tension-graph score was therefore not evidence that the graph recovered the declared conflicts. Its apparent performance arose from class prevalence, metric choice and accidental correlations.

### 7. The perceptual safety test was a self-comparison

The source assigned identical abstract syntax to `true_v` and `pred_v`, making the error zero for both honest and dishonest representations. More generally, if hard and soft states induce identical cue distributions, the best balanced binary decision is chance; if the simulator separates those distributions, learnability was inserted as an assumption.

The suite also gave the active learner the correct action index while smearing passive credit over every dimension, and hardness entered only through the resistance channel. Those experiments demonstrate consequences of information routing, not human intuition.

### 8. The architecture comparison did not match attention

With the frozen default pool of 40, `arch_oracle` called the judge forty times per declared budget unit:

| declared budget | oracle verdict calls |
|---:|---:|
| 8 | 320 |
| 16 | 640 |
| 32 | 1,280 |
| 64 | 2,560 |

The reported approximately 14 percent “inflation” is not a matched-budget estimate. The loop suite also inherited the candidate-writing judge, so its first evaluated candidate could set every blank preference before later candidates were scored.

### 9. Inventory results measured fixture coverage

For six tasks, the retained-category solver repeated the same predicate used to create the truth set. Perfect results were therefore construction, as the attachment partly acknowledged. The suite shows that the chosen data structure can hold seven selected categories and that each was wired to a selected task. It does not establish that seven is complete, that each has the measured effect size, or that engineers solve those tasks in this way.

The break-even is also assumption-sensitive. Under the suite's cost shape:

`revision_share* = h / (h + a*(F_retained-F_geometry))`.

Sweeping only the declared overhead `h` and rework multiplier `a` moved the break-even from `0.0163` to `0.2846`. No single threshold survives without measured costs and revision frequencies.

### 10. One source removes copy divergence, not error

The independent-store formula `p^n` requires independence. With seven stores:

| marginal correctness | dependence-unknown bounds for all correct | independence value |
|---:|---:|---:|
| `0.88` | `[0.16, 0.88]` | `0.408676` |
| `0.96` | `[0.72, 0.96]` | `0.751447` |

A deterministic derivation can also be perfectly repeatable and wrong against an external reference. A source value of 10 passed through a wrong `x * 1.10` derivation produced 11 on every run: internally coherent, externally wrong.

The defensible result is narrower: one authoritative source removes one secondary-copy synchronization failure mode. It does not guarantee source truth, complete intent, correct lowering, correct physics or valid output.

## Suite-by-suite disposition

| Suite | Independent disposition | Bounded learning retained |
|---|---|---|
| COG | Human and universal dimensional claims rejected; fixed-decay optimizer result is real only for that algorithm | Candidate-generation and step adaptation are load-bearing; comparison count grows with dimension and precision |
| PROJ | Zero silent failure is largely guaranteed by selecting every directly violated goal parameter; constant bound falsified | Standing obligations must be checked, with dependency closure and declared suppression |
| CHAN | Fidelity matrix, question ability, attention order and noise advantage were assigned | Channel choice is a candidate design variable; actual fidelity requires task-specific human evidence |
| INTENT | Prompt decay, convergence, provenance and conflict advantage are constructed; reachability covers only the toy grammar | Addressable commitments preserve identity in the toy state machine; harden/soften is a genuine grammar omission there |
| TRAJ | Contract/trajectory outcome depends on invented weights, direct oracle scoring and scenario activation code | Hard constraints cannot be inferred safely from a scalar preference alone in the declared fixture |
| JUDGE | Path dependence and steering are generated by the candidate-writing rule and evaluation order | Proposal path is a plausible risk requiring logging and empirical testing, not a confirmed human effect |
| REPR | Conflict truth is absent from verdict generation; winner rankings depend on hand-built representations and costs | Different projections may serve different operations; no winner or completeness result survives |
| PERCEPT | Safety metric is identical-expression comparison; resistance and active advantage are inserted by information routing | Stable, action-linked feedback is a hypothesis for a future user study |
| LOOP | Attention comparison is 40x unmatched and inherits the mutable judge | Preference inference and constrained search remain separable architectural responsibilities |
| INVENTORY | Solver repeats truth predicates; category count and effect magnitudes are constructed | The fixture covers the seven named information families; completeness and value remain untested |
| INVERT | Perfect derivation, linking and provenance are returned by construction; `p^n` assumes independence | Source-first derivation removes copy divergence but not external error |

## Cross-stage learning

### Stage 1 — research

1. Every claim must carry an evidence class: analytic consequence, source-code property, synthetic sensitivity, human-lab observation, field observation or authoritative external record.
2. Synthetic agents are models under assumptions, not evidence about people. A simulation can reject a universal claim by counterexample but cannot measure an engineer.
3. Human thresholds are property-, reference-, task-, channel- and population-specific. A portable scalar such as `0.02` is inadmissible without matching evidence.
4. Preference construction evidence makes proposal-path influence a serious research question; it does not establish a blank-judge equation.
5. Internal coherence, prediction accuracy, satisfaction, usability and world validity are separate evaluation axes.

### Stage 2 — test material

1. Human-facing claims require representative participants performing representative tasks. NIST describes usability testing in exactly those terms and calls for effectiveness, efficiency and satisfaction evidence: [NIST usability testing](https://www.nist.gov/programs-projects/usability-testing).
2. Future material must include novice and expert tasks, safety-critical change, conflict, correction, authority and multi-party disagreement, with raw interaction records and a frozen analysis plan.
3. Synthetic cases remain admissible only for logic, counterexamples, mutation tests and scale generation; they cannot be the sole material for intuitiveness or learnability.

### Stage 3 — provisional design

1. Keep recorded commitments distinct from inferred preferences. An inference cannot silently become normative intent.
2. A proposal policy is part of provenance because order and coverage may influence later reactions.
3. Output completeness is relative to named active obligations and graph version; it is not a constant-size guarantee.
4. Dependency-mediated goal crossings and simultaneous conflicts must be surfaced; latest-wins and direct-parameter-only selection are insufficient.
5. Record how many obligations or conflicts were aggregated or suppressed, why, and how to reveal them.
6. Label internal coherence separately from external validation and physical correctness.
7. No human-interface mechanism is admitted as intuitive, learnable, safe or manipulation-resistant without appropriate human evidence.

These are candidates for owner review, not silent amendments to the approved v0.4 design.

### Stage 4 — falsification

1. Preserve the eleven old suites as failed/provisional history; their pass counts are not Stage 4 evidence.
2. Use analytic or authoritative oracles before code. Mutation tests must include plausible alternative algorithms and model assumptions.
3. Match budgets, information access, candidate sets and evaluation rules across rivals.
4. Separate source inspection, arithmetic verification, model sensitivity, human evaluation and product validation in every verdict.
5. H7 and all claims about real workspaces or human understanding remain unproven.

## Final disposition

The attachment exposed useful questions, but none of its large behavioral percentages may be carried into the product theory as measured fact. The strongest retained learning is methodological and architectural:

- preserve intent, authority, evidence, dependencies and history as first-class records;
- treat inferred preferences and proposal effects as uncertain and auditable;
- surface goal crossings without promising impossible constant-size completeness;
- validate arithmetic, model structure, human use and world behavior separately;
- never equate internally consistent derivation with reality.

Stage 4 remains open. The next gate is the corrective supplemental specification informed by these constraints, followed separately by a future representative-user protocol for claims that code cannot answer.

