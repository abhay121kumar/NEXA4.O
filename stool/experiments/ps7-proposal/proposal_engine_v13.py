"""PS7 versioned proposal engine v1.3 (supersedes proposal_engine_v12).

v1.3: consumes the relation-admissible custody chain.

v1.2 rationale (kept):

v1.2 diffs: consumes the semantic-custody chain (article_engine_v12,
possibility state v1.2).

v1.1 rationale (kept):

Corrections driving this version (review 2026-08-31):

1. Proposals may be built ONLY from realizable candidates in the PS6 v1.1
   possibility state. An abstract direction (column_mass_scale — computed
   sensitivity with no declared physical means) is refused as a proposal
   source and re-recorded in the output as a non-promotable HOLD row.
2. Adverse-consequence claim is bounded honestly: the machine cannot omit a
   worsening among the THREE declared comparison metrics (total mass,
   footprint radius, seat height); consequences outside that frozen metric
   boundary (strength, floor pressure, cost, ergonomics, manufacturability,
   transport, joint loading, ...) remain unmodelled and are named as such.
3. Consumes definition/state v1.1 through article_engine_v11 (DERIVED custody
   and formula output units enforced fail-closed).

All v1.0 disciplines stand (A-PS7-01..05): baseline never touched; only
status "PROPOSAL"; hash must differ AND version-stripped content must differ;
every improvement figure is a computed signed delta.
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


ARTICLE = _load("article_engine_v13", HERE.parent / "ps2-article")
MATH = _load("math_kernel_v10", HERE.parent / "ps4-math")
PHYSICS = _load("physics_kernel_v10", HERE.parent / "ps5-physics")

ADVERSE_DIRECTIONS = {
    "total_mass_kg": ("increase", "heavier article"),
    "footprint_radius_m": ("increase", "larger floor footprint"),
    "seat_top_z_m": ("change", "seating height differs from the baseline"),
}
UNMODELLED_NOTE = ("adverse enumeration covers ONLY the three declared "
                   "comparison metrics; strength, floor pressure, cost, "
                   "ergonomics, manufacturability, transport, joint loading "
                   "and all other consequences are unmodelled in this slice")
METRIC_TOL = 1e-12
STATUS = "PROPOSAL"  # the only status this checkpoint may emit


class ProposalError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _solve(definition_path: Path, workdir: Path, tag: str) -> dict[str, Any]:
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
    if possibility.get("schema_version") != "ps001-possibility-state-v1.3":
        raise ProposalError("stale possibility schema: v1.3 engine requires "
                            "the v1.3 possibility state")
    workdir.mkdir(parents=True, exist_ok=True)

    before = _solve(baseline_path, workdir, "baseline")

    proposals = []
    for index, candidate in enumerate(possibility.get("candidates", []), 1):
        if candidate.get("type") != "DERIVED_CANDIDATE" \
                or candidate.get("non_promotable"):
            raise ProposalError(
                f"non-promotable row offered as a proposal source: "
                f"{candidate.get('variable')}")
        variant_path = variants_dir / candidate["variant_definition"]
        if sha256_file(variant_path) \
                != candidate["variant_definition_sha256"]:
            raise ProposalError(
                f"variant bytes differ from the PS6 record: "
                f"{candidate['variant_definition']}")
        variant = json.loads(variant_path.read_text(encoding="utf-8"))
        variant = copy.deepcopy(variant)
        variant["article_version"] = f"1.4-proposal-{index}"
        proposal_name = f"PS001-DEFINITION-1.4-proposal-{index}.json"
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
            "adverse_boundary": UNMODELLED_NOTE,
            "information_requests": after["information_requests"],
            "non_claims": ["NOT_ACCEPTED", "NOT_A_SAFETY_CLAIM",
                           "NOT_AN_AUTHORIZATION",
                           "acceptance requires a recorded human judgment "
                           "(PS3 ledger; mediated at PS9)"],
        })

    non_promotable = [
        {"type": "HOLD",
         "variable": row["variable"],
         "derived_value": row["derived_value"],
         "reason": row.get("hold_reason", "PHYSICAL_MEANS_UNSPECIFIED"),
         "basis": "computed sensitivity direction from PS6; no physical "
                  "means (ballast geometry, material, construction) is "
                  "declared, so no proposal exists for it in this slice",
         "computed_comparison": row.get("computed_comparison")}
        for row in possibility.get("abstract_directions", [])]

    result = {
        "schema_version": "ps001-proposal-state-v1.3",
        "baseline_definition_sha256": baseline_sha,
        "possibility_sha256": sha256_file(possibility_path),
        "baseline": before,
        "proposals": proposals,
        "non_promotable_directions": non_promotable,
        "boundaries": [
            "the baseline definition file is untouched; every proposal is a "
            "new versioned definition with a different hash and different "
            "content",
            "no proposal is accepted here; PROPOSAL is the only status this "
            "checkpoint can emit",
            "every improvement figure is a computed signed delta; adverse "
            "enumeration is mechanical but covers only the three declared "
            "metrics — everything else is unmodelled",
            "all results hold inside the declared benchmark assumptions "
            "only; nothing here is real-world ground truth or a safety claim",
        ],
    }
    result["result_sha256"] = hashlib.sha256(
        json.dumps(result, sort_keys=True).encode()).hexdigest().upper()
    return result
