"""PS5 independent verifier — separate implementation, no production imports.

Recomputes each scenario's moments on a different route: it re-derives the
component masses and centroids directly from the definition (not from the PS4
file), computes restoring and overturning torques as separate compensated sums,
re-applies the verdict rule, and re-checks the sliding disposition. Compares
against the kernel result within the frozen tolerance.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

G = 9.80665
THRESHOLD = 5.0
REL_TOL = 1e-9
ABS_TOL = 1e-12


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(ABS_TOL, REL_TOL * max(abs(a), abs(b)))


def _ksum(values: list[float]) -> float:
    total, carry = 0.0, 0.0
    for value in values:
        y = value - carry
        t = total + y
        carry = (t - total) - y
        total = t
    return total


def rederive(definition_path: Path) -> dict[str, Any]:
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    materials = definition["materials"]
    parts = []
    for name in sorted(definition["components"]):
        component = definition["components"][name]
        r = float(component["radius"]["value"])
        h = float(component["height"]["value"])
        rho = float(materials[component["material"]]["density"]["value"])
        mass = rho * (math.pi / 4.0) * (2 * r) * (2 * r) * h
        centroid_x = float(component["axis_xy"]["value"][0])
        centroid_y = float(component["axis_xy"]["value"][1])
        parts.append((mass, centroid_x, centroid_y))
    support = float(definition["support_boundary"]["radius"]["value"])
    person = float(definition["user_load_proxy"]["person_mass"]["value"])
    mu = definition["user_load_proxy"]["friction_coefficient_mu"]
    scenarios = {}
    for scenario in definition["scenarios"]:
        d = scenario["lean_direction"]["value"]
        offset = float(scenario["person_offset_x"]["value"])
        force = float(scenario["horizontal_force"]["value"])
        h_f = float(scenario["force_height_z"]["value"])
        terms = [m * G * (support - (cx * d[0] + cy * d[1]))
                 for m, cx, cy in parts]
        terms.append(person * G * (support - offset))
        restoring = _ksum(terms)
        overturning = force * h_f
        margin = restoring - overturning
        if margin >= THRESHOLD:
            verdict = "BOUNDED_SCENARIO_SATISFIED"
        elif margin < 0:
            verdict = "BOUNDED_SCENARIO_NOT_SATISFIED"
        else:
            verdict = "UNDERDETERMINED"
        sliding = ("INFORMATION_REQUEST" if mu.get("status") == "MISSING"
                   else ("NO_SLIDING" if force <= float(mu["value"])
                         * (person + _ksum([m for m, _, _ in parts])) * G
                         else "SLIDING_POSSIBLE"))
        scenarios[scenario["scenario_id"]] = {
            "restoring": restoring, "overturning": overturning,
            "margin": margin, "verdict": verdict, "sliding": sliding}
    return scenarios


def verify_against(result: dict[str, Any],
                   definition_path: Path) -> list[str]:
    expected_sha = hashlib.sha256(
        definition_path.read_bytes()).hexdigest().upper()
    if result.get("definition_sha256") != expected_sha:
        return ["result does not bind these definition bytes"]
    try:
        mine = rederive(definition_path)
    except (KeyError, TypeError, ValueError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    got_ids = {s["scenario_id"] for s in result.get("scenarios", [])}
    if got_ids != set(mine):
        diffs.append("scenario sets differ")
    for scenario in result.get("scenarios", []):
        sid = scenario["scenario_id"]
        if sid not in mine:
            continue
        expected = mine[sid]
        if not _close(scenario["restoring_moment"]["value"],
                      expected["restoring"]):
            diffs.append(f"restoring differs: {sid}")
        if not _close(scenario["overturning_moment"]["value"],
                      expected["overturning"]):
            diffs.append(f"overturning differs: {sid}")
        if not _close(scenario["stability_margin"]["value"],
                      expected["margin"]):
            diffs.append(f"margin differs: {sid}")
        if scenario["verdict"] != expected["verdict"]:
            diffs.append(f"verdict differs: {sid}")
        sliding = scenario["sliding_check"]["result"]
        if sliding != expected["sliding"]:
            diffs.append(f"sliding disposition differs: {sid}")
    return diffs
