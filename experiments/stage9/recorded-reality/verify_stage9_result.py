from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any


def sha256_bytes(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


def sha256(path: Path) -> str:
    return sha256_bytes(path.read_bytes())


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise RuntimeError(f"expected JSON object: {path}")
    return value


def load_module(path: Path):
    spec = importlib.util.spec_from_file_location("stage9_frozen_preflight_verify", path)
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
    aggregate_lines: list[str] = []
    for row in manifest.get("files", []):
        path = root / row["path"]
        try:
            payload = path.read_bytes()
            observed = sha256_bytes(payload)
        except OSError as exc:
            failures.append({"path": row["path"], "reason": f"UNAVAILABLE: {exc}"})
            continue
        if len(payload) != row["bytes"] or observed != row["sha256"]:
            failures.append({"path": row["path"], "reason": "IDENTITY_MISMATCH"})
        aggregate_lines.append(f"{row['path']}\0{len(payload)}\0{observed}\n")
    aggregate = sha256_bytes("".join(aggregate_lines).encode("utf-8"))
    if aggregate != manifest.get("aggregate_sha256"):
        failures.append({"path": "<aggregate>", "reason": "AGGREGATE_MISMATCH"})

    run_dir = root / "experiments/stage9/recorded-reality/run-v0.1"
    frozen_dir = root / "experiments/stage9/recorded-reality/pre-live-v0.1"
    state = load_json(run_dir / "RECORDED-REALITY-STATE-v0.1.json")
    lane_a = load_json(run_dir / "LANE-A-ASSERTIONS-v0.1.json")
    lane_b_evidence = load_json(run_dir / "LANE-B-EVIDENCE-PACKAGE-v0.1.json")
    lane_b_result = load_json(run_dir / "LANE-B-GRADE-RESULT-v0.1.json")
    rules = load_json(frozen_dir / "P5-GRADE-RULES-v0.1.json")
    grader = load_module(frozen_dir / "stage9_preflight.py")

    for assertion in lane_a.get("assertions", []):
        for evidence in assertion.get("evidence", []):
            path = root / evidence["path"]
            if not path.is_file() or sha256(path) != evidence["sha256"]:
                failures.append({"path": evidence["path"], "reason": f"LANE_A_BINDING_FAILURE:{assertion['assertion_id']}"})

    recomputed: dict[str, Any] = {}
    for claim_id in ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E"):
        recomputed[claim_id] = grader.grade_claim(
            claim_id,
            lane_b_evidence["claims"][claim_id]["evidence"],
            rules,
            artifact_root=root,
            inventory_complete=True,
        )
    if recomputed != lane_b_result.get("grades"):
        failures.append({"path": "LANE-B-GRADE-RESULT-v0.1.json", "reason": "GRADE_RECOMPUTATION_MISMATCH"})
    if recomputed != state.get("lane_b", {}).get("mechanically_recomputed_grades"):
        failures.append({"path": "RECORDED-REALITY-STATE-v0.1.json", "reason": "STATE_GRADE_MISMATCH"})
    if state.get("domain_erasure_check", {}).get("status") != "PASS":
        failures.append({"path": "RECORDED-REALITY-STATE-v0.1.json", "reason": "DOMAIN_ERASURE_NOT_PASS"})

    result = {
        "status": "PASS" if not failures else "FAIL",
        "manifest_files_checked": len(aggregate_lines),
        "lane_a_assertions_checked": len(lane_a.get("assertions", [])),
        "lane_b_grades_recomputed": len(recomputed),
        "aggregate_sha256": aggregate,
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
