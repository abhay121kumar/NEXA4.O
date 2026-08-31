"""PS7 versioned proposal engine (production side).

Turns each PS6-derived candidate into a PROPOSAL record with computed
before/after consequences. Discipline per the frozen contract:

- A-PS7-01: the baseline definition is never touched — a proposal is a NEW
  versioned definition file (article_version 1.1-proposal-N) in the run
  directory, and the engine refuses to write over the baseline path;
- A-PS7-02: every proposal's status is the closed vocabulary word "PROPOSAL";
  no accepted state exists here at all — acceptance is a PS3-ledger human
  judgment act that PS9 will mediate;
- A-PS7-03: the proposal definition's bytes MUST hash differently from the
  baseline; an unchanged hash after a geometry change is refused;
- A-PS7-04: every improvement statement is a computed signed delta (margin
  after minus before), recomputed through the frozen PS2->PS4->PS5 chain —
  never a written summary;
- A-PS7-05: adverse consequences are enumerated mechanically from a declared
  metric table (mass increase, footprint increase, seat-height change); the
  record cannot omit one because the list is produced by comparison, not
  authorship.
"""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any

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

# declared adverse-direction table: how each computed metric can worsen
ADVERSE_DIRECTIONS = {
    "total_mass_kg": ("increase", "heavier article"),
    "footprint_radius_m": ("increase", "larger floor footprint"),
    "seat_top_z_m": ("change", "seating height differs from the baseline"),
}
METRIC_TOL = 1e-12
STATUS = "PROPOSAL"  # the only status this checkpoint may emit


class ProposalError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _solve(definition_path: Path, workdir: Path, tag: str) -> dict[str, Any]:
    """Full-chain solve for one definition file; returns computed metrics."""
    state = ARTICLE.emit_state(definition_path)
    spath = workdir / f"{tag}-state.json"
    spath.write_text(json.dumps(state, indent=1), encoding="utf-8")
    mass_properties = MATH.compute(definition_path, spath)
    mpath = workdir / f"{tag}-mass.json"
    mpath.write_text(json.dumps(mass_properties, indent=1), encoding="utf-8")
    stability = PHYSICS.compute(definition_path, spath, mpath)
    definition = json.loads(definition_path.read_text(encoding="utf-8"))
    return {
        "metrics": {
            "total_mass_kg": mass_properties["total_mass"]["value"],
            "footprint_radius_m":
                definition["support_boundary"]["radius"]["value"],
            "seat_top_z_m":
                definition["declared_stack_check"]["seat_top_z"]["value"],
            "assembly_com_z_m": mass_properties["assembly_com"]["value"][2],
        },
        "scenarios": {s["scenario_id"]: {
            "margin_nm": s["stability_margin"]["value"],
            "verdict": s["verdict"],
            "sliding": s["sliding_check"]["result"]}
            for s in stability["scenarios"]},
        "information_requests": stability["information_requests"],
    }


def propose(baseline_path: Path, possibility_path: Path, variants_dir: Path,
            workdir: Path) -> dict[str, Any]:
    baseline_sha = sha256_file(baseline_path)
    possibility = json.loads(possibility_path.read_text(encoding="utf-8"))
    if possibility.get("definition_sha256") != baseline_sha:
        raise ProposalError("possibility state does not bind this baseline")
    workdir.mkdir(parents=True, exist_ok=True)

    before = _solve(baseline_path, workdir, "baseline")

    proposals = []
    for index, candidate in enumerate(possibility.get("candidates", []), 1):
        variant_path = variants_dir / candidate["variant_definition"]
        if sha256_file(variant_path) \
                != candidate["variant_definition_sha256"]:
            raise ProposalError(
                f"variant bytes differ from the PS6 record: "
                f"{candidate['variant_definition']}")
        variant = json.loads(variant_path.read_text(encoding="utf-8"))
        variant = copy.deepcopy(variant)
        variant["article_version"] = f"1.1-proposal-{index}"
        proposal_name = f"PS001-DEFINITION-1.1-proposal-{index}.json"
        proposal_path = workdir / proposal_name
        if proposal_path.resolve() == baseline_path.resolve():
            raise ProposalError("baseline overwrite refused")
        proposal_path.write_text(json.dumps(variant, indent=1),
                                 encoding="utf-8")
        proposal_sha = sha256_file(proposal_path)
        if proposal_sha == baseline_sha:
            raise ProposalError(
                "unchanged hash after a geometry change: the proposal bytes "
                "equal the baseline bytes")
        # a version bump must not mask unchanged content: compare with the
        # version field stripped — an identical article is not a proposal
        baseline_content = json.loads(baseline_path.read_text(
            encoding="utf-8"))
        stripped_a = {k: v for k, v in variant.items()
                      if k != "article_version"}
        stripped_b = {k: v for k, v in baseline_content.items()
                      if k != "article_version"}
        if json.dumps(stripped_a, sort_keys=True) \
                == json.dumps(stripped_b, sort_keys=True):
            raise ProposalError(
                "version bump without a change: the proposal content equals "
                "the baseline content")

        after = _solve(proposal_path, workdir, f"proposal-{index}")

        margin_deltas = {}
        for scenario_id in sorted(before["scenarios"]):
            b = before["scenarios"][scenario_id]["margin_nm"]
            a = after["scenarios"][scenario_id]["margin_nm"]
            margin_deltas[scenario_id] = {
                "before_nm": b, "after_nm": a, "delta_nm": a - b,
                "verdict_before": before["scenarios"][scenario_id]["verdict"],
                "verdict_after": after["scenarios"][scenario_id]["verdict"],
                "computed_direction": ("IMPROVED" if a - b > METRIC_TOL else
                                       "WORSENED" if b - a > METRIC_TOL else
                                       "UNCHANGED")}

        adverse = []
        for metric, (direction, meaning) in sorted(ADVERSE_DIRECTIONS.items()):
            b = before["metrics"][metric]
            a = after["metrics"][metric]
            worsened = (a - b > METRIC_TOL if direction == "increase"
                        else abs(a - b) > METRIC_TOL)
            if worsened:
                adverse.append({"metric": metric, "before": b, "after": a,
                                "delta": a - b, "meaning": meaning})

        proposals.append({
            "proposal_id": f"PS001-PROPOSAL-{index}",
            "status": STATUS,
            "derived_from_candidate": {
                "variable": candidate["variable"],
                "derived_value": candidate["derived_value"],
                "scenario_id": candidate["scenario_id"]},
            "proposal_definition": proposal_name,
            "proposal_definition_sha256": proposal_sha,
            "baseline_definition_sha256": baseline_sha,
            "before_after": {
                "margins": margin_deltas,
                "metrics_before": before["metrics"],
                "metrics_after": after["metrics"]},
            "adverse_consequences": adverse,
            "information_requests": after["information_requests"],
            "non_claims": ["NOT_ACCEPTED", "NOT_A_SAFETY_CLAIM",
                           "NOT_AN_AUTHORIZATION",
                           "acceptance requires a recorded human judgment "
                           "(PS3 ledger; mediated at PS9)"],
        })

    result = {
        "schema_version": "ps001-proposal-state-v1.0",
        "baseline_definition_sha256": baseline_sha,
        "possibility_sha256": sha256_file(possibility_path),
        "baseline": before,
        "proposals": proposals,
        "boundaries": [
            "the baseline definition file is untouched; every proposal is a "
            "new versioned definition with a different hash",
            "no proposal is accepted here; PROPOSAL is the only status this "
            "checkpoint can emit",
            "every improvement figure is a computed signed delta, and every "
            "adverse consequence is enumerated mechanically",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
