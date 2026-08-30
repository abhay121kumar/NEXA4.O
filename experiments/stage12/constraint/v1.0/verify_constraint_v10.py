"""Independent recomputation verifier for the Stage 12 constraint state.

Separate implementation; does not import the engine's evaluation functions.
Re-derives the constraint applications and the quantitative relation results from
the same frozen inputs and compares. Any difference is a failure.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


def _atom(assertion: dict[str, Any], role: str) -> str:
    predicate = assertion.get("typed_predicate", {})
    pool = ([predicate.get("operator", {})] + predicate.get("arguments", [])
            + predicate.get("qualifiers", []))
    for item in pool:
        if item.get("role") == role:
            return str(item["value"])
    raise ValueError(f"role missing: {role}")


def rederive(contract: dict[str, Any], reality_pkg: dict[str, Any],
             register: dict[str, Any], capability: dict[str, Any],
             root: Path) -> dict[str, Any]:
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    possibilities = register.get("possibilities", [])
    kinds = {p["kind"] for p in possibilities}
    apps: dict[str, list[str]] = {p["possibility_id"]: [] for p in possibilities}
    constraints = []
    for constraint in contract["standing_constraints"]:
        provenance = constraint["provenance"]
        if provenance["type"] == "reality_verdict":
            actual = reality[provenance["assertion_id"]]["evidence_verdict"]
            assert actual == provenance["required_verdict"], constraint["constraint_id"]
        elif provenance["type"] == "capability_grade":
            rows = capability["revised_entries"]
            for claim in provenance["claims"]:
                assert rows[claim]["claim_level_status"] == \
                    provenance["required_status"], claim
        elif provenance["type"] == "governance_document":
            data = (root / provenance["path"]).read_bytes()
            assert hashlib.sha256(data).hexdigest().upper() == \
                provenance["sha256"], provenance["path"]
        else:
            raise ValueError("unknown provenance type")
        for kind in constraint["applies_to_kinds"]:
            assert kind in kinds, kind
        applied = sorted(p["possibility_id"] for p in possibilities
                         if p["kind"] in constraint["applies_to_kinds"]
                         and p["role"] == "candidate")
        for pid in applied:
            apps[pid].append(constraint["constraint_id"])
        constraints.append({"constraint_id": constraint["constraint_id"],
                            "applies_to_possibilities": applied})

    relations = []
    for relation in contract.get("quantitative_relations", []):
        left_assertion = reality[relation["left"]["assertion_id"]]
        right_assertion = reality[relation["right"]["assertion_id"]]
        left = float(_atom(left_assertion,
                           relation["left"]["role"]).replace(",", ""))
        right = float(_atom(right_assertion,
                            relation["right"]["role"]).replace(",", ""))
        norm = relation["custody"]["unit_normalization"]
        lu = norm[_atom(left_assertion, relation["left_unit_role"])]
        ru = norm[_atom(right_assertion, relation["right_unit_role"])]
        assert lu == ru, "units differ after normalization"
        comparator = relation["comparator"]
        holds = left >= right if comparator == ">=" else left <= right
        relations.append({"relation_id": relation["relation_id"],
                          "result": "CONSISTENT" if holds else "INCONSISTENT",
                          "left_value": left, "right_value": right})
    return {"constraints": constraints, "relations": relations,
            "per_possibility": {k: sorted(v) for k, v in sorted(apps.items())}}


def verify_against(state: dict[str, Any], contract: dict[str, Any],
                   reality_pkg: dict[str, Any], register: dict[str, Any],
                   capability: dict[str, Any], root: Path) -> list[str]:
    try:
        mine = rederive(contract, reality_pkg, register, capability, root)
    except (AssertionError, KeyError, ValueError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    theirs_constraints = {c["constraint_id"]: c["applies_to_possibilities"]
                          for c in state.get("constraints", [])}
    mine_constraints = {c["constraint_id"]: c["applies_to_possibilities"]
                        for c in mine["constraints"]}
    if theirs_constraints != mine_constraints:
        diffs.append("constraint applications differ")
    theirs_relations = {r["relation_id"]: (r["result"], r["left_value"],
                                           r["right_value"])
                        for r in state.get("quantitative_relations", [])}
    mine_relations = {r["relation_id"]: (r["result"], r["left_value"],
                                         r["right_value"])
                      for r in mine["relations"]}
    if theirs_relations != mine_relations:
        diffs.append("quantitative relation results differ")
    if state.get("per_possibility_constraints") != mine["per_possibility"]:
        diffs.append("per-possibility constraint lists differ")
    return diffs
