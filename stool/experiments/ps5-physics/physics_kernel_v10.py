"""PS5 bounded stability-physics kernel (production side).

For each frozen quasi-static scenario: combines the article's derived mass
properties (PS4, hash-bound) with the person/load proxy, computes the net
restoring moment about the tipping edge (F-TIP-MARGIN), applies the frozen
verdict rule (F-STABILITY-VERDICT, declared threshold), evaluates friction
sufficiency (F-SLIDE-CHECK) — and, because the friction coefficient is typed
MISSING in the benchmark, emits INFORMATION_REQUEST(mu) for the sliding
sub-question instead of promoting the no-sliding assumption to fact.

Every number is a typed DERIVED quantity with formula and operand identities.
Sensitivities (d margin / d support radius, d margin / d horizontal force) are
derived so a later proposal stage can reason from computed slopes, not slogans.
The promoted verdict source is this kernel plus its independent verifier —
never a visual layer; any 'visual_confirmation' style input is refused.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

G = 9.80665  # m/s^2, per the frozen contract conventions
MARGIN_THRESHOLD = 5.0  # N*m, PS1 F-STABILITY-VERDICT declared benchmark value
FORBIDDEN_INPUT_KEYS = {"visual_confirmation", "looks_stable", "verdict",
                        "margin", "expected_result", "answer"}


class PhysicsError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def _scan(obj: Any, path: str = "") -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() in FORBIDDEN_INPUT_KEYS:
                raise PhysicsError(f"conclusion/visual injection: '{key}' at "
                                   f"{path}")
            _scan(value, f"{path}/{key}")
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _scan(item, f"{path}[{i}]")


def _quantity(value: Any, unit: str, formula_id: str, operand_ids: list[str],
              provenance: str) -> dict[str, Any]:
    return {"value": value, "unit": unit, "status": "DERIVED",
            "formula_id": formula_id, "operand_ids": operand_ids,
            "provenance": provenance}


def compute(definition_path: Path, state_path: Path,
            mass_properties_path: Path) -> dict[str, Any]:
    definition = load_json(definition_path)
    state = load_json(state_path)
    mass_properties = load_json(mass_properties_path)
    definition_sha = sha256_file(definition_path)
    if state.get("definition_sha256") != definition_sha \
            or mass_properties.get("definition_sha256") != definition_sha:
        raise PhysicsError("stale/substituted inputs: hash binding failed")
    _scan(definition.get("scenarios", []), "scenarios")
    _scan(definition.get("user_load_proxy", {}), "user_load_proxy")

    support_radius = float(
        definition["support_boundary"]["radius"]["value"])
    base_radius = float(definition["components"]["base"]["radius"]["value"])
    if support_radius > base_radius + 1e-9:
        raise PhysicsError("false contact: support boundary exceeds base rim")

    person_mass = float(
        definition["user_load_proxy"]["person_mass"]["value"])
    mu_field = definition["user_load_proxy"]["friction_coefficient_mu"]
    components = mass_properties["components"]

    scenarios_out = []
    information_requests = []
    for scenario in definition["scenarios"]:
        direction = scenario["lean_direction"]["value"]
        norm = math.hypot(direction[0], direction[1])
        if abs(norm - 1.0) > 1e-9:
            raise PhysicsError("lean direction is not a unit vector")
        offset = float(scenario["person_offset_x"]["value"])
        force = float(scenario["horizontal_force"]["value"])
        force_height = float(scenario["force_height_z"]["value"])
        if force < 0 or force_height < 0:
            raise PhysicsError("invalid scenario load")

        masses = []
        for name in sorted(components):
            com = components[name]["com"]["value"]
            projection = com[0] * direction[0] + com[1] * direction[1]
            masses.append((f"article.{name}",
                           float(components[name]["mass"]["value"]),
                           projection))
        # the person proxy leans along the declared direction by `offset`
        masses.append(("person_proxy", person_mass, offset))

        restoring = sum(m * G * (support_radius - s) for _, m, s in masses)
        overturning = force * force_height
        margin = restoring - overturning

        if margin >= MARGIN_THRESHOLD:
            verdict = "BOUNDED_SCENARIO_SATISFIED"
        elif margin < 0:
            verdict = "BOUNDED_SCENARIO_NOT_SATISFIED"
        else:
            verdict = "UNDERDETERMINED"

        total_mass = sum(m for _, m, _ in masses)
        if mu_field.get("status") == "MISSING":
            sliding = {"result": "INFORMATION_REQUEST",
                       "missing_value_name":
                           "user_load_proxy.friction_coefficient_mu",
                       "note": "the tipping verdict above is conditional on "
                               "the declared no-sliding assumption; friction "
                               "sufficiency cannot be established without mu"}
            name = "user_load_proxy.friction_coefficient_mu"
            existing = next((r for r in information_requests
                             if r["missing_value_name"] == name), None)
            if existing is None:
                information_requests.append(
                    {"missing_value_name": name,
                     "affects_scenarios": [scenario["scenario_id"]]})
            else:
                existing["affects_scenarios"].append(scenario["scenario_id"])
        else:
            mu = float(mu_field["value"])
            holds = force <= mu * total_mass * G
            sliding = {"result": "NO_SLIDING" if holds else "SLIDING_POSSIBLE",
                       "formula_id": "F-SLIDE-CHECK"}

        scenarios_out.append({
            "scenario_id": scenario["scenario_id"],
            "restoring_moment": _quantity(
                restoring, "N*m", "F-TIP-MARGIN",
                [f"{n}.mass" for n, _, _ in masses]
                + ["support_boundary.radius", "conventions.gravity"],
                "sum of m_i*g*(R_support - s_i) over article components and "
                "the person proxy"),
            "overturning_moment": _quantity(
                overturning, "N*m", "F-TIP-MARGIN",
                [f"{scenario['scenario_id']}.horizontal_force",
                 f"{scenario['scenario_id']}.force_height_z"],
                "F_h * h_F"),
            "stability_margin": _quantity(
                margin, "N*m", "F-TIP-MARGIN",
                ["restoring_moment", "overturning_moment"],
                "restoring minus overturning; margin > 0 means the bounded "
                "scenario does not tip"),
            "verdict": verdict,
            "verdict_rule": {"formula_id": "F-STABILITY-VERDICT",
                             "margin_threshold_nm": MARGIN_THRESHOLD},
            "sliding_check": sliding,
            "sensitivities": {
                "d_margin_d_support_radius": _quantity(
                    sum(m for _, m, _ in masses) * G, "N*m/m",
                    "F-TIP-MARGIN",
                    ["total system mass", "conventions.gravity"],
                    "partial derivative: widening the support boundary adds "
                    "restoring moment at this rate"),
                "d_margin_d_horizontal_force": _quantity(
                    -force_height, "N*m/N", "F-TIP-MARGIN",
                    [f"{scenario['scenario_id']}.force_height_z"],
                    "partial derivative: stronger push reduces the margin at "
                    "this rate"),
            },
            "assumptions": [
                "rigid bodies; quasi-static; flat level floor",
                "no sliding at the contact (declared assumption; see "
                "sliding_check)",
                "circular support boundary equal to the base rim",
                "person modelled as a point mass at the declared offset and "
                "height",
            ],
        })

    result = {
        "schema_version": "ps001-stability-state-v1.0",
        "article_id": definition["article_id"],
        "article_version": definition["article_version"],
        "definition_sha256": definition_sha,
        "mass_properties_sha256": sha256_file(mass_properties_path),
        "scenarios": scenarios_out,
        "information_requests": information_requests,
        "verdict_source": "deterministic kernel plus independent verifier; "
                          "never a visual or interactive layer",
        "boundaries": [
            "bounded quasi-static scenarios only; no dynamics, strength, "
            "fatigue, comfort or safety claim",
            "verdicts are conditional on the stated assumptions; the missing "
            "friction coefficient is an open INFORMATION_REQUEST",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
