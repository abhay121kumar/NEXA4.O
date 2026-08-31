"""PS2 article engine v1.3 — relation-admissible semantic custody.

Supersedes article_engine_v12. Review 2026-08-31 (third pass) proved v1.2
custody was bypassable: self-referential F-EQ, a two-node derivation cycle,
a relation substitution (support boundary rebased from the base rim to the
seat rim), NaN and Infinity values, and duplicate JSON keys were all
accepted. v1.3 closes each class:

1. STRICT BYTES: definitions are loaded refusing NaN/Infinity constants and
   duplicate JSON keys (fail-closed at parse time).
2. FINITE NUMBERS: every numeric typed value (scalars and vector entries)
   must be finite.
3. ADMISSIBLE RELATIONS: a DERIVED value is legal ONLY at a declared target
   path, ONLY through the declared formula, ONLY over the declared operand
   paths (the table below). This is the derivation graph itself — a fixed,
   finite DAG: self-reference, cycles and relation substitution are refused
   because any of them requires a relation outside the table.
4. TOPOLOGICAL RECOMPUTATION: the admissible relations are recomputed in
   dependency order from declared leaves; every recomputed value must agree
   with the declared value within the frozen tolerance.
5. Everything from v1.2 is kept: contract v1.1 pinned by hash, formula
   vocabulary/output units from the contract, operand unit checks, aggregate
   formulas refused in definitions, all structural refusals (A-PS2-01..07,
   stacking, false contact, load plane, seat rim).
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

_DEFINITION_EVALUATORS = {
    "F-STACK-Z": lambda ops: ops["z_below"] + ops["h_below"],
    "F-EQ": lambda ops: ops["source"],
}

# THE derivation graph: target path -> (formula, {symbol: operand path}).
# Listed in topological (leaf-upward) order; recomputation follows this
# order. Any DERIVED value at another path, through another formula, or over
# other operands is refused. The table is acyclic by construction (each
# target's operands appear earlier in the order or are declared leaves), so
# self-reference and cycles are impossible for accepted definitions.
ADMISSIBLE_RELATIONS: list[tuple[str, str, dict[str, str]]] = [
    ("components.column.base_z", "F-STACK-Z",
     {"z_below": "components.base.base_z",
      "h_below": "components.base.height"}),
    ("components.seat.base_z", "F-STACK-Z",
     {"z_below": "components.column.base_z",
      "h_below": "components.column.height"}),
    ("declared_stack_check.seat_top_z", "F-STACK-Z",
     {"z_below": "components.seat.base_z",
      "h_below": "components.seat.height"}),
    ("support_boundary.radius", "F-EQ",
     {"source": "components.base.radius"}),
    ("scenarios[*].person_height_z", "F-EQ",
     {"source": "declared_stack_check.seat_top_z"}),
    ("scenarios[*].force_height_z", "F-EQ",
     {"source": "declared_stack_check.seat_top_z"}),
]


class ArticleError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _refuse_constant(name: str) -> float:
    raise ArticleError(f"non-finite JSON constant refused: {name}")


def _refuse_duplicates(pairs):
    seen = set()
    out = {}
    for key, value in pairs:
        if key in seen:
            raise ArticleError(f"duplicate JSON key refused: '{key}'")
        seen.add(key)
        out[key] = value
    return out


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"),
                       parse_constant=_refuse_constant,
                       object_pairs_hook=_refuse_duplicates)
    if not isinstance(value, dict):
        raise ArticleError(f"expected object: {path}")
    return value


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


def _require_finite(value: Any, name: str) -> None:
    if isinstance(value, bool):
        raise ArticleError(f"boolean where number expected: {name}")
    if isinstance(value, (int, float)):
        if not math.isfinite(value):
            raise ArticleError(f"non-finite value refused: {name} = {value}")
    elif isinstance(value, list):
        for i, item in enumerate(value):
            _require_finite(item, f"{name}[{i}]")
    else:
        raise ArticleError(f"non-numeric value where number expected: {name}")


def _path_matches(pattern: str, path: str) -> bool:
    if "[*]" in pattern:
        prefix, suffix = pattern.split("[*]", 1)
        if not path.startswith(prefix):
            return False
        rest = path[len(prefix):]
        if not rest.startswith("["):
            return False
        close = rest.find("]")
        return close > 0 and rest[:close + 1].strip("[]").isdigit() \
            and rest[close + 1:] == suffix
    return pattern == path


def _admissible_for(path: str):
    for pattern, fid, operands in ADMISSIBLE_RELATIONS:
        if _path_matches(pattern, path):
            return fid, operands
    return None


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
    admissible = _admissible_for(name)
    if admissible is None:
        raise ArticleError(
            f"derivation custody violation: no admissible relation is "
            f"declared for target '{name}' — a DERIVED value may exist only "
            f"at a declared relation target")
    allowed_fid, allowed_operands = admissible
    if fid != allowed_fid:
        raise ArticleError(
            f"relation substitution refused on {name}: declared relation "
            f"uses {allowed_fid}, definition claims {fid}")
    if fid not in formulas:
        raise ArticleError(
            f"unknown formula identity on {name}: '{fid}' is not in the "
            f"contract's formula vocabulary")
    spec = formulas[fid]
    if fid not in _DEFINITION_EVALUATORS:
        raise ArticleError(
            f"inappropriate formula use on {name}: {fid} cannot be resolved "
            f"in a definition context")
    if field.get("unit") != spec["output_unit"]:
        raise ArticleError(
            f"formula output-unit violation on {name}: {fid} produces "
            f"'{spec['output_unit']}', not '{field.get('unit')}'")
    if not isinstance(operand_ids, dict):
        raise ArticleError(
            f"derivation custody violation: operand_ids on {name} must map "
            f"formula symbols to definition paths")
    if operand_ids != allowed_operands:
        raise ArticleError(
            f"relation substitution refused on {name}: operands "
            f"{operand_ids} differ from the declared relation "
            f"{allowed_operands} (this also refuses self-reference and "
            f"cycles, which require undeclared relations)")
    spec_symbols = {op["symbol"]: op for op in spec.get("operands", [])}
    if set(operand_ids) != set(spec_symbols):
        raise ArticleError(
            f"derivation custody violation: operand symbols on {name} do "
            f"not match the formula's operands")
    resolved: dict[str, float] = {}
    for symbol, dotted in operand_ids.items():
        node = _resolve_operand(definition, dotted, name)
        expected_unit = spec_symbols[symbol].get("unit")
        if expected_unit and node["unit"] != expected_unit:
            raise ArticleError(
                f"derivation custody violation: operand '{symbol}' on "
                f"{name} has unit '{node['unit']}', the formula requires "
                f"'{expected_unit}'")
        _require_finite(node["value"], f"{name}<-{dotted}")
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
        _require_finite(field["value"], name)
    if field["status"] == "DERIVED":
        _check_semantic_custody(definition, field, name)
    return field


def _walk_typed(obj: Any, path: str, out: list[tuple[str, dict]]) -> None:
    if isinstance(obj, dict):
        if "status" in obj and "unit" in obj:
            out.append((path, obj))
        for key, value in obj.items():
            _walk_typed(value, f"{path}.{key}" if path else key, out)
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _walk_typed(item, f"{path}[{i}]", out)


def _sweep_all_typed(definition: dict[str, Any]) -> None:
    """Every typed value anywhere: finiteness; every DERIVED: admissible
    relation + topological recomputation. Relations are checked in the
    ADMISSIBLE_RELATIONS (topological) order first, then any remaining
    DERIVED value is refused as target-inadmissible."""
    typed: list[tuple[str, dict]] = []
    _walk_typed(definition, "", typed)
    for path, field in typed:
        if field.get("status") != "MISSING" and field.get("value") is not None:
            _require_finite(field["value"], path)
    derived = {path: field for path, field in typed
               if field.get("status") == "DERIVED"}
    # topological pass over the declared relation order
    for pattern, _, _ in ADMISSIBLE_RELATIONS:
        for path in sorted(derived):
            if _path_matches(pattern, path):
                _check_semantic_custody(definition, derived.pop(path), path)
    # anything DERIVED left over has no admissible target
    for path, field in sorted(derived.items()):
        _check_semantic_custody(definition, field, path)  # raises


def validate_definition(definition: dict[str, Any]) -> dict[str, Any]:
    if definition.get("schema_version") != "ps001-article-definition-v1.3":
        raise ArticleError("stale or foreign definition schema (v1.3 engine "
                           "requires schema v1.3)")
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
                           f"components.{name}.{field_name}")
            if field["status"] != "MISSING" and field_name != "base_z" \
                    and field["value"] <= 0:
                raise ArticleError(f"non-positive dimension: {name}.{field_name}")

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
    _typed(definition, proxy["person_mass"], "user_load_proxy.person_mass")
    mu = _typed(definition, proxy["friction_coefficient_mu"],
                "user_load_proxy.friction_coefficient_mu")
    if mu["status"] == "MISSING":
        missing.append("user_load_proxy.friction_coefficient_mu")

    scenarios = definition["scenarios"]
    if not scenarios:
        raise ArticleError("no load scenarios declared")
    seat_radius = seat["radius"]["value"]
    for index, scenario in enumerate(scenarios):
        for field_name in ("person_offset_x", "person_height_z",
                           "horizontal_force", "force_height_z"):
            field = _typed(definition, scenario[field_name],
                           f"scenarios[{index}].{field_name}")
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

    _sweep_all_typed(definition)
    return {"components": len(components), "scenarios": len(scenarios),
            "missing_decisive_values": missing}


def emit_state(definition_path: Path) -> dict[str, Any]:
    definition = load_json(definition_path)
    summary = validate_definition(definition)
    state = {
        "schema_version": "ps001-article-state-v1.3",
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
