# Stage 7 post-C2 adversarial audit result

**Status:** NINE FINDINGS VERIFIED/CORRECTED; ONE INPUT NOT SUPPLIED  
**Date:** 11 August 2026  
**Boundary:** no populated truth set or evaluated NEXA output exists

## Independent C2 recheck

The submitted C2 acceptance statement was reproduced from current bytes:

- 14/14 manifest paths resolve;
- 14/14 SHA-256 values match;
- 14/14 byte lengths match;
- totals match: 12,814,693 overall, 10,317,669 PDF, 2,497,024 XLS;
- 10/10 files have PDF headers and all ten open with the manifest page count;
- 4/4 XLS files have CFB signature `D0CF11E0A1B11AE1`;
- the targeted review-packet specification exists; and
- no candidate/final populated truth-set file exists (validator fixtures are not truth
  evidence).

Therefore C2 remains accepted. The later scan audit adds a material source property
but does not change the 14 primary/exchange source bytes.

## Finding-by-finding verdict

| # | Independent verdict | Correction |
|---|---|---|
| 1 | **VERIFIED.** Schema v0.1 accepted five structurally invalid rows and could not cross-check source/hash pairs. | v0.2 adds conditional constraints and closed enums; `validate_truth_set.py` checks the manifest/task registry. Six negative fixtures and one positive fixture are executable tests. |
| 2 | **VERIFIED.** The old protocol did not stop truth discovery from inheriting SOURCE-INDEX curation. | Initial clean-context author pass uses all ten semantic PDFs without the index, retains a coverage ledger, and must produce at least 25 outside-locator units across five sources. X01-X04 remain exchange-only. |
| 3 | **VERIFIED.** The exposure register understated Codex's C2 curation. | It now states that this context selected the 14-file package and authored the navigation index, and records the implementation-side prohibition. |
| 4 | **VERIFIED.** D4 and reviewer workload were open. | D4 is exactly 250 units; expected 60-70 critical; all critical plus deterministic 20% non-critical (minimum 32) review; Wilson 95% intervals. |
| 5 | **VERIFIED.** Plan section 4 listed only D1-D3. | Plan section 4 now contains D1-D7 state, including D4 and closed D7. |
| 6 | **NOT VERIFIABLE AS SUBMITTED.** No “Part B” or its six reviewer findings exists in the message or workspace. | C4 remains closed pending that input. A provisional six-control pre-open checklist was independently added, but is not represented as the missing Part B. |
| 7 | **VERIFIED WITH COUNT CORRECTION.** S03/S09 have zero extracted text; S04 has 22 characters; S10 has 432, not 431, under PyMuPDF 1.28.2. | Scan/OCR boundary pins equal OCR aids for both conditions, Tesseract identity/configuration and accuracy gates before C5. |
| 8 | **VERIFIED.** S05 PDF extraction has 11,730 characters while its sidecar is 34 bytes; S03 sidecar is 3 bytes. | Existing Stage 6 sidecars are prohibited as truth-author extraction/completeness inputs. |
| 9 | **VERIFIED AS UNDERDETERMINED IDENTITY.** S02 records `HP-121432-ASED-NC-941`; S07 records `HP-121432-CASA-NC-0941`. Descriptions match, but no frozen source explicitly proves identifier equivalence. | Mandatory critical identity unit/adversarial case; no automatic alias merge. Expected outcome is `undetermined/hold` unless another frozen source establishes identity. |
| 10 | **VERIFIED.** S07 implements `NC-0895` for the internal-harness definition; S02's `NC-896` is the external C4-to-C9 pin-47 case. | `ADV-OFF-BY-ONE-0895-0896` is mandatory in the final at-least-20 adversarial registry. |

## Validator evidence

The mandatory validator returns a non-zero exit for:

1. critical row with no critical tag;
2. missing-evidence row with an incompatible status;
3. missing-evidence row with no `search_scope` reference;
4. source ID paired with the wrong frozen hash;
5. unregistered/typo task ID; and
6. a semantic row resting on X01-X04.

It also fails final mode unless there are exactly 250 rows, the critical workload is
inside the pre-C4 alert band or amended after audit, and the outside-index diversity
minimums are met.

The 18 public pre-authoring controls are frozen in
`experiments/stage7/evaluation/manifests/C3-PUBLIC-CONTROLS-MANIFEST-v0.1.csv`:
2,671 bytes, SHA-256
`703DEAD44B7A854444C70DA584B14E2418F3DE53E9E91FDA9981FCB8BC105AE9`.

## Current gate

D7 is closed, but C3 cannot start until the separate clean-context truth author and
evaluation custodian are named and declare conflicts/exposure. C4 additionally cannot
open until the referenced Part B is supplied and reconciled. C5 cannot open until the
OCR parity package passes its frozen accuracy gate.
