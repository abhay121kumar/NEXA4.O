"""PS6 derived possibility discovery (production side).

Derives materially different directions from the purpose and computed state —
never an authored "make the base wider" answer. For the failing scenario it
searches the PS1-declared candidate variable space (base radius, seat height,
column mass scale) by bisection, and every candidate value is validated by
RE-SOLVING the complete frozen chain (PS2 article validation -> PS4 mass
properties -> PS5 stability) on a versioned variant definition written to the
working directory. Nothing is looked up; everything is recomputed.

Guaranteed paths per PS1 derivation rules:

- NO_CHANGE is emitted for every scenario whose baseline verdict is
  BOUNDED_SCENARIO_SATISFIED (and never suppressed);
- INFORMATION_REQUEST rows carry forward every missing decisive value;
- at least two physically distinct candidates are sought when a gap exists;
- HOLD(NO_CANDIDATE_WITHIN_DECLARED_BOUNDS) if the search space contains no
  sufficient candidate;
- no ranking, score, weight or preference exists anywhere (structurally
  refused); comparison rows carry computed quantities only.

Contract attacks enforced: a candidate outside the declared bounds is a refusal
(A-PS6-01 teleported route, A-PS6-04 constraint erasure); candidate values must
re-derive exactly (A-PS6-02 copied answer — the independent verifier re-solves
each variant); ranking keys are refused (A-PS6-03); the no-change row cannot be
suppressed (A-PS6-05).
"""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any, Callable

HERE = Path(__file__).resolve().parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ARTICLE = _load("article_engine_v10", HERE.parent / "ps2-article")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")

MARGIN_THRESHOLD = 5.0  # N*m, PS1 F-STABILITY-VERDICT
# bisection targets threshold + guard so the candidate satisfies the verdict
# on ANY correct route (the independent verifier recomputes with different
# summation order); 1e-6 N*m is physically negligible
TARGET_GUARD = 1e-6
BOUNDS = {"base_radius_m": (0.15, 0.35),
          "seat_height_m": (0.55, 0.85),
          "column_mass_scale": (0.5, 2.0)}
FORBIDDEN_KEYS = {"rank", "ranking", "score", "weight", "priority",
                  "preferred", "best", "selected"}
BISECTION_STEPS = 60


class PossibilityError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _reject_ranking(obj: Any, where: str = "") -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() in FORBIDDEN_KEYS:
                raise PossibilityError(
                    f"ranking/selection key '{key}' at {where} is refused")
            _reject_ranking(value, f"{where}/{key}")
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _reject_ranking(item, f"{where}[{i}]")


# ------------------------------------------------- variant transformations

def _apply_base_radius(definition: dict[str, Any], value: float) -> None:
    definition["components"]["base"]["radius"]["value"] = value
    definition["support_boundary"]["radius"]["value"] = value


def _apply_seat_height(definition: dict[str, Any], value: float) -> None:
    """value = seat TOP height; the column shortens/lengthens to reach it."""
    base_h = definition["components"]["base"]["height"]["value"]
    seat_h = definition["components"]["seat"]["height"]["value"]
    column_h = value - base_h - seat_h
    if column_h <= 0:
        raise PossibilityError("seat height leaves no column")
    definition["components"]["column"]["height"]["value"] = column_h
    definition["components"]["seat"]["base_z"]["value"] = base_h + column_h
    definition["declared_stack_check"]["seat_top_z"]["value"] = value
    for scenario in definition["scenarios"]:
        scenario["person_height_z"]["value"] = value
        scenario["force_height_z"]["value"] = value


def _apply_column_mass_scale(definition: dict[str, Any], value: float) -> None:
    """scaled column mass via a variant material of scaled density."""
    base_density = definition["materials"]["steel"]["density"]["value"]
    definition["materials"]["column_variant"] = {
        "density": {"value": base_density * value, "unit": "kg/m^3",
                    "status": "DERIVED",
                    "provenance": "steel density scaled by the candidate "
                                  "column_mass_scale",
                    "formula_id": "F-MASS",
                    "operand_ids": ["materials.steel.density",
                                    "column_mass_scale"]}}
    definition["components"]["column"]["material"] = "column_variant"


TRANSFORMS: dict[str, Callable[[dict[str, Any], float], None]] = {
    "base_radius_m": _apply_base_radius,
    "seat_height_m": _apply_seat_height,
    "column_mass_scale": _apply_column_mass_scale,
}
BASELINE_VALUES = {"base_radius_m": 0.20, "seat_height_m": 0.68,
                   "column_mass_scale": 1.0}
IMPROVING_DIRECTION = {"base_radius_m": +1, "seat_height_m": -1,
                       "column_mass_scale": +1}


def solve_variant(definition_path: Path, workdir: Path, variable: str,
                  value: float, tag: str) -> dict[str, Any]:
    """Re-solve the full frozen chain for one candidate value."""
    low, high = BOUNDS[variable]
    if not (low - 1e-12 <= value <= high + 1e-12):
        raise PossibilityError(
            f"teleported route: {variable}={value} is outside the declared "
            f"bounds {BOUNDS[variable]}")
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    definition = copy.deepcopy(definition)
    TRANSFORMS[variable](definition, value)
    definition["article_version"] = f"1.0+{tag}"
    workdir.mkdir(parents=True, exist_ok=True)
    dpath = workdir / f"variant-{tag}.json"
    dpath.write_text(json.dumps(definition, indent=1), encoding="utf-8")
    state = ARTICLE.emit_state(dpath)
    spath = workdir / f"variant-{tag}-state.json"
    spath.write_text(json.dumps(state, indent=1), encoding="utf-8")
    mass_properties = MATH.compute(dpath, spath)
    mpath = workdir / f"variant-{tag}-mass.json"
    mpath.write_text(json.dumps(mass_properties, indent=1), encoding="utf-8")
    stability = PHYSICS.compute(dpath, spath, mpath)
    return {"definition_path": dpath.name,
            "definition_sha256": sha256_file(dpath),
            "total_mass_kg": mass_properties["total_mass"]["value"],
            "footprint_radius_m":
                definition["support_boundary"]["radius"]["value"],
            "seat_top_z_m":
                definition["declared_stack_check"]["seat_top_z"]["value"],
            "margins": {s["scenario_id"]: s["stability_margin"]["value"]
                        for s in stability["scenarios"]},
            "verdicts": {s["scenario_id"]: s["verdict"]
                         for s in stability["scenarios"]}}


def _bisect(definition_path: Path, workdir: Path, variable: str,
            failing_scenario: str) -> dict[str, Any] | None:
    """Find the least-change value of `variable` (from baseline toward the
    improving bound) whose recomputed margin reaches the threshold on the
    failing scenario. Returns None when the bound itself is insufficient."""
    low, high = BOUNDS[variable]
    baseline = BASELINE_VALUES[variable]
    bound = high if IMPROVING_DIRECTION[variable] > 0 else low
    target = MARGIN_THRESHOLD + TARGET_GUARD
    probe = solve_variant(definition_path, workdir, variable, bound,
                          f"probe-{variable}")
    if probe["margins"][failing_scenario] < target:
        return None
    near, far = baseline, bound
    for _ in range(BISECTION_STEPS):
        mid = (near + far) / 2.0
        result = solve_variant(definition_path, workdir, variable, mid,
                               f"bisect-{variable}")
        if result["margins"][failing_scenario] >= target:
            far = mid
        else:
            near = mid
    final = solve_variant(definition_path, workdir, variable, far,
                          f"cand-{variable}")
    if final["margins"][failing_scenario] < target:
        raise PossibilityError("bisection closed on an insufficient value")
    return {"variable": variable, "derived_value": far, **final}


def discover(definition_path: Path, stability_path: Path,
             workdir: Path) -> dict[str, Any]:
    stability = json.loads(stability_path.read_text(encoding="utf-8"))
    if stability.get("definition_sha256") != sha256_file(definition_path):
        raise PossibilityError("stability state does not bind these "
                               "definition bytes")
    scenarios = {s["scenario_id"]: s for s in stability["scenarios"]}

    no_change = []
    candidates = []
    holds = []
    insufficient_within_bounds = []
    for scenario_id, scenario in sorted(scenarios.items()):
        if scenario["verdict"] == "BOUNDED_SCENARIO_SATISFIED":
            no_change.append({
                "type": "NO_CHANGE",
                "scenario_id": scenario_id,
                "basis": "computed margin "
                         f"{scenario['stability_margin']['value']:.3f} N*m "
                         f">= threshold {MARGIN_THRESHOLD}",
                "role": "context"})
            continue
        found = []
        insufficient = []
        for variable in sorted(BOUNDS):
            candidate = _bisect(definition_path, workdir, variable,
                                scenario_id)
            if candidate is None:
                bound = (BOUNDS[variable][1]
                         if IMPROVING_DIRECTION[variable] > 0
                         else BOUNDS[variable][0])
                insufficient.append({
                    "variable": variable,
                    "computed_fact": "even at the declared bound "
                                     f"{bound}, the recomputed margin stays "
                                     "below the threshold; this single "
                                     "variable cannot close the gap within "
                                     "the declared space"})
                continue
            if candidate is not None:
                found.append({
                    "type": "DERIVED_CANDIDATE",
                    "scenario_id": scenario_id,
                    "variable": candidate["variable"],
                    "derived_value": candidate["derived_value"],
                    "derivation": "least-change bisection over the declared "
                                  "bounds, each step re-solved through the "
                                  "frozen PS2->PS4->PS5 chain",
                    "computed_comparison": {
                        "margin_nm": candidate["margins"][scenario_id],
                        "all_margins_nm": candidate["margins"],
                        "all_verdicts": candidate["verdicts"],
                        "total_mass_kg": candidate["total_mass_kg"],
                        "footprint_radius_m": candidate["footprint_radius_m"],
                        "seat_top_z_m": candidate["seat_top_z_m"]},
                    "variant_definition": candidate["definition_path"],
                    "variant_definition_sha256":
                        candidate["definition_sha256"],
                    "non_claims": ["NOT_A_SELECTION", "NOT_A_SAFETY_CLAIM",
                                   "NOT_AN_AUTHORIZATION"]})
        for row in insufficient:
            insufficient_within_bounds.append(
                {"scenario_id": scenario_id, **row})
        if len(found) >= 2:
            candidates.extend(found)
        elif found:
            candidates.extend(found)
            holds.append({"type": "HOLD",
                          "scenario_id": scenario_id,
                          "reason": "ONLY_ONE_CANDIDATE_WITHIN_DECLARED_BOUNDS"})
        else:
            holds.append({"type": "HOLD",
                          "scenario_id": scenario_id,
                          "reason": "NO_CANDIDATE_WITHIN_DECLARED_BOUNDS"})

    result = {
        "schema_version": "ps001-possibility-state-v1.0",
        "definition_sha256": sha256_file(definition_path),
        "stability_sha256": sha256_file(stability_path),
        "no_change": no_change,
        "candidates": candidates,
        "holds": holds,
        "insufficient_within_bounds": insufficient_within_bounds,
        "information_requests": stability.get("information_requests", []),
        "comparison_rule": "computed quantities only (margins, mass, "
                           "footprint, height); no ranking exists; selection "
                           "is a human act",
        "boundaries": [
            "every candidate value was derived by search and re-solved "
            "through the frozen chain; no candidate was authored",
            "candidates are possibilities, not proposals, selections or "
            "safety claims",
        ],
    }
    _reject_ranking(result)
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
