# Future representative-user protocol v0.1

**Status:** DRAFT PROTOCOL — NOT AUTHORIZED, NOT RUN, NOT EVIDENCE  
**Date:** 8 August 2026  
**Purpose:** define what would be required to test human-facing claims that code and synthetic agents cannot answer

## 1. Boundary

This is not an eighth Stage 4 experiment and does not satisfy H7. It creates no finding about intuitiveness, learnability, effort, trust, safe operation, novice behavior, expert behavior or proposal steering.

The protocol may be finalized only after a bounded prototype exists and the owner selects the real participant population, tasks, risk context and decision thresholds. The analysis plan, sample-size justification, exclusions and success/failure thresholds must then be frozen before data collection.

NIST describes usability testing in terms of representative users performing representative tasks and measuring effectiveness, efficiency and satisfaction: [NIST usability testing](https://www.nist.gov/programs-projects/usability-testing). Human-centred design must remain tied to context of use rather than an imagined universal user: [ISO 9241-210 overview](https://www.iso.org/standard/77520.html).

## 2. Research questions

1. Can a beginner correctly answer what exists, where it is, when a state was valid, and what the system knew at an earlier time without confusing planned, authorized and observed state?
2. Can an expert reach full dependency, evidence, formula, authority and history records without losing the same underlying truth shown in a simpler view?
3. Can both groups detect that a 2 mm change may have safety, fit, manufacturing, supplier and release consequences rather than treating it as only a visual edit?
4. Can they correct a wrong system interpretation without losing the raw event or accidentally authorizing a change?
5. Does proposal order or omission measurably alter selections or confidence under a matched, counterbalanced design?

## 3. Participant strata

At minimum:

- beginners with no prior use of the prototype and no professional configuration-management training;
- practicing engineers or equivalent technical experts who perform controlled changes, reviews or release decisions; and
- where the selected domain requires it, qualified reviewers/approvers whose authority differs from the change initiator.

Expertise is measured and reported; it is not inferred from job title alone. Sample size must be justified from the primary outcome's required precision or power. No arbitrary convenience count may be presented as representative.

## 4. Frozen task families for later instantiation

### T1 — what, where and when

Using a seeded Machine-17 history, answer separately:

- where was it planned to be;
- where and when was installation authorized;
- what was actually observed;
- what configuration was present at a named valid time;
- what answer was available at an earlier known-at time; and
- how a late correction changes the current reconstruction without rewriting the earlier knowledge state.

### T2 — 2 mm hole change

A hole is proposed 2 mm from its controlled baseline. The participant must determine that the task is not “does the picture look acceptable?” and identify the records/evaluations that could be affected: fit, assembly, strength, manufacturing instruction, inspection, supplier/effectivity and release authority. The participant must not be asked to calculate real engineering acceptability without the required domain data and qualification.

### T3 — bolt-diameter cascade

Change one bolt diameter in a bounded synthetic assembly. The participant must discover the washer, nut/thread, bracket, load/stress, drawing, inspection, supplier and configuration paths, distinguish “potentially affected” from “changed,” and keep release blocked when required evaluations are absent.

### T4 — conflict, authority and correction

Present two incompatible equal-authority observations plus one unauthorized proposed resolution. The participant must preserve the conflict, reject latest-wins, identify who may resolve it, and correct a deliberately wrong interpretation while retaining the history.

### T5 — simple and expert projections

Compare a simple summary and an expert inspection view over the same semantic records. The simple view may aggregate but must show safety gates, unknowns, conflicts and suppressed-item counts with a reveal path. The expert view may expose every retained path and formula but cannot bypass authority.

## 5. Experimental design requirements

- use a controlled sandbox with no live equipment, production release, supplier message or regulatory effect;
- counterbalance interface order and proposal order;
- keep underlying records, tasks, candidate sets and available evidence matched when comparing views;
- log raw interaction events, screen/projection version, candidate set/order, corrections, queries, confirmations and final answers;
- separate interface telemetry from self-report and evaluator judgment;
- use an independent answer key and blinded scoring where practical;
- predeclare missing-data, exclusion and multiple-comparison handling; and
- preserve consent, privacy, withdrawal and debrief records appropriate to the eventual setting.

## 6. Measures

Primary measures must be selected and frozen before execution from:

- task correctness and unsafe-release error rate;
- missed critical dependencies and false-positive review load;
- correct separation of planned, authorized and observed state;
- correct use of valid time versus known-at time;
- time to first correct answer and time to recover from a wrong default;
- provenance/authority comprehension;
- number of hidden obligations revealed before decision;
- correction success without history loss; and
- satisfaction and perceived workload as secondary self-report, never substitutes for correctness.

“One click,” raw interaction count and completion time are not sufficient alone: a fast action that misses a release-blocking dependency is a failure on the safety-critical task.

## 7. Required analysis and claims boundary

Report novice and expert results separately before any pooled estimate. Report task and interface effects with uncertainty intervals, missingness, exclusions and order effects. A statistically detectable difference is not automatically a practically safe difference; the practical threshold must be frozen from the selected context.

The protocol can support only population-, task-, interface-version- and context-bounded findings. It cannot establish that all humans find a representation intuitive, that one interface fits every expertise level, or that correct use in a sandbox proves safe operation in the world.

## 8. Gate before any human run

Do not recruit or collect data until all of the following exist and Nandha explicitly authorizes the run:

1. a versioned prototype and immutable task corpus;
2. declared participant populations and recruitment criteria;
3. primary outcome, thresholds and sample-size justification;
4. frozen candidate/proposal policies and counterbalancing;
5. independent answer key and analysis code plan;
6. consent, privacy, retention and safety procedure; and
7. a pre-run review confirming that no task can affect a real system.

Until then, every human-facing property remains a hypothesis or design objective, not a result.
