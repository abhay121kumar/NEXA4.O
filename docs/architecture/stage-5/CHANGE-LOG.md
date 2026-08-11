# Stage 5 change log

All entries are append-only. Nothing in this directory edits a locked file.

## v0.1 — 9 August 2026 — initial frozen baseline

**Opened** on the owner's explicit instruction to start Stage 5, after Stage 4 was approved and closed on 9 August 2026.

**Produced**

| Artifact | Kind |
|---|---|
| [`STAGE-5-PLAN.md`](STAGE-5-PLAN.md) | opening record, frozen working plan, candidate decisions |
| [`FINDINGS-AND-FAILED-ASSUMPTIONS.md`](FINDINGS-AND-FAILED-ASSUMPTIONS.md) | evidence ledger + separate failed-assumptions register |
| [`ARCHITECTURE-BASELINE-v0.1.md`](ARCHITECTURE-BASELINE-v0.1.md) | responsibilities, mandatory boundaries, component obligations |
| [`CONTRACT-CATALOG-v0.1.md`](CONTRACT-CATALOG-v0.1.md) | 16 contracts, 32 clauses, 16 invariants |
| [`BENCHMARK-QUESTION-LIST.md`](BENCHMARK-QUESTION-LIST.md) | 20 questions, 9 mandatory Q8 |
| [`TRACEABILITY-MATRIX.md`](TRACEABILITY-MATRIX.md) | clause-level trace, 32/32 |
| [`OPEN-RISK-REGISTER.md`](OPEN-RISK-REGISTER.md) | architecture-wide and clause-level risks |
| [`STAGE-5-REVIEW.md`](STAGE-5-REVIEW.md) | owner review and closure conditions |
| `STAGE-5-MACHINE-RESULT.json` | the executed run, source of every figure |
| `STAGE-5-RUN-PACKAGE.json` | hashes, process gate, determinism, detection power |
| `STAGE-5-DETECTION-POWER.json` | 19 injected faults and what turned red |

**Corrections made during the run, retained as history**

1. **Component derivation retracted before publication.** A four-component cut produced at one threshold band was withdrawn after a 357-combination sweep showed it occurs in 8.7 % of combinations. Replaced by the boundary-based result (56 mandatory separations, 0 mandatory co-locations, 46.7 % of packaging undetermined).
2. **Charter H1 verdict corrected** from "not reproduced" to `underdetermined`. Refuting H1 would require evidence that no five-way packaging satisfies the contracts; no such evidence exists.
3. **Nondeterminism fixed.** `cluster()` iterated a `set` of forbidden pairs, making `blocked_by` vary between processes. All nine content gates passed on both runs; only the byte-identity gate caught it.
4. **Benchmark fault-injection strengthened.** The first attempt was blocked by the constructor guard, so it tested the constructor rather than the validator. Rewritten to bypass the constructor so `validate()` is what must catch the defect.

**Not done, deliberately**

No technology, database, language, cloud, graph engine or UI engine selected. No product domain, no BRD. No usability research. No scale or concurrency claim. No exchange testing. No charter amendment — the H4 conflict is escalated as a separate owner governance decision.

**Locked files verified unmodified:** `FOUNDING-CHARTER.md` (`3B6483B467B88D9C…`), `EXECUTION-ROADMAP.md` (`A369ADAA0C3B1C0B…`).
