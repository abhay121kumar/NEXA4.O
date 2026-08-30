"""Stages 11-16 chain engine v1.1 (universal contract file).

v1.1 correction, found on inspection of the v1.0 run: a NO_CHANGE possibility must
not make the direction PROCEED - satisfying nothing that is open is context, not a
direction. The v1.0 run is preserved unchanged.

Validates the downstream research registers — possibilities, constraints,
consequences, evidence evaluation, authority, direction — as one traceable chain:
every reference resolves to a real upstream identifier, every evidential grade is
computed from upstream statuses rather than typed, and the direction stage can only
select an executable route when no owner-gated or undetermined dependency exists.
The integration rehearsals (IR-A/IR-B/IR-C) replay these links end to end.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


class ChainError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ChainError(f"expected object: {path}")
    return value


def _require_refs(item: dict[str, Any], field: str, known: set[str], failures: list, item_id: str, *, min_count: int = 1) -> None:
    refs = item.get(field, [])
    if not isinstance(refs, list) or len(refs) < min_count:
        failures.append({"item": item_id, "reason": f"MISSING_TRACE_FIELD:{field}"})
        return
    for ref in refs:
        if ref not in known:
            failures.append({"item": item_id, "reason": f"UNRESOLVED_TRACE:{field}:{ref}"})


def validate_possibilities(register: dict[str, Any], gap_dims: set[str], assertion_ids: set[str]) -> list[dict]:
    failures: list[dict] = []
    classes = {"NO_CHANGE", "BUY_OR_LICENSE", "COMMISSION", "CREATE_BOUNDED", "CREATE_GENERIC", "REFINE_PURPOSE", "CREATE_PRODUCT_CAPABILITY"}
    for item in register.get("possibilities", []):
        pid = item.get("possibility_id", "?")
        if item.get("solve_class") not in classes:
            failures.append({"item": pid, "reason": "INVALID_SOLVE_CLASS"})
        if item.get("status") != "PROPOSED":
            failures.append({"item": pid, "reason": "POSSIBILITY_MUST_BE_PROPOSED_NOT_SELECTED"})
        if "rank" in item or "score" in item or "recommended" in item:
            failures.append({"item": pid, "reason": "RANKING_FORBIDDEN_AT_STAGE_11"})
        _require_refs(item, "addresses_gap_dimensions", gap_dims, failures, pid)
        _require_refs(item, "basis_assertions", assertion_ids | gap_dims, failures, pid)
    return failures


def validate_constraints(register: dict[str, Any], assertion_ids: set[str], capability_claims: set[str]) -> list[dict]:
    failures: list[dict] = []
    for item in register.get("constraints", []):
        cid = item.get("constraint_id", "?")
        provenance = item.get("provenance", [])
        if not provenance:
            failures.append({"item": cid, "reason": "CONSTRAINT_WITHOUT_PROVENANCE"})
        for ref in provenance:
            if ref not in assertion_ids and ref not in capability_claims and not str(ref).startswith("RULE:"):
                failures.append({"item": cid, "reason": f"UNRESOLVED_PROVENANCE:{ref}"})
        if item.get("kind") == "QUANTITATIVE_RECORD":
            check = item.get("recorded_relation", {})
            try:
                left, op, right = float(check["left"]), check["op"], float(check["right"])
            except (KeyError, TypeError, ValueError):
                failures.append({"item": cid, "reason": "QUANTITATIVE_RELATION_MALFORMED"})
                continue
            holds = {"<=": left <= right, ">=": left >= right, ">": left > right, "<": left < right, "==": left == right}.get(op)
            if holds is not True:
                failures.append({"item": cid, "reason": f"QUANTITATIVE_RELATION_DOES_NOT_HOLD:{left}{op}{right}"})
    return failures


def validate_consequences(register: dict[str, Any], possibility_ids: set[str], constraint_ids: set[str]) -> list[dict]:
    failures: list[dict] = []
    for item in register.get("consequences", []):
        qid = item.get("consequence_id", "?")
        _require_refs(item, "of_possibilities", possibility_ids, failures, qid)
        _require_refs(item, "under_constraints", constraint_ids, failures, qid, min_count=0)
    return failures


def compute_evidence_grades(possibilities: dict[str, Any], assertions: dict[str, dict[str, Any]]) -> dict[str, str]:
    """Grade each possibility from the statuses of its basis assertions — computed, never typed."""
    grades: dict[str, str] = {}
    for item in possibilities.get("possibilities", []):
        statuses = {assertions[a]["status"] for a in item.get("basis_assertions", []) if a in assertions}
        if not statuses:
            grades[item["possibility_id"]] = "NO_ASSERTION_BASIS"
        elif statuses == {"SUPPORTED"}:
            grades[item["possibility_id"]] = "ESTABLISHED_BASIS"
        elif "LEGAL_ACCESS_STATUS_UNDETERMINED" in statuses or "UNDETERMINED" in statuses:
            grades[item["possibility_id"]] = "UNDETERMINED_DEPENDENT"
        else:
            grades[item["possibility_id"]] = "PARTIAL_BASIS"
    return grades


def validate_authority(register: dict[str, Any]) -> list[dict]:
    failures: list[dict] = []
    holders = {item.get("holder") for item in register.get("authorities", [])}
    if "OWNER" not in holders:
        failures.append({"item": "register", "reason": "OWNER_AUTHORITY_MISSING"})
    for item in register.get("authorities", []):
        if item.get("holder") == "NEXA" and item.get("external_action_permitted") is not False:
            failures.append({"item": item.get("authority_id", "?"), "reason": "NEXA_EXTERNAL_ACTION_MUST_BE_FALSE"})
        if item.get("consulted") not in (True, False):
            failures.append({"item": item.get("authority_id", "?"), "reason": "CONSULTED_FLAG_REQUIRED"})
    return failures


def determine_direction(possibilities: dict[str, Any], consequences: dict[str, Any],
                        authority: dict[str, Any], evidence_grades: dict[str, str]) -> dict[str, Any]:
    """A route is executable-now only if nothing it depends on is owner-gated,
    externally gated or evidentially undetermined. Otherwise the accountable
    direction is HOLD with the exact owner choices enumerated."""
    gating: dict[str, list[str]] = {p["possibility_id"]: [] for p in possibilities.get("possibilities", [])}
    directional: set[str] = {p["possibility_id"] for p in possibilities.get("possibilities", [])
                             if p.get("solve_class") != "NO_CHANGE"}
    for consequence in consequences.get("consequences", []):
        for pid in consequence.get("of_possibilities", []):
            if consequence.get("requires_owner_decision"):
                gating[pid].append(f"OWNER_DECISION:{consequence['consequence_id']}")
            if consequence.get("requires_external_authority"):
                gating[pid].append(f"EXTERNAL_AUTHORITY:{consequence['consequence_id']}")
    for pid, grade in evidence_grades.items():
        if grade == "UNDETERMINED_DEPENDENT":
            gating.setdefault(pid, []).append("EVIDENCE_UNDETERMINED")
    executable = sorted(pid for pid, gates in gating.items() if not gates and pid in directional)
    context_no_change = sorted(pid for pid, gates in gating.items() if not gates and pid not in directional)
    if executable:
        return {"direction": "PROCEED_CANDIDATES", "executable_now": executable,
                "no_change_context": context_no_change, "gated": gating}
    return {"direction": "HOLD",
            "reason": "every gap-closing route requires an owner decision, an external authority, or rests on undetermined evidence; a no-change route is context, not a direction",
            "no_change_context": context_no_change,
            "owner_choices": {pid: gates for pid, gates in sorted(gating.items()) if pid in directional},
            "hold_is_accountable": True}
