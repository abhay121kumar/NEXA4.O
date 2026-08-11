# E5 corrective run 2

**Date:** 6 August 2026  
**Verdict:** **PASS** for the bounded semantic and source-sample scenarios.  
**Code:** `experiments/e5_change_identity_run2.py`, SHA-256 `010ca1c1140cbe13f1297a1c9e29d176e7c3ecfd6c9178ab0d19ab6c65d89739`  
**Output:** `E5-RUN-2-output.txt`, SHA-256 `edd7c53cfa895912ad91895463fa8ff4334d29c2b507632d3bf2eaa1930c990e`

The run retains identity and revision history, covers all six frozen impact partitions,
handles a cycle, reports graph-relative rather than world completeness, preserves
concurrent revisions, and keeps a record stale until both stale causes are cleared.

A negative control removes the sensible-heat coupling and must detect the omission;
this proves the positive traversal is not passing merely because expected edges were
preloaded. The sample-state check reads the retained Year 1 and Year 2 records and keeps
missing, zero, and populated values distinct. Scale and unknown real-world couplings
remain untested.
