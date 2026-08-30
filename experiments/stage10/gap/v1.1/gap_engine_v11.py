"""Stage 10 gap-determination engine v1.1 (universal contract file).

Corrected replacement for the invalidated v1.0 engine, per the two findings of
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23:

1. A bounded corpus non-find or undetermined reality can never become
   ``GAP_ESTABLISHED``. The v1.0 ``gap_if_absent`` mechanism is removed entirely;
   a contract that still declares it is refused before any dimension runs.
2. Purpose-element resolution (for example variant/version/configuration identity)
   is a separate dimension kind from desired-condition satisfaction (for example
   engine-family identity), so the two can reach different outcomes and can never
   be collapsed into one.

``GAP_ESTABLISHED`` remains reachable only for CAPABILITY_VS_REQUIRED_BEHAVIOUR
dimensions, where an independently accepted positive record itself states the
deficiency. The engine never invents reality, consumes only the typed Run-2
verdict vocabulary, and treats every unrecognized status fail-closed as
undetermined rather than as support or absence.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


OUTCOMES = {"NO_GAP", "PURPOSE_ALREADY_SATISFIED", "GAP_ESTABLISHED",
            "PERCEIVED_PROBLEM_NOT_ESTABLISHED", "GAP_UNDETERMINED"}

# Exact typed Run-2 verdict vocabulary. Nothing else counts as support.
SUPPORTED = "SUPPORTED_AS_SOURCE_LITERAL"
UNDETERMINED_STATUSES = {"UNDETERMINED_SEMANTIC_PRESENCE",
                         "LEGAL_ACCESS_STATUS_UNDETERMINED"}

REALITY_KIND = "DESIRED_CONDITION_VS_RECORDED_REALITY"
RESOLUTION_KIND = "PURPOSE_ELEMENT_RESOLUTION"
CAPABILITY_KIND = "CAPABILITY_VS_REQUIRED_BEHAVIOUR"

# v1.0 contract fields whose semantics the audit rejected. Their presence anywhere
# in a v1.1 contract is a structural error, not a mappable rule.
FORBIDDEN_CONTRACT_FIELDS = {"gap_if_absent", "gap_reason"}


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


def verdict_of(assertion: dict[str, Any]) -> str:
    """The typed evidence verdict; anything malformed is unrecognized."""
    verdict = assertion.get("evidence_verdict")
    return verdict if isinstance(verdict, str) else "MALFORMED_VERDICT"


def reject_forbidden_fields(contract: dict[str, Any]) -> None:
    for dimension in contract.get("dimensions", []):
        found = FORBIDDEN_CONTRACT_FIELDS.intersection(dimension)
        if found:
            raise GapError(
                "v1.0-style absence-to-gap mapping is forbidden: dimension "
                f"{dimension.get('dimension_id')} declares {sorted(found)}")


def _classify(ids: list[str], reality: dict[str, dict[str, Any]],
              trace: dict[str, Any]) -> dict[str, Any] | None:
    """Shared fail-closed status walk. Returns an early undetermined result or None."""
    for aid in ids:
        if aid not in reality:
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": f"MAPPED_REALITY_ASSERTION_MISSING:{aid}", "trace": trace}
    trace["reality_assertions"] = sorted(set(ids))
    for aid in ids:
        verdict = verdict_of(reality[aid])
        if verdict == SUPPORTED:
            continue
        if verdict in UNDETERMINED_STATUSES:
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": f"MAPPED_REALITY_UNDETERMINED:{aid}:{verdict}",
                    "trace": trace}
        return {"outcome": "GAP_UNDETERMINED",
                "reason": f"UNRECOGNIZED_STATUS:{aid}:{verdict}", "trace": trace}
    return None


def determine(dimension: dict[str, Any], reality: dict[str, dict[str, Any]],
              capability: dict[str, Any] | None) -> dict[str, Any]:
    """One bounded result for one dimension, from its frozen mapping only."""
    kind = dimension.get("kind")
    trace: dict[str, Any] = {"reality_assertions": [], "capability_claims": []}

    if kind == REALITY_KIND:
        satisfied_ids = dimension.get("satisfied_if_supported", [])
        blocking_ids = dimension.get("undetermined_if_undetermined", [])
        if not satisfied_ids and not blocking_ids:
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": "NO_MAPPED_REALITY_DECLARED", "trace": trace}
        early = _classify(satisfied_ids + blocking_ids, reality, trace)
        if early is not None:
            if blocking_ids and early["reason"].startswith("MAPPED_REALITY_UNDETERMINED"):
                early["reason"] = dimension.get(
                    "undetermined_reason", early["reason"])
            return early
        # every mapped assertion is SUPPORTED_AS_SOURCE_LITERAL
        return {"outcome": "PURPOSE_ALREADY_SATISFIED",
                "reason": "desired condition is supported by recorded reality",
                "trace": trace}

    if kind == RESOLUTION_KIND:
        resolution_ids = dimension.get("resolution_assertions", [])
        if not resolution_ids:
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": dimension.get(
                        "unresolved_reason",
                        "NO_ADMITTED_ASSERTION_RESOLVES_ELEMENT"),
                    "trace": trace}
        early = _classify(resolution_ids, reality, trace)
        if early is not None:
            return early
        return {"outcome": "PURPOSE_ALREADY_SATISFIED",
                "reason": "purpose element is resolved by recorded reality",
                "trace": trace}

    if kind == CAPABILITY_KIND:
        if capability is None:
            return {"outcome": "GAP_UNDETERMINED",
                    "reason": "capability reality input missing", "trace": trace}
        claims = dimension.get("capability_claims", [])
        rows = capability.get("revised_entries", {})
        missing_behaviour = []
        for claim in claims:
            if claim not in rows:
                return {"outcome": "GAP_UNDETERMINED",
                        "reason": f"UNKNOWN_CAPABILITY_CLAIM:{claim}", "trace": trace}
            row = rows[claim]
            trace["capability_claims"].append({
                "claim": claim, "evidenced": row["evidenced_token_count"],
                "required": row["required_token_count"],
                "status": row["claim_level_status"]})
            if row["claim_level_status"] == "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED":
                missing_behaviour.append(claim)
        if missing_behaviour:
            return {"outcome": "GAP_ESTABLISHED",
                    "reason": ("distinctive behaviours undemonstrated: "
                               + ", ".join(missing_behaviour)),
                    "scope": "against the independently accepted capability record",
                    "trace": trace}
        return {"outcome": "NO_GAP",
                "reason": "all required behaviours demonstrated", "trace": trace}

    raise GapError(f"unknown dimension kind: {kind}")


def run(contract: dict[str, Any], reality_pkg: dict[str, Any],
        capability: dict[str, Any] | None) -> dict[str, Any]:
    reject_forbidden_fields(contract)
    reality = index_assertions(reality_pkg)
    results: dict[str, Any] = {}
    for dimension in contract["dimensions"]:
        result = determine(dimension, reality, capability)
        if result["outcome"] not in OUTCOMES:
            raise GapError(f"engine produced an unlisted outcome: {result['outcome']}")
        if (dimension.get("kind") in {REALITY_KIND, RESOLUTION_KIND}
                and result["outcome"] == "GAP_ESTABLISHED"):
            raise GapError(
                "structural invariant violated: a recorded-reality dimension "
                "produced GAP_ESTABLISHED")
        results[dimension["dimension_id"]] = {
            "title": dimension["title"],
            "purpose_element": dimension["purpose_element"], **result}
    counts: dict[str, int] = {}
    for row in results.values():
        counts[row["outcome"]] = counts.get(row["outcome"], 0) + 1
    return {"results": results, "outcome_counts": counts}
