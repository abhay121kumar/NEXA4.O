"""Stage 11 possibility-discovery engine v1.0 (universal contract file).

Corrected replacement for the invalidated combined-sweep Stage-11 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 4: the sweep's
possibilities were authored constants whose validator checked only resolvable IDs
and therefore accepted nonsense.

This engine accepts NO authored possibility register. It mechanically GENERATES
the register by applying frozen generation rules (in the contract) to the promoted
Stage-10 gap state, inheriting every basis from the gap state's own traces. What a
possibility cites is therefore never chosen by an author, and a possibility that
does not follow from a frozen rule applied to a frozen input cannot exist.

Boundaries enforced structurally:

- kinds are descriptive labels from the contract, never an engine taxonomy
  (P2R-04: labels are descriptions only, never architectural modules);
- no ranking, scoring, priority, ordering-preference or selection field may appear
  anywhere in the rules or the output — their presence is a refusal;
- every possibility carries explicit non-claims (not feasibility, not safety, not
  authorization, not selection);
- a NO_CHANGE possibility is generated only for a satisfied dimension and carries
  role "context", never a gap-closing route (preserving the v1.1 chain-engine
  correction that a no-op is not a proceed candidate);
- gap-state/reality consistency is re-checked: a satisfied dimension whose traced
  assertion is not supported, a traced assertion missing from the reality package,
  or an unrecognized verdict is a fail-closed refusal;
- the contract's required coverage tags (no change, existing sufficient thing,
  missing information, non-obvious alternative — the P2R-04 completion condition)
  are measured on the generated register and their absence is a refusal.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any

SUPPORTED = "SUPPORTED_AS_SOURCE_LITERAL"
KNOWN_VERDICTS = {SUPPORTED, "UNDETERMINED_SEMANTIC_PRESENCE",
                  "LEGAL_ACCESS_STATUS_UNDETERMINED"}
KNOWN_OUTCOMES = {"PURPOSE_ALREADY_SATISFIED", "GAP_UNDETERMINED",
                  "GAP_ESTABLISHED", "NO_GAP",
                  "PERCEIVED_PROBLEM_NOT_ESTABLISHED"}
FORBIDDEN_FIELD_TOKENS = {"rank", "ranking", "score", "priority", "preferred",
                          "order", "weight", "select", "selected", "best"}
NON_CLAIMS = ["NOT_A_FEASIBILITY_CLAIM", "NOT_A_SAFETY_CLAIM",
              "NOT_AN_AUTHORIZATION", "NOT_A_SELECTION"]


class PossibilityError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise PossibilityError(f"expected object: {path}")
    return value


def _reject_forbidden_fields(obj: Any, where: str) -> None:
    if isinstance(obj, dict):
        for key, val in obj.items():
            lowered = key.lower()
            for token in FORBIDDEN_FIELD_TOKENS:
                if token == lowered or lowered.startswith(token + "_") \
                        or lowered.endswith("_" + token):
                    raise PossibilityError(
                        f"forbidden ranking/selection field '{key}' in {where}")
            _reject_forbidden_fields(val, where)
    elif isinstance(obj, list):
        for item in obj:
            _reject_forbidden_fields(item, where)


def _template_fields(template: dict[str, Any], where: str) -> None:
    for field in ("kind", "statement_template", "coverage", "role"):
        if field not in template:
            raise PossibilityError(f"template missing '{field}' in {where}")
    if template["role"] not in {"context", "candidate"}:
        raise PossibilityError(f"unknown template role in {where}")


def validate_rules(rules: dict[str, Any]) -> None:
    _reject_forbidden_fields(rules, "generation_rules")
    by_outcome = rules.get("by_outcome", {})
    for outcome, templates in by_outcome.items():
        if outcome not in KNOWN_OUTCOMES:
            raise PossibilityError(f"rule keyed to unknown outcome: {outcome}")
        for template in templates:
            _template_fields(template, f"by_outcome[{outcome}]")
            if outcome == "PURPOSE_ALREADY_SATISFIED":
                if template["role"] != "context":
                    raise PossibilityError(
                        "a satisfied dimension may generate only context "
                        "possibilities, never gap-closing candidates")
    for dim_id, templates in rules.get("by_dimension_extra", {}).items():
        for template in templates:
            _template_fields(template, f"by_dimension_extra[{dim_id}]")
            if template["role"] == "context":
                raise PossibilityError(
                    f"dimension extras must be candidates: {dim_id}")
    if not isinstance(rules.get("required_coverage"), list) \
            or not rules["required_coverage"]:
        raise PossibilityError("required_coverage missing or empty")


def _verify_dimension_consistency(dim_id: str, row: dict[str, Any],
                                  reality: dict[str, dict[str, Any]]) -> None:
    outcome = row.get("outcome")
    if outcome not in KNOWN_OUTCOMES:
        raise PossibilityError(f"unknown gap outcome for {dim_id}: {outcome}")
    traced = row.get("trace", {}).get("reality_assertions", [])
    for aid in traced:
        if aid not in reality:
            raise PossibilityError(
                f"gap trace cites assertion absent from reality: {dim_id}:{aid}")
        verdict = reality[aid].get("evidence_verdict")
        if verdict not in KNOWN_VERDICTS:
            raise PossibilityError(
                f"unrecognized reality verdict: {dim_id}:{aid}:{verdict}")
        if outcome == "PURPOSE_ALREADY_SATISFIED" and verdict != SUPPORTED:
            raise PossibilityError(
                f"satisfied dimension rests on a non-supported assertion: "
                f"{dim_id}:{aid}:{verdict}")
    if outcome == "GAP_ESTABLISHED":
        claims = row.get("trace", {}).get("capability_claims", [])
        if not claims:
            raise PossibilityError(
                f"GAP_ESTABLISHED without a positive capability-record basis: "
                f"{dim_id} — absence-derived gaps are forbidden")


def _fill(template_text: str, dim_id: str, row: dict[str, Any]) -> str:
    return (template_text
            .replace("{dimension_id}", dim_id)
            .replace("{title}", str(row.get("title", "")))
            .replace("{reason}", str(row.get("reason", ""))))


def _possibility(dim_id: str, row: dict[str, Any],
                 template: dict[str, Any]) -> dict[str, Any]:
    trace = row.get("trace", {})
    return {
        "possibility_id": f"POS-{dim_id}-{template['kind']}",
        "kind": template["kind"],
        "role": template["role"],
        "generated_from_dimension": dim_id,
        "dimension_outcome": row["outcome"],
        "dimension_reason": row.get("reason", ""),
        "statement": _fill(template["statement_template"], dim_id, row),
        "basis_reality_assertions": sorted(trace.get("reality_assertions", [])),
        "basis_capability_claims": [c["claim"] if isinstance(c, dict) else c
                                    for c in trace.get("capability_claims", [])],
        "coverage": sorted(template["coverage"]),
        "non_claims": list(NON_CLAIMS),
    }


def generate(contract: dict[str, Any], gap_state: dict[str, Any],
             reality_pkg: dict[str, Any]) -> dict[str, Any]:
    rules = contract["generation_rules"]
    validate_rules(rules)
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    dims = gap_state.get("results", {})
    if not dims:
        raise PossibilityError("gap state contains no dimension results")

    possibilities: list[dict[str, Any]] = []
    for dim_id in sorted(dims):
        row = dims[dim_id]
        _verify_dimension_consistency(dim_id, row, reality)
        outcome = row["outcome"]
        for template in rules.get("by_outcome", {}).get(outcome, []):
            possibilities.append(_possibility(dim_id, row, template))
        extras = rules.get("by_dimension_extra", {}).get(dim_id, [])
        if extras and outcome == "PURPOSE_ALREADY_SATISFIED":
            raise PossibilityError(
                f"contract declares gap-closing extras for a satisfied "
                f"dimension: {dim_id} — contract/reality mismatch")
        for template in extras:
            possibilities.append(_possibility(dim_id, row, template))

    possibilities.sort(key=lambda p: p["possibility_id"])
    ids = [p["possibility_id"] for p in possibilities]
    if len(ids) != len(set(ids)):
        raise PossibilityError("duplicate possibility ids generated")

    covered = sorted({tag for p in possibilities for tag in p["coverage"]})
    missing = [tag for tag in rules["required_coverage"] if tag not in covered]
    if missing:
        raise PossibilityError(
            f"required coverage not reachable from the frozen inputs: {missing}")

    register = {
        "schema_version": "stage11-possibility-register-v1.0",
        "possibility_count": len(possibilities),
        "possibilities": possibilities,
        "coverage_achieved": covered,
        "boundaries": [
            "possibilities are machine-generated from frozen rules applied to the "
            "promoted gap state; no authored register was accepted",
            "no possibility is claimed feasible, safe, authorized or selected",
            "no ranking or ordering preference exists or may be inferred from "
            "listing order (ids are sorted lexically)",
            "a context possibility records that nothing needs changing; it is "
            "not a gap-closing route",
            "listing an engagement or acquisition possibility authorizes no "
            "external contact and no acquisition",
        ],
    }
    _reject_forbidden_fields(register, "generated register")
    return register


def compare_registers(a: dict[str, Any], b: dict[str, Any]) -> list[str]:
    """Content comparison for independent recomputation; returns differences."""
    diffs = []
    if a.get("possibility_count") != b.get("possibility_count"):
        diffs.append("possibility_count differs")
    pa = {p["possibility_id"]: p for p in a.get("possibilities", [])}
    pb = {p["possibility_id"]: p for p in b.get("possibilities", [])}
    for pid in sorted(set(pa) | set(pb)):
        if pid not in pa or pid not in pb:
            diffs.append(f"possibility present on one side only: {pid}")
        elif pa[pid] != pb[pid]:
            diffs.append(f"possibility content differs: {pid}")
    if a.get("coverage_achieved") != b.get("coverage_achieved"):
        diffs.append("coverage_achieved differs")
    return diffs
