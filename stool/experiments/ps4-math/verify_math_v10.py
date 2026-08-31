"""PS4 independent verifier — separate implementation, imports no production
result-producing code.

Recomputes every promoted value on a different arithmetic route (diameter form
V = (pi/4) d^2 h; Kahan-style compensated summation for totals and moments) and
compares against the kernel's result within the frozen tolerance
(relative 1e-9, absolute 1e-12). Any disagreement is a listed difference; the
caller fails closed.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

REL_TOL = 1e-9
ABS_TOL = 1e-12


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(ABS_TOL, REL_TOL * max(abs(a), abs(b)))


def _kahan_sum(values: list[float]) -> float:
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
    out: dict[str, Any] = {"components": {}}
    masses: list[float] = []
    moments: dict[int, list[float]] = {0: [], 1: [], 2: []}
    for name in sorted(definition["components"]):
        component = definition["components"][name]
        diameter = 2.0 * float(component["radius"]["value"])
        height = float(component["height"]["value"])
        volume = (math.pi / 4.0) * diameter * diameter * height
        density = float(materials[component["material"]]["density"]["value"])
        mass = density * volume
        com = [float(component["axis_xy"]["value"][0]),
               float(component["axis_xy"]["value"][1]),
               float(component["base_z"]["value"]) + height * 0.5]
        out["components"][name] = {"volume": volume, "mass": mass, "com": com}
        masses.append(mass)
        for axis in range(3):
            moments[axis].append(mass * com[axis])
    total = _kahan_sum(masses)
    out["total_mass"] = total
    out["assembly_com"] = [_kahan_sum(moments[axis]) / total
                           for axis in range(3)]
    return out


def verify_against(result: dict[str, Any],
                   definition_path: Path) -> list[str]:
    diffs: list[str] = []
    expected_sha = hashlib.sha256(
        definition_path.read_bytes()).hexdigest().upper()
    if result.get("definition_sha256") != expected_sha:
        return ["result does not bind these definition bytes"]
    try:
        mine = rederive(definition_path)
    except (KeyError, TypeError, ValueError) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    for name, expected in mine["components"].items():
        got = result.get("components", {}).get(name)
        if got is None:
            diffs.append(f"component missing from result: {name}")
            continue
        if not _close(got["volume"]["value"], expected["volume"]):
            diffs.append(f"volume differs: {name}")
        if not _close(got["mass"]["value"], expected["mass"]):
            diffs.append(f"mass differs: {name}")
        for axis in range(3):
            if not _close(got["com"]["value"][axis], expected["com"][axis]):
                diffs.append(f"com axis {axis} differs: {name}")
    extra = set(result.get("components", {})) - set(mine["components"])
    for name in sorted(extra):
        diffs.append(f"unexpected component in result: {name}")
    if not _close(result["total_mass"]["value"], mine["total_mass"]):
        diffs.append("total mass differs")
    for axis in range(3):
        if not _close(result["assembly_com"]["value"][axis],
                      mine["assembly_com"][axis]):
            diffs.append(f"assembly com axis {axis} differs")
    return diffs
