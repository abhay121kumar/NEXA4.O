# E2 corrective run 2

> **Later resolution:** this partial/fail verdict remains valid for the original P1.
> The verified replacement breadth package is tested in [`E2-RUN-3.md`](E2-RUN-3.md).

**Date:** 6 August 2026  
**Verdict:** **CORE SCENARIOS PASS; FULL E2 FAILS** because P1 breadth evidence is inadmissible.  
**Code:** `experiments/e2_conflicts_run2.py`, SHA-256 `eadfe46a37bf1310de377d0233495c95882a789da17103dd431c16999530397e`  
**Output:** `E2-RUN-2-output.txt`, SHA-256 `a677f2766bf40e3e76c069255a960b55b9d90fdca2a793909bca196d39a3ec16`

The corrected synthetic fixture is geometric: the porch record leaves about half the
four-window area unshaded while the synthetic hard demand requires all of it unshaded.
It does not pretend that glazing fraction equals thermal gain. The real trade-off,
drop-one minimality check, satisfiable control, and CPython governed-exception scenario
all pass.

E2 still cannot complete because its breadth row consumes the failed P1 registry.
This is a dependency failure, not a failure of the four bounded conflict scenarios.
