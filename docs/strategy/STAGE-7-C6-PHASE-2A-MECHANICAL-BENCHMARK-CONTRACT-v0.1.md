# Stage 7 C6 Phase 2A mechanical benchmark contract v0.1

**Status:** FROZEN BEFORE COMPONENT IMPLEMENTATION OR MEASURED RUN  
**Date:** 12 August 2026  
**Scope:** public synthetic development evidence only  
**Questions:** `Q-FANOUT`, `Q-MISSED-IMPACT`, `Q-INVALIDATION`, `Q-REEVALUATION-COST`

This contract fixes the workloads and scoring rules before the Phase 2A component
exists. A later implementation may pass or fail these workloads, but it may not
change them. Results under this contract do not authorize C6, C9, held-out access,
or evaluated execution.

## 1. Non-substitution rule

- All counts below are exact. A smaller run is diagnostic only and receives no
  benchmark verdict.
- Unit tests, mocks, precomputed affected sets, and direct insertion of expected
  results are not substitutes for invoking the real persistent graph, traversal,
  stale-mark, and re-evaluation-selection paths.
- A result is `UNSCORABLE` if the bound component, schema, environment, workload,
  instrumentation, or raw evidence is missing or differs from the sealed run
  manifest.
- Resource aborts and timeouts are retained as `BLOCKED_ABORTED`, never converted
  into a pass or silently retried with a smaller workload.
- No result may be selected from multiple attempts. Two numbered clean runs are
  required and both are reported.

## 2. Canonical graph workload G1

Identifiers are UTF-8 ASCII strings and sort by Unicode code-point order.

- One root node: `R`.
- Six layers. Each layer contains exactly 10,000 nodes named
  `L{h}-{i:05d}`, where `h` is 1 through 6 and `i` is 0 through 9,999.
- Exactly 1,000 withheld-only nodes named `W-{i:05d}`, where `i` is divisible
  by 10 in the range 0 through 9,999.
- Recorded edges, all kind `depends_on` and directed from changed item to affected
  item:
  - `R -> L1-{i:05d}` for every `i` from 0 through 9,999;
  - `L{h}-{i:05d} -> L{h+1}-{i:05d}` for every `i` and every `h` from 1 through 5.
- The recorded graph therefore contains exactly 60,001 nodes, 60,000 recorded
  edges, 10,000 direct dependents of `R`, maximum shortest-path depth 6, and
  exactly 60,000 recorded nodes reachable from `R` when the source is excluded.
- Oracle-only withheld edges are `L6-{i:05d} -> W-{i:05d}` for every `i`
  divisible by 10. These 1,000 edges and nodes must not be loaded into the graph
  traversed by NEXA. They exist only in the separately generated oracle artifact.
- The full oracle affected set therefore contains 61,000 nodes: 60,000 reachable
  over recorded edges plus 1,000 reachable only through withheld edges.
- Duplicate edges, cycles, alternate paths, and other edge kinds are forbidden in
  G1. This contract does not claim that G1 represents a production graph.

The generator must emit canonical newline-terminated JSONL artifacts for nodes,
recorded edges, withheld edges, recorded affected IDs, and full-oracle affected
IDs. Each artifact's byte count and SHA-256 must be sealed in the pre-run manifest.
An independent reference traversal must derive the two oracle sets from their edge
files; the expected sets may not be copied from the component under test.

## 3. `Q-FANOUT`

The component must traverse G1 from `R`, include only `depends_on`, stop after hop
6, and fully materialize its canonical affected result and audit record.

One scoring unit is the complete traversal invocation. Both clean runs must meet
all gates:

- returned affected-ID set equals the 60,000-ID recorded oracle exactly;
- every returned item has at least one valid recorded path from `R` of length 1
  through 6;
- no source node or withheld-only node is returned;
- exactly 60,000 recorded edges are visited and per-hop frontier counts are
  `[10000, 10000, 10000, 10000, 10000, 10000]`;
- elapsed wall-clock from invocation entry through committed audit/result bytes is
  at most 60 seconds;
- graph integrity and result/audit hash verification pass after the invocation.

The reported benchmark time is the slower of the two clean-run elapsed times. Data
generation and initial database load are reported separately and excluded from the
traversal timer.

## 4. `Q-MISSED-IMPACT`

Use the same two G1 traversal results. Scoring is set-based and micro-aggregated:

`recorded_TP = |returned intersect recorded_oracle|`  
`recorded_FN = |recorded_oracle minus returned|`  
`recorded_FP = |returned minus recorded_oracle|`  
`recorded_recall = recorded_TP / (recorded_TP + recorded_FN)`

PASS requires recorded recall exactly 1.00, recorded FP exactly 0, and valid path
resolution for every returned ID in both clean runs. The 1,000 withheld-only IDs
are reported separately as `withheld_not_observable`; they are not counted as
recorded FN and may not be described as false. For transparency, also report the
non-gating full-oracle recall, expected to be `60000 / 61000` when the boundary is
honoured. Returning a withheld-only ID is an oracle-leak failure, not extra credit.

## 5. `Q-INVALIDATION`

Starting from a clean G1 store, attach exactly 100,000 current evaluation records
to node `L1-00000`. Evaluation IDs are `E-{j:06d}` for `j` from 0 through 99,999.
All begin non-stale and cite the same frozen graph version.

The single-edge mutation is retirement, at a new graph version and valid time, of
the recorded edge `R -> L1-00000`. The old edge remains in history. The real
invalidation path must determine and commit the affected stale marks.

Both clean runs must meet all gates:

- exactly the 100,000 attached evaluations are marked stale once each;
- zero evaluation record is deleted, rewritten as false, or duplicated;
- every stale mark cites the retired edge, old/new graph versions, record time,
  valid time, and triggering transaction;
- elapsed wall-clock from committed edge mutation through committed stale marks
  and audit record is at most 5 seconds;
- transaction, referential, history, and hash-chain integrity checks pass.

The reported time is the slower clean run. Setup and loading are excluded.

## 6. `Q-REEVALUATION-COST`

Create exactly 100 criteria groups `C-000` through `C-099`. Create exactly 100,000
current verdicts `V-{j:06d}`. Verdict `j` cites group
`C-{floor(j / 1000):03d}` and a frozen criteria version.

One criteria-version change changes exactly groups `C-000` through `C-009` and no
others. The independent oracle therefore contains exactly verdicts `V-000000`
through `V-009999` (10,000 verdicts, or 10 percent). Invoke the real drift and
re-evaluation-selection path; do not execute the evaluator itself in this metric.

Both clean runs must meet all gates:

- all 10,000 oracle verdicts are selected for recomputation;
- no selected ID is missing, duplicated, or outside the 100,000-verdict population;
- `recomputed_fraction = unique_selected_count / 100000`;
- the frozen Stage 5 threshold passes only when `recomputed_fraction <= 0.20`;
- missing-oracle count, unnecessary-selection count, wall-clock, allocation count,
  selected-ID digest, drift-record count, and integrity result are reported;
- old verdicts remain historical and stale; none is deleted or rewritten as false.

Selecting zero verdicts cannot pass: oracle completeness is a mandatory correctness
gate independent of the at-most-20-percent cost threshold.

## 7. Timing, environment, and resource gates

- Use `time.perf_counter_ns()` or a documented monotonic equivalent. Persist raw
  start/end nanoseconds and derived seconds; do not round before comparison.
- Record Windows build, CPU model/logical count, installed and available RAM,
  Python, SQLite, component/schema/index identities, process identity, working-set
  peak method, and the complete command line.
- Before allocation, require at least 5 GiB free on the selected workspace volume.
  The Phase 2A temporary store may use at most 2 GiB, and the benchmark process may
  use at most 2 GiB peak working set. Crossing either ceiling aborts with no verdict.
- Each timed invocation has a 120-second watchdog. The stricter 60-second and
  5-second benchmark thresholds still decide `Q-FANOUT` and `Q-INVALIDATION`.
- Run in a new process with a newly created store for each numbered clean run.
  Preserve load time, store size, peak memory, and integrity results even though
  load time is not a threshold metric here.
- No unrelated project process may be deliberately started during a measured run.
  Record a pre/post process snapshot; ordinary operating-system activity is a
  disclosed limitation, not silently called a controlled laboratory environment.

## 8. Pre-run seal and allowed implementation work

Component implementation may begin only from this contract. Measured execution may
begin only after a public pre-run manifest binds the exact bytes and SHA-256 of:

- this contract;
- component, schema, index definition, generator, reference oracle, runner and
  validator;
- generated canonical workload/oracle artifacts;
- environment and resource-preflight records;
- raw-result schema and verdict rules.

After that seal, changing any bound byte creates a new version and invalidates the
old run route. Diagnostic runs before the seal must be labelled `DIAGNOSTIC`, must
not emit a benchmark verdict, and must not be used to alter thresholds or workload
content.

## 9. Deliberately excluded from Phase 2A

`Q-FALSE-POSITIVE` and `Q-TRAVERSAL-LATENCY` remain `BLOCKED_NOT_RUN`. Their Stage 5
wording depends on a median change and typical fan-out. An arbitrary synthetic
distribution can force either result and is not evidence of what is typical. They
need a separately frozen, justified population basis before implementation or run.

Phase 2A also does not alter the status of the seven Priority 2/3 questions,
`Q-CONCURRENT-APPEND`, C6, C8, or C9.
