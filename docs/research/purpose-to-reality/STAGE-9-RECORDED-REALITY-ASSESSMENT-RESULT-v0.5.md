# Stage 9 recorded-reality assessment result v0.5

**Status:** BOUNDED VERIFICATION OVERLAY PASS — INDEPENDENT SEMANTIC REPRODUCTION PENDING — STAGE 9 OPEN  
**Run date:** 20 August 2026  
**Base assessment:** preserved v0.4 run  
**Stage 10:** NOT AUTHORIZED  
**Reproduction brief:** PREPARED — HELD — NOT RELEASED

## Outcome

Independent attack confirmed that the numerical v0.4 run results were reproducible,
but found four residual control defects and one vision-boundary defect. This v0.5
overlay corrects only those defects. It does not repeat the source assessment, change
the five Lane-B grades, close Stage 9, or promote any claim.

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

The approved Stage-8 human purpose remains the purpose. Point-5 capabilities describe
parts of NEXA that may help carry that purpose; they are not a substitute purpose.
Where matching recorded reality for the purpose subject is missing, the permitted
Stage-10 boundary is:

`GAP_UNDETERMINED(MATCHING_RECORDED_REALITY_FOR_PURPOSE_SUBJECT_MISSING)`

## Defects independently reproduced

1. The producer could expand bounded-HOLD eligibility and still pass the v0.4 rule
   validator.
2. A declared quote-term subset could pass while leaving other predicate semantics
   mechanically unchecked; 29 present terms were being described too strongly.
3. A file omitted from both domain-erasure populations was invisible to the gate.
4. The v0.4 result verifier required only that `aggregate_recipe` be a dictionary, not
   that it equal the canonical recipe.
5. The promotion-scope document replaced the approved human purpose with the internal
   Point-5 capability objective.

## v0.5 corrections

- bounded-HOLD eligibility is an exact fixed policy: only P5-B's
  `traceable_answer_or_hold` token accepts a bounded HOLD;
- domain-erasure population is an exact ordered set of 10 universal-contract files and
  2 declared sample files, followed by the existing content scan;
- the run aggregate recipe must equal the canonical recipe exactly;
- Lane A now reports only what the mechanical control proves: 10 assertions declare
  29 quote terms that are present; complete predicate semantics remains
  `PENDING_INDEPENDENT_HUMAN_REVIEW`; and
- promotion scope preserves the approved human purpose and the exact underdetermined
  result when corresponding recorded reality is missing.

## Measured overlay result

- freeze manifest: 17/17 files verified with exact recipe and aggregate;
- freeze-before-run: `PASS` through a receipt bound to the freeze hash;
- guardrail tests: 7 tests, count parsed from unittest output, all `PASS`;
- live guardrail evaluation: `PASS`;
- preserved v0.4 read-only verifier: `PASS`;
- v0.5 run manifest: 7/7 files verified, exact recipe `PASS`;
- grade change: `NONE`;
- Stage 9 closed: `false`;
- Stage 10 authorized: `false`; and
- reproduction brief released: `false`.

The retained Lane-B grades remain four `BOUNDED_DEMONSTRATION_ONLY` and one
`NOT_BUILT_IN_DECLARED_SCOPE`. Nothing reached
`IMPLEMENTED_AND_REPLAY_VERIFIED`.

## Canonical artifacts

- v0.5 freeze manifest SHA-256:
  `3AD4D294B4D68AFC82D941AE52417578C251FDAF338ED92DE7260637C7892475`
- v0.5 run-start receipt SHA-256:
  `477940426E3B062A750A08E531051FF2E79D8AA9E4460D1DDE557CEF9EE7FE47`
- v0.5 recorded-reality state SHA-256:
  `907CA93F85B76D662E88983FF7CAE10EB8651DF53B72ED27EA4DD105B6859AB9`
- v0.5 run manifest SHA-256:
  `5F42EE8BC52C0F68F7024B752FE4F8CE91BDB3352E8E3CA691DEDF7D28121D92`

Read-only verification:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v05.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.5\STAGE-9-RUN-MANIFEST-v0.5.json
```

## Boundary

This overlay proves the stated controls and identities only. It does not independently
accept all Lane-A predicate semantics, close NCR-0941, prove revision-C supersession,
strengthen a Lane-B grade, establish a definite purpose-to-reality gap, close Stage 9,
or authorize Stage 10.

The next permitted action is owner release of the held v0.5 brief to a reviewer who is
acceptance-independent of the artifact producer. After that reviewer returns `PASS` or
`HOLD`, the owner separately decides Stage 9 closure.
