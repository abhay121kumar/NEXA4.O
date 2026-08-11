# Stage 5 benchmark-question list

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 benchmark-question list](v0.2/BENCHMARK-QUESTION-LIST-v0.2.md). This file
> is retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


Stage 5 writes the questions. It does not manufacture answers before an implementation exists. **20 questions, 9 of them the mandatory Q8 family.** Every question carries a numeric failure threshold; the constructor rejects one that does not.

## Q-SCALE-CONFIG  (mandatory Q8)

**Question:** Can the record set hold a million-order subject/record configuration?

| Field | Value |
|---|---|
| hypothesis | Record count alone is not the limiting factor; graph fan-out is. |
| workload shape | 1e6 subjects with realistic assertion, evidence and relation multiplicity, loaded from a cold store |
| metric | wall-clock load time; resident memory; store size |
| **failure threshold** | **FAIL if load exceeds 30 minutes or resident memory exceeds 32 GB at 1e6 subjects** |
| instrumentation | per-phase timers, allocation counters, store size sampling |
| applicable contracts | C03, C04 |
| run when | before any storage technology is selected |
| informs decision | storage engine and record layout |

## Q-FANOUT  (mandatory Q8)

**Question:** What happens to a high-fan-out multi-hop change?

| Field | Value |
|---|---|
| hypothesis | Traversal cost grows with reachable set size, not with total record count. |
| workload shape | change at a node with 1e4 direct dependents and 6 hops of depth |
| metric | reachable set size; traversal wall-clock; peak memory |
| **failure threshold** | **FAIL if a 6-hop traversal over 1e4 direct dependents exceeds 60 seconds** |
| instrumentation | edge visit counter, frontier size per hop, timer per hop |
| applicable contracts | C06 |
| run when | before graph technology selection |
| informs decision | graph engine choice |

## Q-MISSED-IMPACT  (mandatory Q8)

**Question:** How many true impacts does traversal miss?

| Field | Value |
|---|---|
| hypothesis | Missed impacts come from unrecorded edges, not from traversal error. |
| workload shape | seeded ground-truth graph with a known affected set, including edges deliberately withheld from the recorded graph |
| metric | recall against the seeded ground truth |
| **failure threshold** | **FAIL if recall over RECORDED edges is below 1.00 (traversal must be exact on what it has); withheld-edge misses are reported separately, never as recall** |
| instrumentation | per-edge visit log, ground-truth diff |
| applicable contracts | C06 |
| run when | before graph technology selection |
| informs decision | whether traversal needs an approximate mode at all |

## Q-FALSE-POSITIVE  (mandatory Q8)

**Question:** What review load do false positives create?

| Field | Value |
|---|---|
| hypothesis | Over-broad edge kinds inflate the affected set faster than depth does. |
| workload shape | same graph with progressively looser included-edge-kind sets |
| metric | affected-set size per edge-kind configuration; human review items per change |
| **failure threshold** | **FAIL if the median change produces more than 50 items requiring human review** |
| instrumentation | affected-set size distribution per configuration |
| applicable contracts | C06, C08 |
| run when | before workspace design |
| informs decision | default edge-kind inclusion policy |

## Q-TRAVERSAL-LATENCY  (mandatory Q8)

**Question:** What is interactive traversal latency?

| Field | Value |
|---|---|
| hypothesis | Interactive use needs sub-second answers at typical fan-out. |
| workload shape | p50/p95/p99 over 1e4 randomly chosen change points |
| metric | latency percentiles |
| **failure threshold** | **FAIL if p95 exceeds 1000 ms at typical fan-out** |
| instrumentation | per-query timer with percentile aggregation |
| applicable contracts | C06 |
| run when | before workspace design |
| informs decision | synchronous versus asynchronous impact |

## Q-INVALIDATION  (mandatory Q8)

**Question:** What is incremental invalidation latency?

| Field | Value |
|---|---|
| hypothesis | Marking dependents stale is cheaper than recomputing them. |
| workload shape | single-edge change in a graph with 1e5 evaluations attached |
| metric | time to mark the affected evaluation set stale |
| **failure threshold** | **FAIL if incremental invalidation exceeds 5 seconds for a single-edge change** |
| instrumentation | stale-set size, timer, allocation counter |
| applicable contracts | C06, C12 |
| run when | before storage selection |
| informs decision | whether staleness is pushed or pulled |

## Q-REEVALUATION-COST  (mandatory Q8)

**Question:** What does re-evaluation after criteria change cost?

| Field | Value |
|---|---|
| hypothesis | Criteria drift re-evaluation is bounded by affected verdicts, not all verdicts. |
| workload shape | criteria version bump touching 10 percent of 1e5 verdicts |
| metric | re-evaluation wall-clock; number of verdicts recomputed |
| **failure threshold** | **FAIL if a 10 percent criteria change forces recomputation of more than 20 percent of verdicts** |
| instrumentation | verdict recompute counter, drift-record counter |
| applicable contracts | C12 |
| run when | after evaluator design |
| informs decision | evaluator caching strategy |

## Q-RECOVERY-TIME  (mandatory Q8)

**Question:** What is recovery and replay time from a cold start?

| Field | Value |
|---|---|
| hypothesis | Replay time grows linearly with retained events. |
| workload shape | cold rebuild from 1e7 retained events |
| metric | rebuild wall-clock; divergence count |
| **failure threshold** | **FAIL if rebuild exceeds 4 hours or produces any divergence at all** |
| instrumentation | event counter, checkpoint timing, divergence log |
| applicable contracts | C16 |
| run when | before storage selection |
| informs decision | checkpoint and snapshot policy |

## Q-GROWTH  (mandatory Q8)

**Question:** How do memory and storage grow with history?

| Field | Value |
|---|---|
| hypothesis | Append-only history grows linearly; indexes may not. |
| workload shape | steady write load over a simulated multi-year history |
| metric | bytes per record; index size growth curve |
| **failure threshold** | **FAIL if total storage grows faster than 2x the raw appended bytes** |
| instrumentation | store size sampling, index size sampling |
| applicable contracts | C03, C16 |
| run when | before storage selection |
| informs decision | retention and compaction policy |

## Q-CONCURRENT-APPEND

**Question:** What concurrent append throughput is achievable?

| Field | Value |
|---|---|
| hypothesis | Append-only records permit high concurrency because no record is updated. |
| workload shape | N writers appending to overlapping subjects |
| metric | appends per second; lost-update count |
| **failure threshold** | **FAIL on any lost update, or if throughput collapses below 100 appends/second at 64 concurrent writers** |
| instrumentation | per-writer counters, conflict counter, lost-update detector |
| applicable contracts | C03 |
| run when | before storage selection |
| informs decision | concurrency control model |

## Q-CONFLICT-BEHAVIOR

**Question:** How does the system behave under simultaneous changes?

| Field | Value |
|---|---|
| hypothesis | Simultaneous changes to one subject produce conflicts, never silent merges. |
| workload shape | two writers proposing incompatible changes to one subject at the same instant |
| metric | count of silent merges; count of conflicts surfaced |
| **failure threshold** | **FAIL on any silent merge (threshold: 0 silent merges permitted)** |
| instrumentation | merge/conflict counters, record diff log |
| applicable contracts | C04, C07 |
| run when | before storage selection |
| informs decision | conflict resolution policy |

## Q-BITEMPORAL-LATENCY

**Question:** What is bitemporal query latency?

| Field | Value |
|---|---|
| hypothesis | Two time axes cost more than one but stay interactive with the right index. |
| workload shape | as-of queries across valid and known-at ranges over 1e6 records |
| metric | p50/p95 latency by query shape |
| **failure threshold** | **FAIL if p95 exceeds 2000 ms for a single-subject as-of query** |
| instrumentation | per-query timer, index hit/miss counters |
| applicable contracts | C04 |
| run when | before storage selection |
| informs decision | temporal index design |

## Q-HISTORY-COST

**Question:** What does historical reconstruction cost?

| Field | Value |
|---|---|
| hypothesis | Reconstructing a past belief state is bounded by that subject's history. |
| workload shape | reconstruct the state of one subject at 100 past instants |
| metric | time per reconstruction; records scanned |
| **failure threshold** | **FAIL if a single-subject reconstruction scans more than 10x that subject's own record count** |
| instrumentation | scan counter per reconstruction |
| applicable contracts | C04, C16 |
| run when | before storage selection |
| informs decision | snapshotting strategy |

## Q-CAPABILITY-ISOLATION

**Question:** Do capabilities stay isolated and time-bounded?

| Field | Value |
|---|---|
| hypothesis | A hung or hostile capability cannot stall or corrupt the record store. |
| workload shape | capability that hangs, one that exceeds memory, one that returns malformed output |
| metric | containment rate; time to timeout; store corruption count |
| **failure threshold** | **FAIL if any capability failure corrupts a record, or if timeout exceeds 2x the declared budget** |
| instrumentation | sandbox telemetry, timeout log, store integrity check |
| applicable contracts | C11 |
| run when | before capability runtime selection |
| informs decision | isolation mechanism |

## Q-DETERMINISTIC-REPLAY

**Question:** Is replay deterministic?

| Field | Value |
|---|---|
| hypothesis | Given identical retained inputs, outcomes are reproducible. |
| workload shape | replay 1e5 recorded operations twice and compare |
| metric | divergence count |
| **failure threshold** | **FAIL on any divergence (threshold: 0)** |
| instrumentation | per-operation output digest comparison |
| applicable contracts | C16 |
| run when | before storage selection |
| informs decision | whether nondeterministic steps must be quarantined |

## Q-EVALUATOR-INDEPENDENCE

**Question:** Can evaluator independence be enforced mechanically?

| Field | Value |
|---|---|
| hypothesis | Producer and evaluator identity separation is checkable at run time. |
| workload shape | attempt self-evaluation through every available call path |
| metric | count of self-evaluations that succeed |
| **failure threshold** | **FAIL if any self-evaluation succeeds (threshold: 0)** |
| instrumentation | identity comparison log on every verdict |
| applicable contracts | C11, C12 |
| run when | before evaluator implementation |
| informs decision | evaluator deployment model |

## Q-WORKSPACE-DELTA

**Question:** What is workspace delta latency?

| Field | Value |
|---|---|
| hypothesis | Projection deltas are cheaper than full re-projection. |
| workload shape | 1e3 record changes streamed to an open workspace view |
| metric | delta latency p95; bytes per delta |
| **failure threshold** | **FAIL if p95 delta latency exceeds 500 ms** |
| instrumentation | delta timer, payload size sampling |
| applicable contracts | C13 |
| run when | after a prototype exists |
| informs decision | workspace transport design |

## Q-DUPLICATE-DELIVERY

**Question:** How are offline recovery and duplicate delivery handled?

| Field | Value |
|---|---|
| hypothesis | Duplicate delivery converges to one record without operator action. |
| workload shape | same event delivered N times, including concurrently, across a partition |
| metric | duplicate governed records created |
| **failure threshold** | **FAIL if more than 0 duplicate governed records are created** |
| instrumentation | digest index, duplicate counter |
| applicable contracts | C01, C16 |
| run when | before ingestion design |
| informs decision | idempotency mechanism |

## Q-ISSUED-REPRODUCIBILITY

**Question:** Are issued records reproducible?

| Field | Value |
|---|---|
| hypothesis | An issued record can be regenerated byte-identically from its cited inputs. |
| workload shape | regenerate 1e3 issued records from retained inputs and rule versions |
| metric | byte-identical regeneration rate |
| **failure threshold** | **FAIL if reproduction rate is below 1.00** |
| instrumentation | digest comparison per record, input resolution log |
| applicable contracts | C14 |
| run when | before exit-path design |
| informs decision | issued-record format and pinning |

## Q-AUDIT-EXPORT

**Question:** What is audit export size and verification cost?

| Field | Value |
|---|---|
| hypothesis | A full audit export is verifiable in reasonable time by a third party. |
| workload shape | export and independently verify a full year of history |
| metric | export size; independent verification wall-clock |
| **failure threshold** | **FAIL if verification of a one-year export exceeds 24 hours** |
| instrumentation | export size, verification timer, hash-chain check |
| applicable contracts | C16 |
| run when | before exit-path design |
| informs decision | audit format and portability |
