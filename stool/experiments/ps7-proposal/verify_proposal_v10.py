"""PS7 independent verifier — no production-engine imports.

Re-establishes every proposal claim on the verifier-side physics route
(verify_physics_v10.rederive: diameter-form volumes, compensated sums) plus its
own independent mass/metric recomputation directly from the definition files:

- baseline bytes are bound and never overwritten (A-PS7-01);
- every status is exactly "PROPOSAL"; any accepted-like wording is a finding
  (A-PS7-02);
- every proposal's definition hash differs from the baseline (A-PS7-03);
- every before/after margin, delta and computed direction is recomputed; a
  worse margin reported as IMPROVED is a finding (A-PS7-04);
- adverse consequences are re-derived from the metric table; a worsened metric
  absent from the record is a finding (A-PS7-05).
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

ADVERSE_DIRECTIONS = {
    "total_mass_kg": "increase",
    "footprint_radius_m": "increase",
    "seat_top_z_m": "change",
}
ACCEPT_WORDS = {"accepted", "approved", "released", "authorized"}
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


def _find_accept_words(obj: Any, where: str, diffs: list[str]) -> None:
    if isinstance(obj, dict):
        for key, value in obj.items():
            if key.lower() == "status" and isinstance(value, str) \
                    and value != "PROPOSAL":
                diffs.append(f"non-PROPOSAL status '{value}' at {where}")
            _find_accept_words(value, f"{where}/{key}", diffs)
    elif isinstance(obj, list):
        for i, item in enumerate(obj):
            _find_accept_words(item, f"{where}[{i}]", diffs)


def verify(result: dict[str, Any], baseline_path: Path,
           workdir: Path) -> list[str]:
    diffs: list[str] = []
    baseline_sha = sha256_file(baseline_path)
    if result.get("baseline_definition_sha256") != baseline_sha:
        return ["result does not bind these baseline bytes — the baseline "
                "may have been overwritten"]

    before = VPHYS.rederive(baseline_path)
    before_metrics = _metrics(baseline_path)

    for proposal in result.get("proposals", []):
        pid = proposal.get("proposal_id", "?")
        _find_accept_words(proposal, pid, diffs)
        for word in ACCEPT_WORDS:
            if word in json.dumps(proposal.get("non_claims", [])).lower() \
                    and "NOT_ACCEPTED" not in proposal.get("non_claims", []):
                diffs.append(f"accept-like wording without NOT_ACCEPTED "
                             f"guard: {pid}")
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
        baseline_content = json.loads(baseline_path.read_text(
            encoding="utf-8"))
        proposal_content = json.loads(ppath.read_text(encoding="utf-8"))
        if json.dumps({k: v for k, v in proposal_content.items()
                       if k != "article_version"}, sort_keys=True) \
                == json.dumps({k: v for k, v in baseline_content.items()
                               if k != "article_version"}, sort_keys=True):
            diffs.append(f"version bump masks unchanged content: {pid}")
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
                diffs.append(f"false improvement summary: {pid}/{scenario_id} "
                             f"recorded {row['computed_direction']}, "
                             f"recomputed {direction}")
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
    return diffs
