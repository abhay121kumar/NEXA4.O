# Verification-harness failure and retained learning

**Date:** 8 August 2026  
**Status:** PROJECT LEARNING — not a charter amendment, design amendment, experiment approval, or Stage 4 closure record

## Scope

This record concerns the supplemental mathematical, thrust, regulatory-claim, and valid-time/record-time harnesses recorded in:

- `docs/experiments/runs/MATH-PHYSICS-VERIFICATION-REPORT.md`
- `experiments/verify_math.py`
- `experiments/exp_physics_thrust.py`
- `experiments/exp_claims.py`
- `experiments/exp_bitemporal.py`
- `experiments/exp_bitemporal_scale.py`
- `experiments/verify_critique.py`

The original report is retracted in part and retained as failed history. It does not amend Stages 1–3 and does not support Stage 4 closure.

## What the corrective check established

The corrective source inspection and recomputation support these bounded findings:

1. Six of seven answers in the four-coordinate comparison were literal `lambda: False` values. The reported “1 of 7” result measured the harness construction, not a fair rival representation. Retracted.
2. Removing the pressure term leaves a dimensionally valid force expression. Dimensional homogeneity cannot establish that every required physical term is present. The claim that it catches the omission was false. Retracted.
3. The generic modality table was defective: `require` ignored the condition, `permit` ignored whether the action occurred, and `waive` was constant. The “11 of 16” figure has no general evidential value. Retracted; the single installation-prohibition case survives only as a bounded case.
4. Force and issuer authority are necessary distinctions, but a boolean `adopted` field cannot establish compliance. Applicability, subject, required action, effective time, performance evidence, exceptions, and credit remain necessary. The sufficiency claim was retracted.
5. Analytic propagation, finite differences, and Monte Carlo shared the same equation, input set, distribution assumptions, and independence assumption. They cross-check numerical propagation; they are not independent validations of the physical model.
6. The thrust fixture used one mass flow and therefore depended on an undeclared equal-inlet/exit-mass-flow assumption.
7. The state projection selected one overlapping record with `max(valid_from, record_time)`. That is a latest-wins resolution and can conceal a legitimate conflict.
8. Transition events were retained but never consumed by the projection, so fact history and event history could disagree without detection.
9. The 100,000-record check duplicated the selection predicate in its claimed oracle. It tested a narrow, single-subject, append-only selector against itself, not the full configuration structure or dependency propagation.

## Limits of the corrective verifier

`verify_critique.py` confirms important properties of the existing source, but it is not an independent system-validation oracle:

- several checks are text or regular-expression searches rather than behavioral tests;
- the modality function is copied into the verifier instead of exercised from the source under test;
- counting one definition of `F()` does not by itself prove how every numerical path uses it;
- the compliance check searches for field names in a bounded source-text slice rather than evaluating a source-derived compliance fixture;
- the event counter reports three constructed events because it subtracts one from the constructor-call count, while `exp_bitemporal.py` contains four event constructions;
- the 2 percent fuel-addition calculation demonstrates sensitivity to unequal mass flow, but the description of that value as realistic requires an external basis.

Therefore “nine of nine confirmed” means nine selected code-level critique checks returned true. It does not mean the corrected design, physical model, legal interpretation, time-aware structure, human usability, or large-system behavior has been verified.

## What survives

- Dimensional arithmetic catches incompatible quantities.
- The three numerical methods agree for the same synthetic equation and stated uncertainty assumptions.
- A performed installation that violates the stated installation condition is a violation in the retained clause-specific fixture.
- Ignoring coercive force can invent a violation for a non-binding recommendation.
- Previous-action compliance credit requires an explicit, narrowly scoped relation; ordinary lineage alone is insufficient.
- Separating valid time from record time remains a necessary design direction, but the current projection does not establish sufficiency.

## Durable experiment rule

Before a result may be reported:

1. Freeze the question, inputs, expected invariants, failure conditions, and oracle before implementing the harness.
2. Preserve the exact specification, code, input, environment, and output identity for every run. Never edit a failed run's code in place.
3. A reported value must be produced by behavior that could yield a different value; literal verdicts and constant mappings cannot score an experiment.
4. Positive controls, negative controls, and varied outputs are necessary but not sufficient. Mutation tests must include plausible, dimensionally valid, semantically wrong implementations.
5. An oracle must have an independent derivation or authoritative source. Rewriting the implementation predicate is not verification.
6. A rival representation must be implemented in its strongest relevant form and tested against the same frozen questions.
7. Separate arithmetic verification, model verification, source interpretation, physical validation, and human-usability evaluation. Success in one cannot be promoted to another.
8. Preserve conflicts and unknowns. A projection must not turn missing knowledge into nonexistence or select a winner without an explicit authority/resolution rule.
9. Keep failed runs and retractions visible, while ensuring the current status and surviving conclusions cannot be confused with the historical body.

## Next gate

Stage 4 remains open. The next authorized research action is a new corrective supplemental specification and run series, not an edit of the failed harnesses:

1. freeze source-derived physics, regulatory, and time-aware test oracles;
2. implement new versioned harnesses with adversarial mutations;
3. test conflict-preserving projection, event/fact consistency, present/absent/unknown, planned versus observed records, corrections, authority, and both valid-time and record-time queries;
4. run a fair alternative-representation comparison without literal answers;
5. keep human usability explicitly untested until real users perform defined tasks;
6. retain the million-object/high-fan-out benchmark as the declared Q8 handoff rather than treating the current 100,000-record selector as that result.

