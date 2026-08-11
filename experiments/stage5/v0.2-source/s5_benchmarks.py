"""Stage 5 step 13 — benchmark question list.

Stage 5 writes the questions; it does not manufacture answers before an
implementation exists. Every question must carry a hypothesis, workload shape,
metric, a FAILURE THRESHOLD that could actually be crossed, instrumentation,
the contract it bears on, when it must run, and the later decision it informs.

The constructor rejects a question missing any of those, so "benchmark questions
lack failure thresholds" is mechanically impossible to ship.
"""

from __future__ import annotations

from dataclasses import dataclass, fields as dataclass_fields
import re
from typing import Tuple

from s5_contracts import CONTRACTS

CONTRACT_IDS = {contract.id for contract in CONTRACTS}
THRESHOLD = re.compile(r"^FAIL\s+(?:if|on)\b.*\d", re.IGNORECASE)


@dataclass(frozen=True)
class BenchmarkQuestion:
    id: str
    question: str
    hypothesis: str
    workload_shape: str
    metric: str
    failure_threshold: str
    instrumentation: str
    applicable_contracts: Tuple[str, ...]
    run_when: str
    informs_decision: str
    mandatory_q8: bool = False

    def __post_init__(self):
        for field in dataclass_fields(self):
            value = getattr(self, field.name)
            if field.name == "mandatory_q8":
                continue
            if value is None or (isinstance(value, str) and not value.strip()):
                raise ValueError("benchmark %s: field '%s' is empty" % (self.id, field.name))
            if isinstance(value, tuple) and not value:
                raise ValueError("benchmark %s: field '%s' is empty" % (self.id, field.name))
        # A threshold must have a failure direction and a number, not an aspiration.
        if not THRESHOLD.search(self.failure_threshold):
            raise ValueError("benchmark %s: failure threshold is not executable" % self.id)
        unknown = [contract for contract in self.applicable_contracts
                   if contract not in CONTRACT_IDS]
        if unknown:
            raise ValueError("benchmark %s: unknown contracts %s" % (self.id, unknown))


Q = BenchmarkQuestion

QUESTIONS = (
    # ---------------- mandatory Q8 family ----------------
    Q("Q-SCALE-CONFIG", "Can the record set hold a million-order subject/record configuration?",
      "Record count alone is not the limiting factor; graph fan-out is.",
      "1e6 subjects with realistic assertion, evidence and relation multiplicity, "
      "loaded from a cold store",
      "wall-clock load time; resident memory; store size",
      "FAIL if load exceeds 30 minutes or resident memory exceeds 32 GB at 1e6 subjects",
      "per-phase timers, allocation counters, store size sampling",
      ("C03", "C04"), "before any storage technology is selected",
      "storage engine and record layout", True),
    Q("Q-FANOUT", "What happens to a high-fan-out multi-hop change?",
      "Traversal cost grows with reachable set size, not with total record count.",
      "change at a node with 1e4 direct dependents and 6 hops of depth",
      "reachable set size; traversal wall-clock; peak memory",
      "FAIL if a 6-hop traversal over 1e4 direct dependents exceeds 60 seconds",
      "edge visit counter, frontier size per hop, timer per hop",
      ("C06",), "before graph technology selection", "graph engine choice", True),
    Q("Q-MISSED-IMPACT", "How many true impacts does traversal miss?",
      "Missed impacts come from unrecorded edges, not from traversal error.",
      "seeded ground-truth graph with a known affected set, including edges "
      "deliberately withheld from the recorded graph",
      "recall against the seeded ground truth",
      "FAIL if recall over RECORDED edges is below 1.00 (traversal must be exact "
      "on what it has); withheld-edge misses are reported separately, never as recall",
      "per-edge visit log, ground-truth diff",
      ("C06",), "before graph technology selection",
      "whether traversal needs an approximate mode at all", True),
    Q("Q-FALSE-POSITIVE", "What review load do false positives create?",
      "Over-broad edge kinds inflate the affected set faster than depth does.",
      "same graph with progressively looser included-edge-kind sets",
      "affected-set size per edge-kind configuration; human review items per change",
      "FAIL if the median change produces more than 50 items requiring human review",
      "affected-set size distribution per configuration",
      ("C06", "C08"), "before workspace design", "default edge-kind inclusion policy", True),
    Q("Q-TRAVERSAL-LATENCY", "What is interactive traversal latency?",
      "Interactive use needs sub-second answers at typical fan-out.",
      "p50/p95/p99 over 1e4 randomly chosen change points",
      "latency percentiles",
      "FAIL if p95 exceeds 1000 ms at typical fan-out",
      "per-query timer with percentile aggregation",
      ("C06",), "before workspace design", "synchronous versus asynchronous impact", True),
    Q("Q-INVALIDATION", "What is incremental invalidation latency?",
      "Marking dependents stale is cheaper than recomputing them.",
      "single-edge change in a graph with 1e5 evaluations attached",
      "time to mark the affected evaluation set stale",
      "FAIL if incremental invalidation exceeds 5 seconds for a single-edge change",
      "stale-set size, timer, allocation counter",
      ("C06", "C12"), "before storage selection", "whether staleness is pushed or pulled", True),
    Q("Q-REEVALUATION-COST", "What does re-evaluation after criteria change cost?",
      "Criteria drift re-evaluation is bounded by affected verdicts, not all verdicts.",
      "criteria version bump touching 10 percent of 1e5 verdicts",
      "re-evaluation wall-clock; number of verdicts recomputed",
      "FAIL if a 10 percent criteria change forces recomputation of more than 20 "
      "percent of verdicts",
      "verdict recompute counter, drift-record counter",
      ("C12",), "after evaluator design", "evaluator caching strategy", True),
    Q("Q-RECOVERY-TIME", "What is recovery and replay time from a cold start?",
      "Replay time grows linearly with retained events.",
      "cold rebuild from 1e7 retained events",
      "rebuild wall-clock; divergence count",
      "FAIL if rebuild exceeds 4 hours or produces any divergence at all",
      "event counter, checkpoint timing, divergence log",
      ("C16",), "before storage selection", "checkpoint and snapshot policy", True),
    Q("Q-GROWTH", "How do memory and storage grow with history?",
      "Append-only history grows linearly; indexes may not.",
      "steady write load over a simulated multi-year history",
      "bytes per record; index size growth curve",
      "FAIL if total storage grows faster than 2x the raw appended bytes",
      "store size sampling, index size sampling",
      ("C03", "C16"), "before storage selection", "retention and compaction policy", True),

    # ---------------- additional questions ----------------
    Q("Q-CONCURRENT-APPEND", "What concurrent append throughput is achievable?",
      "Append-only records permit high concurrency because no record is updated.",
      "N writers appending to overlapping subjects",
      "appends per second; lost-update count",
      "FAIL on any lost update, or if throughput collapses below 100 appends/second "
      "at 64 concurrent writers",
      "per-writer counters, conflict counter, lost-update detector",
      ("C03",), "before storage selection", "concurrency control model"),
    Q("Q-CONFLICT-BEHAVIOR", "How does the system behave under simultaneous changes?",
      "Simultaneous changes to one subject produce conflicts, never silent merges.",
      "two writers proposing incompatible changes to one subject at the same instant",
      "count of silent merges; count of conflicts surfaced",
      "FAIL on any silent merge (threshold: 0 silent merges permitted)",
      "merge/conflict counters, record diff log",
      ("C04", "C07"), "before storage selection", "conflict resolution policy"),
    Q("Q-BITEMPORAL-LATENCY", "What is bitemporal query latency?",
      "Two time axes cost more than one but stay interactive with the right index.",
      "as-of queries across valid and known-at ranges over 1e6 records",
      "p50/p95 latency by query shape",
      "FAIL if p95 exceeds 2000 ms for a single-subject as-of query",
      "per-query timer, index hit/miss counters",
      ("C04",), "before storage selection", "temporal index design"),
    Q("Q-HISTORY-COST", "What does historical reconstruction cost?",
      "Reconstructing a past belief state is bounded by that subject's history.",
      "reconstruct the state of one subject at 100 past instants",
      "time per reconstruction; records scanned",
      "FAIL if a single-subject reconstruction scans more than 10x that subject's "
      "own record count",
      "scan counter per reconstruction",
      ("C04", "C16"), "before storage selection", "snapshotting strategy"),
    Q("Q-CAPABILITY-ISOLATION", "Do capabilities stay isolated and time-bounded?",
      "A hung or hostile capability cannot stall or corrupt the record store.",
      "capability that hangs, one that exceeds memory, one that returns malformed output",
      "containment rate; time to timeout; store corruption count",
      "FAIL if any capability failure corrupts a record, or if timeout exceeds 2x "
      "the declared budget",
      "sandbox telemetry, timeout log, store integrity check",
      ("C11",), "before capability runtime selection", "isolation mechanism"),
    Q("Q-DETERMINISTIC-REPLAY", "Is replay deterministic?",
      "Given identical retained inputs, outcomes are reproducible.",
      "replay 1e5 recorded operations twice and compare",
      "divergence count",
      "FAIL on any divergence (threshold: 0)",
      "per-operation output digest comparison",
      ("C16",), "before storage selection", "whether nondeterministic steps must be quarantined"),
    Q("Q-EVALUATOR-INDEPENDENCE", "Can evaluator independence be enforced mechanically?",
      "Producer and evaluator identity separation is checkable at run time.",
      "attempt self-evaluation through every available call path",
      "count of self-evaluations that succeed",
      "FAIL if any self-evaluation succeeds (threshold: 0)",
      "identity comparison log on every verdict",
      ("C11", "C12"), "before evaluator implementation", "evaluator deployment model"),
    Q("Q-WORKSPACE-DELTA", "What is workspace delta latency?",
      "Projection deltas are cheaper than full re-projection.",
      "1e3 record changes streamed to an open workspace view",
      "delta latency p95; bytes per delta",
      "FAIL if p95 delta latency exceeds 500 ms",
      "delta timer, payload size sampling",
      ("C13",), "after a prototype exists", "workspace transport design"),
    Q("Q-DUPLICATE-DELIVERY", "How are offline recovery and duplicate delivery handled?",
      "Duplicate delivery converges to one record without operator action.",
      "same event delivered N times, including concurrently, across a partition",
      "duplicate governed records created",
      "FAIL if more than 0 duplicate governed records are created",
      "digest index, duplicate counter",
      ("C01", "C16"), "before ingestion design", "idempotency mechanism"),
    Q("Q-ISSUED-REPRODUCIBILITY", "Are issued records reproducible?",
      "An issued record can be regenerated byte-identically from its cited inputs.",
      "regenerate 1e3 issued records from retained inputs and rule versions",
      "byte-identical regeneration rate",
      "FAIL if reproduction rate is below 1.00",
      "digest comparison per record, input resolution log",
      ("C14",), "before exit-path design", "issued-record format and pinning"),
    Q("Q-AUDIT-EXPORT", "What is audit export size and verification cost?",
      "A full audit export is verifiable in reasonable time by a third party.",
      "export and independently verify a full year of history",
      "export size; independent verification wall-clock",
      "FAIL if verification of a one-year export exceeds 24 hours",
      "export size, verification timer, hash-chain check",
      ("C16",), "before exit-path design", "audit format and portability"),
)


def validate() -> dict:
    ids = [q.id for q in QUESTIONS]
    duplicates = sorted({i for i in ids if ids.count(i) > 1})
    mandatory = [q.id for q in QUESTIONS if q.mandatory_q8]
    referenced = sorted({c for q in QUESTIONS for c in q.applicable_contracts})
    without_threshold = [q.id for q in QUESTIONS
                         if not THRESHOLD.search(q.failure_threshold)]
    no_answers = [q.id for q in QUESTIONS
                  if any(word in q.failure_threshold.lower()
                         for word in ("passes", "achieved", "measured at"))]
    unknown_contracts = [q.id for q in QUESTIONS
                         if any(contract not in CONTRACT_IDS
                                for contract in q.applicable_contracts)]
    return {
        "total_questions": len(QUESTIONS),
        "mandatory_q8_questions": mandatory,
        "mandatory_q8_count": len(mandatory),
        "duplicate_ids": duplicates,
        "contracts_referenced": referenced,
        "questions_without_numeric_threshold": without_threshold,
        "questions_asserting_an_answer": no_answers,
        "questions_with_unknown_contract": unknown_contracts,
        "valid": not duplicates and not without_threshold and not no_answers
                 and not unknown_contracts,
    }


if __name__ == "__main__":
    import json
    print(json.dumps({"validation": validate(),
                      "questions": [q.__dict__ for q in QUESTIONS]},
                     indent=2, sort_keys=True, default=str))
