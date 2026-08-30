"""Integration rehearsals IR-A, IR-B and IR-C (universal contract file).

Replays the complete bounded chain from the live Stage 8 expression to the Stage 16
direction using only already-produced artifacts: verifies each artifact's identity,
resolves every cross-stage trace in both directions where required, and recomputes the
gap results, evidence grades and direction from the frozen inputs, comparing them to
the stored values. Adds no ontology, no requirement and no new capability.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8"))


def module(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(m)
    return m


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    failures: list[dict[str, str]] = []

    purpose = load(root / "experiments/stage8/purpose-formation/runs/S8-PF-20260819-001-purpose-state.json")
    reality = load(root / "experiments/stage9/recorded-reality-run-2/run-v1.0/RUN2-ASSERTIONS-v1.0.json")
    capability = load(root / "experiments/stage9/recorded-reality/run-v0.6/LANE-B-TOKEN-PRESENTATION-v0.6.json")
    contract = load(root / "experiments/stage10/gap/GAP-CONTRACT-v1.0.json")
    gap_state = load(root / "experiments/stage10/gap/run-v1.0/GAP-STATE-v1.0.json")
    run_dir = root / "experiments/stage11-16/run-v1.1"
    possibilities = load(run_dir / "STAGE11-POSSIBILITIES-v1.0.json")
    constraints = load(run_dir / "STAGE12-CONSTRAINTS-v1.0.json")
    consequences = load(run_dir / "STAGE13-CONSEQUENCES-v1.0.json")
    evidence = load(run_dir / "STAGE14-EVIDENCE-EVALUATION-v1.0.json")
    authority = load(run_dir / "STAGE15-AUTHORITY-v1.0.json")
    direction = load(run_dir / "STAGE16-DIRECTION-v1.0.json")

    # IR-A: expression -> purpose -> recorded reality -> gap state
    ir_a: dict[str, Any] = {"checks": 0}
    if purpose["original_expression"] != "i want to make engine of":
        failures.append({"ir": "A", "reason": "ORIGINAL_EXPRESSION_NOT_PRESERVED"})
    ir_a["checks"] += 1
    for name, ref in contract["inputs"].items():
        if sha256_file(root / ref["path"]) != ref["sha256"]:
            failures.append({"ir": "A", "reason": f"INPUT_IDENTITY_DRIFT:{name}"})
        ir_a["checks"] += 1
    gap_engine = module(root / "experiments/stage10/gap/gap_engine_v10.py", "gap_engine_ir")
    recomputed_gap = gap_engine.run(contract, reality, capability)
    if recomputed_gap["results"] != gap_state["results"]:
        failures.append({"ir": "A", "reason": "GAP_RECOMPUTATION_MISMATCH"})
    ir_a["checks"] += 1
    assertion_ids = {a["assertion_id"] for a in reality["assertions"]}
    for dim_id, row in gap_state["results"].items():
        for aid in row["trace"].get("reality_assertions", []):
            if aid not in assertion_ids:
                failures.append({"ir": "A", "reason": f"GAP_TRACE_UNRESOLVED:{dim_id}:{aid}"})
            ir_a["checks"] += 1

    # IR-B: gap -> possibilities -> constraints -> consequences
    ir_b: dict[str, Any] = {"checks": 0}
    chain = module(root / "experiments/stage11-16/chain_engine_v10.py", "chain_engine_ir")
    gap_dims = set(gap_state["results"])
    assertions = {a["assertion_id"]: a for a in reality["assertions"]}
    for name, result in [
        ("possibilities", chain.validate_possibilities(possibilities, gap_dims, set(assertions))),
        ("constraints", chain.validate_constraints(constraints, set(assertions), set(capability["revised_entries"]))),
        ("consequences", chain.validate_consequences(consequences,
            {p["possibility_id"] for p in possibilities["possibilities"]},
            {c["constraint_id"] for c in constraints["constraints"]})),
        ("authority", chain.validate_authority(authority)),
    ]:
        failures.extend({"ir": "B", "reason": f"{name}:{row['reason']}", "item": row.get("item", "")} for row in result)
        ir_b["checks"] += 1
    open_gaps = {d for d, row in gap_state["results"].items() if row["outcome"].startswith("GAP")}
    covered = {d for p in possibilities["possibilities"] for d in p["addresses_gap_dimensions"]}
    for dim in sorted(open_gaps - covered):
        failures.append({"ir": "B", "reason": f"OPEN_GAP_WITHOUT_ANY_POSSIBILITY:{dim}"})
    ir_b["checks"] += 1

    # IR-C: complete bounded path from purpose to accountable direction or HOLD
    ir_c: dict[str, Any] = {"checks": 0}
    recomputed_grades = chain.compute_evidence_grades(possibilities, assertions)
    if recomputed_grades != evidence["grades"]:
        failures.append({"ir": "C", "reason": "EVIDENCE_GRADE_RECOMPUTATION_MISMATCH"})
    ir_c["checks"] += 1
    recomputed_direction = chain.determine_direction(possibilities, consequences, authority, recomputed_grades)
    stored_direction = {k: v for k, v in direction.items() if k in recomputed_direction}
    if recomputed_direction != stored_direction:
        failures.append({"ir": "C", "reason": "DIRECTION_RECOMPUTATION_MISMATCH"})
    ir_c["checks"] += 1
    if direction["direction"] == "HOLD":
        for pid, gates in direction["owner_choices"].items():
            if not gates:
                failures.append({"ir": "C", "reason": f"HOLD_ROUTE_WITHOUT_NAMED_GATE:{pid}"})
            ir_c["checks"] += 1

    result = {
        "status": "PASS" if not failures else "FAIL",
        "IR-A": {**ir_a, "connects": "expression -> purpose -> recorded reality -> gap state"},
        "IR-B": {**ir_b, "connects": "gap -> possibilities -> constraints -> consequences"},
        "IR-C": {**ir_c, "connects": "complete bounded path from purpose to accountable direction or HOLD"},
        "direction": direction["direction"],
        "failures": failures,
    }
    print(json.dumps(result, indent=1, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
