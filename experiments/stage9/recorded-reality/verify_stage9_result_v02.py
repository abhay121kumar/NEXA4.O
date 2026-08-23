from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any

from lane_a_grounding_v02 import load_index, verify_assertions
from lane_b_inventory_v02 import verify_inventory


CLAIM_IDS = ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E")


def sha256_bytes(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise RuntimeError(f"expected JSON object: {path}")
    return value


def load_grader(path: Path):
    spec = importlib.util.spec_from_file_location("stage9_v02_frozen_grader_verify", path)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load frozen grader")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    manifest_path = args.manifest.resolve()
    manifest_path.relative_to(root)
    manifest = load_json(manifest_path)
    failures: list[dict[str, str]] = []

    aggregate_lines = []
    for row in manifest.get("files", []):
        path = root / row["path"]
        if not path.is_file():
            failures.append({"path": row["path"], "reason": "UNAVAILABLE"})
            continue
        payload = path.read_bytes()
        observed = sha256_bytes(payload)
        if len(payload) != row["bytes"] or observed != row["sha256"]:
            failures.append({"path": row["path"], "reason": "IDENTITY_MISMATCH"})
        aggregate_lines.append(f"{row['path']}\0{len(payload)}\0{observed}\n")
    aggregate = sha256_bytes("".join(aggregate_lines).encode("utf-8"))
    if aggregate != manifest.get("aggregate_sha256"):
        failures.append({"path": "<aggregate>", "reason": "AGGREGATE_MISMATCH"})

    stage9 = root / "experiments/stage9/recorded-reality"
    run_dir = stage9 / "run-v0.2"
    controls = stage9 / "pre-live-v0.2"
    state = load_json(run_dir / "RECORDED-REALITY-STATE-v0.2.json")
    lane_a = load_json(run_dir / "LANE-A-ASSERTIONS-v0.2.json")
    lane_a_result = verify_assertions(root, lane_a, load_index(stage9 / "run-v0.1/work/lane-a-pages.jsonl"))
    if lane_a_result["status"] != "PASS":
        failures.extend({"path": "LANE-A-ASSERTIONS-v0.2.json", "reason": row["reason"]} for row in lane_a_result["failures"])

    inventory_path = run_dir / "lane-b-inventory.jsonl"
    inventory_result = verify_inventory(root, inventory_path)
    if not inventory_result["inventory_complete"]:
        failures.append({"path": "lane-b-inventory.jsonl", "reason": "INVENTORY_INCOMPLETE_OR_MISMATCHED"})
    lane_b_evidence = load_json(run_dir / "LANE-B-EVIDENCE-PACKAGE-v0.2.json")
    lane_b_result = load_json(run_dir / "LANE-B-GRADE-RESULT-v0.2.json")
    rules = load_json(controls / "P5-GRADE-RULES-v0.2.json")
    grader = load_grader(controls / "stage9_preflight.py")
    recomputed = {
        claim_id: grader.grade_claim(claim_id, lane_b_evidence["claims"][claim_id]["evidence"], rules, artifact_root=root, inventory_complete=inventory_result["inventory_complete"])
        for claim_id in CLAIM_IDS
    }
    if recomputed != lane_b_result.get("grades"):
        failures.append({"path": "LANE-B-GRADE-RESULT-v0.2.json", "reason": "GRADE_RECOMPUTATION_MISMATCH"})
    if recomputed != state.get("lane_b", {}).get("mechanically_recomputed_grades"):
        failures.append({"path": "RECORDED-REALITY-STATE-v0.2.json", "reason": "STATE_GRADE_MISMATCH"})
    if state.get("status") != "REPAIR_RERUN_COMPLETE_STAGE9_OPEN_BRIEF_NOT_RELEASED":
        failures.append({"path": "RECORDED-REALITY-STATE-v0.2.json", "reason": "STAGE9_OPEN_STATUS_MISMATCH"})

    result = {
        "status": "PASS" if not failures else "FAIL",
        "meaning": "PASS verifies bytes, exact Lane-A quotes and scan coverage, computed Lane-B inventory completeness and grade recomputation; independent semantic acceptance remains pending.",
        "manifest_files_checked": len(aggregate_lines),
        "lane_a": lane_a_result,
        "lane_b_inventory": inventory_result,
        "lane_b_grades_recomputed": recomputed,
        "aggregate_sha256": aggregate,
        "stage9_closed": False,
        "reproduction_brief_released": False,
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
