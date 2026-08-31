"""PS6 independent verifier v1.2 — no production-engine imports.

v1.2 adds: a scenario-level HOLD whose reason has no PS1 basis is a
finding (HOLD is emitted iff no candidate has sufficient basis).

Everything the v1.0 verifier established, plus the review-2026-08-31 rules:

- a candidate may only be a REALIZABLE geometry variable (base_radius_m,
  seat_height_m); an abstract variable (column_mass_scale) in `candidates`
  is a finding;
- every abstract_directions row must carry HOLD(PHYSICAL_MEANS_UNSPECIFIED)
  and non_promotable, and its margin must recompute exactly;
- formula custody scan over every variant definition: a formula_id may only
  appear on a DERIVED value, must belong to the contract's closed formula
  vocabulary, and the value's unit must equal the formula's output unit
  (the Proposal-2 forgery shape: a kg/m^3 density claiming F-MASS);
- everything else as v1.0: hash bindings, bounds, structural diff against the
  baseline, recomputed margin equality, threshold with epsilon, per-variable
  least-change slack, NO_CHANGE completeness, insufficiency claims,
  information requests carried verbatim, no ranking keys.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
THRESHOLD = 5.0
BOUNDS = {"base_radius_m": (0.15, 0.35),
          "seat_height_m": (0.55, 0.85),
          "column_mass_scale": (0.5, 2.0)}
REALIZABLE_VARIABLES = {"base_radius_m", "seat_height_m"}
ABSTRACT_VARIABLES = {"column_mass_scale"}
IMPROVING_DIRECTION = {"base_radius_m": +1, "seat_height_m": -1,
                       "column_mass_scale": +1}
FORBIDDEN_KEYS = {"rank", "ranking", "score", "weight", "priority",
                  "preferred", "best", "selected"}
CONTRACT_FORMULAS = {"F-VOL-CYL", "F-MASS", "F-TOTAL-MASS", "F-COM",
                     "F-TIP-MARGIN", "F-SLIDE-CHECK", "F-STABILITY-VERDICT",
                     "F-STACK-Z", "F-EQ"}  # contract v1.1 vocabulary
FORMULA_OUTPUT_UNITS = {"F-VOL-CYL": "m^3", "F-MASS": "kg",
                        "F-TOTAL-MASS": "kg", "F-COM": "m",
                        "F-TIP-MARGIN": "N*m",
                        "F-STACK-Z": "m", "F-EQ": "m"}
REL_TOL = 1e-9
LEAST_CHANGE_SLACK = 1e-3  # N*m above threshold allowed at bisection close
THRESHOLD_EPS = 1e-7  # route-difference allowance at the threshold itself


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


# verifier-side physics route only (never the production kernels)
VPHYS = _load("verify_physics_v10", HERE.parent / "ps5-physics")


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _find_ranking(obj: Any, where: str, diffs: list[str]) -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() in FORBIDDEN_KEYS:
                diffs.append(f"ranking/selection key '{key}' at {where}")
            _find_ranking(value, f"{where}/{key}", diffs)
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _find_ranking(item, f"{where}[{i}]", diffs)


def _scan_formula_custody(obj: Any, where: str, diffs: list[str]) -> None:
    if isinstance(obj, dict):
        if "formula_id" in obj:
            fid = obj["formula_id"]
            if obj.get("status") != "DERIVED":
                diffs.append(f"formula custody on non-DERIVED value at "
                             f"{where}")
            if fid not in CONTRACT_FORMULAS:
                diffs.append(f"unknown formula '{fid}' at {where}")
            expected = FORMULA_OUTPUT_UNITS.get(fid)
            if expected and obj.get("unit") != expected:
                diffs.append(f"formula output-unit violation at {where}: "
                             f"{fid} produces '{expected}', value is "
                             f"'{obj.get('unit')}'")
        if obj.get("status") == "DERIVED" and (
                not obj.get("formula_id") or not obj.get("operand_ids")):
            diffs.append(f"DERIVED without custody at {where}")
        for key, value in obj.items():
            _scan_formula_custody(value, f"{where}/{key}", diffs)
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _scan_formula_custody(item, f"{where}[{i}]", diffs)


def _structural_diff(baseline: dict, variant: dict,
                     path: str = "") -> list[str]:
    diffs = []
    keys = set(baseline) | set(variant)
    for key in sorted(keys):
        sub = f"{path}.{key}" if path else key
        if key not in baseline:
            diffs.append(f"+{sub}")
        elif key not in variant:
            diffs.append(f"-{sub}")
        else:
            a, b = baseline[key], variant[key]
            if isinstance(a, dict) and isinstance(b, dict):
                diffs.extend(_structural_diff(a, b, sub))
            elif isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
                for i, (x, y) in enumerate(zip(a, b)):
                    if isinstance(x, dict) and isinstance(y, dict):
                        diffs.extend(_structural_diff(x, y, f"{sub}[{i}]"))
                    elif x != y:
                        diffs.append(f"~{sub}[{i}]")
            elif a != b:
                diffs.append(f"~{sub}")
    return diffs


ALLOWED_CHANGE_PREFIXES = {
    "base_radius_m": ("components.base.radius.value",
                      "support_boundary.radius.value", "article_version"),
    "seat_height_m": ("components.column.height.value",
                      "components.seat.base_z.value",
                      "declared_stack_check.seat_top_z.value",
                      "scenarios[0].person_height_z.value",
                      "scenarios[0].force_height_z.value",
                      "scenarios[1].person_height_z.value",
                      "scenarios[1].force_height_z.value",
                      "article_version"),
    "column_mass_scale": ("materials.column_probe",
                          "components.column.material", "article_version"),
}


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(1e-12, REL_TOL * max(abs(a), abs(b)))


def _check_solved_row(row: dict[str, Any], baseline: dict, workdir: Path,
                      baseline_sha: str, diffs: list[str]) -> None:
    """Shared physics/bounds/diff/custody checks for candidate and abstract
    rows."""
    cid = f"{row['scenario_id']}/{row['variable']}"
    variable = row["variable"]
    value = row["derived_value"]
    if variable not in BOUNDS:
        diffs.append(f"undeclared variable: {cid}")
        return
    low, high = BOUNDS[variable]
    if not (low - 1e-12 <= value <= high + 1e-12):
        diffs.append(f"derived value escapes declared bounds: {cid}")
    vpath = workdir / row["variant_definition"]
    if not vpath.exists():
        diffs.append(f"variant definition missing: {cid}")
        return
    if sha256_file(vpath) != row["variant_definition_sha256"]:
        diffs.append(f"variant definition bytes differ from the recorded "
                     f"hash: {cid}")
        return
    variant = json.loads(vpath.read_text(encoding="utf-8"))
    _scan_formula_custody(variant, f"variant:{cid}", diffs)
    changed = _structural_diff(baseline, variant)
    allowed = ALLOWED_CHANGE_PREFIXES[variable]
    for change in changed:
        path = change.lstrip("+-~")
        if not any(path.startswith(prefix) for prefix in allowed):
            diffs.append(f"variant changed an undeclared field "
                         f"'{change}': {cid}")
    try:
        margin = VPHYS.rederive(vpath)[row["scenario_id"]]["margin"]
    except (KeyError, TypeError, ValueError) as exc:
        diffs.append(f"independent rederivation failed for {cid}: {exc!r}")
        return
    recorded = row["computed_comparison"]["margin_nm"]
    if not _close(margin, recorded):
        diffs.append(f"copied/unsupported answer: recomputed margin "
                     f"{margin} differs from recorded {recorded}: {cid}")
    if margin < THRESHOLD - THRESHOLD_EPS:
        diffs.append(f"row does not reach the frozen threshold: {cid}")
    if margin > THRESHOLD + LEAST_CHANGE_SLACK:
        diffs.append(f"row is not per-variable least-change (margin {margin} "
                     f"exceeds threshold+slack): {cid}")


def verify(possibility: dict[str, Any], definition_path: Path,
           stability_path: Path, workdir: Path) -> list[str]:
    diffs: list[str] = []
    if possibility.get("definition_sha256") != sha256_file(definition_path):
        return ["possibility state does not bind these definition bytes"]
    if possibility.get("stability_sha256") != sha256_file(stability_path):
        return ["possibility state does not bind these stability bytes"]
    stability = json.loads(stability_path.read_text(encoding="utf-8"))
    baseline = json.loads(definition_path.read_text(encoding="utf-8"))

    _find_ranking(possibility, "", diffs)

    satisfied = {s["scenario_id"] for s in stability["scenarios"]
                 if s["verdict"] == "BOUNDED_SCENARIO_SATISFIED"}
    no_change_ids = {r["scenario_id"] for r in possibility.get("no_change", [])}
    for scenario_id in satisfied - no_change_ids:
        diffs.append(f"no-change row suppressed for satisfied scenario "
                     f"{scenario_id}")
    for scenario_id in no_change_ids - satisfied:
        diffs.append(f"no-change row invented for unsatisfied scenario "
                     f"{scenario_id}")

    if possibility.get("information_requests") \
            != stability.get("information_requests", []):
        diffs.append("information requests not carried forward verbatim")

    baseline_sha = sha256_file(definition_path)
    for candidate in possibility.get("candidates", []):
        if candidate["variable"] in ABSTRACT_VARIABLES:
            diffs.append(f"abstract variable promoted to candidate: "
                         f"{candidate['scenario_id']}/{candidate['variable']}")
        _check_solved_row(candidate, baseline, workdir, baseline_sha, diffs)

    for row in possibility.get("abstract_directions", []):
        cid = f"{row['scenario_id']}/{row['variable']}"
        if row["variable"] not in ABSTRACT_VARIABLES:
            diffs.append(f"realizable variable demoted to abstract: {cid}")
        if row.get("hold_reason") != "PHYSICAL_MEANS_UNSPECIFIED":
            diffs.append(f"abstract direction lacks "
                         f"PHYSICAL_MEANS_UNSPECIFIED hold: {cid}")
        if row.get("non_promotable") is not True:
            diffs.append(f"abstract direction not marked non-promotable: "
                         f"{cid}")
        _check_solved_row(row, baseline, workdir, baseline_sha, diffs)

    for row in possibility.get("insufficient_within_bounds", []):
        variable = row["variable"]
        probe = workdir / f"variant-probe-{variable}.json"
        if not probe.exists():
            diffs.append(f"insufficiency claim has no probe artifact: "
                         f"{variable}")
            continue
        margin = VPHYS.rederive(probe)[row["scenario_id"]]["margin"]
        if margin >= THRESHOLD:
            diffs.append(f"insufficiency claim is false: {variable} at its "
                         f"bound reaches margin {margin}")

    allowed_hold_reasons = {"NO_REALIZABLE_CANDIDATE_WITHIN_DECLARED_"
                            "BOUNDS"}
    by_scenario_candidates = {}
    for c in possibility.get("candidates", []):
        by_scenario_candidates.setdefault(c["scenario_id"], []).append(c)
    for hold in possibility.get("holds", []):
        if hold.get("reason") not in allowed_hold_reasons:
            diffs.append(f"HOLD without contract basis: {hold.get('reason')}")
        elif by_scenario_candidates.get(hold.get("scenario_id")):
            diffs.append(f"HOLD emitted although a sufficient candidate "
                         f"exists: {hold.get('scenario_id')}")

    failing = {s["scenario_id"] for s in stability["scenarios"]
               if s["verdict"] != "BOUNDED_SCENARIO_SATISFIED"}
    covered = ({c["scenario_id"] for c in possibility.get("candidates", [])}
               | {h["scenario_id"] for h in possibility.get("holds", [])})
    for scenario_id in failing - covered:
        diffs.append(f"failing scenario silently dropped: {scenario_id}")
    return diffs
