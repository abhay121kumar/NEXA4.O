# Stage 9 independent reproduction brief v0.3

> **WITHDRAWN BEFORE RELEASE:** do not send or use this v0.3 brief. Its verifier
> could not catch a failed located run outcome, an unscoped bounded hold, an
> unexecuted domain-erasure gate or an uncovered predicate term. Those are repaired
> only in v0.4.

**Status:** PREPARED — HELD — NOT RELEASED  
**Owner controls delivery:** yes  
**Stage 9:** open

This brief is intentionally withheld. It may be released only by a later explicit
owner direction. Preparing and testing it does not send, authorize or perform the
independent reproduction.

## Reviewer boundary

Perform this check personally and read-only. Do not edit project files, use an AI to
make the judgments, expand the corpus, search the internet, or treat an unavailable
fact as false. Report only what the declared evidence establishes.

The Herschel/SPIRE material is a bounded evidence sample. It is not NEXA's
architecture. NCR-0941 closure must remain missing/undetermined unless the declared
evidence contains an NCR-specific closure record.

## 1. Mechanical reproduction

From `D:\personal project\NEXA-4`, run:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v03.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.3\STAGE-9-RUN-MANIFEST-v0.3.json
```

The command must return exit code 0 and report:

- overall `status: PASS` with zero failures;
- freeze-before-run `PASS`;
- 18 manifested files checked;
- 10 Lane-A assertions, 15 exact quotes, 2 corpus scans and 8 freshly
  re-extracted PDF pages;
- 243 declared and 243 observed Lane-B files with zero inventory differences;
- four `BOUNDED_DEMONSTRATION_ONLY` grades and one
  `NOT_BUILT_IN_DECLARED_SCOPE`; and
- `stage9_closed: false` and `reproduction_brief_released: false`.

Then run the frozen adversarial preflight:

```powershell
python -B experiments\stage9\recorded-reality\pre-live-v0.3\stage9_preflight.py --rules experiments\stage9\recorded-reality\pre-live-v0.3\P5-GRADE-RULES-v0.3.json --fixture experiments\stage9\recorded-reality\pre-live-v0.3\fixtures\injected-faults-v0.3.json --grader-fixture experiments\stage9\recorded-reality\pre-live-v0.3\fixtures\grader-injected-faults-v0.3.json --artifact-root .
```

It must report 4/4 named generic faults red and 12/12 grader cases matched. In
particular, a bounded failing run, reused code/run path, and PASS assertion lines in
an overall-failed run must each be red rather than graded.

## 2. Lane A semantic boundary

Open only:

`experiments/stage9/recorded-reality/run-v0.3/LANE-A-ASSERTIONS-v0.3.json`

For A-001 through A-010, decide whether each `predicate` and `status` follows from its
displayed verbatim quote, support, scope and limitation. The mechanical verifier has
already re-extracted the eight cited PDF pages and checked the index and exact quotes;
the reviewer supplies semantic judgment, not document rediscovery.

Required boundary checks:

- A-004 must not silently equate the ASED and CASA NCR identities;
- A-005 must remain `MISSING` within the frozen corpus, not global nonexistence;
- A-006 must distinguish a planned closure decision from approval;
- A-007 must distinguish successful testing from universal acceptance or closure;
- A-008 must preserve closed, could-be-closed and under-discussion as different;
- A-009 must remain visual/unverified, undetermined and non-promotable; and
- no assertion may establish NCR-0941 closure or present physical correctness.

Record one outcome for each assertion: `PASS` or `HOLD` with the exact mismatch.

## 3. Lane B capability boundary

Open only:

`experiments/stage9/recorded-reality/run-v0.3/LANE-B-EVIDENCE-PACKAGE-v0.3.json`

For P5-A, P5-B, P5-C and P5-E, check that the exact code and retained-run locators
support the stated narrow behavior and no more. For P5-D, check that evidence is empty
and `NOT_BUILT_IN_DECLARED_SCOPE` follows from the mechanically complete 243-file
inventory rather than a populated completeness claim.

Record one outcome for each claim: `PASS` or `HOLD` with path, locator and reason.

## 4. Reply format

If every check passes:

> **Stage 9 v0.3 independent reproduction — PASS.** Both commands passed. I checked
> all ten Lane-A semantic boundaries and all five Lane-B grades personally and
> read-only. I found no mismatch and made no edits. This does not close Stage 9 or
> authorize Stage 10.

If any check does not pass:

> **Stage 9 v0.3 independent reproduction — HOLD.** Mismatch: `[check ID, path,
> locator and reason]`. I made no edits. No Stage 9 closure claim is made.

## Exact limit

This reproduction checks one bounded recorded-reality result. It does not prove
complete reality, NCR-0941 closure, revision-C supersession, complete Point-5
implementation, generality, Stage 9 closure or Stage 10 authorization.
