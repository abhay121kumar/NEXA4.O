# Stage 9 independent reproduction brief v0.2

> **WITHDRAWN BEFORE RELEASE:** Do not send or use this v0.2 brief. R1-R3 residual
> defects are repaired only in v0.3.

**Status:** PREPARED — NOT RELEASED — OWNER CONTROLS DELIVERY  
**Purpose:** one bounded read-only mechanical and semantic check  
**Do not edit any file**

## 1. Mechanical check

From `D:\personal project\NEXA-4`, run:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v02.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.2\STAGE-9-RUN-MANIFEST-v0.2.json
```

It must report `status: PASS`, 23 manifest files, 15 exact Lane-A quotations, two
corpus scans, a computed 243/243 Lane-B inventory, five recomputed grades and zero
failures.

## 2. Lane A — ten short semantic checks

Open `experiments/stage9/recorded-reality/run-v0.2/LANE-A-ASSERTIONS-v0.2.json`.
For A-001 through A-010, compare each `predicate` and `status` only with its
`verbatim_quote`, `support`, limitation and page. Record `PASS` or the exact mismatch.

For A-009 only, inspect the retained render named in the evidence. Confirm only that
the record honestly remains `UNDETERMINED(...)`, visual/unverified and
non-promotable. Do not treat the render or its summary as source text.

## 3. Lane B — bounded capability checks

Open `experiments/stage9/recorded-reality/run-v0.2/LANE-B-EVIDENCE-PACKAGE-v0.2.json`.
For P5-A, P5-B, P5-C and P5-E, confirm the exact locators support only the stated
bounded behavior. For P5-D, confirm its evidence is empty and the verifier computed
inventory completeness rather than trusting a populated field.

## Reply

If all checks pass:

> **Stage 9 independent reproduction — PASS.** The v0.2 verifier passed. I checked
> all ten Lane-A assertion boundaries, including A-009 as visual/unverified only, and
> the five Lane-B grades. I found no mismatch and made no edits.

Otherwise:

> **Stage 9 independent reproduction — HOLD.** Mismatch: `[assertion/claim, path,
> locator and reason]`. I made no edits.

This reproduction does not close Stage 9 or authorize Stage 10.
