# Stage 9 independent reproduction brief v0.4

> **WITHDRAWN BEFORE RELEASE:** do not send this brief. The v0.4 result is held for
> the residual controls recorded in the v0.5 correction.

**Status:** PREPARED — HELD — NOT RELEASED  
**Owner controls delivery:** yes  
**Stage 9:** open

This brief is intentionally withheld. It may be released only by a later explicit owner
direction. Preparing and testing it does not send, authorize or perform the independent
reproduction.

## Reviewer boundary

Perform this check personally and read-only. Do not edit project files, use an AI to make
the judgments, expand the corpus, search the internet, or treat an unavailable fact as
false. Report only what the declared evidence establishes.

The retained sample is bounded evidence. It is not NEXA's architecture. NCR-0941 closure
must remain missing or undetermined unless the declared evidence contains an
NCR-specific closure record.

## 1. Mechanical reproduction

From `D:\personal project\NEXA-4`, run:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v04.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.4\STAGE-9-RUN-MANIFEST-v0.4.json
```

It must exit 0 and report:

- overall `status: PASS` with zero failures;
- `freeze_before_run: PASS`;
- 19 manifested files checked;
- Lane A `PASS` with 10 assertions, 17 exact quotes, 8 freshly re-extracted PDF pages,
  2 corpus scans, 29 predicate terms checked and 1 visual observation unverified;
- 243 declared and 243 observed Lane-B files with `inventory_complete: true`;
- four `BOUNDED_DEMONSTRATION_ONLY` grades and one `NOT_BUILT_IN_DECLARED_SCOPE`;
- `domain_erasure` `PASS` over 10 contract files and 18 forbidden terms; and
- `stage9_closed: false` and `reproduction_brief_released: false`.

Then run the frozen adversarial preflight:

```powershell
python -B experiments\stage9\recorded-reality\pre-live-v0.4\stage9_preflight.py --rules experiments\stage9\recorded-reality\pre-live-v0.4\P5-GRADE-RULES-v0.4.json --fixture experiments\stage9\recorded-reality\pre-live-v0.4\fixtures\injected-faults-v0.4.json --grader-fixture experiments\stage9\recorded-reality\pre-live-v0.4\fixtures\grader-injected-faults-v0.4.json --artifact-root .
```

It must report 4/4 named generic faults red and 18/18 grader cases matched. In
particular each of these must be red rather than graded: a bounded failing run, a reused
code/run path, PASS assertion lines inside an overall-failed run, a JSON run whose
located item failed, a JSON run whose located object records no outcome, and a `HOLD`
offered to a token that does not declare one. The fixture also contains positive
controls that must still be awarded a grade, so a checker that refuses everything fails
this step.

Finally run the gate's own detection tests:

```powershell
python -B experiments\stage9\recorded-reality\pre-live-v0.4\test_domain_erasure_v04.py
```

It must report 8 tests OK.

## 2. Lane A — ten semantic checks

Open only:

`experiments/stage9/recorded-reality/run-v0.4/LANE-A-ASSERTIONS-v0.4.json`

For A-001 through A-010, decide whether each `predicate` and `status` follows from its
`verbatim_quote` values, `support`, `declared_interpretation`, scope and limitation. The
mechanical verifier has already re-extracted the cited pages from the source PDFs and
confirmed every quote and declared predicate term; you supply semantic judgment, not
document rediscovery.

Required boundary checks:

- A-001 must rely on its declared table-layout interpretation rather than presenting the
  row grouping as directly quoted;
- A-004 must not silently equate the two NCR identifiers;
- A-005 must remain `MISSING` within the frozen corpus, not global nonexistence;
- A-006 must distinguish a planned closure decision from an approval;
- A-007 must distinguish successful testing from universal acceptance or closure, and its
  item count must be readable from inside the quote;
- A-008 must preserve closed, could-be-closed and under-discussion as different;
- A-009 must remain visual, unverified, undetermined and non-promotable; and
- no assertion may establish NCR-0941 closure or present physical correctness.

Record one outcome per assertion: `PASS` or `HOLD` with the exact mismatch.

## 3. Lane B — five capability checks

Open only:

`experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json`

For P5-A, P5-B, P5-C and P5-E, confirm the cited code and retained-run locators support
only the stated bounded behaviour and no more. Confirm specifically that P5-B is the only
claim resting on a `HOLD` outcome and that its token declares one. For P5-D, confirm the
evidence list is empty and that `NOT_BUILT_IN_DECLARED_SCOPE` follows from a computed
243-file inventory rather than a populated completeness claim.

Record one outcome per claim: `PASS` or `HOLD` with path, locator and reason.

## 4. Reply format

If every check passes:

> **Stage 9 v0.4 independent reproduction — PASS.** All three commands passed. I checked
> all ten Lane-A semantic boundaries, including A-001's declared interpretation and A-009
> as visual and unverified only, and all five Lane-B grades. I found no mismatch and made
> no edits. This does not close Stage 9 or authorize Stage 10.

Otherwise:

> **Stage 9 v0.4 independent reproduction — HOLD.** Mismatch: `[check ID, path, locator
> and reason]`. I made no edits. No Stage 9 closure claim is made.

## Exact limit

This reproduction checks one bounded recorded-reality result. It does not prove complete
reality, NCR-0941 closure, revision-C supersession, complete Point-5 implementation,
generality, Stage 9 closure or Stage 10 authorization.
