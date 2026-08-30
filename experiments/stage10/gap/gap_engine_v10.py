"""Stage 10 gap-determination engine (universal contract file).

Computes one bounded gap result per declared dimension by mechanically pairing a
purpose requirement with the reality assertions its frozen mapping names. The engine
never invents reality: a dimension whose mapped reality is absent or undetermined can
only return an undetermined result, and a dimension whose desired condition is
supported returns the no-change answer. Every result carries exact traces.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


OUTCOMES = {"NO_GAP", "PURPOSE_ALREADY_SATISFIED", "GAP_ESTABLISHED",
            "PERCEIVED_PROBLEM_NOT_ESTABLISHED", "GAP_UNDETERMINED"}
SUPPORTED = "SUPPORTED"
ABSENT_STATUSES = {"NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS", "MISSING_IN_APPROVED_CORPUS"}
UNDETERMINED_STATUSES = {"LEGAL_ACCESS_STATUS_UNDETERMINED", "UNDETERMINED"}


class GapError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise GapError(f"expected object: {path}")
    return value


def index_assertions(package: dict[str, Any]) -> dict[str, dict[str, Any]]:
    out: dict[str, dict[str, Any]] = {}
    for assertion in package.get("assertions", []):
        out[assertion["assertion_id"]] = assertion
    return out


def determine(dimension: dict[str, Any], reality: dict[str, dict[str, Any]],
              capability: dict[str, Any] | None) -> dict[str, Any]:
    """One bounded result for one dimension, from its frozen mapping only."""
    kind = dimension.get("kind")
    trace: dict[str, Any] = {"reality_assertions": [], "capability_claims": []}
    if kind == "DESIRED_CONDITION_VS_RECORDED_REALITY":
        satisfied_ids = dimension.get("satisfied_if_supported", [])
        gap_ids = dimension.get("gap_if_absent", [])
        blocking_ids = dimension.get("undetermined_if_undetermined", [])
        for aid in satisfied_ids + gap_ids + blocking_ids:
            if aid not in reality:
                return {"outcome": "GAP_UNDETERMINED",
                        "reason": f"MAPPED_REALITY_ASSERTION_MISSING:{aid}", "trace": trace}
        trace["reality_assertions"] = sorted(set(satisfied_ids + gap_ids + blocking_ids))
        if satisfied_ids and all(reality[a]["status"] == SUPPORTED for a in satisfied_ids):
            return {"outcome": "PURPOSE_ALREADY_SATISFIED",
                    "reason": "desired condition is supported by recorded reality", "trace": trace}
        if blocking_ids and any(reality[a]["status"] in UNDETERMINED_STATUSES for a in blocking_ids):
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": dimension.get("undetermined_reason", "mapped reality is undetermined"),
                    "trace": trace}
        if gap_ids and all(reality[a]["status"] in ABSENT_STATUSES for a in gap_ids):
            return {"outcome": "GAP_ESTABLISHED",
                    "reason": dimension.get("gap_reason", "desired condition absent from admitted evidence"),
                    "scope": "within the admitted evidence boundary only", "trace": trace}
        return {"outcome": "GAP_UNDETERMINED", "reason": "mapped statuses fit no frozen rule", "trace": trace}
    if kind == "CAPABILITY_VS_REQUIRED_BEHAVIOUR":
        if capability is None:
            return {"outcome": "GAP_UNDETERMINED", "reason": "capability reality input missing", "trace": trace}
        claims = dimension.get("capability_claims", [])
        rows = capability.get("revised_entries", {})
        missing_behaviour = []
        for claim in claims:
            if claim not in rows:
                return {"outcome": "GAP_UNDETERMINED", "reason": f"UNKNOWN_CAPABILITY_CLAIM:{claim}", "trace": trace}
            row = rows[claim]
            trace["capability_claims"].append({
                "claim": claim, "evidenced": row["evidenced_token_count"],
                "required": row["required_token_count"], "status": row["claim_level_status"]})
            if row["claim_level_status"] == "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED":
                missing_behaviour.append(claim)
        if missing_behaviour:
            return {"outcome": "GAP_ESTABLISHED",
                    "reason": f"distinctive behaviours undemonstrated: {', '.join(missing_behaviour)}",
                    "scope": "against the independently accepted capability record", "trace": trace}
        return {"outcome": "NO_GAP", "reason": "all required behaviours demonstrated", "trace": trace}
    raise GapError(f"unknown dimension kind: {kind}")


def run(contract: dict[str, Any], reality_pkg: dict[str, Any],
        capability: dict[str, Any] | None) -> dict[str, Any]:
    reality = index_assertions(reality_pkg)
    results: dict[str, Any] = {}
    for dimension in contract["dimensions"]:
        result = determine(dimension, reality, capability)
        if result["outcome"] not in OUTCOMES:
            raise GapError(f"engine produced an unlisted outcome: {result['outcome']}")
        results[dimension["dimension_id"]] = {
            "title": dimension["title"], "purpose_element": dimension["purpose_element"], **result}
    counts: dict[str, int] = {}
    for row in results.values():
        counts[row["outcome"]] = counts.get(row["outcome"], 0) + 1
    return {"results": results, "outcome_counts": counts}
