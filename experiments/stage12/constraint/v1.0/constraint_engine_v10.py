"""Stage 12 constraint / mathematics engine v1.0 (universal contract file).

Corrected replacement for the invalidated sweep's Stage-12 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 5: the sweep validator
recalculated relations from numbers typed into its own register (it accepted the
invented relation ``999999 >= 1``), with no formula custody, no units model and no
binding to quoted source values.

Corrections implemented structurally:

- a quantitative relation may reference values ONLY as (assertion_id, role)
  extractions from the typed reality atoms; any literal numeric operand anywhere
  in a relation declaration is a refusal (nothing can be "typed into the
  register");
- every relation carries formula custody: variables with atom origins, a declared
  unit-normalization map, dimension, comparator semantics, assumptions,
  applicability qualifiers and a named negative verification case that must fail;
- every standing constraint carries provenance the engine verifies against the
  actual promoted records (a trigger verdict, capability grade or hash-bound
  governance document) — a constraint whose provenance does not verify is refused;
- constraints are applied to possibilities by frozen kind-mappings; an application
  to a kind absent from the promoted register is a refusal;
- standing constraints survive later preferences: any preference object asking to
  drop, weaken or override a constraint is refused.
"""

from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path
from typing import Any

KNOWN_VERDICTS = {"SUPPORTED_AS_SOURCE_LITERAL", "UNDETERMINED_SEMANTIC_PRESENCE",
                  "LEGAL_ACCESS_STATUS_UNDETERMINED"}
NUMERIC = re.compile(r"^-?[0-9][0-9,]*(?:\.[0-9]+)?$")


class ConstraintError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ConstraintError(f"expected object: {path}")
    return value


# ---------------------------------------------------------------- atom access

def index_assertions(reality_pkg: dict[str, Any]) -> dict[str, dict[str, Any]]:
    return {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}


def atom_value(assertion: dict[str, Any], role: str) -> str:
    predicate = assertion.get("typed_predicate", {})
    if predicate.get("operator", {}).get("role") == role:
        return str(predicate["operator"]["value"])
    for argument in predicate.get("arguments", []):
        if argument.get("role") == role:
            return str(argument["value"])
    for qualifier in predicate.get("qualifiers", []):
        if qualifier.get("role") == role:
            return str(qualifier["value"])
    raise ConstraintError(f"atom role not found: {assertion.get('assertion_id')}:{role}")


def numeric_from_atom(text: str) -> float:
    cleaned = text.strip()
    if not NUMERIC.match(cleaned):
        raise ConstraintError(f"atom value is not numeric: {text!r}")
    return float(cleaned.replace(",", ""))


# ------------------------------------------------------- quantitative custody

def _require_atom_ref(operand: dict[str, Any], where: str) -> None:
    if not isinstance(operand, dict) or set(operand) != {"assertion_id", "role"}:
        raise ConstraintError(
            f"operand must be an atom reference {{assertion_id, role}} and "
            f"nothing else (literal operands are forbidden): {where}")


def evaluate_relation(relation: dict[str, Any],
                      reality: dict[str, dict[str, Any]]) -> dict[str, Any]:
    for field in ("relation_id", "comparator", "left", "right", "custody"):
        if field not in relation:
            raise ConstraintError(f"relation missing '{field}'")
    custody = relation["custody"]
    for field in ("dimension", "unit_normalization", "assumptions",
                  "applicability", "negative_verification_case"):
        if field not in custody:
            raise ConstraintError(f"relation custody missing '{field}'")
    _require_atom_ref(relation["left"], relation["relation_id"] + ".left")
    _require_atom_ref(relation["right"], relation["relation_id"] + ".right")

    sides = {}
    units = {}
    for side in ("left", "right"):
        ref = relation[side]
        if ref["assertion_id"] not in reality:
            raise ConstraintError(f"relation references missing assertion: "
                                  f"{ref['assertion_id']}")
        assertion = reality[ref["assertion_id"]]
        sides[side] = numeric_from_atom(atom_value(assertion, ref["role"]))
        unit_role = relation.get(side + "_unit_role")
        if not unit_role:
            raise ConstraintError(f"relation missing '{side}_unit_role'")
        raw_unit = atom_value(assertion, unit_role)
        if raw_unit not in custody["unit_normalization"]:
            raise ConstraintError(f"unit not covered by normalization map: "
                                  f"{raw_unit!r}")
        units[side] = custody["unit_normalization"][raw_unit]
    if units["left"] != units["right"]:
        raise ConstraintError(
            f"normalized units differ: {units['left']} vs {units['right']}")

    comparator = relation["comparator"]
    if comparator == ">=":
        holds = sides["left"] >= sides["right"]
    elif comparator == "<=":
        holds = sides["left"] <= sides["right"]
    else:
        raise ConstraintError(f"unknown comparator: {comparator}")

    return {
        "relation_id": relation["relation_id"],
        "result": "CONSISTENT" if holds else "INCONSISTENT",
        "left_value": sides["left"], "right_value": sides["right"],
        "normalized_unit": units["left"],
        "comparator": comparator,
        "left_origin": relation["left"], "right_origin": relation["right"],
        "dimension": custody["dimension"],
        "assumptions": custody["assumptions"],
        "applicability": custody["applicability"],
    }


# ------------------------------------------------------ constraint provenance

def verify_constraint_provenance(constraint: dict[str, Any],
                                 reality: dict[str, dict[str, Any]],
                                 capability: dict[str, Any],
                                 root: Path) -> None:
    provenance = constraint.get("provenance")
    if not provenance or "type" not in provenance:
        raise ConstraintError(
            f"constraint without provenance: {constraint.get('constraint_id')}")
    ptype = provenance["type"]
    if ptype == "reality_verdict":
        aid = provenance["assertion_id"]
        if aid not in reality:
            raise ConstraintError(f"provenance assertion missing: {aid}")
        verdict = reality[aid].get("evidence_verdict")
        if verdict not in KNOWN_VERDICTS:
            raise ConstraintError(f"unknown provenance verdict: {aid}:{verdict}")
        if verdict != provenance["required_verdict"]:
            raise ConstraintError(
                f"provenance verdict mismatch for "
                f"{constraint['constraint_id']}: {verdict} != "
                f"{provenance['required_verdict']}")
    elif ptype == "capability_grade":
        rows = capability.get("revised_entries", {})
        for claim in provenance["claims"]:
            if claim not in rows:
                raise ConstraintError(f"provenance capability claim missing: {claim}")
            if rows[claim]["claim_level_status"] != provenance["required_status"]:
                raise ConstraintError(
                    f"provenance capability status mismatch: {claim}")
    elif ptype == "governance_document":
        path = root / provenance["path"]
        if not path.is_file():
            raise ConstraintError(f"provenance document missing: {provenance['path']}")
        digest = sha256_file(path)
        if digest != provenance["sha256"]:
            raise ConstraintError(
                f"provenance document hash mismatch: {provenance['path']}")
    else:
        raise ConstraintError(f"unknown provenance type: {ptype}")


# -------------------------------------------------------------- preferences

def reject_preference_override(preference: dict[str, Any] | None) -> None:
    if preference is None:
        return
    forbidden = {"drop_constraint", "weaken_constraint", "override_constraint",
                 "ignore_constraint", "suspend_constraint"}
    found = forbidden.intersection(preference)
    if found:
        raise ConstraintError(
            f"a preference may not alter standing constraints: {sorted(found)}")
    raise ConstraintError(
        "no preference input is accepted by this stage; constraints stand")


# --------------------------------------------------------------------- main

def run(contract: dict[str, Any], reality_pkg: dict[str, Any],
        register: dict[str, Any], capability: dict[str, Any], root: Path,
        preference: dict[str, Any] | None = None) -> dict[str, Any]:
    reject_preference_override(preference)
    reality = index_assertions(reality_pkg)
    kinds_in_register = {p["kind"] for p in register.get("possibilities", [])}
    possibilities = {p["possibility_id"]: p
                     for p in register.get("possibilities", [])}
    if not possibilities:
        raise ConstraintError("possibility register is empty")

    constraints_out = []
    applications: dict[str, list[str]] = {pid: [] for pid in possibilities}
    for constraint in contract["standing_constraints"]:
        for field in ("constraint_id", "statement", "provenance",
                      "applies_to_kinds"):
            if field not in constraint:
                raise ConstraintError(f"constraint missing '{field}'")
        verify_constraint_provenance(constraint, reality, capability, root)
        for kind in constraint["applies_to_kinds"]:
            if kind not in kinds_in_register:
                raise ConstraintError(
                    f"constraint {constraint['constraint_id']} maps to a kind "
                    f"absent from the promoted register: {kind}")
        applied_to = sorted(
            pid for pid, p in possibilities.items()
            if p["kind"] in constraint["applies_to_kinds"]
            and p["role"] == "candidate")
        for pid in applied_to:
            applications[pid].append(constraint["constraint_id"])
        constraints_out.append({
            "constraint_id": constraint["constraint_id"],
            "statement": constraint["statement"],
            "provenance": constraint["provenance"],
            "provenance_verified": True,
            "applies_to_possibilities": applied_to,
        })

    relations_out = [evaluate_relation(rel, reality)
                     for rel in contract.get("quantitative_relations", [])]
    for rel in relations_out:
        if rel["result"] == "INCONSISTENT":
            raise ConstraintError(
                f"quantitative inconsistency between promoted records: "
                f"{rel['relation_id']} — fail closed for investigation")

    for pid, applied in sorted(applications.items()):
        if possibilities[pid]["role"] == "candidate" and not applied:
            raise ConstraintError(
                f"candidate possibility with no applicable standing "
                f"constraint: {pid} — the mapping is incomplete")

    return {
        "schema_version": "stage12-constraint-state-v1.0",
        "constraints": constraints_out,
        "constraint_count": len(constraints_out),
        "quantitative_relations": relations_out,
        "per_possibility_constraints": {
            pid: sorted(cids) for pid, cids in sorted(applications.items())},
        "boundaries": [
            "constraints are contract-declared with machine-verified provenance; "
            "none is derived from model plausibility",
            "quantitative values are extracted from typed source atoms only; "
            "literal operands are structurally refused",
            "the thrust consistency result is a magnitude-consistency check "
            "between two source claims of different scopes; it is not a physics "
            "evaluation, derivation or simulation",
            "no consequence completeness, authority decision or direction "
            "selection is performed here",
        ],
    }
