"""PS2 article engine v1.2 — SEMANTIC derivation custody.

Supersedes article_engine_v11. Review 2026-08-31 proved v1.1's custody was
syntactic: a fabricated derivation with a known formula name and the right
output unit (e.g. F-COM with nonexistent operands) was accepted. v1.2:

- loads the formula vocabulary from the PS1 contract v1.1 by exact bytes
  (hash-pinned; a modified contract is refused);
- for EVERY DERIVED value anywhere in the definition: resolves each
  operand_id to a typed non-MISSING value in the definition, checks the
  operand's unit against the formula's operand spec, RECOMPUTES the value
  through the formula, and refuses on unresolvable operands, unit mismatch,
  output-unit mismatch, missing/extra operands, aggregate formulas that are
  not resolvable in a definition context (F-TOTAL-MASS, F-COM,
  F-TIP-MARGIN, F-SLIDE-CHECK, F-STABILITY-VERDICT belong to PS4/PS5
  kernels, never to a definition), or numeric disagreement beyond the frozen
  tolerance;
- keeps every v1.1 structural/consistency refusal (A-PS2-01..07, stacking,
  false contact, load plane, seat rim, unit table).
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
CONTRACT_PATH = HERE.parent / "ps1-contract" / "PS001-PROOF-CONTRACT-v1.1.json"
CONTRACT_SHA = ("CDBB6696FC986325E953474B7447F15E8F7832AD"
                "3F6B0DDAB8D9D6CCE28D5ACC")

STATUSES = {"OWNER_PROVIDED", "SOURCED", "DECLARED_BENCHMARK_ASSUMPTION",
            "DERIVED", "MISSING"}
EXPECTED_UNITS = {"radius": "m", "height": "m", "base_z": "m", "density": "kg/m^3",
                  "person_mass": "kg", "horizontal_force": "N",
                  "person_offset_x": "m", "person_height_z": "m",
                  "force_height_z": "m",
                  "friction_coefficient_mu": "dimensionless"}
GEOM_TOL = 1e-9
REL_TOL = 1e-9
ABS_TOL = 1e-12

# formulas whose statements resolve from scalar operands in a definition;
# each entry: callable over resolved operand dict
_DEFINITION_EVALUATORS = {
    "F-STACK-Z": lambda ops: ops["z_below"] + ops["h_below"],
    "F-EQ": lambda ops: ops["source"],
    "F-VOL-CYL": lambda ops: math.pi * ops["r"] ** 2 * ops["h"],
    "F-MASS": lambda ops: ops["rho"] * ops["V"],
}


class ArticleError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_contract(contract_path: Path = CONTRACT_PATH,
                  expected_sha: str = CONTRACT_SHA) -> dict[str, Any]:
    if sha256_file(contract_path) != expected_sha:
        raise ArticleError(
            "contract binding failure: the PS1 contract bytes do not match "
            "the pinned hash — refusing all custody decisions")
    return json.loads(contract_path.read_text(encoding="utf-8"))


_CONTRACT_CACHE: dict[str, Any] | None = None


def _contract() -> dict[str, Any]:
    global _CONTRACT_CACHE
    if _CONTRACT_CACHE is None:
        _CONTRACT_CACHE = load_contract()
    return _CONTRACT_CACHE


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ArticleError(f"expected object: {path}")
    return value


def _resolve_operand(definition: dict[str, Any], dotted: str,
                     name: str) -> dict[str, Any]:
    node: Any = definition
    for part in dotted.split("."):
        if not isinstance(node, dict) or part not in node:
            raise ArticleError(
                f"derivation custody violation: operand '{dotted}' on {name} "
                f"does not resolve in the definition")
        node = node[part]
    if not isinstance(node, dict) or "value" not in node \
            or "unit" not in node or "status" not in node:
        raise ArticleError(
            f"derivation custody violation: operand '{dotted}' on {name} is "
            f"not a typed value")
    if node["status"] == "MISSING" or node["value"] is None:
        raise ArticleError(
            f"derivation custody violation: operand '{dotted}' on {name} is "
            f"MISSING — a derived value cannot rest on a missing operand")
    return node


def _check_semantic_custody(definition: dict[str, Any],
                            field: dict[str, Any], name: str) -> None:
    formulas = _contract()["formulas"]
    fid = field.get("formula_id")
    operand_ids = field.get("operand_ids")
    if not fid or not operand_ids:
        raise ArticleError(
            f"derivation custody violation: DERIVED value {name} lacks "
            f"formula_id/operand_ids (contract typed_value_rule)")
    if fid not in formulas:
        raise ArticleError(
            f"unknown formula identity on {name}: '{fid}' is not in the "
            f"contract's formula vocabulary")
    spec = formulas[fid]
    if fid not in _DEFINITION_EVALUATORS:
        raise ArticleError(
            f"inappropriate formula use on {name}: {fid} is an aggregate/"
            f"verdict formula that cannot be resolved in a definition "
            f"context (it belongs to the PS4/PS5 kernels)")
    if field.get("unit") != spec["output_unit"]:
        raise ArticleError(
            f"formula output-unit violation on {name}: {fid} produces "
            f"'{spec['output_unit']}', not '{field.get('unit')}'")
    if not isinstance(operand_ids, dict):
        raise ArticleError(
            f"derivation custody violation: operand_ids on {name} must map "
            f"formula symbols to definition paths")
    spec_symbols = {op["symbol"]: op for op in spec.get("operands", [])}
    if set(operand_ids) != set(spec_symbols):
        raise ArticleError(
            f"derivation custody violation: operand symbols on {name} "
            f"{sorted(operand_ids)} do not match the formula's operands "
            f"{sorted(spec_symbols)}")
    resolved: dict[str, float] = {}
    for symbol, dotted in operand_ids.items():
        node = _resolve_operand(definition, dotted, name)
        expected_unit = spec_symbols[symbol].get("unit")
        if expected_unit and node["unit"] != expected_unit:
            raise ArticleError(
                f"derivation custody violation: operand '{symbol}' on "
                f"{name} has unit '{node['unit']}', the formula requires "
                f"'{expected_unit}'")
        resolved[symbol] = float(node["value"])
    recomputed = _DEFINITION_EVALUATORS[fid](resolved)
    declared = float(field["value"])
    if abs(recomputed - declared) > max(ABS_TOL,
                                        REL_TOL * max(abs(recomputed),
                                                      abs(declared))):
        raise ArticleError(
            f"derivation custody violation: {name} declares {declared} but "
            f"{fid} over its operands recomputes to {recomputed}")


def _typed(definition: dict[str, Any], field: dict[str, Any],
           name: str) -> dict[str, Any]:
    if not isinstance(field, dict) or "status" not in field or "unit" not in field:
        raise ArticleError(f"untyped value: {name}")
    if field["status"] not in STATUSES:
        raise ArticleError(f"unknown status on {name}: {field['status']}")
    expected = EXPECTED_UNITS.get(name.split(".")[-1])
    if expected and field["unit"] != expected:
        raise ArticleError(
            f"unit substitution on {name}: got '{field['unit']}', "
            f"the field requires '{expected}'")
    if field["status"] == "MISSING":
        if field.get("value") is not None:
            raise ArticleError(f"MISSING value carries a value: {name}")
    else:
        if field.get("value") is None:
            raise ArticleError(f"non-MISSING value absent: {name}")
    if field["status"] == "DERIVED":
        _check_semantic_custody(definition, field, name)
    return field


def _sweep_all_derived(definition: dict[str, Any]) -> None:
    """Every DERIVED value anywhere must pass semantic custody — including
    values in sections the structural walk does not name individually."""

    def sweep(obj: Any, path: str) -> None:
        if isinstance(obj, dict):
            if obj.get("status") == "DERIVED":
                _check_semantic_custody(definition, obj, path)
            for key, value in obj.items():
                sweep(value, f"{path}.{key}" if path else key)
        elif isinstance(obj, list):
            for i, item in enumerate(obj):
                sweep(item, f"{path}[{i}]")

    sweep(definition, "")


def validate_definition(definition: dict[str, Any]) -> dict[str, Any]:
    if definition.get("schema_version") != "ps001-article-definition-v1.2":
        raise ArticleError("stale or foreign definition schema (v1.2 engine "
                           "requires schema v1.2)")
    if definition.get("article_id") != "PS001-STOOL-BENCHMARK":
        raise ArticleError("subject substitution: wrong article id")
    conventions = definition["conventions"]["coordinates"]
    if "z up" not in conventions or "origin at base-centre" not in conventions:
        raise ArticleError("coordinate convention differs from the frozen "
                           "contract (reversal or origin shift)")
    _typed(definition, definition["conventions"]["gravity"], "gravity")

    materials = definition["materials"]
    for material, spec in materials.items():
        density = _typed(definition, spec["density"],
                         f"materials.{material}.density")
        if density["value"] <= 0:
            raise ArticleError(f"non-physical density: {material}")

    missing: list[str] = []
    components = definition["components"]
    if not components:
        raise ArticleError("no components")
    for name, component in components.items():
        if component["shape"] != "cylinder":
            raise ArticleError(f"undeclared shape on {name}")
        if component["material"] not in materials:
            raise ArticleError(
                f"fabricated material property: {name} uses "
                f"'{component['material']}' which is not in the declared "
                f"material table")
        for field_name in ("radius", "height", "base_z"):
            field = _typed(definition, component[field_name],
                           f"{name}.{field_name}")
            if field["status"] != "MISSING" and field_name != "base_z" \
                    and field["value"] <= 0:
                raise ArticleError(f"non-positive dimension: {name}.{field_name}")

    # structural consistency (independent of the custody recomputation)
    base, column, seat = (components["base"], components["column"],
                          components["seat"])
    if abs(base["base_z"]["value"] - 0.0) > GEOM_TOL:
        raise ArticleError("base does not rest on the floor plane")
    if abs(column["base_z"]["value"]
           - (base["base_z"]["value"] + base["height"]["value"])) > GEOM_TOL:
        raise ArticleError("column is not stacked on the base top face")
    if abs(seat["base_z"]["value"]
           - (column["base_z"]["value"] + column["height"]["value"])) > GEOM_TOL:
        raise ArticleError("seat is not stacked on the column top face")
    seat_top = seat["base_z"]["value"] + seat["height"]["value"]
    declared_top = definition["declared_stack_check"]["seat_top_z"]["value"]
    if abs(seat_top - declared_top) > GEOM_TOL:
        raise ArticleError(
            f"stack inconsistency: computed seat top {seat_top} differs from "
            f"declared {declared_top} — a mm/m mislabel or edited height")

    support = _typed(definition, definition["support_boundary"]["radius"],
                     "support_boundary.radius")
    if support["value"] > base["radius"]["value"] + GEOM_TOL:
        raise ArticleError(
            "false contact: the support boundary exceeds the base rim")

    proxy = definition["user_load_proxy"]
    _typed(definition, proxy["person_mass"], "person_mass")
    mu = _typed(definition, proxy["friction_coefficient_mu"],
                "friction_coefficient_mu")
    if mu["status"] == "MISSING":
        missing.append("user_load_proxy.friction_coefficient_mu")

    scenarios = definition["scenarios"]
    if not scenarios:
        raise ArticleError("no load scenarios declared")
    seat_radius = seat["radius"]["value"]
    for scenario in scenarios:
        for field_name in ("person_offset_x", "person_height_z",
                           "horizontal_force", "force_height_z"):
            field = _typed(definition, scenario[field_name],
                           f"{scenario['scenario_id']}.{field_name}")
            if field["value"] < 0:
                raise ArticleError(
                    f"negative scenario value: {scenario['scenario_id']}."
                    f"{field_name}")
        if scenario["person_offset_x"]["value"] > seat_radius + GEOM_TOL:
            raise ArticleError(
                f"person proxy placed beyond the seat rim: "
                f"{scenario['scenario_id']}")
        for field_name in ("person_height_z", "force_height_z"):
            if abs(scenario[field_name]["value"] - declared_top) > GEOM_TOL:
                raise ArticleError(
                    f"load-plane inconsistency: {scenario['scenario_id']}."
                    f"{field_name} differs from the declared seat top")
        direction = scenario["lean_direction"]["value"]
        norm = (direction[0] ** 2 + direction[1] ** 2) ** 0.5
        if abs(norm - 1.0) > 1e-9:
            raise ArticleError(
                f"lean direction is not a unit vector: "
                f"{scenario['scenario_id']}")

    _sweep_all_derived(definition)
    return {"components": len(components), "scenarios": len(scenarios),
            "missing_decisive_values": missing}


def emit_state(definition_path: Path) -> dict[str, Any]:
    definition = load_json(definition_path)
    summary = validate_definition(definition)
    state = {
        "schema_version": "ps001-article-state-v1.2",
        "article_id": definition["article_id"],
        "article_version": definition["article_version"],
        "definition_path": definition_path.name,
        "definition_sha256": sha256_file(definition_path),
        "contract_sha256": CONTRACT_SHA,
        "validated": summary,
        "missing_decisive_values": summary["missing_decisive_values"],
        "state_disposition": ("COMPLETE_WITH_DECLARED_MISSING"
                              if summary["missing_decisive_values"]
                              else "COMPLETE"),
        "boundaries": [
            "typed state only; this benchmark is an authored model — physics "
            "is a deterministic oracle inside its declared assumptions, not "
            "real-world ground truth",
            "mass properties and verdicts are not established here (PS4/PS5)",
            "a MISSING decisive value can only produce INFORMATION_REQUEST or "
            "HOLD downstream, never a default",
        ],
    }
    return state


def verify_state_binding(state: dict[str, Any], definition_path: Path) -> None:
    definition = load_json(definition_path)
    if state.get("article_id") != definition.get("article_id"):
        raise ArticleError("subject substitution between state and definition")
    if state.get("article_version") != definition.get("article_version"):
        raise ArticleError("stale article version consumed")
    if state.get("definition_sha256") != sha256_file(definition_path):
        raise ArticleError("state/definition hash mismatch")
