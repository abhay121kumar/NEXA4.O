# E6 corrective run 2

**Date:** 6 August 2026  
**Verdict:** **PASS** for record semantics in a scripted apparatus.  
**Code:** `experiments/e6_interaction_run2.py`, SHA-256 `e1e09f3170ae87184a9804736fc7c115fbec804b8f0b0a6a26ed08df80fc5f23`  
**Output:** `E6-RUN-2-output.txt`, SHA-256 `d75a113a9113c445781e77129ae12e76d5b6ce84ff28768bca984cbebb628e10`

Run 1 omitted frozen P4 fields and mutated in-memory records. Run 2 uses immutable source
events, interpretations, typed records, lifecycle events, and authority grants. Every
event carries timestamp, workspace version, and correlation identity. The deliberately
wrong decision is blocked and retained as rejected; the corrected proposal is separately
recorded; high-impact change cannot become an accepted decision without qualified
authority.

The real issue-opening event is correctly classified as an expression and coordination
record, not a direct manipulation. The manipulation stimuli remain declared synthetic.
No live client or human participant was tested, so H7 remains unproven.
