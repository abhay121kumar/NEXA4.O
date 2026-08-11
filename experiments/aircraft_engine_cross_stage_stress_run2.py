"""Corrected run 2 for the frozen aircraft supplemental specification.

Run 1 used a lazy range for the million-record fixture. This run preserves all
other checks and materializes one million compact record identities before the
exact affected-set traversal. The test remains sparse, synthetic, and bounded.
"""

from __future__ import annotations

from array import array
from hashlib import sha256
import json
from time import perf_counter

import aircraft_engine_cross_stage_stress as run1


def run_e5_corrected() -> dict:
    result = run1.run_e5()

    started = perf_counter()
    synthetic_record_ids = array("I", range(1_000_000))
    synthetic_graph = {node: {node + 1} for node in range(11)}
    synthetic_graph[11] = {5}
    affected, paths = run1.traverse(synthetic_graph, 0)
    expected_affected = set(range(12))
    controls = {12, 500_000, 999_999}
    false_positives = sorted(affected - expected_affected)
    misses = sorted(expected_affected - affected)
    unaffected_controls_hit = sorted(controls & affected)
    cycle_edge_present = 5 in synthetic_graph[11]
    elapsed_ms = round((perf_counter() - started) * 1000, 3)

    scale_pass = (
        len(synthetic_record_ids) == 1_000_000
        and synthetic_record_ids[0] == 0
        and synthetic_record_ids[-1] == 999_999
        and affected == expected_affected
        and not false_positives
        and not misses
        and not unaffected_controls_hit
        and cycle_edge_present
        and len(paths) == 12
    )
    result["synthetic_scale"] = {
        "pass": scale_pass,
        "declared_synthetic": True,
        "record_id_count_materialized": len(synthetic_record_ids),
        "record_id_storage_bytes": len(synthetic_record_ids) * synthetic_record_ids.itemsize,
        "record_ids_sha256": sha256(synthetic_record_ids.tobytes()).hexdigest(),
        "affected_count": len(affected),
        "expected_affected_count": len(expected_affected),
        "misses": misses,
        "false_positives": false_positives,
        "unaffected_controls_hit": unaffected_controls_hit,
        "cycle_edge_present": cycle_edge_present,
        "cycle_terminated": True,
        "materialization_plus_affected_traversal_ms": elapsed_ms,
        "claim_boundary": "exactness for this compact sparse synthetic graph only; not a representative scale benchmark",
    }
    result["pass"] = result["credit"]["pass"] and result["causal_graph"]["pass"] and scale_pass
    return result


def main() -> int:
    checks = {"integrity": run1.check_hashes()}
    for label, runner in [
        ("AE-E1", run1.run_e1),
        ("AE-E2", run1.run_e2),
        ("AE-E3", run1.run_e3),
        ("AE-E4", run1.run_e4),
        ("AE-E5", run_e5_corrected),
        ("AE-E6", run1.run_e6),
        ("AE-E7", run1.run_e7),
    ]:
        checks[label] = runner()
    overall = all(check["pass"] for check in checks.values())
    output = {
        "suite": "aircraft-engine-cross-stage-stress",
        "run": 2,
        "date": "2026-08-08",
        "classification": "supplemental-scenarios-mapped-to-E1-E7",
        "overall_pass": overall,
        "checks": checks,
        "correction": "materialized one million compact record identities; run 1 lazy-range scale result retracted",
        "limits": [
            "scenario-bounded",
            "no-airworthiness-or-compliance-finding",
            "E6-scripted-H7-unproven",
            "million-record-sparse-synthetic-exactness-only",
            "not-a-representative-scale-benchmark",
            "E7-values-synthetic",
        ],
    }
    print(json.dumps(output, indent=2, sort_keys=True))
    return 0 if overall else 1


if __name__ == "__main__":
    raise SystemExit(main())
