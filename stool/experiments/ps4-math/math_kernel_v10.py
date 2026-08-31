"""PS4 deterministic mathematics kernel (production side).

Derives the article's mass properties from the typed PS2 state: component
volumes (F-VOL-CYL), masses (F-MASS), total mass (F-TOTAL-MASS) and the
assembly centre of mass (F-COM). Every output is a typed DERIVED quantity
carrying formula identity, operand identities, unit and provenance, plus a
result hash over the canonical outputs.

Fail-closed rules (contract A-PS4 family):

- inputs must bind to the exact frozen article definition (bytes by SHA-256);
  a stale or substituted definition refuses (A-PS4-06, A-PS2 bindings);
- the definition must not smuggle conclusions: any mass/volume/verdict-like
  field inside the input is refused (A-PS4-07, A-PS4-01);
- units are validated at every step; no conversion happens implicitly
  (A-PS4-03);
- no output number exists without its formula and operands — the PS3 core
  quantity validator is applied to every emitted quantity.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import math
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
_core_spec = importlib.util.spec_from_file_location(
    "ps3_core", HERE.parent / "ps3-core" / "core_v10.py")
CORE = importlib.util.module_from_spec(_core_spec)
assert _core_spec.loader is not None
_core_spec.loader.exec_module(CORE)

FORBIDDEN_INPUT_KEYS = {"mass", "volume", "weight", "margin", "verdict",
                        "centre_of_mass", "center_of_mass", "com",
                        "expected_result", "answer"}


class MathError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def _scan_for_conclusions(obj: Any, path: str = "") -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() in FORBIDDEN_INPUT_KEYS:
                raise MathError(
                    f"typed-conclusion injection: input carries '{key}' at "
                    f"{path} — the kernel derives, it does not accept")
            _scan_for_conclusions(value, f"{path}/{key}")
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _scan_for_conclusions(item, f"{path}[{i}]")


def _value(field: dict[str, Any], expected_unit: str, name: str) -> float:
    if field.get("unit") != expected_unit:
        raise MathError(f"unit violation on {name}: got '{field.get('unit')}', "
                        f"requires '{expected_unit}'")
    if field.get("value") is None:
        raise MathError(f"missing value: {name}")
    return float(field["value"])


def _quantity(value: float, unit: str, formula_id: str,
              operand_ids: list[str], provenance: str) -> dict[str, Any]:
    quantity = {"value": value, "unit": unit, "status": "DERIVED",
                "formula_id": formula_id, "operand_ids": operand_ids,
                "provenance": provenance}
    CORE.validate_quantity(quantity, formula_id)
    return quantity


def compute(definition_path: Path, state_path: Path) -> dict[str, Any]:
    definition = load_json(definition_path)
    state = load_json(state_path)
    if state.get("definition_sha256") != sha256_file(definition_path):
        raise MathError("stale operand: article state does not bind these "
                        "definition bytes")
    if state.get("article_id") != definition.get("article_id") \
            or state.get("article_version") != definition.get("article_version"):
        raise MathError("subject substitution between state and definition")
    _scan_for_conclusions(definition.get("components", {}), "components")
    _scan_for_conclusions(definition.get("user_load_proxy", {}),
                          "user_load_proxy")

    materials = definition["materials"]
    components_out: dict[str, Any] = {}
    total_mass = 0.0
    moment = [0.0, 0.0, 0.0]
    for name in sorted(definition["components"]):
        component = definition["components"][name]
        radius = _value(component["radius"], "m", f"{name}.radius")
        height = _value(component["height"], "m", f"{name}.height")
        base_z = _value(component["base_z"], "m", f"{name}.base_z")
        axis_xy = component["axis_xy"]["value"]
        density = _value(materials[component["material"]]["density"],
                         "kg/m^3", f"{name}.density")
        if radius <= 0 or height <= 0 or density <= 0:
            raise MathError(f"formula validity violated for {name}")
        volume = math.pi * radius * radius * height
        mass = density * volume
        com = [float(axis_xy[0]), float(axis_xy[1]), base_z + height / 2.0]
        components_out[name] = {
            "volume": _quantity(volume, "m^3", "F-VOL-CYL",
                                [f"{name}.radius", f"{name}.height"],
                                "pi * r^2 * h over the declared cylinder"),
            "mass": _quantity(mass, "kg", "F-MASS",
                              [f"materials.{component['material']}.density",
                               f"{name}.volume"],
                              "rho * V with declared density"),
            "com": {"value": com, "unit": "m", "status": "DERIVED",
                    "formula_id": "F-COM",
                    "operand_ids": [f"{name}.base_z", f"{name}.height",
                                    f"{name}.axis_xy"],
                    "provenance": "cylinder centroid: axis position, "
                                  "half-height above base_z"},
        }
        total_mass += mass
        for axis in range(3):
            moment[axis] += mass * com[axis]
    if total_mass <= 0:
        raise MathError("no mass derived")
    assembly_com = [m / total_mass for m in moment]
    result = {
        "schema_version": "ps001-mass-properties-v1.0",
        "article_id": definition["article_id"],
        "article_version": definition["article_version"],
        "definition_sha256": state["definition_sha256"],
        "components": components_out,
        "total_mass": _quantity(total_mass, "kg", "F-TOTAL-MASS",
                                [f"{n}.mass" for n in
                                 sorted(definition["components"])],
                                "sum of component masses"),
        "assembly_com": {"value": assembly_com, "unit": "m",
                         "status": "DERIVED", "formula_id": "F-COM",
                         "operand_ids": [f"{n}.mass" for n in
                                         sorted(definition["components"])]
                         + [f"{n}.com" for n in
                            sorted(definition["components"])],
                         "provenance": "mass-weighted mean of component "
                                       "centroids (article only, no person)"},
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
