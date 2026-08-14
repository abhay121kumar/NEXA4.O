# Stage 7 C6 development benchmark result v0.2

**Status:** DEVELOPMENT BENCHMARK EVIDENCE ONLY — C6 NOT PASSED  
**Date:** 12 August 2026  
**Evaluated output:** none

The v0.1 result and machine manifest remain historical and are not overwritten. After
freezing `STAGE-7-C6-PHASE-1-DEVELOPMENT-BENCHMARK-CONTRACT-v0.2.md`, the separately
bound SQLite/subprocess development candidate produced
`experiments/stage7/benchmarks/runs/development-v0.2/run-manifest.json`.

## Aggregate

| State | Count |
|---|---:|
| `RUN / PASS` | 5 |
| `RUN / FAIL` | 0 |
| pre-result `NOT_APPLICABLE` | 2 |
| `BLOCKED_NOT_RUN` | 13 |
| total | 20 |

The two retained v0.1 passes are deterministic replay and evaluator independence.
Phase 1 added three exact passes:

- `Q-CONFLICT-BEHAVIOR`: exactly two synchronized incompatible proposals against one
  base; one accepted, one explicit conflict, zero silent merges, SQLite integrity
  `ok` (about 0.0224 seconds).

  **Scope limit:** the two proposals ran in barrier-synchronized threads inside one
  process against a single-writer SQLite store. This is a legitimate pass against
  the frozen zero-silent-merge rule for that bounded two-proposal case only. It is
  not evidence of concurrent multi-writer, distributed, partition-recovery or
  throughput behaviour. `Q-CONCURRENT-APPEND` remains `NOT_APPLICABLE` to this
  architecture.
- `Q-HISTORY-COST`: exactly 100 subject records reconstructed at 100 instants from one
  indexed read; 100 records scanned, ratio 1.0, query plan used
  `idx_history_subject_time`, integrity `ok` (about 0.00324 seconds).
- `Q-ISSUED-REPRODUCIBILITY`: exactly 1,000 canonical issued records regenerated;
  1,000 byte-identical, zero mismatches, rate 1.00, integrity `ok` (about 8.065 seconds).

## Preflights that remain blocked

The duplicate component delivered the same event 64 times concurrently and 64 times
after reopen, producing one insert and one governed row. This does not establish the
frozen across-partition shape, so `Q-DUPLICATE-DELIVERY` remains `BLOCKED_NOT_RUN`.

The real subprocess preflight timed out a hanging process at ratio about 1.092,
rejected malformed output, and retained SQLite integrity `ok`. The selected Windows
standard-library runner cannot enforce the declared hard memory limit, so
`Q-CAPABILITY-ISOLATION` remains `BLOCKED_NOT_RUN`.

`Q-CONCURRENT-APPEND` remains unclaimed: no exact 64-writer, at-least-100-appends/s
benchmark was run. Every other v0.1 blocker not explicitly transitioned remains
blocked. No 1e6-subject or 1e7-event workload was attempted.

## Boundary

This is synthetic development evidence for the bound v0.2 component only. It does not
pass C6, identify an evaluated build, open C9, or support a Stage 7 proof claim.
