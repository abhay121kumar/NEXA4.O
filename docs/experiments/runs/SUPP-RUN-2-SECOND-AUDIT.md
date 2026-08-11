# Supplemental run 2 — second independent audit

**Date:** 9 August 2026  
**Status:** EXECUTED — audit valid; v1.1 **NOT CLEAN**  
**Stage boundary:** Stage 4 remains open.

## Result

The stored v1.1 result (`60/60`, `11/11`, E1–E7 regression `7/7`) reproduced. That reproduction did not make the apparatus complete.

The frozen second audit ran 13 predeclared counterexamples twice. Both processes exited 0, both stderr streams were empty, and the original stdout bytes were identical with SHA-256 `59039A3AA20F6AE15DF19079765CADE1951C8F345AF29892C5F9BEE0F3EAB834`.

- 13/13 audit discriminators reproduced;
- 10 additional implementation defects reproduced; and
- 3 verification/evidence defects reproduced.

## Verification defects

1. `verify_review_claims_v1.py` typed `CONFIRMED` directly for REP4.
2. It typed `CONFIRMED` directly for REP5.
3. Its REP1 check found the wrong-projector control but returned no E5 hit, while the narrative claimed both examples were independently verified.

One earlier counterexample is enough to refute the universal claim that no earlier suite had detection power, so REP1's basic correction survives. The “15/15 verified by computation” headline does not survive unchanged.

## Additional implementation defects

| Audit row | Reproduced result |
|---|---|
| A04 | empty authority string releases a high-consequence proposal |
| A05 | empty-authority formula resolution executes and emits `33,200 N` |
| A06 | empty-authority transition displaces a competing state claim |
| A07 | two cyclic transition relations crash with `IndexError` |
| A08 | duplicate threshold events yield different verdicts when reordered |
| A09 | duplicate presence rules yield different verdicts when reordered |
| A10 | undeclared unit `slug/hour` crashes with `KeyError` |
| A11 | an extra `invented-term` is silently ignored and execution succeeds |
| A12 | `undetermined` and invalid release dispositions are treated as satisfied |
| A13 | `{authorized: true}` alone waives a release criterion without party, authority basis, scope, effectivity or reason |

These findings do not re-open the ten exact R02–R11 counterexamples fixed by v1.1. They show that each repair was too narrow around its authored row. In particular, storing an authority field is not the same as validating authority, and rejecting one missing term is not the same as validating a formula specification.

## What still survives

- the original v1 defects remain correctly identified;
- the exact v1.1 authored rows still reproduce 60/60;
- its eleven selected injected faults turn named rows red without crashing;
- the frozen thrust arithmetic and uncertainty numbers reproduce under their declared inputs;
- the authoritative E1–E7 outputs still reproduce; and
- no human-facing claim was tested.

## Custody

| Artifact | SHA-256 |
|---|---|
| frozen second-audit specification | `6C7C3C6D172B2646B9F68BDD4257DE99579ACFCB1B1F6C4730697388BB1F93A4` |
| second-audit implementation | `CC02BD54674E12B137D6112F1949D938EB26059C8D9BFFE4B8C30912E4A22E0C` |
| second-audit runner | `8A76F112ECE494F31E723B0C2046767564F8E286A3342ACE32B88EF4D35AE726` |
| raw audit output | `59039A3AA20F6AE15DF19079765CADE1951C8F345AF29892C5F9BEE0F3EAB834` |
| audit package | `497737C46A62B683355F81DD91C57AE99FD2F6A3C777516334C523F37D8AB36E` |

Artifacts: [`../STAGE-4-SUPPLEMENT-v1.1-SECOND-AUDIT-SPEC-v1.0.md`](../STAGE-4-SUPPLEMENT-v1.1-SECOND-AUDIT-SPEC-v1.0.md) · [`SUPP-RUN-2-SECOND-AUDIT-output.json`](SUPP-RUN-2-SECOND-AUDIT-output.json) · [`SUPP-RUN-2-SECOND-AUDIT-package.json`](SUPP-RUN-2-SECOND-AUDIT-package.json)

## Disposition

The v1.1 files remain unchanged as history. A v1.2 correction must address A01–A13 with predeclared regression rows and detection-power checks before the supplement can support Stage 4 review.
