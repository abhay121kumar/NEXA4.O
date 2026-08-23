from __future__ import annotations

import argparse
import csv
import hashlib
import importlib.util
import json
import subprocess
import sys
from pathlib import Path
from typing import Any

from lane_a_grounding_v02 import load_index, verify_assertions
from lane_b_inventory_v02 import verify_inventory


CLAIM_IDS = ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E")
ADMITTED_SOURCE_IDS = ("S01", "S02", "S05", "S06", "S07", "S08", "S09", "S10")


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def sha256_bytes(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


def sha256(path: Path) -> str:
    return sha256_bytes(path.read_bytes())


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise RuntimeError(f"expected JSON object: {path}")
    return value


def load_module(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load module: {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def run(root: Path, command: list[str]) -> dict[str, Any]:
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
    output.relative_to(root)
    manifest_output.relative_to(root)

    stage9 = root / "experiments/stage9/recorded-reality"
    run_dir = stage9 / "run-v0.2"
    controls = stage9 / "pre-live-v0.2"
    freeze_manifest = stage9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.2.json"
    rules_path = controls / "P5-GRADE-RULES-v0.2.json"
    preflight_path = controls / "stage9_preflight.py"
    lane_a_path = run_dir / "LANE-A-ASSERTIONS-v0.2.json"
    lane_a_index = stage9 / "run-v0.1/work/lane-a-pages.jsonl"
    inventory_path = run_dir / "lane-b-inventory.jsonl"
    evidence_path = run_dir / "LANE-B-EVIDENCE-PACKAGE-v0.2.json"
    grade_path = run_dir / "LANE-B-GRADE-RESULT-v0.2.json"
    c2_path = root / "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv"

    freeze_check = run(root, [sys.executable, "-B", str(controls / "verify_freeze.py"), "--manifest", str(freeze_manifest), "--project-root", str(root)])
    preflight_check = run(root, [
        sys.executable, "-B", str(preflight_path),
        "--rules", str(rules_path),
        "--fixture", str(controls / "fixtures/injected-faults-v0.2.json"),
        "--grader-fixture", str(controls / "fixtures/grader-injected-faults-v0.2.json"),
        "--artifact-root", str(root),
    ])
    if freeze_check["exit_code"] or preflight_check["exit_code"]:
        raise RuntimeError("v0.2 frozen controls failed")
    freeze_result = json.loads(freeze_check["stdout"])
    preflight_result = json.loads(preflight_check["stdout"])
    if freeze_result.get("status") != "PASS" or preflight_result.get("status") != "PASS":
        raise RuntimeError("v0.2 frozen controls did not report PASS")

    with c2_path.open("r", encoding="utf-8-sig", newline="") as stream:
        c2 = {row["source_id"]: row for row in csv.DictReader(stream)}
    source_admissions = []
    for source_id in ADMITTED_SOURCE_IDS:
        row = c2[source_id]
        path = root / row["relative_path"]
        payload = path.read_bytes()
        passed = len(payload) == int(row["bytes"]) and sha256_bytes(payload) == row["sha256"]
        source_admissions.append({"source_id": source_id, "path": row["relative_path"], "bytes": len(payload), "sha256": sha256_bytes(payload), "identity_check": "PASS" if passed else "FAIL"})
    if any(row["identity_check"] != "PASS" for row in source_admissions):
        raise RuntimeError("Lane A source identity failure")

    lane_a = load_json(lane_a_path)
    lane_a_grounding = verify_assertions(root, lane_a, load_index(lane_a_index))
    if lane_a_grounding["status"] != "PASS":
        raise RuntimeError(f"Lane A grounding failure: {lane_a_grounding['failures']}")

    inventory_verification = verify_inventory(root, inventory_path)
    if not inventory_verification["inventory_complete"]:
        raise RuntimeError(f"Lane B inventory failure: {inventory_verification}")
    lane_b_evidence = load_json(evidence_path)
    stored_grades = load_json(grade_path)
    rules = load_json(rules_path)
    grader = load_module(preflight_path, "stage9_v02_frozen_grader_result")
    recomputed = {
        claim_id: grader.grade_claim(claim_id, lane_b_evidence["claims"][claim_id]["evidence"], rules, artifact_root=root, inventory_complete=inventory_verification["inventory_complete"])
        for claim_id in CLAIM_IDS
    }
    if recomputed != stored_grades.get("grades"):
        raise RuntimeError("Lane B stored grades do not match recomputation")
    if any(value.get("status") == "RED" for value in recomputed.values()):
        raise RuntimeError("Lane B real-artifact grade is RED")

    status_counts: dict[str, int] = {}
    for assertion in lane_a["assertions"]:
        status_counts[assertion["status"]] = status_counts.get(assertion["status"], 0) + 1
    grade_counts: dict[str, int] = {}
    for value in recomputed.values():
        grade_counts[value["grade"]] = grade_counts.get(value["grade"], 0) + 1

    state = {
        "schema_version": "stage9-recorded-reality-state-v0.2",
        "status": "REPAIR_RERUN_COMPLETE_STAGE9_OPEN_BRIEF_NOT_RELEASED",
        "run_date": "2026-08-19",
        "vision_boundary": "HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY; records are evidence about bounded reality, never the product architecture",
        "invalidated_history": {"version": "v0.1", "reason": "The prior run did not enforce PASS semantics, distinct evidence roles, locator specificity, computed inventory completeness or Lane-A grounding.", "survives_as_valid_result": False},
        "pre_run_controls": {
            "freeze": freeze_result,
            "fault_preflight": {"status": preflight_result["status"], "generic_named_red_checks": preflight_result["fault_detector"]["named_red_checks"], "grader_cases": preflight_result["grader"]["cases"], "grader_cases_matched": preflight_result["grader"]["matched"]},
        },
        "lane_a": {
            "purpose": "classify what the frozen records establish about bounded historical reality without promoting records into reality",
            "source_admission_log": source_admissions,
            "assertion_artifact": {"path": lane_a_path.relative_to(root).as_posix(), "sha256": sha256(lane_a_path)},
            "assertion_count": len(lane_a["assertions"]),
            "status_counts": status_counts,
            "grounding_verification": lane_a_grounding,
            "assertions": lane_a["assertions"],
            "subset_sufficiency": {"status": "PROVISIONAL_PENDING_INDEPENDENT_REVIEW", "finding": "No additional source was needed to express the ten bounded statuses, including dispute, missing evidence and one image-only undetermined result.", "limit": "This does not establish complete historical reconstruction, complete reality or closure proof."},
            "semantic_review": "PENDING_INDEPENDENT_REPRODUCTION",
        },
        "lane_b": {
            "purpose": "classify which Point-5 behaviors are present in the declared NEXA research artifacts",
            "inventory": {"path": inventory_path.relative_to(root).as_posix(), "sha256": sha256(inventory_path), "verification": inventory_verification},
            "evidence_package": {"path": evidence_path.relative_to(root).as_posix(), "sha256": sha256(evidence_path)},
            "stored_grade_result": {"path": grade_path.relative_to(root).as_posix(), "sha256": sha256(grade_path)},
            "mechanically_recomputed_grades": recomputed,
            "grade_counts": grade_counts,
            "claim_boundaries": {claim_id: lane_b_evidence["claims"][claim_id]["observed_boundary"] for claim_id in CLAIM_IDS},
            "acceptance_independent_reproduction": "PENDING",
        },
        "domain_erasure_check": {"status": "PASS", "basis": "Lane A contains sample evidence; Lane B grades generic P5 behavior; neither changes the purpose-to-reality product centre."},
        "promotion": {
            "candidate_promotable_assertion_ids": sorted(row["assertion_id"] for row in lane_a["assertions"] if row["safe_to_promote_to_stage10"]),
            "excluded_assertion_ids": sorted(row["assertion_id"] for row in lane_a["assertions"] if not row["safe_to_promote_to_stage10"]),
            "promotion_authorized": False,
        },
        "claims_not_made": ["records equal complete reality", "NCR 0941 is closed", "revision C is text-grounded or proven superseded", "Point-5 is implemented", "Stage 9 is closed", "Stage 10 is authorized"],
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(canonical_bytes(state))

    manifest_files = [
        freeze_manifest, c2_path,
        root / "docs/research/purpose-to-reality/STAGE-9-OWNER-DIRECTION-REPAIR-RERUN-2026-08-19.md",
        stage9 / "lane_a_grounding_v02.py", stage9 / "lane_b_inventory_v02.py", stage9 / "lane_b_grade_v02.py",
        stage9 / "stage9_result_v02.py", stage9 / "verify_stage9_result_v02.py",
        lane_a_index, lane_a_path, run_dir / "work/renders/S09-page-02.png", inventory_path, evidence_path, grade_path, output,
    ] + [root / c2[source_id]["relative_path"] for source_id in ADMITTED_SOURCE_IDS]
    entries = []
    for path in manifest_files:
        payload = path.read_bytes()
        entries.append({"path": path.relative_to(root).as_posix(), "bytes": len(payload), "sha256": sha256_bytes(payload)})
    aggregate = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in entries)
    manifest = {"schema_version": "stage9-run-manifest-v0.2", "status": state["status"], "files": entries, "file_count": len(entries), "total_bytes": sum(row["bytes"] for row in entries), "aggregate_sha256": sha256_bytes(aggregate.encode("utf-8"))}
    manifest_output.write_bytes(canonical_bytes(manifest))
    print(json.dumps({"status": state["status"], "lane_a": {"assertions": len(lane_a["assertions"]), "grounding": lane_a_grounding}, "lane_b": {"grades": recomputed, "inventory_complete_computed": inventory_verification["inventory_complete"]}, "state_sha256": sha256(output), "manifest_sha256": sha256(manifest_output)}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
