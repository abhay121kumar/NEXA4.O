# Stage 7 C4 Abhay main-review pre-open freeze receipt v0.1

**Status:** PASS — HUMAN REVIEW NOT AUTHORIZED OR STARTED  
**Date:** 14 August 2026  
**Custodian:** EC-01

No truth row, panel proposition, expected answer, reviewer key or source content is
reproduced in this public receipt.

## Frozen assignment

- evidence panels: exactly 75;
- unique row judgments: exactly 105;
- critical judgments: all 68;
- deterministic non-critical sample: 37;
- linked-row distribution: 57 panels with 1 row, 10 with 2, 6 with 3 and 2 with 5;
- unique source pages: 55; and
- first-view author/status/answer leakage: 0.

## Controlled limit-first topology

- candidate-boundary reveal paths/events: exactly 2;
- controlled logical panels preserved: 5/5;
- shared controlled material requires both relevant independent locks;
- active composite render QA: 6/6 PASS; and
- neutral first view precedes immutable limit lock and controlled reveal.

## Integrity

- package bindings independently recomputed: 331/331 PASS;
- canonical package: 321 files / 60,004,598 bytes;
- canonical package SHA-256:
  `A97D8DAD947FE41C9CD5EC2F1EE4B5E0EDBB5C65133F4223E8707C456766CBF5`;
- package manifest SHA-256:
  `D7DE9938B5FF7BF2EE9E2E15F7AEB9E1A254EAA450689C172580A47470D57662`;
- reviewer manifest SHA-256:
  `C7D6DFC5E946FC61F95B7152D39B3EC344E826D01C12BC84EF89914EB03143A5`;
- QA SHA-256:
  `28EA6DABA3D2BCEE6D67279E8764A5B3E2BC5C904963F644E0E8B4348656FB05`;
- workflow-contract SHA-256:
  `FEF4B0577A00A44E71C613C91EBEEA2DD2920448384F0BF649D73685B9EF27D5`;
- sealed-resolution SHA-256:
  `9E4EB9450DE4421C4AF1B88602186E18A4EA6FAFBC5B3A523CA9E81FF0834354`.

C3 and C5 canonical custody identities remain unchanged.

## Public content-blind interface

- reference-only config:
  `experiments/stage7/evaluation/human-protocol/fixtures/abhay-main-review-v0.1-reference-only.json`;
- config bytes: 25,076;
- config SHA-256:
  `B09D2DE57E18E819335FB5650A7E7B45D9A920A5E6A2CBBD9DD01A7233B5B4D3`;
- loader validation: 75 panels / 105 rows / 2 reveal paths PASS with zero external
  filesystem I/O; and
- public human-protocol tests: 22/22 PASS.

The interface opens each neutral panel once by default, gathers all linked judgments,
and atomically commits complete panels. It resumes after committed panels without
duplicating their open attribution. An interrupted uncommitted panel is replayed.

No delivery or human review is authorized by this freeze receipt. Abhay must receive
a short operating instruction and the owner must separately authorize opening. C4
and C9 remain fail closed until the review completes and all findings resolve.
