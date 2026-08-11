# E7 corrective run 2

**Date:** 6 August 2026  
**Verdict:** **PASS** for the corrected capability-chain scenarios.  
**Code:** `experiments/e7_capability_run2.py`, SHA-256 `cfbfe57f0d8e44fb2b9ecabe3c6a278174b6b5fc1346d92049e146410f73404f`  
**Output:** `E7-RUN-2-output.txt`, SHA-256 `0c51b4225112dad65d8468285ce81776571cff2edcedee93e0c93eb8777c0ce9`

The producer returns the corrected interval and its uncertainty basis; a separate
evaluator applies QDR-1 v2.0. Self-evaluation is blocked. A failed execution produces
neither output nor verdict. An actual criterion change from zero to a 1,000 kWh minimum
changes `SATISFIED` to `UNDETERMINED` while retaining and linking both verdicts.

Replayability now means exact input-hash verification. Run 1's substring check was
invalid because the text `non-replayable` contains `replayable`; that defect is removed.

