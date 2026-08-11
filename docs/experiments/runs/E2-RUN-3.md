# E2 run 3 — corrected breadth, conflict, and explanation tests

**Date:** 6 August 2026  
**Final verdict:** **PASS** for the frozen bounded scenarios.  
**Spec:** `../P3-CORRECTED-FROZEN-SPEC-v2.0.md`, SHA-256 `4a50cc6920ba1e392dd15bb7071795e49688bb48aabd115e827201b25c6f8ceb`  
**Fixture:** `../P1-V2-FIXTURES.json`, SHA-256 `281cb42176515bba57bd16d11ac1f3e540483f6e6dd14e5962efee52f670af2f`  
**Code:** `experiments/e2_conflicts_run3.py`, SHA-256 `b52d1ef12b5889c862cffac38ebe3e11a944905fdfc784c50864da8e3d3413bb`  
**Final output:** `E2-RUN-3-output.txt`, SHA-256 `277d4eb2bb065696194327d8bb1b5cf79302fad7c0e492220e7200a20d248e31`

The real porch record remains satisfiable and is classified as a trade-off. The
synthetic hard test is purely geometric: recorded porch geometry leaves about 0.50 of
the affected window area unshaded, while the test-only constraint requires 1.00. The
pair is infeasible and removal-minimal. A 0.40 control is satisfiable. The separate
human explanation retains both constraint identities, parties, values, and the rule
that no exact heat-gain ratio is inferred.

The CPython interval is classified as a governed exception against its target and hard
bound. All 20 breadth records are classified without sampling: 30 hard, 6 soft, and 44
non-constraint principal assertions. Zero hard conflicts are claimed inside that breadth
set because the records have separate subjects/scopes; this does not assert that deeper
full-text conflicts do not exist.

## Run-3 custody note

The first run-3 attempt failed because the source check used a Unicode dash while the
retained PEP uses an ASCII dash. That was a literal custody mismatch, not a changed
number. The runner also printed an unconditional supported-claim line after the failure;
the final runner now suppresses that line whenever any check fails.

The initial failure output file was accidentally overwritten by the successful rerun.
[`E2-RUN-3A-output-reconstructed.txt`](E2-RUN-3A-output-reconstructed.txt), SHA-256
`bc726cb4feea2fdad6da1bb8a653caea6547af963b2efb89b0df44c4d71162aa`, is an exact
reconstruction from the retained terminal capture and is explicitly not represented as
the original raw file.

