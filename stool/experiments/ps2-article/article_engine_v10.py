"""PS2 article engine (universal contract file).

Establishes the owned benchmark-article state from the versioned definition
without pretending anything is physical truth: every value stays typed
(OWNER_PROVIDED / SOURCED / DECLARED_BENCHMARK_ASSUMPTION / DERIVED / MISSING),
completeness and internal consistency are machine-checked, and the emitted state
binds the definition's exact bytes by SHA-256 so no stale or substituted
definition can feed later checkpoints.

Fail-closed refusals implement the PS1 adversarial families A-PS2-01..07:
unit substitution, omitted mass basis, subject substitution, coordinate
reversal, stale version, state/definition hash mismatch and fabricated material
properties. Derived values here are structural only (stacking heights, seat-top
plane, support radius); mass properties and verdicts belong to PS4/PS5.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any

STATUSES = {"OWNER_PROVIDED", "SOURCED", "DECLARED_BENCHMARK_ASSUMPTION",
            "DERIVED", "MISSING"}
EXPECTED_UNITS = {"radius": "m", "height": "m", "base_z": "m", "density": "kg/m^3",
                  "person_mass": "kg", "horizontal_force": "N",
                  "person_offset_x": "m", "person_height_z": "m",
                  "force_height_z": "m",
                  "friction_coefficient_mu": "dimensionless"}
GEOM_TOL = 1e-9


class ArticleError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise ArticleError(f"expected object: {path}")
    return value


def _typed(field: dict[str, Any], name: str) -> dict[str, Any]:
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
    return field


def validate_definition(definition: dict[str, Any]) -> dict[str, Any]:
    if definition.get("schema_version") != "ps001-article-definition-v1.0":
        raise ArticleError("stale or foreign definition schema")
    if definition.get("article_id") != "PS001-STOOL-BENCHMARK":
        raise ArticleError("subject substitution: wrong article id")
    conventions = definition["conventions"]["coordinates"]
    if "z up" not in conventions or "origin at base-centre" not in conventions:
        raise ArticleError("coordinate convention differs from the frozen "
                           "contract (reversal or origin shift)")
    _typed(definition["conventions"]["gravity"], "gravity")

    materials = definition["materials"]
    for material, spec in materials.items():
        density = _typed(spec["density"], f"materials.{material}.density")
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
            field = _typed(component[field_name], f"{name}.{field_name}")
            if field["status"] != "MISSING" and field_name != "base_z" \
                    and field["value"] <= 0:
                raise ArticleError(f"non-positive dimension: {name}.{field_name}")

    # stacking consistency: each part sits exactly on the previous top face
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

    support = _typed(definition["support_boundary"]["radius"],
                     "support_boundary.radius")
    if support["value"] > base["radius"]["value"] + GEOM_TOL:
        raise ArticleError(
            "false contact: the support boundary exceeds the base rim")

    proxy = definition["user_load_proxy"]
    _typed(proxy["person_mass"], "person_mass")
    mu = _typed(proxy["friction_coefficient_mu"], "friction_coefficient_mu")
    if mu["status"] == "MISSING":
        missing.append("user_load_proxy.friction_coefficient_mu")

    scenarios = definition["scenarios"]
    if not scenarios:
        raise ArticleError("no load scenarios declared")
    seat_radius = seat["radius"]["value"]
    for scenario in scenarios:
        for field_name in ("person_offset_x", "person_height_z",
                           "horizontal_force", "force_height_z"):
            field = _typed(scenario[field_name],
                           f"{scenario['scenario_id']}.{field_name}")
            if field["value"] < 0:
                raise ArticleError(
                    f"negative scenario value: {scenario['scenario_id']}."
                    f"{field_name}")
        if scenario["person_offset_x"]["value"] > seat_radius + GEOM_TOL:
            raise ArticleError(
                f"person proxy placed beyond the seat rim: "
                f"{scenario['scenario_id']}")
        direction = scenario["lean_direction"]["value"]
        norm = (direction[0] ** 2 + direction[1] ** 2) ** 0.5
        if abs(norm - 1.0) > 1e-9:
            raise ArticleError(
                f"lean direction is not a unit vector: "
                f"{scenario['scenario_id']}")
    return {"components": len(components), "scenarios": len(scenarios),
            "missing_decisive_values": missing}


def emit_state(definition_path: Path) -> dict[str, Any]:
    definition = load_json(definition_path)
    summary = validate_definition(definition)
    state = {
        "schema_version": "ps001-article-state-v1.0",
        "article_id": definition["article_id"],
        "article_version": definition["article_version"],
        "definition_path": definition_path.name,
        "definition_sha256": sha256_file(definition_path),
        "validated": summary,
        "missing_decisive_values": summary["missing_decisive_values"],
        "state_disposition": ("COMPLETE_WITH_DECLARED_MISSING"
                              if summary["missing_decisive_values"]
                              else "COMPLETE"),
        "boundaries": [
            "typed state only; nothing here is physical truth about any real "
            "article",
            "mass properties and verdicts are not established here (PS4/PS5)",
            "a MISSING decisive value can only produce INFORMATION_REQUEST or "
            "HOLD downstream, never a default",
        ],
    }
    return state


def verify_state_binding(state: dict[str, Any], definition_path: Path) -> None:
    """Refuses subject substitution, stale versions and hash mismatches."""
    definition = load_json(definition_path)
    if state.get("article_id") != definition.get("article_id"):
        raise ArticleError("subject substitution between state and definition")
    if state.get("article_version") != definition.get("article_version"):
        raise ArticleError("stale article version consumed")
    if state.get("definition_sha256") != sha256_file(definition_path):
        raise ArticleError("state/definition hash mismatch")
