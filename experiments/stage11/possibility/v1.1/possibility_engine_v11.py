"""Stage 11 v1.1: minimal typed possibility entailment.

No route catalogue or statement template is accepted. The engine emits only the
logical next-state class entailed by each promoted gap outcome. It deliberately
does not pretend to discover real-world means that are absent from the world model.
"""

from __future__ import annotations

import hashlib
import json
from typing import Any


class PossibilityV11Error(ValueError):
    pass


OUTCOME_OPERATOR = {
    "PURPOSE_ALREADY_SATISFIED": "CONTEXT_NO_INTERVENTION",
    "GAP_UNDETERMINED": "EVIDENCE_RESOLUTION_REQUIRED",
    "GAP_ESTABLISHED": "GAP_CLOSURE_WORK_REQUIRED",
}


def canonical_hash(value: Any) -> str:
    return hashlib.sha256(json.dumps(
        value, sort_keys=True, separators=(",", ":")).encode()).hexdigest().upper()


def derive(gap_state: dict[str, Any]) -> dict[str, Any]:
    results = gap_state.get("results")
    if not isinstance(results, dict) or not results:
        raise PossibilityV11Error("gap results missing")
    records = []
    for dimension_id in sorted(results):
        row = results[dimension_id]
        outcome = row.get("outcome")
        if outcome not in OUTCOME_OPERATOR:
            raise PossibilityV11Error(
                f"unsupported gap outcome: {dimension_id}:{outcome}")
        trace = row.get("trace")
        if not isinstance(trace, dict):
            raise PossibilityV11Error(f"trace missing: {dimension_id}")
        operator = OUTCOME_OPERATOR[outcome]
        role = "context" if operator == "CONTEXT_NO_INTERVENTION" else "candidate"
        records.append({
            "possibility_id": f"P11-{dimension_id}-{operator}",
            "dimension_id": dimension_id,
            "role": role,
            "operator": operator,
            "derivation": {
                "rule": f"{outcome}_ENTAILS_{operator}",
                "antecedent_outcome": outcome,
                "antecedent_trace_sha256": canonical_hash(trace),
                "source_dimension": dimension_id,
            },
            "basis": {
                "reality_assertions": sorted(trace.get("reality_assertions", [])),
                "capability_claims": trace.get("capability_claims", []),
            },
            "claims_not_made": [
                "METHOD_IDENTIFIED", "FEASIBLE", "SAFE", "AUTHORIZED", "SELECTED"
            ],
        })
    achieved = {
        "no_intervention_context": any(
            r["operator"] == "CONTEXT_NO_INTERVENTION" for r in records),
        "missing_information_state": any(
            r["operator"] == "EVIDENCE_RESOLUTION_REQUIRED" for r in records),
        "established_gap_work_state": any(
            r["operator"] == "GAP_CLOSURE_WORK_REQUIRED" for r in records),
        "evidence_derived_existing_solution": False,
        "evidence_derived_non_obvious_alternative": False,
        "evidence_derived_intervention_method": False,
    }
    missing = sorted(key for key, value in achieved.items() if not value)
    return {
        "schema_version": "stage11-possibility-state-v1.1",
        "stage_verdict": "UNDERDETERMINED" if missing else "DEMONSTRATED",
        "records": records,
        "record_count": len(records),
        "coverage": achieved,
        "missing_capabilities": missing,
        "residual": (
            "The admitted state identifies no evidence-derived real-world means, "
            "existing sufficient thing, or non-obvious alternative. Adding such a "
            "route would be authored/teleported output."
            if missing else None),
        "boundaries": [
            "typed logical next-state classes only",
            "no method, route, feasibility, authority, action or selection inferred",
            "UNDERDETERMINED is a valid result, not permission to insert templates",
        ],
    }
