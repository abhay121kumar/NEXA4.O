from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import sys
from datetime import datetime
from pathlib import Path
from typing import Any

from lane_a_grounding_v04 import load_index, verify_assertions
from lane_b_inventory_v04 import verify_inventory

sys.path.insert(0, str(Path(__file__).resolve().parent / "pre-live-v0.4"))
from domain_erasure_v04 import check as domain_erasure_check, load_policy as load_domain_erasure_policy


CLAIMS = ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E")


def digest(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


def load(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict): raise RuntimeError(f"expected object: {path}")
    return value


def grader(path: Path):
    spec = importlib.util.spec_from_file_location("stage9_v04_verify_grader", path)
    if spec is None or spec.loader is None: raise RuntimeError("cannot load grader")
    value = importlib.util.module_from_spec(spec); spec.loader.exec_module(value); return value


def main() -> int:
    parser = argparse.ArgumentParser(); parser.add_argument("--project-root", type=Path, required=True); parser.add_argument("--manifest", type=Path, required=True); args = parser.parse_args()
    root = args.project_root.resolve(); manifest_path = args.manifest.resolve(); manifest_path.relative_to(root); manifest = load(manifest_path)
    failures: list[dict[str, Any]] = []; lines = []
    for row in manifest.get("files", []):
        path = root / row["path"]
        if not path.is_file(): failures.append({"path": row["path"], "reason": "UNAVAILABLE"}); continue
        payload = path.read_bytes(); observed = digest(payload)
        if len(payload) != row["bytes"] or observed != row["sha256"]: failures.append({"path": row["path"], "reason": "IDENTITY_MISMATCH"})
        lines.append(f"{row['path']}\0{len(payload)}\0{observed}\n")
    aggregate = digest("".join(lines).encode("utf-8"))
    if aggregate != manifest.get("aggregate_sha256"): failures.append({"path": "<aggregate>", "reason": "AGGREGATE_MISMATCH"})
    if not isinstance(manifest.get("aggregate_recipe"), dict): failures.append({"path": "<aggregate_recipe>", "reason": "MISSING"})
    stage9 = root / "experiments/stage9/recorded-reality"; run = stage9 / "run-v0.4"; controls = stage9 / "pre-live-v0.4"
    freeze = load(stage9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.4.json"); receipt = load(run / "RUN-START-RECEIPT-v0.4.json")
    if receipt["freeze_manifest"]["sha256"] != digest((stage9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.4.json").read_bytes()): failures.append({"path": "RUN-START-RECEIPT-v0.4.json", "reason": "FREEZE_BINDING_MISMATCH"})
    if datetime.fromisoformat(receipt["run_started_at_utc"].replace("Z", "+00:00")) <= datetime.fromisoformat(freeze["freeze_created_at_utc"].replace("Z", "+00:00")): failures.append({"path": "RUN-START-RECEIPT-v0.4.json", "reason": "FREEZE_NOT_BEFORE_RUN"})
    lane_a = load(run / "LANE-A-ASSERTIONS-v0.4.json"); lane_a_result = verify_assertions(root, lane_a, load_index(run / "work/lane-a-pages.jsonl"))
    if lane_a_result["status"] != "PASS": failures.extend(lane_a_result["failures"])
    inventory = verify_inventory(root, run / "lane-b-inventory.jsonl")
    if not inventory["inventory_complete"]: failures.append({"path": "lane-b-inventory.jsonl", "reason": "INVENTORY_INCOMPLETE"})
    evidence = load(run / "LANE-B-EVIDENCE-PACKAGE-v0.4.json"); stored = load(run / "LANE-B-GRADE-RESULT-v0.4.json"); rules = load(controls / "P5-GRADE-RULES-v0.4.json"); engine = grader(controls / "stage9_preflight.py")
    recomputed = {claim: engine.grade_claim(claim, evidence["claims"][claim]["evidence"], rules, artifact_root=root, inventory_complete=inventory["inventory_complete"]) for claim in CLAIMS}
    if recomputed != stored.get("grades"): failures.append({"path": "LANE-B-GRADE-RESULT-v0.4.json", "reason": "GRADE_RECOMPUTATION_MISMATCH"})
    erasure = domain_erasure_check(root, load_domain_erasure_policy(controls / "DOMAIN-ERASURE-POLICY-v0.4.json"))
    if erasure["status"] != "PASS":
        failures.extend({"path": row["path"], "reason": row["reason"]} for row in erasure["failures"])
    state = load(run / "RECORDED-REALITY-STATE-v0.4.json")
    if state.get("status") != "V0.4_REPAIR_RERUN_COMPLETE_STAGE9_OPEN_BRIEF_HELD" or state.get("stage9_closed") is not False or state.get("reproduction_brief_released") is not False: failures.append({"path": "RECORDED-REALITY-STATE-v0.4.json", "reason": "FAIL_CLOSED_STATUS_MISMATCH"})
    result = {"status": "PASS" if not failures else "FAIL", "manifest_files_checked": len(lines), "aggregate_sha256": aggregate, "freeze_before_run": "PASS" if not any(row.get("reason") in {"FREEZE_BINDING_MISMATCH", "FREEZE_NOT_BEFORE_RUN"} for row in failures) else "FAIL", "lane_a": lane_a_result, "lane_b_inventory": inventory, "lane_b_grades_recomputed": recomputed, "domain_erasure": erasure, "stage9_closed": False, "reproduction_brief_released": False, "failures": failures}
    print(json.dumps(result, sort_keys=True)); return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
