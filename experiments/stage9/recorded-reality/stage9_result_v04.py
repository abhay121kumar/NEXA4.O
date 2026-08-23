from __future__ import annotations

import argparse
import csv
import hashlib
import importlib.util
import json
import subprocess
import sys
from datetime import datetime
from pathlib import Path
from typing import Any

from lane_a_grounding_v04 import load_index, verify_assertions
from lane_b_inventory_v04 import verify_inventory


CLAIMS = ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E")
SOURCES = ("S01", "S02", "S05", "S06", "S07", "S08", "S09", "S10")
RECIPE = {"algorithm": "SHA-256", "file_order": "files array order", "line_encoding": "UTF-8", "line_format": "path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF", "aggregate": "SHA-256 of concatenated line bytes"}


def canonical(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise RuntimeError(f"expected JSON object: {path}")
    return value


def module(path: Path):
    spec = importlib.util.spec_from_file_location("stage9_v04_frozen_grader", path)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load frozen grader")
    value = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(value)
    return value


def execute(root: Path, command: list[str]) -> dict[str, Any]:
    completed = subprocess.run(command, cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return {"exit_code": completed.returncode, "stdout": completed.stdout.strip(), "stderr": completed.stderr.strip()}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--manifest-output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    output = args.output.resolve()
    manifest_output = args.manifest_output.resolve()
    output.relative_to(root); manifest_output.relative_to(root)
    stage9 = root / "experiments/stage9/recorded-reality"
    run_dir = stage9 / "run-v0.4"
    controls = stage9 / "pre-live-v0.4"
    freeze_path = stage9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.4.json"
    receipt_path = run_dir / "RUN-START-RECEIPT-v0.4.json"
    rules_path = controls / "P5-GRADE-RULES-v0.4.json"
    grader_path = controls / "stage9_preflight.py"
    lane_a_path = run_dir / "LANE-A-ASSERTIONS-v0.4.json"
    index_path = run_dir / "work/lane-a-pages.jsonl"
    inventory_path = run_dir / "lane-b-inventory.jsonl"
    evidence_path = run_dir / "LANE-B-EVIDENCE-PACKAGE-v0.4.json"
    grades_path = run_dir / "LANE-B-GRADE-RESULT-v0.4.json"
    c2_path = root / "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv"

    freeze_check = execute(root, [sys.executable, "-B", str(controls / "verify_freeze.py"), "--manifest", str(freeze_path), "--project-root", str(root)])
    if freeze_check["exit_code"] or json.loads(freeze_check["stdout"])["status"] != "PASS":
        raise RuntimeError("frozen v0.4 controls failed identity verification")
    freeze = load(freeze_path); receipt = load(receipt_path)
    if receipt["freeze_manifest"]["sha256"] != digest(freeze_path):
        raise RuntimeError("run receipt does not bind current freeze")
    frozen_at = datetime.fromisoformat(freeze["freeze_created_at_utc"].replace("Z", "+00:00"))
    started_at = datetime.fromisoformat(receipt["run_started_at_utc"].replace("Z", "+00:00"))
    if started_at <= frozen_at or receipt.get("ordering_check") != "PASS":
        raise RuntimeError("freeze-before-run ordering failed")

    with c2_path.open("r", encoding="utf-8-sig", newline="") as stream:
        c2 = {row["source_id"]: row for row in csv.DictReader(stream)}
    admissions = []
    for source_id in SOURCES:
        row = c2[source_id]; path = root / row["relative_path"]; payload = path.read_bytes()
        observed = hashlib.sha256(payload).hexdigest().upper()
        passed = len(payload) == int(row["bytes"]) and observed == row["sha256"]
        admissions.append({"source_id": source_id, "path": row["relative_path"], "bytes": len(payload), "sha256": observed, "identity_check": "PASS" if passed else "FAIL"})
    if any(row["identity_check"] != "PASS" for row in admissions):
        raise RuntimeError("source identity failure")

    lane_a = load(lane_a_path)
    lane_a_check = verify_assertions(root, lane_a, load_index(index_path))
    if lane_a_check["status"] != "PASS":
        raise RuntimeError(f"Lane A grounding failed: {lane_a_check['failures']}")
    inventory = verify_inventory(root, inventory_path)
    if not inventory["inventory_complete"]:
        raise RuntimeError(f"Lane B inventory failed: {inventory}")
    evidence = load(evidence_path); stored = load(grades_path); rules = load(rules_path); grader = module(grader_path)
    recomputed = {claim: grader.grade_claim(claim, evidence["claims"][claim]["evidence"], rules, artifact_root=root, inventory_complete=inventory["inventory_complete"]) for claim in CLAIMS}
    if recomputed != stored.get("grades") or any(value.get("status") == "RED" for value in recomputed.values()):
        raise RuntimeError("Lane B grade recomputation failed")

    erasure_module = module(controls / "domain_erasure_v04.py")
    erasure = erasure_module.check(root, erasure_module.load_policy(controls / "DOMAIN-ERASURE-POLICY-v0.4.json"))
    if erasure["status"] != "PASS":
        raise RuntimeError(f"domain-erasure gate failed: {erasure['failures']}")

    status_counts: dict[str, int] = {}
    for assertion in lane_a["assertions"]:
        status_counts[assertion["status"]] = status_counts.get(assertion["status"], 0) + 1
    grade_counts: dict[str, int] = {}
    for value in recomputed.values():
        grade_counts[value["grade"]] = grade_counts.get(value["grade"], 0) + 1
    state = {
        "schema_version": "stage9-recorded-reality-state-v0.4",
        "status": "V0.4_REPAIR_RERUN_COMPLETE_STAGE9_OPEN_BRIEF_HELD",
        "vision_boundary": "HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY; Herschel/SPIRE records are bounded evidence about reality, not NEXA architecture",
        "freeze_before_run": {"status": "PASS", "freeze_created_at_utc": freeze["freeze_created_at_utc"], "run_started_at_utc": receipt["run_started_at_utc"], "freeze_manifest_sha256": digest(freeze_path), "run_start_receipt_sha256": digest(receipt_path)},
        "held_history": {"v0.1": "invalidated", "v0.2": "held after reproduced R1-R3 defects", "v0.3": "held after reproduced located-outcome, bounded-hold and predicate-coverage defects", "semantic_results_promoted_without_v0.4_checks": False},
        "lane_a": {"source_admission_log": admissions, "assertion_artifact": {"path": lane_a_path.relative_to(root).as_posix(), "sha256": digest(lane_a_path)}, "assertion_count": len(lane_a["assertions"]), "status_counts": status_counts, "grounding_verification": lane_a_check, "assertions": lane_a["assertions"], "semantic_review": "PENDING_INDEPENDENT_REPRODUCTION"},
        "lane_b": {"inventory": {"path": inventory_path.relative_to(root).as_posix(), "sha256": digest(inventory_path), "verification": inventory}, "evidence_package": {"path": evidence_path.relative_to(root).as_posix(), "sha256": digest(evidence_path)}, "stored_grade_result": {"path": grades_path.relative_to(root).as_posix(), "sha256": digest(grades_path)}, "mechanically_recomputed_grades": recomputed, "grade_counts": grade_counts, "acceptance_independent_reproduction": "PENDING"},
        "domain_erasure_check": erasure,
        "promotion": {"promotion_authorized": False},
        "stage9_closed": False,
        "stage10_authorized": False,
        "reproduction_brief_released": False,
    }
    output.parent.mkdir(parents=True, exist_ok=True); output.write_bytes(canonical(state))
    manifest_files = [freeze_path, receipt_path, c2_path, lane_a_path, index_path, run_dir / "work/renders/S09-page-02.png", inventory_path, evidence_path, grades_path, controls / "DOMAIN-ERASURE-POLICY-v0.4.json", output] + [root / c2[source]["relative_path"] for source in SOURCES]
    entries = []
    for path in manifest_files:
        payload = path.read_bytes(); entries.append({"path": path.relative_to(root).as_posix(), "bytes": len(payload), "sha256": hashlib.sha256(payload).hexdigest().upper()})
    lines = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in entries).encode("utf-8")
    manifest = {"schema_version": "stage9-run-manifest-v0.4", "status": state["status"], "aggregate_recipe": RECIPE, "files": entries, "file_count": len(entries), "total_bytes": sum(row["bytes"] for row in entries), "aggregate_sha256": hashlib.sha256(lines).hexdigest().upper()}
    manifest_output.write_bytes(canonical(manifest))
    print(json.dumps({"status": state["status"], "lane_a": lane_a_check, "lane_b_grades": recomputed, "state_sha256": digest(output), "manifest_sha256": digest(manifest_output)}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
