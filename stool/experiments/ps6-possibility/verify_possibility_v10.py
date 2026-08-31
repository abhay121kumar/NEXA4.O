"""PS6 independent verifier — no production-engine imports.

Shares no result-producing code with possibility_engine_v10: it re-derives each
candidate's physics through the PS5 *verifier* route (verify_physics_v10:
diameter-form volumes, compensated torque sums), applied to the variant
definition files the engine emitted. For every recorded row it re-establishes:

- hash bindings (baseline definition, stability state, each variant file);
- bounds membership of every derived value (A-PS6-01/04);
- the variant changed ONLY what its declared variable changes (structural
  diff against the baseline definition);
- the recomputed margin matches the recorded margin and reaches the frozen
  threshold, and is least-change (not grossly over-provisioned) (A-PS6-02);
- absence of any ranking/selection key (A-PS6-03);
- a NO_CHANGE row exists for every satisfied baseline scenario (A-PS6-05);
- each insufficient_within_bounds claim is true at the recomputed bound;
- information requests are carried forward verbatim from the stability state.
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
IMPROVING_DIRECTION = {"base_radius_m": +1, "seat_height_m": -1,
                       "column_mass_scale": +1}
FORBIDDEN_KEYS = {"rank", "ranking", "score", "weight", "priority",
                  "preferred", "best", "selected"}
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


def _structural_diff(baseline: dict, variant: dict,
                     path: str = "") -> list[str]:
    """Paths where the two definitions differ (values compared exactly)."""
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
    "column_mass_scale": ("materials.column_variant",
                          "components.column.material", "article_version"),
}


def _margin_for(definition_path: Path, scenario_id: str) -> float:
    return VPHYS.rederive(definition_path)[scenario_id]["margin"]


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(1e-12, REL_TOL * max(abs(a), abs(b)))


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

    # A-PS6-05: a NO_CHANGE row for every satisfied baseline scenario
    satisfied = {s["scenario_id"] for s in stability["scenarios"]
                 if s["verdict"] == "BOUNDED_SCENARIO_SATISFIED"}
    no_change_ids = {r["scenario_id"] for r in possibility.get("no_change", [])}
    for scenario_id in satisfied - no_change_ids:
        diffs.append(f"no-change row suppressed for satisfied scenario "
                     f"{scenario_id}")
    for scenario_id in no_change_ids - satisfied:
        diffs.append(f"no-change row invented for unsatisfied scenario "
                     f"{scenario_id}")

    # information requests carried forward verbatim
    if possibility.get("information_requests") \
            != stability.get("information_requests", []):
        diffs.append("information requests not carried forward verbatim")

    # each candidate: bounds, structural diff, recomputation, least-change
    for candidate in possibility.get("candidates", []):
        cid = f"{candidate['scenario_id']}/{candidate['variable']}"
        variable = candidate["variable"]
        value = candidate["derived_value"]
        if variable not in BOUNDS:
            diffs.append(f"undeclared variable: {cid}")
            continue
        low, high = BOUNDS[variable]
        if not (low - 1e-12 <= value <= high + 1e-12):
            diffs.append(f"derived value escapes declared bounds: {cid}")
        vpath = workdir / candidate["variant_definition"]
        if not vpath.exists():
            diffs.append(f"variant definition missing: {cid}")
            continue
        if sha256_file(vpath) != candidate["variant_definition_sha256"]:
            diffs.append(f"variant definition bytes differ from the recorded "
                         f"hash: {cid}")
            continue
        variant = json.loads(vpath.read_text(encoding="utf-8"))
        changed = _structural_diff(baseline, variant)
        allowed = ALLOWED_CHANGE_PREFIXES[variable]
        for change in changed:
            path = change.lstrip("+-~")
            if not any(path.startswith(prefix) for prefix in allowed):
                diffs.append(f"variant changed an undeclared field "
                             f"'{change}': {cid}")
        try:
            margin = _margin_for(vpath, candidate["scenario_id"])
        except (KeyError, TypeError, ValueError) as exc:
            diffs.append(f"independent rederivation failed for {cid}: {exc!r}")
            continue
        recorded = candidate["computed_comparison"]["margin_nm"]
        if not _close(margin, recorded):
            diffs.append(f"copied/unsupported answer: recomputed margin "
                         f"{margin} differs from recorded {recorded}: {cid}")
        if margin < THRESHOLD - THRESHOLD_EPS:
            diffs.append(f"candidate does not reach the frozen threshold: "
                         f"{cid}")
        if margin > THRESHOLD + LEAST_CHANGE_SLACK:
            diffs.append(f"candidate is not least-change (margin {margin} "
                         f"exceeds threshold+slack): {cid}")

    # each insufficiency claim must be true at the recomputed bound
    for row in possibility.get("insufficient_within_bounds", []):
        variable = row["variable"]
        bound = (BOUNDS[variable][1] if IMPROVING_DIRECTION[variable] > 0
                 else BOUNDS[variable][0])
        probe = workdir / f"variant-probe-{variable}.json"
        if not probe.exists():
            diffs.append(f"insufficiency claim has no probe artifact: "
                         f"{variable}")
            continue
        margin = VPHYS.rederive(probe)[row["scenario_id"]]["margin"]
        if margin >= THRESHOLD:
            diffs.append(f"insufficiency claim is false: {variable} at its "
                         f"bound (recorded as {bound}) reaches margin "
                         f"{margin}")

    # HOLD honesty: failing scenarios need candidates or holds
    failing = {s["scenario_id"] for s in stability["scenarios"]
               if s["verdict"] != "BOUNDED_SCENARIO_SATISFIED"}
    covered = ({c["scenario_id"] for c in possibility.get("candidates", [])}
               | {h["scenario_id"] for h in possibility.get("holds", [])})
    for scenario_id in failing - covered:
        diffs.append(f"failing scenario silently dropped: {scenario_id}")
    return diffs
