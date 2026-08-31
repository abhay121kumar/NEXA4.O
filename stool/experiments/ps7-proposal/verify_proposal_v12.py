"""PS7 independent verifier v1.2 — no production-engine imports.

v1.2: unchanged checks, applied to the v1.2 chain artifacts.

All v1.0 checks (A-PS7-01..05) plus the review-2026-08-31 rules:

- a proposal derived from an abstract variable (column_mass_scale) is a
  finding: only realizable geometry variables may be proposed;
- formula custody scan over every proposal definition (DERIVED custody,
  closed formula vocabulary, formula output units — the Proposal-2 forgery
  shape is a finding);
- every abstract direction present in the bound possibility state must appear
  in non_promotable_directions (a dropped hold is a finding).
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import math
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


VPHYS = _load("verify_physics_v10", HERE.parent / "ps5-physics")

REALIZABLE_VARIABLES = {"base_radius_m", "seat_height_m"}
ADVERSE_DIRECTIONS = {
    "total_mass_kg": "increase",
    "footprint_radius_m": "increase",
    "seat_top_z_m": "change",
}
CONTRACT_FORMULAS = {"F-VOL-CYL", "F-MASS", "F-TOTAL-MASS", "F-COM",
                     "F-TIP-MARGIN", "F-SLIDE-CHECK", "F-STABILITY-VERDICT",
                     "F-STACK-Z", "F-EQ"}  # contract v1.1 vocabulary
FORMULA_OUTPUT_UNITS = {"F-VOL-CYL": "m^3", "F-MASS": "kg",
                        "F-TOTAL-MASS": "kg", "F-COM": "m",
                        "F-TIP-MARGIN": "N*m",
                        "F-STACK-Z": "m", "F-EQ": "m"}
REL_TOL = 1e-9
METRIC_TOL = 1e-12


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _close(a: float, b: float) -> bool:
    return abs(a - b) <= max(1e-12, REL_TOL * max(abs(a), abs(b)))


def _metrics(definition_path: Path) -> dict[str, float]:
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    total = 0.0
    for name in sorted(definition["components"]):
        component = definition["components"][name]
        r = float(component["radius"]["value"])
        h = float(component["height"]["value"])
        rho = float(definition["materials"][component["material"]]
                    ["density"]["value"])
        total += rho * (math.pi / 4.0) * (2 * r) * (2 * r) * h
    return {
        "total_mass_kg": total,
        "footprint_radius_m":
            float(definition["support_boundary"]["radius"]["value"]),
        "seat_top_z_m":
            float(definition["declared_stack_check"]["seat_top_z"]["value"]),
    }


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
                diffs.append(f"formula output-unit violation at {where}")
        if obj.get("status") == "DERIVED" and (
                not obj.get("formula_id") or not obj.get("operand_ids")):
            diffs.append(f"DERIVED without custody at {where}")
        for key, value in obj.items():
            _scan_formula_custody(value, f"{where}/{key}", diffs)
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _scan_formula_custody(item, f"{where}[{i}]", diffs)


def verify(result: dict[str, Any], baseline_path: Path,
           possibility_path: Path, workdir: Path) -> list[str]:
    diffs: list[str] = []
    baseline_sha = sha256_file(baseline_path)
    if result.get("baseline_definition_sha256") != baseline_sha:
        return ["result does not bind these baseline bytes — the baseline "
                "may have been overwritten"]
    if result.get("possibility_sha256") != sha256_file(possibility_path):
        return ["result does not bind these possibility bytes"]
    possibility = json.loads(possibility_path.read_text(encoding="utf-8"))

    before = VPHYS.rederive(baseline_path)
    before_metrics = _metrics(baseline_path)

    for proposal in result.get("proposals", []):
        pid = proposal.get("proposal_id", "?")
        if proposal.get("status") != "PROPOSAL":
            diffs.append(f"non-PROPOSAL status "
                         f"'{proposal.get('status')}' at {pid}")
        variable = proposal.get("derived_from_candidate", {}).get("variable")
        if variable not in REALIZABLE_VARIABLES:
            diffs.append(f"proposal from non-realizable variable "
                         f"'{variable}': {pid}")
        ppath = workdir / proposal["proposal_definition"]
        if not ppath.exists():
            diffs.append(f"proposal definition missing: {pid}")
            continue
        psha = sha256_file(ppath)
        if psha != proposal["proposal_definition_sha256"]:
            diffs.append(f"proposal bytes differ from the recorded hash: "
                         f"{pid}")
            continue
        if psha == baseline_sha:
            diffs.append(f"unchanged hash after a geometry change: {pid}")
        proposal_content = json.loads(ppath.read_text(encoding="utf-8"))
        baseline_content = json.loads(baseline_path.read_text(
            encoding="utf-8"))
        if json.dumps({k: v for k, v in proposal_content.items()
                       if k != "article_version"}, sort_keys=True) \
                == json.dumps({k: v for k, v in baseline_content.items()
                               if k != "article_version"}, sort_keys=True):
            diffs.append(f"version bump masks unchanged content: {pid}")
        _scan_formula_custody(proposal_content, f"proposal:{pid}", diffs)
        try:
            after = VPHYS.rederive(ppath)
            after_metrics = _metrics(ppath)
        except (KeyError, TypeError, ValueError) as exc:
            diffs.append(f"independent rederivation failed: {pid}: {exc!r}")
            continue

        margins = proposal["before_after"]["margins"]
        if set(margins) != set(before):
            diffs.append(f"scenario sets differ: {pid}")
        for scenario_id, row in margins.items():
            if scenario_id not in before or scenario_id not in after:
                continue
            b, a = before[scenario_id]["margin"], after[scenario_id]["margin"]
            if not _close(row["before_nm"], b):
                diffs.append(f"before-margin differs: {pid}/{scenario_id}")
            if not _close(row["after_nm"], a):
                diffs.append(f"after-margin differs: {pid}/{scenario_id}")
            if not _close(row["delta_nm"], a - b):
                diffs.append(f"delta differs: {pid}/{scenario_id}")
            direction = ("IMPROVED" if a - b > METRIC_TOL else
                         "WORSENED" if b - a > METRIC_TOL else "UNCHANGED")
            if row["computed_direction"] != direction:
                diffs.append(f"false improvement summary: {pid}/{scenario_id}")
            if row["verdict_before"] != before[scenario_id]["verdict"] \
                    or row["verdict_after"] != after[scenario_id]["verdict"]:
                diffs.append(f"verdict pair differs: {pid}/{scenario_id}")

        recorded_metrics = proposal["before_after"]["metrics_after"]
        for metric, value in after_metrics.items():
            if metric in recorded_metrics \
                    and not _close(recorded_metrics[metric], value):
                diffs.append(f"after-metric differs: {pid}/{metric}")

        recorded_adverse = {row["metric"]
                            for row in proposal.get("adverse_consequences",
                                                    [])}
        for metric, direction in ADVERSE_DIRECTIONS.items():
            b, a = before_metrics[metric], after_metrics[metric]
            worsened = (a - b > METRIC_TOL if direction == "increase"
                        else abs(a - b) > METRIC_TOL)
            if worsened and metric not in recorded_adverse:
                diffs.append(f"adverse consequence omitted: {pid}/{metric}")
            if not worsened and metric in recorded_adverse:
                diffs.append(f"adverse consequence invented: {pid}/{metric}")

    # every abstract direction must surface as a non-promotable hold
    abstract = {row["variable"]
                for row in possibility.get("abstract_directions", [])}
    recorded_holds = {row["variable"]
                      for row in result.get("non_promotable_directions", [])}
    for variable in abstract - recorded_holds:
        diffs.append(f"abstract direction dropped from proposal record: "
                     f"{variable}")
    proposed_variables = {p.get("derived_from_candidate", {}).get("variable")
                          for p in result.get("proposals", [])}
    for variable in abstract & proposed_variables:
        diffs.append(f"abstract direction proposed: {variable}")
    return diffs
