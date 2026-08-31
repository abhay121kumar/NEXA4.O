# Third review response — corrected chain v1.3

**Date:** 31 August 2026 · Every finding was reproduced as evidence before
any change (attack script retained the results below); nothing accepted
blindly, nothing fixed without a failing demonstration first.

## Reproduction results (v1.2, before fixes)

```text
self-referential F-EQ                  ACCEPTED   -> defect confirmed
two-node cycle                         ACCEPTED   -> defect confirmed
support boundary rebased to seat rim   ACCEPTED   -> defect confirmed
NaN base radius                        ACCEPTED   -> defect confirmed
Infinity base radius                   ACCEPTED   -> defect confirmed
duplicate JSON keys                    silent last-wins
fault classifier, 20-ERROR synthetic   DETECTED   -> unsound, confirmed
PS8 plan body                          v1.1 refs + PS3 claim, confirmed
PS8 manifest                           not self-anchored, confirmed
```

All four proven defects, all design criticisms, and the count/status
corrections were ACCEPTED. The reviewer's physics numbers all reproduce
exactly: full-rebuild derivative 1472.871690 N·m/m; required µ 0.055253 (S1)
and 0.138132 (S2); added mass 1.998942 kg.

## Corrections implemented

1. **PS2 v1.3 / article_engine_v13** — DERIVED values are admitted ONLY at
   the fixed `ADMISSIBLE_RELATIONS` table (target → formula → exact operand
   paths). The table IS the derivation graph — finite and acyclic by
   construction, checked in topological order — so self-reference, cycles
   and relation substitution are refusals, each with a named test. Finite
   numbers required everywhere (scalars and vector entries); NaN/Infinity
   constants and duplicate keys refused at JSON parse time. 28/28 tests,
   including every reproduced attack.
2. **Fault driver v1.3** — per-case target suite + expected named tests;
   DETECTED only on assertion FAILs (ERROR = crash, never counts; the v1.2
   misclassification shape is now structurally impossible); receipt retains
   registry/driver/suite/mutation hashes, exit codes, full outputs,
   PASS/FAIL/ERROR/SKIP counts. 8/8 detected.
3. **Chain rerun v1.3** — identical numerics measured, not assumed
   (S1 +102.833512009 / S2 −9.851400491; one proposal; column direction
   held; no scenario HOLD). Controls freeze `8B4E5CA9…D918B22C` (17 files).
4. **PS8-INPUT-MANIFEST-v1.1** — carries its aggregate recipe, declared
   canonical root, exact-set rule and single-buffer verify-then-parse rule;
   its own SHA-256 is pinned OUTSIDE itself (`PS8-MANIFEST-PIN-v1.0.json`,
   `3E83870C5DF2EC662F332865BD0B2D7E75DF3E3541C3C6D90CCFC47819DC4A14`) as
   the custody layer's compile-time constant.
5. **PS8-CHECKPOINT-PLAN-v0.2 + PS8-SYSTEM-DESIGN-v1.1** (v0.1/v1.0 kept as
   history) — v1.3 bindings only; PS3-ledger claim removed; split
   baseline/proposal agreement anchors; full abs+rel tolerance; custody
   GATEWAY naming with PIE-scope note; synchronous recompute (no worker
   queue) and fixed overlay set (no pool) until a retained performance
   receipt proves otherwise; canonical verdict mapping; one-directional
   event rule (input → recompute → projection; projection can never
   generate input; no retries).
6. **Honest display duties frozen as data**
   (`PS8-HONEST-DISPLAY-NUMBERS-v1.0.json`): threshold clearance
   +0.000001 N·m named as such — computationally satisfied, not robust,
   never a safety result; partial vs full sensitivity labelled; required-µ
   values shown as requirements, not floor facts.

## Status

```text
PS0–PS1            retained (contract v1.1)
PS2 v1.3           corrected — every reproduced bypass now a named refusal
PS3                retained
PS4–PS7 v1.3       re-measured, independent verification PASS
PS8 environment    provisioned, compile-proven
PS8 inputs         frozen + trust-anchored + pinned
PS8 plan/design    v0.2 / v1.1 (simplified per review)
PS8 coding         may begin: L0 custody, tests first
PS9–PS11           waiting
```
