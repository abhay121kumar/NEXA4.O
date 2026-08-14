# Stage 7 C6 Phase 2 plan v0.1

**Status:** DEFERRED BY OWNER POC-DEPTH DECISION D8; PHASE 2A CONTRACT PRESERVED; NO IMPLEMENTATION OR MEASURED RUN AUTHORIZED  
**Date:** 12 August 2026  
**Scope:** 13 `BLOCKED_NOT_RUN` questions in development-v0.2

This plan uses only public synthetic development state. It does not alter Stage 5
thresholds, unblock C6, authorize dangerous scale allocation, or permit evaluated or
held-out access. Phase 2A public component implementation is now permitted only
under its separately frozen contract. Measured execution still requires the second
pre-run manifest; all other Phase 2 component work remains unauthorized.

Owner decision D8 subsequently paused even that permitted Phase 2A implementation.
The contract and seal remain unchanged for later use. This is a scheduling/scope
deferral, not a PASS, threshold amendment or deletion of any blocked question.

## Public review disposition

Review against the frozen Stage 5 question list found that four Priority-1
questions can be specified mechanically without inventing a representative user
distribution. Their exact pre-implementation contract is
`STAGE-7-C6-PHASE-2A-MECHANICAL-BENCHMARK-CONTRACT-v0.1.md`.

`Q-FALSE-POSITIVE` and `Q-TRAVERSAL-LATENCY` remain blocked even though test code
could be written: "median change" and "typical fan-out" require a justified frozen
population. Choosing a convenient synthetic distribution after seeing the
threshold would manufacture the answer. Priority 1 is therefore split into:

- Phase 2A mechanical: `Q-FANOUT`, `Q-MISSED-IMPACT`, `Q-INVALIDATION`, and
  `Q-REEVALUATION-COST`;
- Phase 2B representation-dependent: `Q-FALSE-POSITIVE` and
  `Q-TRAVERSAL-LATENCY`, still `BLOCKED_NOT_RUN` pending a population basis.

## Priority 1 — shared persistent graph/evaluation candidate

Build one versioned SQLite-backed graph/evaluation candidate only after freezing its
schema, generator seed, canonical workload hashes and resource-stop rules.

| Question | Proposed exact frozen workload/component | Required raw evidence | Current state |
|---|---|---|---|
| `Q-FANOUT` | A graph with one root, exactly 10,000 direct dependents and a frozen six-hop reachable structure. Run the real traversal component from the root. | Edge/vertex counts, per-hop frontier/visits, elapsed seconds, peak memory, affected digest, integrity. Threshold remains at most 60 seconds. | `BLOCKED_NOT_RUN` |
| `Q-MISSED-IMPACT` | A seeded oracle separating recorded edges from deliberately withheld edges. Traverse only the recorded graph; compare against the exact recorded-edge affected set and report withheld misses separately. | Recorded TP/FN and recall, withheld count, traversal digest/path resolution. Threshold remains recorded-edge recall 1.00. | `BLOCKED_NOT_RUN` |
| `Q-FALSE-POSITIVE` | Freeze a synthetic population of changes and edge-kind policies plus a deterministic definition of one human-review item. Use the real graph result, not a fabricated count. | Items/change distribution, median, policy/version and raw affected IDs. Threshold remains median at most 50. | `BLOCKED_NOT_RUN` |
| `Q-TRAVERSAL-LATENCY` | Freeze exactly 10,000 seeded change points and a documented typical-fan-out distribution in the same persistent graph. | All latencies, p50/p95/p99, seed, warm/cold state and query digests. Threshold remains p95 at most 1,000 ms. | `BLOCKED_NOT_RUN` |
| `Q-INVALIDATION` | Attach exactly 100,000 evaluation records to the frozen graph and execute one real single-edge mutation through a versioned stale-mark component. | Required/marked IDs and digest, elapsed seconds, transaction/integrity record. Threshold remains at most 5 seconds. | `BLOCKED_NOT_RUN` |
| `Q-REEVALUATION-COST` | Freeze 100,000 verdicts and a criteria-version change whose oracle touches exactly 10,000. Run real cache/invalidation/re-evaluation selection. | Total/touched/recomputed counts, fraction, IDs/digests, elapsed seconds. Threshold remains recomputation at most 20%. | `BLOCKED_NOT_RUN` |

Priority-1 freeze gate: generator reproducibility, oracle independence, schema/index
identity, deterministic seed derivation, disk/memory estimate and abort-with-no-verdict
rules must pass before allocation.

## Priority 2 — persistent scale, temporal and portability

| Question | Proposed exact frozen workload/component | Required raw evidence | Current state |
|---|---|---|---|
| `Q-BITEMPORAL-LATENCY` | Exactly 1,000,000 bitemporal records in the selected indexed store and a pre-generated single-subject as-of query set. | Per-query latency, p50/p95, query plans, index identity, record count/digest. Threshold remains p95 at most 2,000 ms. | `BLOCKED_NOT_RUN` |
| `Q-SCALE-CONFIG` | Exactly 1,000,000 subjects with the frozen realistic assertion/evidence/relation multiplicity, loaded cold into the selected store. | Phase timers, resident/peak memory, store/index bytes, subject/record counts and digests. Threshold remains at most 30 minutes and 32 GB. | `BLOCKED_NOT_RUN` |
| `Q-GROWTH` | Freeze a synthetic multi-year append stream and measure raw canonical appended bytes against total store plus indexes at registered checkpoints. | Raw/store/index bytes per checkpoint, growth ratio/curve, retention settings. Threshold remains at most 2x raw bytes. | `BLOCKED_NOT_RUN` |
| `Q-AUDIT-EXPORT` | Define “one year” as an exact versioned event population derived from the same stream. Add a separately identified local verifier process that receives only the export. | Export bytes/files/digest, reference resolution, verifier identity, verification time and failures. Threshold remains at most 24 hours. | `BLOCKED_NOT_RUN` |

Priority-2 resource gate: obtain an explicit safe disk/RAM budget and free-space floor;
generate into a dedicated temporary workspace; abort before creation if estimates
exceed the budget. A downscaled result cannot be labeled as any exact benchmark.

## Priority 3 — architecture-dependent isolation, partition and recovery

| Question | Required architecture decision and exact workload | Current state / reason |
|---|---|---|
| `Q-CAPABILITY-ISOLATION` | Select a real containment mechanism that enforces both process-tree wall time and hard memory limits on Windows (for example a pinned Job Object implementation). Record kernel/API/helper identity and prove enforcement with hang, memory-exhaustion and malformed-output children plus store-integrity checks. Threshold remains zero corruption and timeout at most 2x budget. | `BLOCKED_NOT_RUN`; current standard-library runner cannot enforce memory. Any non-stdlib helper requires a D3 identity/dependency amendment before freeze. |
| `Q-DUPLICATE-DELIVERY` | Define a real partition/recovery model with two independently running delivery endpoints, loss/retry/reordering, durable reopen and concurrent identical delivery. Freeze N and partition schedule before results. | `BLOCKED_NOT_RUN`; SQLite retry/reopen preflight is not partition semantics. |
| `Q-RECOVERY-TIME` | Select persistent event/checkpoint architecture, then cold rebuild from exactly 10,000,000 retained events with full digest comparison against the pre-run state. | `BLOCKED_NOT_RUN`; dangerous scale. Threshold remains at most four hours and zero divergence. Requires the strongest resource/stop approval and comes last. |

## Explicit non-transitions

- `Q-CONCURRENT-APPEND` remains pre-result conditional/N/A for the current single-
  process design. Phase 2 does not claim it unless a separately frozen 64-writer,
  at-least-100-appends/second workload is implemented and run.
- The five existing development passes remain version-bound; Phase 2 may not silently
  pool or overwrite them.
- No benchmark may transition from blocked based on component unit tests alone.
- C6 stays **OPEN / NOT PASS**, and C9 stays fail closed.

## Required freeze decision before work

For each priority group, freeze: component identity, exact schema, workload generator
and output hashes, numeric resource ceiling, abort rule, environment, instrumentation,
raw result schema and independent validation test. Until that record is approved and
frozen, Phase 2 remains planning only.
