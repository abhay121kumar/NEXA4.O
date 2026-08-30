"""Independent recomputation verifier for the Stage 11 possibility register.

Deliberately does NOT import the engine's generation function. It re-derives the
register from the same frozen contract, gap state and reality package with its own
separate implementation, then compares content. Any difference is a failure.
"""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

SUPPORTED = "SUPPORTED_AS_SOURCE_LITERAL"
KNOWN_VERDICTS = {SUPPORTED, "UNDETERMINED_SEMANTIC_PRESENCE",
                  "LEGAL_ACCESS_STATUS_UNDETERMINED"}
NON_CLAIMS = ["NOT_A_FEASIBILITY_CLAIM", "NOT_A_SAFETY_CLAIM",
              "NOT_AN_AUTHORIZATION", "NOT_A_SELECTION"]


def _fill(text: str, dim_id: str, row: dict[str, Any]) -> str:
    return (text.replace("{dimension_id}", dim_id)
            .replace("{title}", str(row.get("title", "")))
            .replace("{reason}", str(row.get("reason", ""))))


def rederive(contract: dict[str, Any], gap_state: dict[str, Any],
             reality_pkg: dict[str, Any]) -> list[str]:
    """Returns a list of problems; empty means the recomputation is possible.

    The derived register is stored on the function attribute ``last_register``.
    """
    problems: list[str] = []
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    rules = contract["generation_rules"]
    out: list[dict[str, Any]] = []
    for dim_id in sorted(gap_state.get("results", {})):
        row = gap_state["results"][dim_id]
        outcome = row.get("outcome")
        traced = row.get("trace", {}).get("reality_assertions", [])
        for aid in traced:
            if aid not in reality:
                problems.append(f"trace assertion missing: {dim_id}:{aid}")
                continue
            verdict = reality[aid].get("evidence_verdict")
            if verdict not in KNOWN_VERDICTS:
                problems.append(f"unknown verdict: {dim_id}:{aid}:{verdict}")
            elif outcome == "PURPOSE_ALREADY_SATISFIED" and verdict != SUPPORTED:
                problems.append(f"satisfied dim on non-supported basis: {dim_id}:{aid}")
        if outcome == "GAP_ESTABLISHED" \
                and not row.get("trace", {}).get("capability_claims"):
            problems.append(f"established gap without positive basis: {dim_id}")
        templates = list(rules.get("by_outcome", {}).get(outcome, []))
        extras = rules.get("by_dimension_extra", {}).get(dim_id, [])
        if extras and outcome == "PURPOSE_ALREADY_SATISFIED":
            problems.append(f"extras declared for satisfied dimension: {dim_id}")
        templates += extras
        for template in templates:
            out.append({
                "possibility_id": f"POS-{dim_id}-{template['kind']}",
                "kind": template["kind"],
                "role": template["role"],
                "generated_from_dimension": dim_id,
                "dimension_outcome": outcome,
                "dimension_reason": row.get("reason", ""),
                "statement": _fill(template["statement_template"], dim_id, row),
                "basis_reality_assertions": sorted(traced),
                "basis_capability_claims": [
                    c["claim"] if isinstance(c, dict) else c
                    for c in row.get("trace", {}).get("capability_claims", [])],
                "coverage": sorted(template["coverage"]),
                "non_claims": list(NON_CLAIMS),
            })
    out.sort(key=lambda p: p["possibility_id"])
    covered = sorted({t for p in out for t in p["coverage"]})
    for tag in rules.get("required_coverage", []):
        if tag not in covered:
            problems.append(f"required coverage tag unreachable: {tag}")
    rederive.last_register = {
        "schema_version": "stage11-possibility-register-v1.0",
        "possibility_count": len(out),
        "possibilities": out,
        "coverage_achieved": covered,
    }
    return problems


def verify_against(register: dict[str, Any], contract: dict[str, Any],
                   gap_state: dict[str, Any],
                   reality_pkg: dict[str, Any]) -> list[str]:
    problems = rederive(contract, gap_state, reality_pkg)
    if problems:
        return problems
    mine = rederive.last_register
    diffs: list[str] = []
    if register.get("possibility_count") != mine["possibility_count"]:
        diffs.append("possibility_count differs from independent recomputation")
    theirs = {p["possibility_id"]: p for p in register.get("possibilities", [])}
    ours = {p["possibility_id"]: p for p in mine["possibilities"]}
    for pid in sorted(set(theirs) | set(ours)):
        if pid not in theirs or pid not in ours:
            diffs.append(f"possibility on one side only: {pid}")
        elif theirs[pid] != ours[pid]:
            diffs.append(f"possibility content differs: {pid}")
    if sorted(register.get("coverage_achieved", [])) != mine["coverage_achieved"]:
        diffs.append("coverage_achieved differs")
    return diffs
