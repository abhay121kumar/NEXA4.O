# Stage 7 held-out relocation map v0.1

**Status:** EFFECTIVE - EXTERNAL CUSTODY VERIFIED
**Date:** 12 August 2026
**Custodian:** EC-01 (`/root/eval_custodian_ec01`)

## Authoritative path map

This is the only public map from former project paths to external custody paths.
Public records should reference the logical names below instead of copying or
reconstructing held-out content in the project tree.

| Logical name | Former project directory | Authoritative external directory | State |
|---|---|---|---|
| `C3-QUARANTINED-v0.1` | `D:\personal project\NEXA-4\experiments\stage7\evaluation\held-out` | `D:\nexa4-heldout\stage7\c3-quarantined-v0.1` | quarantined; read only |
| `C4-CALIBRATION-v0.1-TA01` | `D:\personal project\NEXA-4\experiments\stage7\evaluation\c4-calibration-v0.1-ta01` | `D:\nexa4-heldout\stage7\c4-calibration-v0.1-ta01` | sealed calibration custody |

The former directories are absent. The external directories resolve exactly to the
paths shown above.

## Move receipts

The before and after inventories contain one record per file with a root-relative
`/` path, byte count and uppercase SHA-256.

| Package | Files | Bytes | Before inventory | After inventory | Differences |
|---|---:|---:|---|---|---:|
| `C3-QUARANTINED-v0.1` | 1,170 | 31,516,012 | `D:\nexa4-heldout\stage7\custody-receipts\c3-before-move-inventory.csv` | `D:\nexa4-heldout\stage7\custody-receipts\c3-after-move-inventory.csv` | 0 |
| `C4-CALIBRATION-v0.1-TA01` | 22 | 3,271,223 | `D:\nexa4-heldout\stage7\custody-receipts\c4-before-move-inventory.csv` | `D:\nexa4-heldout\stage7\custody-receipts\c4-after-move-inventory.csv` | 0 |

- C3 before/after inventory SHA-256:
  `72D6FD5B5ECF687C7BF7DA154644E66D4D4781D8D3BC813421C6CFBA562E3A24`
- C4 before/after inventory SHA-256:
  `648BF82D7058835BEFCCE33CB00176B00BD4DCDA8ECF4AF1950AD94C10A6FD97`

EC-01 verification renders were moved to
`D:\nexa4-heldout\stage7\custody-receipts\ec01-c4-verification-renders`.
They are not part of either package digest.

## Canonical tree digest

Public implementation:
`experiments/stage7/evaluation/tools/canonical_tree_digest.py`
SHA-256: `ECB793D2F83D40F291C7FD9EC161EBA6FA81DCFEFB349802CCB7B0F1274ECD23`

Tests:
`experiments/stage7/evaluation/tools/test_canonical_tree_digest.py`
SHA-256: `1261449585FE3E895578391522657D21BDA8848DC4ABA8BC214995B8B1863AC5`

The canonical algorithm includes every recursively discovered regular file and rejects
symbolic links. It encodes root-relative `/` paths, sorts by ordinal UTF-8 bytes,
uses uppercase per-file SHA-256, and hashes exact UTF-8
`path<TAB>bytes<TAB>SHA256<LF>` records. The script writes only JSON to stdout and
creates nothing inside the hashed root.

Three tests passed. Two independent runs on each moved package agreed:

| Package | Canonical SHA-256 |
|---|---|
| `C3-QUARANTINED-v0.1` | `A74F99FF2B067AB54EFF2DB59D70856D3FB989A5E707DF9FB6B10F1C15D4CA72` |
| `C4-CALIBRATION-v0.1-TA01` | `97AFA5C0E81FA80FBCD0E286C9DF1A135768B64B7728A7A970B46CE66B8FE930` |

The former C3 value
`EAC7C480324075B39A8FE8C3AB4B871E0D8A22D030CE476ECC2AED5EDAC45D49`
is **NON-REPRODUCIBLE / RETIRED**. No standalone script was frozen with that claim,
and a reconstruction from the sealed before-move inventory produced
`D05850AD4B07B12657EA67F564718A71F715C31F0F27855F77FFA5CCD15E70DA`,
not the claimed value. EAC7 is retained only as historical incident evidence and is
not integrity proof.

## Project-tree clearance

The post-move sweep found:

- both former source directories absent;
- zero candidate-truth-set files;
- zero held-out draft/candidate/coverage-ledger files;
- zero held-out page-text files;
- zero sealed calibration keys;
- zero calibration panel PDFs; and
- zero PDFs anywhere under `experiments/stage7/evaluation`.

Only public controls, scripts, tests, pointer documents and aggregate receipts may
remain in the project tree.
