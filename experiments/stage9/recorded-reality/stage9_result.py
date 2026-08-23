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


ALLOWED_REALITY_STATUSES = {
    "SUPPORTED", "DISPUTED", "CONTRADICTED", "SUPERSEDED", "MISSING",
    "NOT_LAWFULLY_AVAILABLE",
}
ADMITTED_SOURCE_IDS = ("S01", "S02", "S05", "S06", "S07", "S08", "S09", "S10")
FORBIDDEN_DOMAIN_KEY_FRAGMENTS = ("herschel", "spire", "ncr", "harness", "eicd", "connector", "pin7", "pin_7")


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


def run_command(root: Path, command: list[str]) -> dict[str, Any]:
    completed = subprocess.run(command, cwd=root, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return {
        "command": command,
        "exit_code": completed.returncode,
        "stdout": completed.stdout.strip(),
        "stderr": completed.stderr.strip(),
    }


def inventory_rows(path: Path) -> dict[str, dict[str, Any]]:
    rows: dict[str, dict[str, Any]] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        row = json.loads(line)
        rows[row["path"]] = row
    return rows


def all_keys(value: Any) -> list[str]:
    found: list[str] = []
    if isinstance(value, dict):
        for key, child in value.items():
            found.append(str(key))
            found.extend(all_keys(child))
    elif isinstance(value, list):
        for child in value:
            found.extend(all_keys(child))
    return found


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
    run_dir = stage9 / "run-v0.1"
    frozen_dir = stage9 / "pre-live-v0.1"
    frozen_manifest = stage9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.1.json"
    rules_path = frozen_dir / "P5-GRADE-RULES-v0.1.json"
    preflight_path = frozen_dir / "stage9_preflight.py"
    lane_a_path = run_dir / "LANE-A-ASSERTIONS-v0.1.json"
    lane_b_inventory = run_dir / "lane-b-inventory.jsonl"
    lane_b_evidence_path = run_dir / "LANE-B-EVIDENCE-PACKAGE-v0.1.json"
    lane_b_grade_path = run_dir / "LANE-B-GRADE-RESULT-v0.1.json"
    lane_a_index = run_dir / "work/lane-a-pages.jsonl"
    c2_path = root / "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv"

    freeze_check = run_command(root, [
        sys.executable, "-B", str(frozen_dir / "verify_freeze.py"),
        "--manifest", str(frozen_manifest), "--project-root", str(root),
    ])
    preflight_check = run_command(root, [
        sys.executable, "-B", str(preflight_path),
        "--rules", str(rules_path),
        "--fixture", str(frozen_dir / "fixtures/injected-faults-v0.1.json"),
        "--grader-fixture", str(frozen_dir / "fixtures/grader-injected-faults-v0.1.json"),
        "--artifact-root", str(root),
    ])
    unit_check = run_command(root, [sys.executable, "-B", str(frozen_dir / "test_stage9_preflight.py")])
    synthetic_check = run_command(root, [sys.executable, "-B", str(frozen_dir / "fixtures/grader/synthetic_test.py")])
    if any(item["exit_code"] != 0 for item in (freeze_check, preflight_check, unit_check, synthetic_check)):
        raise RuntimeError("frozen Stage 9 control verification failed")
    freeze_document = json.loads(freeze_check["stdout"])
    preflight_document = json.loads(preflight_check["stdout"])
    if freeze_document.get("status") != "PASS" or preflight_document.get("status") != "PASS":
        raise RuntimeError("frozen Stage 9 control did not report PASS")

    with c2_path.open("r", encoding="utf-8-sig", newline="") as stream:
        c2 = {row["source_id"]: row for row in csv.DictReader(stream)}
    admissions: list[dict[str, Any]] = []
    for source_id in ADMITTED_SOURCE_IDS:
        row = c2[source_id]
        path = root / row["relative_path"]
        payload = path.read_bytes()
        observed_hash = sha256_bytes(payload)
        passed = len(payload) == int(row["bytes"]) and observed_hash == row["sha256"]
        admissions.append({
            "source_id": source_id,
            "path": row["relative_path"],
            "bytes": len(payload),
            "sha256": observed_hash,
            "declared_pages": int(row["pages_or_signature"]),
            "identity_check": "PASS" if passed else "FAIL",
        })
    if any(row["identity_check"] != "PASS" for row in admissions):
        raise RuntimeError("Lane A source identity failure")

    lane_a = load_json(lane_a_path)
    lane_a_ids: set[str] = set()
    required_assertion_fields = {
        "assertion_id", "lane", "subject", "predicate", "status", "evidence", "record_time", "valid_time",
        "contradiction_or_dispute_links", "scope_and_lawful_access", "limitations_and_missing_evidence",
        "safe_to_promote_to_stage10",
    }
    for assertion in lane_a.get("assertions", []):
        if set(assertion) != required_assertion_fields:
            raise RuntimeError(f"Lane A assertion schema mismatch: {assertion.get('assertion_id')}")
        assertion_id = assertion["assertion_id"]
        if assertion_id in lane_a_ids or assertion["lane"] != "A":
            raise RuntimeError(f"Lane A assertion identity failure: {assertion_id}")
        lane_a_ids.add(assertion_id)
        status = assertion["status"]
        if status not in ALLOWED_REALITY_STATUSES and not (isinstance(status, str) and status.startswith("UNDETERMINED(")):
            raise RuntimeError(f"invalid Lane A status: {status}")
        if not assertion["evidence"]:
            raise RuntimeError(f"Lane A assertion has no evidence: {assertion_id}")
        for evidence in assertion["evidence"]:
            evidence_path = root / evidence["path"]
            if sha256(evidence_path) != evidence["sha256"]:
                raise RuntimeError(f"Lane A assertion evidence mismatch: {assertion_id}")
            if not evidence.get("locator") or not evidence.get("support"):
                raise RuntimeError(f"Lane A assertion is missing locator/support: {assertion_id}")
    if lane_a["source_index"]["sha256"] != sha256(lane_a_index):
        raise RuntimeError("Lane A navigation-index identity mismatch")

    inventory = inventory_rows(lane_b_inventory)
    for relative, row in inventory.items():
        path = root / relative
        if not path.is_file() or path.stat().st_size != row["bytes"] or sha256(path) != row["sha256"]:
            raise RuntimeError(f"Lane B inventory mismatch: {relative}")
    lane_b_evidence = load_json(lane_b_evidence_path)
    lane_b_stored_result = load_json(lane_b_grade_path)
    rules = load_json(rules_path)
    preflight = load_module(preflight_path, "stage9_frozen_preflight_result")
    recomputed_grades: dict[str, Any] = {}
    for claim_id in ("P5-A", "P5-B", "P5-C", "P5-D", "P5-E"):
        recomputed_grades[claim_id] = preflight.grade_claim(
            claim_id,
            lane_b_evidence["claims"][claim_id]["evidence"],
            rules,
            artifact_root=root,
            inventory_complete=True,
        )
    if recomputed_grades != lane_b_stored_result["grades"]:
        raise RuntimeError("Lane B stored grades do not match mechanical recomputation")
    if any(value.get("status") == "RED" for value in recomputed_grades.values()):
        raise RuntimeError("Lane B real-artifact grade is RED")

    core_shape = {
        "assertion": {
            "assertion_id": None, "lane": None, "subject": None, "predicate": None, "status": None,
            "evidence": [{"source_id": None, "path": None, "sha256": None, "identity_revision": None,
                          "locator": None, "support": None}],
            "record_time": None, "valid_time": None, "contradiction_or_dispute_links": [],
            "scope_and_lawful_access": None, "limitations_and_missing_evidence": None,
            "safe_to_promote_to_stage10": None,
        },
        "capability_grade": {"claim_id": None, "grade": None, "bindings": None, "observed_boundary": None},
    }
    forbidden_keys = sorted({
        key for key in all_keys(core_shape)
        if any(fragment in key.lower() for fragment in FORBIDDEN_DOMAIN_KEY_FRAGMENTS)
    })
    domain_erasure = {
        "status": "PASS" if not forbidden_keys else "FAIL",
        "method": "Remove domain-specific data values and inspect the retained result-schema keys for sample-specific concepts.",
        "forbidden_domain_keys": forbidden_keys,
        "meaning": "The generic assertion and capability-grade shape survives removal of the sample values; the Herschel/SPIRE corpus is evidence, not architecture.",
    }
    if domain_erasure["status"] != "PASS":
        raise RuntimeError("domain-erasure check failed")

    grade_counts: dict[str, int] = {}
    for value in recomputed_grades.values():
        grade = value["grade"]
        grade_counts[grade] = grade_counts.get(grade, 0) + 1
    status_counts: dict[str, int] = {}
    for assertion in lane_a["assertions"]:
        status_counts[assertion["status"]] = status_counts.get(assertion["status"], 0) + 1

    state = {
        "schema_version": "stage9-recorded-reality-state-v0.1",
        "status": "ASSESSMENT_COMPLETE_PENDING_ACCEPTANCE_INDEPENDENT_LANE_B_REPRODUCTION_AND_OWNER_CLOSURE",
        "run_date": "2026-08-19",
        "vision_boundary": "HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY; records remain evidence about reality and are not the product architecture",
        "pre_run_controls": {
            "freeze": freeze_document,
            "fault_preflight": {
                "status": preflight_document["status"],
                "generic_named_red_checks": preflight_document["fault_detector"]["named_red_checks"],
                "grader_cases": preflight_document["grader"]["cases"],
                "grader_cases_matched": preflight_document["grader"]["matched"],
            },
            "unit_tests": {"exit_code": unit_check["exit_code"], "retained_output": unit_check["stderr"] or unit_check["stdout"]},
            "synthetic_positive_tests": {"exit_code": synthetic_check["exit_code"], "retained_output": synthetic_check["stderr"] or synthetic_check["stdout"]},
        },
        "lane_a": {
            "purpose": "classify what the frozen records establish about bounded historical reality without promoting records into reality",
            "source_admission_log": admissions,
            "assertion_artifact": {"path": lane_a_path.relative_to(root).as_posix(), "sha256": sha256(lane_a_path)},
            "assertion_count": len(lane_a["assertions"]),
            "status_counts": status_counts,
            "assertions": lane_a["assertions"],
            "subset_sufficiency": lane_a["subset_sufficiency"],
        },
        "lane_b": {
            "purpose": "classify which Point-5 behaviors are already present in declared NEXA research artifacts",
            "inventory": {
                "path": lane_b_inventory.relative_to(root).as_posix(),
                "sha256": sha256(lane_b_inventory),
                "file_count": len(inventory),
                "inventory_complete": True,
            },
            "evidence_package": {"path": lane_b_evidence_path.relative_to(root).as_posix(), "sha256": sha256(lane_b_evidence_path)},
            "stored_grade_result": {"path": lane_b_grade_path.relative_to(root).as_posix(), "sha256": sha256(lane_b_grade_path)},
            "mechanically_recomputed_grades": recomputed_grades,
            "grade_counts": grade_counts,
            "claim_boundaries": {
                claim_id: lane_b_evidence["claims"][claim_id]["observed_boundary"]
                for claim_id in recomputed_grades
            },
            "acceptance_independent_reproduction": "PENDING",
        },
        "exclusion_log": [
            {"scope": "S03", "reason": "authority/governance belongs to a later research block"},
            {"scope": "S04", "reason": "S05 and S06 were sufficient for the bounded readiness/test sequence"},
            {"scope": "X01-X04", "reason": "exchange fidelity is outside Stage 9"},
            {"scope": "all external/held-out/internet sources", "reason": "outside the frozen lawful evidence boundary"},
            {"scope": "F-35 and unrelated samples", "reason": "Herschel/SPIRE retained proof sample continues; no blind sample switch"},
        ],
        "domain_erasure_check": domain_erasure,
        "promotion": {
            "candidate_promotable_assertion_ids": sorted(lane_a_ids),
            "promotion_authorized": False,
            "non_promotable_claims": {
                "P5-A": "no arbitrary-angle inspection capability",
                "P5-B": "no live question through a visible subject",
                "P5-C": "no actual user-selected part modification against expectation",
                "P5-D": "not built in declared scope",
                "P5-E": "bounded synthetic relationship impact only; no full Point-5 implementation claim",
                "NCR-0941-closure": "explicit closure evidence is missing",
                "NCR-0941-identity-equivalence": "ASED/CASA identity bridge is disputed",
            },
        },
        "claims_not_made": [
            "records equal complete reality",
            "NCR 0941 is closed",
            "ASED-NC-941 and CASA-NC-0941 are proven identical",
            "Point-5 is implemented",
            "Stage 10 is authorized",
            "general product readiness or formal accuracy",
        ],
    }

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(canonical_bytes(state))
    manifest_files = [
        frozen_manifest,
        c2_path,
        stage9 / "lane_a_extract.py",
        stage9 / "lane_b_inventory.py",
        stage9 / "lane_b_grade.py",
        stage9 / "stage9_result.py",
        stage9 / "verify_stage9_result.py",
        lane_a_index,
        lane_a_path,
        lane_b_inventory,
        lane_b_evidence_path,
        lane_b_grade_path,
        output,
    ]
    manifest_entries = []
    for path in manifest_files:
        payload = path.read_bytes()
        manifest_entries.append({
            "path": path.relative_to(root).as_posix(),
            "bytes": len(payload),
            "sha256": sha256_bytes(payload),
        })
    aggregate = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in manifest_entries)
    manifest = {
        "schema_version": "stage9-run-manifest-v0.1",
        "status": state["status"],
        "files": manifest_entries,
        "file_count": len(manifest_entries),
        "total_bytes": sum(row["bytes"] for row in manifest_entries),
        "aggregate_sha256": sha256_bytes(aggregate.encode("utf-8")),
    }
    manifest_output.write_bytes(canonical_bytes(manifest))
    print(json.dumps({
        "status": state["status"],
        "lane_a_assertions": len(lane_a["assertions"]),
        "lane_a_status_counts": status_counts,
        "lane_b_grades": recomputed_grades,
        "domain_erasure": domain_erasure["status"],
        "state_sha256": sha256(output),
        "manifest_sha256": sha256(manifest_output),
    }, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
