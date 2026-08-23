# Stage 9 independent reproduction brief v0.5

**Status:** RELEASED — 20 August 2026 — by explicit owner direction  
**Named reviewer:** Abhay (acceptance-independent; produced no Stage 9 artifact)  
**Release record:** `STAGE-9-BRIEF-RELEASE-RECORD-2026-08-20.md`  
**Stage 9:** open

This brief was held until the owner explicitly named the reviewer. Release authorizes
one bounded read-only reproduction by the named reviewer only. It does not close
Stage 9 and does not authorize Stage 10.

## Reviewer boundary

Perform this review personally and read-only. Do not edit project files, expand the
corpus, search the internet, or treat unavailable evidence as false. The historical
engineering records are bounded evidence about recorded reality, not NEXA's
architecture. NCR-0941 closure remains missing or undetermined unless the frozen
evidence contains an NCR-specific closure record.

## 1. Mechanical reproduction

From `D:\personal project\NEXA-4`, run:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v05.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.5\STAGE-9-RUN-MANIFEST-v0.5.json
```

It must exit 0 and report:

- overall `status: PASS` with zero failures;
- 7 manifested files checked;
- exact aggregate recipe and freeze-before-run `PASS`;
- preserved v0.4 base verifier `PASS`;
- v0.5 guardrails and their machine-observed test count `PASS`;
- `grade_change: NONE`; and
- `stage9_closed: false` and `stage10_authorized: false`.

Then independently verify the frozen v0.5 controls:

```powershell
python -B experiments\stage9\recorded-reality\verify_freeze_v05.py --project-root . --manifest experiments\stage9\recorded-reality\STAGE-9-V0.5-OVERLAY-FREEZE-MANIFEST.json
python -B experiments\stage9\recorded-reality\test_stage9_guardrails_v05.py
```

The freeze must verify 17/17 files, and unittest must report its own passing count.

## 2. Lane A — independent semantic acceptance

Review all ten assertions in:

`experiments/stage9/recorded-reality/run-v0.4/LANE-A-ASSERTIONS-v0.4.json`

For each assertion, decide whether the complete predicate and status follow from the
exact quotes, declared interpretation, evidence class, scope and limitation.

The mechanical result proves only that 10 assertions declare 29 terms found inside
their quotes. It does **not** prove that those terms exhaust or semantically support the
complete predicate. This is the human review being requested.

Preserve these boundaries:

- A-004 must not silently equate the two NCR identifiers;
- A-005 is missing only within the frozen corpus;
- A-006 distinguishes a planned decision from approval;
- A-008 preserves closed, could-be-closed and under-discussion as different states;
- A-009 remains visual, unverified, undetermined and non-promotable; and
- no assertion establishes NCR-0941 closure or present physical correctness.

Record `PASS` or `HOLD`, with assertion ID and exact reason, for every assertion.

## 3. Lane B — grade-boundary review

Review all five claims in:

`experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json`

Confirm that P5-A, P5-B, P5-C and P5-E support only the stated bounded demonstrations,
that P5-B alone may use `traceable_answer_or_hold`, and that P5-D's
`NOT_BUILT_IN_DECLARED_SCOPE` follows from the computed inventory rather than a typed
completeness assertion. Confirm no claim deserves the top grade.

Record `PASS` or `HOLD`, with claim ID, path, locator and reason, for every claim.

## 4. Reply format

If all checks pass:

> **Stage 9 v0.5 independent reproduction — PASS.** The v0.5 mechanical checks passed.
> I independently reviewed all ten Lane-A predicates and all five Lane-B grade
> boundaries and found no mismatch. I made no edits. This does not close Stage 9 or
> authorize Stage 10.

Otherwise:

> **Stage 9 v0.5 independent reproduction — HOLD.** Mismatch: `[check ID, path,
> locator and reason]`. I made no edits. No Stage 9 closure claim is made.

## Exact limit

This reproduction checks one bounded recorded-reality result and its v0.5 control
overlay. It does not prove complete reality, NCR-0941 closure, complete Point-5
implementation, a definite gap for the approved human purpose, generality, Stage 9
closure or Stage 10 authorization.
