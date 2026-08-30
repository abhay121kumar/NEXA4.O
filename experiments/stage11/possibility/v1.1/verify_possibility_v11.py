"""Independent Stage 11 v1.1 verifier; imports no engine code."""

from __future__ import annotations

import hashlib
import json
from typing import Any


MAP = {
    "PURPOSE_ALREADY_SATISFIED": "CONTEXT_NO_INTERVENTION",
    "GAP_UNDETERMINED": "EVIDENCE_RESOLUTION_REQUIRED",
    "GAP_ESTABLISHED": "GAP_CLOSURE_WORK_REQUIRED",
}


def digest(value: Any) -> str:
    raw = json.dumps(value, sort_keys=True, separators=(",", ":")).encode()
    return hashlib.sha256(raw).hexdigest().upper()


def expected_records(gap: dict[str, Any]) -> list[dict[str, Any]]:
    output = []
    for dim in sorted(gap["results"]):
        source = gap["results"][dim]
        op = MAP[source["outcome"]]
        trace = source["trace"]
        output.append({
            "possibility_id": f"P11-{dim}-{op}",
            "dimension_id": dim,
            "role": "context" if op == "CONTEXT_NO_INTERVENTION" else "candidate",
            "operator": op,
            "derivation": {
                "rule": f"{source['outcome']}_ENTAILS_{op}",
                "antecedent_outcome": source["outcome"],
                "antecedent_trace_sha256": digest(trace),
                "source_dimension": dim,
            },
            "basis": {
                "reality_assertions": sorted(trace.get("reality_assertions", [])),
                "capability_claims": trace.get("capability_claims", []),
            },
            "claims_not_made": [
                "METHOD_IDENTIFIED", "FEASIBLE", "SAFE", "AUTHORIZED", "SELECTED"
            ],
        })
    return output


def verify(state: dict[str, Any], gap: dict[str, Any]) -> list[str]:
    failures = []
    permitted = set(MAP.values())
    expected = expected_records(gap)
    actual = state.get("records", [])
    if actual != expected:
        failures.append("records differ from independent derivation")
    for record in actual:
        if record.get("operator") not in permitted:
            failures.append(f"unproved operator: {record.get('operator')}")
        forbidden = {"statement", "statement_template", "method", "rank", "score"}
        if forbidden.intersection(record):
            failures.append(f"free/authored semantic field: {record.get('possibility_id')}")
    expected_missing = sorted([
        "evidence_derived_existing_solution",
        "evidence_derived_intervention_method",
        "evidence_derived_non_obvious_alternative",
    ])
    if state.get("stage_verdict") != "UNDERDETERMINED":
        failures.append("stage verdict must be UNDERDETERMINED on current inputs")
    if sorted(state.get("missing_capabilities", [])) != expected_missing:
        failures.append("missing capabilities differ")
    return failures
