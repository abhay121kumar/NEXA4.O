# Stage 7 small visible PoC closure

**Status:** CLOSED AS BOUNDED NON-EVALUATED POC  
**Date:** 14 August 2026  
**Formal evaluation:** PRESERVED AND DEFERRED / NOT PASSED

## 1. Owner-visible workflow completed

The owner opened the local interface and completed all four fixed representative
engineering cases through the visible workflow:

`question -> interpretation -> deterministic search -> evidence assembly -> answer/HOLD panel -> human judgment`

The four cases covered:

1. direct engineering-document fact;
2. recorded ECR/DCN process relationship;
3. missing disposition evidence with a NEXA `HOLD`; and
4. scoped temporary-change authority with a permanent-change boundary.

## 2. Judgment record

Canonical project-local record:
`experiments/stage7/poc/runs/poc-judgments.jsonl`

- records: 4;
- unique cases: 4/4;
- duplicate case judgments: 0;
- duplicate event IDs: 0;
- schema/identity/time/reason errors: 0;
- human judgments: 3 `PASS`, 0 `FIX`, 1 `HOLD`;
- first recorded UTC: `2026-08-14T11:04:50.941519Z`;
- last recorded UTC: `2026-08-14T11:54:00.154904Z`;
- bytes: 1,601;
- judgment-record SHA-256:
  `7AECCB5FE732F1B17E4BCFD157487E0BE7906A753649686CA6C65E090D52C8F4`; and
- ordered-reasons SHA-256:
  `D4F13911863847E775CF5EDD3F29F4E394DE87F047A38AF95A94441A05F2F1CA`.

Per-case disposition:

| Case | Human judgment |
|---|---|
| Direct fact | `PASS` |
| Relationship | `PASS` |
| Missing evidence | `HOLD` |
| Authority/status boundary | `PASS` |

The missing-evidence `HOLD` is preserved as an honest bounded outcome. It is not
silently converted to `PASS`, and it does not prevent this workflow PoC from closing:
the required behavior of that case is to expose missing disposition evidence and
avoid invented approval. This record does not claim sealed-key adjudication.

## 3. Technical and evidence result

- exactly four fixed public cases were served;
- both search-index hashes and both authoritative PDF hashes resolved;
- all four short evidence anchors resolved to the declared PDF pages;
- required source, page, revision, time, authority boundary, excerpt and limitation
  fields were visible;
- original retained PDFs were available for drill-down;
- the local browser render passed visual inspection;
- automatic free localhost-port selection passed;
- focused PoC tests passed 8/8;
- the public Stage 7 suite passed 108/108 across 15 files; and
- the server was stopped after the human review.

## 4. What Stage 7 proved

Stage 7 demonstrated on four fixed public engineering cases that a small NEXA slice
can interpret a bounded question, search a declared evidence index, assemble a
traceable answer or `HOLD`, expose authority and evidence limits, provide exact source
drill-down and capture a human judgment.

This supports the product principle:

> NEXA performs the searching and evidence assembly. The human performs the judgment.

## 5. What remains unproven and deferred

This closure does not establish:

- general free-form or full-corpus search;
- Herschel/CATIA-specific replacement capability;
- correctness of the remaining 101 stopped C4 judgments;
- complete truth-set validity;
- 99% precision or recall;
- production-scale performance, isolation or reproducibility;
- nine-participant usability or 80% time improvement;
- private-record fitness;
- C4, C6, C8 or C9 formal PASS;
- evaluated machine execution under C10;
- participant execution under C11; or
- locked formal scoring under C12.

All formal evaluation artifacts remain preserved and versioned. They may be resumed
later under a fresh explicit product-validation decision. They are not destroyed,
weakened or retrospectively reported as passed.

## 6. Closure decision

Stage 7 is closed only as the small visible PoC defined in
`STAGE-7-SMALL-VISIBLE-POC-CLOSURE-CONTRACT-v0.1.md`.

Permitted summary:

> Stage 7 demonstrated the complete NEXA evidence workflow on four fixed public
> engineering cases. Formal accuracy, scale, participant and production validation
> were deferred. No 99% performance or product-readiness claim was made.
