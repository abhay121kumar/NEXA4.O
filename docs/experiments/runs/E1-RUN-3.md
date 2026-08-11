# E1 run 3 — verified breadth and complete provenance envelope

**Date:** 6 August 2026  
**Verdict:** **PASS** at four-principal-assertion depth.  
**Fixture:** `../P1-V2-FIXTURES.json`, SHA-256 `281cb42176515bba57bd16d11ac1f3e540483f6e6dd14e5962efee52f670af2f`  
**Code:** `experiments/e1_representation_run3.py`, SHA-256 `c905780d719b86fa8133098b56128c4577128111dc86d4056083997375b9f02d`  
**Output:** `E1-RUN-3-output.txt`, SHA-256 `4f9726e1981f1a7eaa3b71a6754869d4b849aad0b3ef9d568110f3cf851604fd`

The replacement P1 package contains 20 retained issuer/canonical records: eight
physical-facility and twelve software/governance. The Stage 2 anchors are separately
represented and are not counted in the twenty. All 80 principal assertions link through
an interpretation and source event to an exact retained artifact hash and source marker.

The complete provisional envelope is immutable and includes source entry,
interpretation, authority, time, and all approved relation fields. Both families cover
all eight primary candidate kinds when their anchor fixtures are included. The real
owner instruction remains an instruction record; the charter reference remains a
reference record; neither is silently converted into an accepted factual assertion.

The core rejects an attempted family-private field. This is a bounded representation
pass, not proof of exhaustive document encoding, semantic equivalence, scale, or a
universal representation.
