# Aircraft-engine cross-stage run 1 - false pass retained

**Date:** 8 August 2026  
**Frozen spec:** [`../AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md`](../AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md)  
**Code SHA-256:** `2e8bc8dc66b81acb02b06dbbc8cc9c762dc5eb3f4246b81c8c2b95d20719d39f`  
**Raw output:** [`AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1-output.json`](AIRCRAFT-ENGINE-CROSS-STAGE-RUN-1-output.json), SHA-256 `37200e59cc9a605ae5cb207b4d5faf7d85bb624df5cd36dd9624179a37578656`

## Verdict

**INVALID FALSE PASS.** The program printed `overall_pass: true`, but AE-E5 did not meet the frozen meaning of a generated million-record fixture. It used Python's lazy `range(1_000_000)` as the record collection, then traversed only the 12-node affected subgraph. The reported 0.018 ms therefore measured a tiny indexed traversal, not materialization or checking of one million record identities.

AE-E1, E2, E3, E4, E6, E7, source hashes and locked-document hashes passed their frozen checks. They were rerun unchanged in run 2. The invalid AE-E5 scale subtest prevents run 1 from being an acceptable overall pass.

## Correction

The acceptance condition was not weakened. Run 2 materializes one million compact record identities, hashes them, confirms the first/last identity and count, then performs the same exact affected-set and cycle test. This remains a sparse synthetic fixture and cannot prove representative scale.

The false output is preserved to prevent the project from converting a convenient implementation shortcut into evidence.
