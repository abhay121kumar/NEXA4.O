# Stage 7 C6 Phase 1 development benchmark contract v0.2

**Status:** FROZEN BEFORE v0.2 COMPONENT IMPLEMENTATION/RUN  
**Date:** 12 August 2026  
**Scope:** public synthetic development only; no evaluated or held-out material

This contract covers only `Q-CONFLICT-BEHAVIOR`, `Q-DUPLICATE-DELIVERY`,
`Q-HISTORY-COST`, `Q-ISSUED-REPRODUCIBILITY`, and `Q-CAPABILITY-ISOLATION`. It does
not change any Stage 5 threshold.

## Component boundary and identity

The candidate is a new standard-library CPython 3.13.7 module using `sqlite3`,
`subprocess`, canonical UTF-8 JSON and SHA-256. It is local/no-network and synthetic.
Before any benchmark run, the run manifest binds byte length/SHA-256 for this contract,
component, environment, schemas, harness and fixtures. SQLite runtime version, Python
version, platform and resource preflight are retained.

## Frozen workloads

| Question | Exact Phase 1 workload and instrumentation | Unchanged failure threshold | Phase-1 decision rule |
|---|---|---|---|
| `Q-CONFLICT-BEHAVIOR` | One admitted base record plus exactly two concurrent threads, synchronized by a barrier, proposing incompatible values against the same base digest. Explicit SQLite transactions; retain attempts, committed proposal count, conflict rows, silent merges, elapsed seconds and integrity check. | FAIL on any silent merge; zero permitted. | Run only after concurrency tests pass. PASS requires one proposal accepted, one explicit conflict, zero silent merges and intact store. |
| `Q-DUPLICATE-DELIVERY` | One identical event with one idempotency key delivered exactly 64 times concurrently, then close/reopen the database and deliver the identical event 64 more times. Retain delivery count, inserted count, duplicate acknowledgements, governed-row count, reopen boundary and integrity check. | FAIL if more than zero duplicate governed records are created. | This is a retry/reopen simulation, not a real network partition. Component evidence may pass its harness, but the frozen benchmark remains `BLOCKED_NOT_RUN` until genuine partition/recovery semantics are defined and run. |
| `Q-HISTORY-COST` | One subject with exactly 100 bitemporal versions. Reconstruct that subject at exactly 100 pre-frozen valid/known instants in one indexed history read. Instrument subject records returned/scanned, reconstruction count, elapsed seconds and query plan. | FAIL if reconstruction scans more than 10x that subject's own record count. | PASS requires exactly 100 returned/scanned records, 100 reconstructions, ratio 1.0 and indexed query-plan evidence. |
| `Q-ISSUED-REPRODUCIBILITY` | Create exactly 1,000 issued records. Each canonical byte sequence binds stable issue ID, baseline ID, exact retained input digests and rule digests. Regenerate all 1,000 independently from retained bindings; retain byte/digest comparisons, mismatches, elapsed seconds and tamper discriminator. | FAIL if byte-identical regeneration rate is below 1.00. | PASS requires 1,000/1,000 byte-identical and rate 1.00. |
| `Q-CAPABILITY-ISOLATION` | Real child Python processes: one exceeds a 0.25-second declared wall budget by hanging; one exits within budget with malformed non-JSON output. Runner records process identity, start/end, timeout ratio, output validation, termination method and SQLite integrity before/after. Windows process-tree termination uses `taskkill /T /F` after `Popen.kill` fallback. | FAIL on any store corruption or timeout above 2x declared budget. | Memory budget is declared but CPython/Windows standard library cannot enforce a hard child-process memory ceiling. Therefore the full benchmark remains `BLOCKED_NOT_RUN` regardless of timeout/malformed checks; those checks are component preflight only. |

## Resource limits and prohibited substitutions

- Temporary SQLite databases only; journal mode WAL; busy timeout 5 seconds.
- Conflict and duplicate harnesses use at most 64 threads and 128 deliveries.
- Issued-record workload is exactly 1,000; history is exactly 100 records/100 instants.
- Capability children receive no project data and no network instructions.
- Any different count, sequential substitute for a concurrent shape, timeout-only
  substitute for memory isolation, or retry/reopen substitute called a partition is
  invalid and cannot pass the frozen question.
- `Q-CONCURRENT-APPEND` remains open/not claimed: the exact 64-writer and at least
  100-appends/second workload is outside this contract.

All outputs are development benchmark evidence only and cannot pass C9 or support an
evaluated Stage 7 claim.
