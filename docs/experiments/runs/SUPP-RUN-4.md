# Stage 4 corrective supplemental run 4 (v1.3)

**Executed:** 9 August 2026  
**Status:** FINAL BOUNDED APPARATUS-HARDENING PASS - FOR OWNER REVIEW  
**Frozen specification:** [`../STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.3-SPEC.md`](../STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.3-SPEC.md)  
**Formal package:** [`SUPP-RUN-4-package.json`](SUPP-RUN-4-package.json)

## What was run

v1.3 adds six bounded guards derived from approved Stage 3 rules and the post-v1.2 boundary probe:

- C18: a malformed or blank change proposal cannot release;
- C19: an empty, blank, duplicate or contaminated release-criteria registry cannot release;
- C20: threshold truth is exactly Boolean or unknown, never general truthiness;
- C21: presence-bearing and observation vocabularies are closed and timestamps offset-aware;
- C22: formula magnitudes are numeric, non-Boolean and finite, and formula provenance metadata is minimally admitted; and
- C23: projection request times are offset-aware and relation IDs are non-empty and unique.

## Formal result

- v1.3 boundary suite: **19/19 pass**;
- representative injected faults: **6/6 detected by named red assertions, 0 crashes**;
- both v1.3 processes: exit code 0, stderr empty, original stdout byte-identical;
- exact v1.2 36-row stdout reproduced;
- exact v1.1 60-row stdout reproduced;
- authoritative E1-E7 regression: **7/7 pass, every historical output byte-identical**;
- all frozen source hashes matched.

Raw v1.3 stdout SHA-256: `056DFFF08987A50DBBAD8019FCFDEB28FADF6AAC7207ED393A71E1CB217C90A4`.  
Detection output SHA-256: `8BB5C6F78BF0E1B069CA57B1F9CB160B1277302A89929A1679975EF0B5BE9ACC`.  
Final verification package SHA-256: `5F693D4A4512A67CC9348D4E22980B9AF6E8FFA2DECE3D4218D351374568D4B9`.

The formal runner's first invocation failed at parse time because of a bracket error in report construction. It executed no experiment and produced no verdict. The runner was corrected, compiled, and then executed successfully; that failure is not erased.

## Exact finding

The Stage 4 supplemental apparatus now handles every correction predeclared through C23 and its assertions demonstrably respond to the thirteen most recent representative faults (7 in v1.2 and 6 in v1.3, with one set belonging to each version). This is not exhaustive defect coverage. It does not convert authored fixtures into independent evidence for general design adequacy.

The seven locked roadmap experiments themselves were already complete on the execution side. v1.3 adds no eighth experiment and changes no E1-E7 verdict.

## What remains outside Stage 4 completion

- no person participated; H7 and every human-facing claim remain unproven;
- the design-blind corpus is a proposed stronger supplemental test, not an unpaid S1 or locked Stage 4 obligation;
- representative scale and concurrency belong to Stage 5; exchange remains Stage 7;
- aircraft v0.5 and other Stage 3 learning additions remain candidates until the owner decides whether to admit them; and
- Stage 4 cannot close until Nandha reviews and explicitly approves the deliverable under the locked roadmap.
