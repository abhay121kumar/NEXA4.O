# Stage 6 CATIA ecosystem proof screen - v1 initial review

**Status:** INSUFFICIENT / NOT A STAGE 6 RESULT, 10 August 2026.

## What ran

The v1 specification and fixture were frozen before implementation. All six retained
source hashes matched. The first runner launch failed twice before test execution: it
looked for `FROZEN` while the legitimate freeze record said `Frozen:`. The failure is
retained in `experiments/stage6/runs/S6-CATIA-SCREEN-v1-PREFLIGHT-FAILURE.txt`.

I corrected that runner defect in place and then obtained two byte-identical successful
stdout results: baseline 10/10 green, and ten deliberate producer-source mutations
turned their named oracle rows red without a crash. The raw successful output is
retained at `experiments/stage6/runs/S6-CATIA-SCREEN-v1-raw-output.json`.

## Why the green result is not accepted

Review of the implementation and independent oracle found four defects:

1. `S6-06` checks the source-ID set taken directly from the **fixture**, not from the
   produced screen. A producer could omit source bindings and still pass.
2. `S6-03` checks that any returned reaction kinds are `preference`, but does not
   require both `RX-1` and `RX-2` to be present.
3. `S6-05` checks that a consequence string exists, but does not represent or check
   that the warning appears before a recommendation as required by the frozen spec.
4. I edited the v1 runner in place after its failed preflight instead of making a new
   version. The failed version is reconstructed only through the retained error/output
   record, so its exact executable identity was not preserved.

The first three defects mean the apparatus cannot establish all ten stated checks.
The fourth is a custody failure. The count `10/10` is therefore a **checker
qualification attempt**, not evidence that the CATIA ecosystem screen holds.

## What remains true

- The source-custody verification did pass for the six source artefacts in the v1
  fixture.
- The preflight failure was exposed rather than converted into a pass.
- The baseline and the particular ten mutations were deterministic after the runner
  repair.
- No person participated. The scripted reactions remain stimuli, not human evidence.

## Required corrective path

Do not modify v1 further. Create a v1.1 specification/fixture/apparatus with:

1. produced source-to-track bindings, including an explicit time/unknown-time record;
2. exact reaction-ID coverage and standing-goal preservation;
3. an explicit response order so pre-recommendation surprise disclosure is testable;
4. bounded affected-set assertions, not only its completeness label; and
5. a new freeze record and source snapshot before execution.

Stage 6 remains open. No selection memo, BRD, product domain, commercial claim,
human-usability claim or Stage 7 work follows from this initial apparatus.
