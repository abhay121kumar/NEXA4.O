"""PS6 derived possibility discovery v1.3 (supersedes possibility_engine_v12).

v1.3: consumes the relation-admissible custody chain (article_engine_v13 +
definition v1.3); logic unchanged from v1.2.

v1.2 rationale (kept):

v1.2 diffs (review 2026-08-31, second pass): consumes the semantic-custody
chain (article_engine_v12 + definition v1.2); the extra-contractual
scenario HOLD "ONLY_ONE_REALIZABLE_CANDIDATE_WITHIN_DECLARED_BOUNDS" is
removed — per PS1, HOLD is emitted iff no candidate has sufficient basis;
a single sufficient realizable candidate is simply presented, unselected,
for human judgment.

v1.1 rationale (kept):

Corrections driving this version (review 2026-08-31):

1. `column_mass_scale` is a contract-admitted SEARCH DIRECTION (the declared
   candidate variable space includes component mass distribution), but v1.0
   promoted it to a candidate as if it were a realizable article change,
   implemented through a synthetic material density mislabelled with
   formula_id F-MASS (dimensionally impossible: F-MASS outputs kg, not
   kg/m^3). v1.1 splits the output: REALIZABLE geometry changes
   (base_radius_m, seat_height_m) may become candidates; column_mass_scale is
   emitted under `abstract_directions` with
   HOLD(PHYSICAL_MEANS_UNSPECIFIED), non-promotable, and its probe density is
   honestly typed DECLARED_BENCHMARK_ASSUMPTION ("computational probe") with
   no formula custody claim.
2. "Least change" is claimed per variable only — the minimum
   threshold-reaching value separately along each admitted one-variable
   direction within the frozen bounds and numerical guard; no cross-variable
   comparison measure exists.
3. Consumes the v1.1 article definition through article_engine_v11 (which
   enforces DERIVED custody and formula output units fail-closed).

All v1.0 guarantees stand: NO_CHANGE per satisfied scenario (never
suppressed); INFORMATION_REQUEST carried verbatim; insufficiency within
bounds recorded as computed fact; no ranking anywhere; every value re-solved
through the full frozen chain (attacks A-PS6-01..05).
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


ARTICLE = _load("article_engine_v13", HERE.parent / "ps2-article")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")

MARGIN_THRESHOLD = 5.0  # N*m, PS1 F-STABILITY-VERDICT
# bisection targets threshold + guard so the candidate satisfies the verdict
# on ANY correct route; 1e-6 N*m is a numerical guard, not physical precision
TARGET_GUARD = 1e-6
BOUNDS = {"base_radius_m": (0.15, 0.35),
          "seat_height_m": (0.55, 0.85),
          "column_mass_scale": (0.5, 2.0)}
# geometry changes an owner could enact on the article as declared
REALIZABLE_VARIABLES = {"base_radius_m", "seat_height_m"}
# admitted search directions with no declared physical means in this benchmark
ABSTRACT_VARIABLES = {"column_mass_scale"}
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
    """Computational probe ONLY: scales column mass through a probe material.

    No physical means (ballast geometry, material choice, construction) is
    declared for this direction in the benchmark, so this transformation may
    never feed a candidate or proposal — only an abstract_directions row."""
    base_density = definition["materials"]["steel"]["density"]["value"]
    definition["materials"]["column_probe"] = {
        "density": {"value": base_density * value, "unit": "kg/m^3",
                    "status": "DECLARED_BENCHMARK_ASSUMPTION",
                    "provenance": "computational probe: column mass scaled "
                                  "abstractly to explore the admitted "
                                  "mass-distribution direction; NO physical "
                                  "means (ballast/material/construction) is "
                                  "specified; not a realizable article change"}}
    definition["components"]["column"]["material"] = "column_probe"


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
    """Re-solve the full frozen chain for one variable value."""
    low, high = BOUNDS[variable]
    if not (low - 1e-12 <= value <= high + 1e-12):
        raise PossibilityError(
            f"teleported route: {variable}={value} is outside the declared "
            f"bounds {BOUNDS[variable]}")
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    definition = copy.deepcopy(definition)
    TRANSFORMS[variable](definition, value)
    definition["article_version"] = f"1.3+{tag}"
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
    """Minimum threshold-reaching value along THIS one variable direction
    (from baseline toward the improving bound, within the frozen bounds and
    numerical guard). Returns None when the bound itself is insufficient."""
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


def _comparison(candidate: dict[str, Any], scenario_id: str) -> dict[str, Any]:
    return {"margin_nm": candidate["margins"][scenario_id],
            "all_margins_nm": candidate["margins"],
            "all_verdicts": candidate["verdicts"],
            "total_mass_kg": candidate["total_mass_kg"],
            "footprint_radius_m": candidate["footprint_radius_m"],
            "seat_top_z_m": candidate["seat_top_z_m"]}


def discover(definition_path: Path, stability_path: Path,
             workdir: Path) -> dict[str, Any]:
    stability = json.loads(stability_path.read_text(encoding="utf-8"))
    if stability.get("definition_sha256") != sha256_file(definition_path):
        raise PossibilityError("stability state does not bind these "
                               "definition bytes")
    scenarios = {s["scenario_id"]: s for s in stability["scenarios"]}

    no_change = []
    candidates = []
    abstract_directions = []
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
        realizable_found = []
        for variable in sorted(BOUNDS):
            solved = _bisect(definition_path, workdir, variable, scenario_id)
            if solved is None:
                bound = (BOUNDS[variable][1]
                         if IMPROVING_DIRECTION[variable] > 0
                         else BOUNDS[variable][0])
                insufficient_within_bounds.append({
                    "scenario_id": scenario_id,
                    "variable": variable,
                    "computed_fact": "even at the declared bound "
                                     f"{bound}, the recomputed margin stays "
                                     "below the threshold; this single "
                                     "variable cannot close the gap within "
                                     "the declared space"})
                continue
            row = {
                "scenario_id": scenario_id,
                "variable": solved["variable"],
                "derived_value": solved["derived_value"],
                "derivation": "minimum threshold-reaching value along this "
                              "one variable direction, bisected within the "
                              "frozen bounds and numerical guard; every step "
                              "re-solved through the frozen PS2->PS4->PS5 "
                              "chain; no cross-variable comparison measure "
                              "exists",
                "computed_comparison": _comparison(solved, scenario_id),
                "variant_definition": solved["definition_path"],
                "variant_definition_sha256": solved["definition_sha256"],
            }
            if variable in REALIZABLE_VARIABLES:
                row["type"] = "DERIVED_CANDIDATE"
                row["non_claims"] = ["NOT_A_SELECTION", "NOT_A_SAFETY_CLAIM",
                                     "NOT_AN_AUTHORIZATION"]
                realizable_found.append(row)
            else:
                row["type"] = "ABSTRACT_DIRECTION"
                row["hold_reason"] = "PHYSICAL_MEANS_UNSPECIFIED"
                row["non_promotable"] = True
                row["non_claims"] = [
                    "NOT_A_CANDIDATE", "NOT_A_PROPOSAL",
                    "no ballast geometry, material choice or construction "
                    "establishes this mass change; it is a computed "
                    "sensitivity direction only"]
                abstract_directions.append(row)
        candidates.extend(realizable_found)
        if not realizable_found:
            # per PS1: HOLD iff no candidate has sufficient basis
            holds.append({"type": "HOLD",
                          "scenario_id": scenario_id,
                          "reason": "NO_REALIZABLE_CANDIDATE_WITHIN_"
                                    "DECLARED_BOUNDS"})

    result = {
        "schema_version": "ps001-possibility-state-v1.3",
        "definition_sha256": sha256_file(definition_path),
        "stability_sha256": sha256_file(stability_path),
        "no_change": no_change,
        "candidates": candidates,
        "abstract_directions": abstract_directions,
        "holds": holds,
        "insufficient_within_bounds": insufficient_within_bounds,
        "information_requests": stability.get("information_requests", []),
        "comparison_rule": "computed quantities only (margins, mass, "
                           "footprint, height); no ranking exists; selection "
                           "is a human act",
        "boundaries": [
            "every value was derived by per-variable search and re-solved "
            "through the frozen chain; no value was authored",
            "candidates are realizable geometry possibilities, not "
            "proposals, selections or safety claims",
            "abstract directions are computed sensitivity results with no "
            "declared physical means; they can never become proposals in "
            "this slice",
            "all results hold inside the declared benchmark assumptions "
            "only; nothing here is real-world ground truth",
        ],
    }
    _reject_ranking(result)
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
