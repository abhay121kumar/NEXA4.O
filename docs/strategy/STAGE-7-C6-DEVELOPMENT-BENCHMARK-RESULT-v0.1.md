# Stage 7 C6 development benchmark result v0.1

**Status:** DEVELOPMENT BENCHMARK EVIDENCE ONLY — C6 NOT PASSED  
**Date:** 12 August 2026  
**Evaluated output:** none

The machine-readable run is
`experiments/stage7/benchmarks/runs/development-v0.1/run-manifest.json`. It binds the
C7 source, environment, schemas, benchmark registry and runner by byte length and
SHA-256. The public runner performed no network or external-custody access.

## Aggregate

| State | Count |
|---|---:|
| `RUN / PASS` | 2 |
| `RUN / FAIL` | 0 |
| pre-result `NOT_APPLICABLE` | 2 |
| `BLOCKED_NOT_RUN` | 16 |
| total | 20 |

`Q-DETERMINISTIC-REPLAY` ran the exact 100,000-operation shape twice. Each canonical
governed export was 45,967,475 bytes with SHA-256
`B35A382FA339772FC3C5F43FDDCF13EE55431D6D1F1AFE1DDDB35A5DA2C6D155`;
observed divergence was zero. The two build/export observations were approximately
2.259 and 6.214 seconds. Windows `GetProcessMemoryInfo` reported a peak process
working set of 318,816,256 bytes by the end of the two-replay run. These are raw
development observations, not a scale threshold or evaluated result. This passes only
the current in-memory development component.

`Q-EVALUATOR-INDEPENDENCE` enumerated the current component's one evaluation call
path, attempted self-evaluation and observed one explicit rejection and zero successful
self-evaluations. It passes only the current public C7 call surface.

`Q-CONCURRENT-APPEND` is pre-result `NOT_APPLICABLE` because the C7 architecture is a
single-process in-memory ledger, not a multi-writer store. `Q-WORKSPACE-DELTA` is
pre-result `NOT_APPLICABLE` because C7 has no streamed workspace transport.

The remaining questions are blocked rather than downscaled: missing persistent-scale
architecture, exact graph/population definitions, invalidation/re-evaluation paths,
concurrency/partition behavior, scan instrumentation, subprocess isolation, issued
records or a defined one-year audit workload. The 1e6-subject and 1e7-event runs were
not attempted because the current architecture/harness is unsuitable and dangerous
allocation is not authorized.

These results do not pass C6, C7 or C9, do not identify an evaluated build, and cannot
support a Stage 7 claim.

## C9 skeleton state

A public fail-closed validator, schema and synthetic current-state fixture exist under
`experiments/stage7/evaluation/preflight/`. The fixture fails with explicit missing
C4-C8, custody-resolution, evaluated-build, reviewer, participant and authorization
blockers. The validator always reports `seal_created: false`; no C9 seal exists.
