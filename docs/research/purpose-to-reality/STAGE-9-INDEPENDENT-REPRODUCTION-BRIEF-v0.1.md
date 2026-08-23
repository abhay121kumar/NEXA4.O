# Stage 9 independent reproduction brief v0.1

**INVALIDATED — DO NOT SEND.** This brief cannot detect the defects recorded in
`STAGE-9-V0.1-RESULT-INVALIDATION-2026-08-19.md`. Use of this brief is prohibited.

**Purpose:** one short read-only check before Stage 9 closure  
**Expected effort:** about 10-20 minutes  
**Do not edit any file**

## What to do

From `D:\personal project\NEXA-4`, run:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.1\STAGE-9-RUN-MANIFEST-v0.1.json
```

The command must exit normally and report:

```text
status=PASS
manifest_files_checked=13
lane_a_assertions_checked=10
lane_b_grades_recomputed=5
failures=0
```

Then open:

`experiments/stage9/recorded-reality/run-v0.1/LANE-B-EVIDENCE-PACKAGE-v0.1.json`

For `P5-A`, `P5-B`, `P5-C` and `P5-E`, inspect the exact cited code locator and
retained run locator. Confirm only this:

> The cited bytes support the stated bounded behavior and do not support the complete
> Point-5 claim.

For `P5-D`, confirm that its evidence list is empty and that the complete declared
inventory is recorded as 243 files.

## Reply format

If everything matches:

> **Stage 9 independent reproduction — PASS.** The read-only verifier passed with 13
> manifest files, 10 Lane-A assertions, five recomputed Lane-B grades and zero
> failures. The four bounded grades are supported only within their stated limits;
> P5-D has no evidence in the complete declared 243-file scope. I made no edits.

If anything does not match, reply:

> **Stage 9 independent reproduction — HOLD.** Mismatch: `[exact claim, path,
> locator or verifier failure]`. I made no edits.

Do not approve Stage 10 in this reproduction. Stage 9 closure remains a separate owner
decision.
