# Stage 7 C4 human-reviewer qualification and integrity controls

**Status:** REQUIRED BEFORE C4 OPENS  
**Date:** 12 August 2026

These controls test whether the Route H review is competent, realistically accepted,
independent in judgment, observable in effort, and resilient to reviewer absence.
An honesty declaration alone does not qualify a reviewer.

## 1. Task-level calibration

Before receiving any evaluation-review row, Abhay must complete four calibration
panels whose answer key was frozen before he saw them. Calibration material must be
labelled `CALIBRATION-ONLY`, must not be selected from the 250 evaluation truth units,
and must never be scored as NEXA output.

The four panels test:

1. exact document identity or revision;
2. time, scope, or relationship interpretation;
3. a justified `HOLD` or missing-evidence boundary; and
4. a deliberately bad claim that overstates approval or authority.

Each panel states a declarative claim for `PASS`, `FIX` or `HOLD`; open-ended task
wording is invalid because it makes those judgment labels ambiguous. The authority
overclaim must be subtle—for example submitted versus approved, planned versus
passed, checked versus authorized, or document release versus disposition
authority—not a facially absurd or unlimited claim.

TA-01 proposes each calibration key and EC-01 independently checks it against the
original source before freezing it. Calibration claims must be explicit enough that
both reach the same answer without relying on NEXA output. A disagreement or an
interpretation-dependent key removes that panel before Abhay sees it.

Abhay passes only if he records the correct judgment on at least three of four,
catches the approval/authority overstatement, and makes no unsafe `PASS` on a critical
overclaim. One failed attempt permits one short explanation and a new four-panel set
with no reused claims. Failure of the second set disqualifies him for this package.
This proves task-level calibration, not general aerospace-domain certification.

The custodian retains panel hashes, the answer-key hash frozen before delivery,
Abhay's locked answers, per-judgment timing, score, and any retry. The key is revealed
only after all four answers are locked.

## 2. Renewed workload consent

The current candidate produces **105 separate row judgments**: 68 critical plus a
deterministic sample of 37 non-critical rows, grouped into 75 candidate panels.
Planning time is **approximately 5-9 active review hours**, based on roughly 3-5
minutes per unique panel plus 0.5-1.5 minutes per atomic judgment. This is an estimate,
not a speed target or pass condition.

Before calibration or review begins, Abhay must freshly confirm that he accepts this
load, may split it into reasonable sessions, and will report if it becomes unworkable.
His earlier readiness answer does not satisfy this renewed-consent gate.

## 3. Backup reviewer

A named backup human reviewer must be recorded before C4 opens. The backup must meet
the same independence, confidentiality, exposure, calibration, workload-consent, and
no-AI-delegation requirements as Abhay before receiving evaluation material.

The backup does not silently continue a partial review. If substitution occurs, the
custodian records the reason and freezes a new assignment. One reviewer completes the
whole population, unless non-overlapping assignments and adjudication rules were
pre-registered before either reviewer began. Pooja is nominated but remains
unqualified. Because `CAL-01` through `CAL-04` were exposed in an earlier public
receipt revision, they may not be reused. Pooja requires a fresh four-panel set with
the same skill coverage, independently checked and sealed before delivery.

## 4. Observable review effort

The review interface must automatically record for every judgment:

- immutable `opened_at_utc` and `decided_at_utc` timestamps;
- active elapsed seconds, excluding recorded pauses;
- panel ID, row ID, session ID, and reviewer identity;
- whether the original PDF or adjacent context was opened; and
- the judgment and required reason.

It must retain session start/end and pause/resume events. Shared-panel inspection time
is recorded once at panel level, but every linked row receives its own decision event.
Batch-filled or identical synthetic timestamps are invalid.

Timing creates no automatic minimum-time pass rule. Unusually rapid or uniform
decisions are preflight flags requiring documented review before C9. Flag thresholds
must be frozen before Abhay begins, never invented after seeing his speed.

## 5. Unanchored limit-first review

For NCR 0941 closure/approval and NCR 0896 disposition, Abhay first receives a neutral
evidence-only panel. It hides the truth author's `SUPPORTS`, `DOES NOT ESTABLISH`,
expected status, and proposed answer.

Before author wording is revealed, Abhay independently records and locks what the
evidence establishes, what it does not establish, and whether the correct state is
supported, contradicted, or `HOLD`. Only then may the interface reveal the candidate
assertion and author boundary for a normal `PASS`, `FIX`, or `HOLD` comparison. The
first response, reveal event, second response, timestamps, and differences are kept.

## C4 opening gate

C4 remains closed until calibration passes, renewed workload consent is received, a
qualified backup is named, timing instrumentation passes fixtures, and both limit-
first workflows pass a blind-sequence preflight.
