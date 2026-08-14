# Stage 7 C8 operational apparatus state v0.1

**Status:** SYNTHETIC APPARATUS PREFLIGHT MAY PASS; C8 NOT READY  
**Date:** 12 August 2026

Public deterministic tooling exists at `experiments/stage7/human-study/` for synthetic
slot validation, schedule generation, immutable protocol events, paired timing,
facilitator-event validation and current authorization gates. It contains no real
identity, outreach record, private record, task answer or measured result.

The declared public schedule seed is `PUBLIC-SEED-C8-v0.1`. It deterministically
produces exactly 72 synthetic trial slots: nine participants, four generic task IDs
and two conditions. Condition-first allocation is 5/4, and task order rotates
deterministically. Synthetic roster fixtures contain P01-P09 in exact 3+3+3 allocation
and one pre-registered same-perspective reserve for each perspective. They are empty
slots, not enrolled people.

The timing tool requires all 36 participant-task pairs. It computes each eligible
reduction as `(baseline seconds - NEXA seconds) / baseline seconds` and reports their
median only when all 36 outputs completed and passed required gates. Fast-wrong,
failed, withdrawn or intervention-affected pairs are retained with dispositions and
cannot silently improve the passing median.

## Current blockers

- backup acceptance reviewer Pooja is **QUALIFIED** by the timed v0.2 calibration;
- owner recruitment authorization is **FALSE**;
- owner human-run authorization is **FALSE**;
- real candidates/enrolment are **ZERO**;
- private-record authorization and component eligibility are **FALSE**;
- private permissions and privacy/data custodians are absent; and
- C9 is **NOT PASSED**.

Therefore C8 is **NOT READY**. No recruitment, contact, consent collection, private
record receipt, measured trial or evaluated execution is authorized.
