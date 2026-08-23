from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any

from lane_b_inventory_v04 import verify_inventory


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_preflight(path: Path):
    spec = importlib.util.spec_from_file_location("stage9_frozen_preflight", path)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load frozen Stage 9 preflight")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def load_inventory(path: Path) -> dict[str, dict[str, Any]]:
    records: dict[str, dict[str, Any]] = {}
    for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        row = json.loads(line)
        relative = row.get("path")
        if not isinstance(relative, str) or not relative or relative in records:
            raise RuntimeError(f"invalid inventory row {line_number}")
        records[relative] = row
    return records


def binding(root: Path, inventory: dict[str, dict[str, Any]], path: str, locator: str) -> dict[str, str]:
    if path not in inventory:
        raise RuntimeError(f"binding is outside the frozen Lane-B inventory: {path}")
    target = root / path
    payload = target.read_bytes()
    observed = hashlib.sha256(payload).hexdigest().upper()
    expected = inventory[path]["sha256"]
    if observed != expected or len(payload) != inventory[path]["bytes"]:
        raise RuntimeError(f"inventory integrity failure: {path}")
    try:
        text = payload.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise RuntimeError(f"binding is not UTF-8: {path}") from exc
    if locator not in text:
        raise RuntimeError(f"locator missing: {path}::{locator}")
    return {"path": path, "sha256": observed, "locator": locator}


def capability(
    root: Path,
    inventory: dict[str, dict[str, Any]],
    evidence_id: str,
    token: str,
    code: tuple[str, str],
    run: tuple[str, str],
    test: tuple[str, str] | None = None,
) -> dict[str, Any]:
    bindings = {
        "code": binding(root, inventory, *code),
        "run": binding(root, inventory, *run),
    }
    if test is not None:
        bindings["test"] = binding(root, inventory, *test)
    return {"evidence_id": evidence_id, "kind": "capability_observation", "token": token, "bindings": bindings}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--inventory", type=Path, required=True)
    parser.add_argument("--rules", type=Path, required=True)
    parser.add_argument("--preflight", type=Path, required=True)
    parser.add_argument("--evidence-output", type=Path, required=True)
    parser.add_argument("--result-output", type=Path, required=True)
    args = parser.parse_args()

    root = args.project_root.resolve()
    for candidate in (args.inventory, args.rules, args.preflight, args.evidence_output, args.result_output):
        candidate.resolve().relative_to(root)

    inventory = load_inventory(args.inventory)
    for relative, row in inventory.items():
        target = root / relative
        if not target.is_file() or target.stat().st_size != row["bytes"] or sha256(target) != row["sha256"]:
            raise RuntimeError(f"frozen inventory no longer matches: {relative}")

    rules = json.loads(args.rules.read_text(encoding="utf-8"))
    preflight = load_preflight(args.preflight)
    preflight.validate_rules(rules)

    claims: dict[str, dict[str, Any]] = {
        "P5-A": {
            "claim": rules["claims"]["P5-A"]["claim"],
            "evidence": [
                capability(
                    root, inventory, "P5-A-E01", "stable_visible_subject_identity",
                    ("experiments/stage7/poc/static/app.js", "async function run(id){active=id;"),
                    ("experiments/stage7/poc/runs/poc-judgments.jsonl", '"case_id":"POC-AUTHORITY-BOUNDARY"'),
                )
            ],
            "observed_boundary": "A static evidence-panel case remained identifiable through UI selection, test and retained judgment. No user-controlled 3D viewpoint or multiple-orientation replay exists in the declared scope.",
        },
        "P5-B": {
            "claim": rules["claims"]["P5-B"]["claim"],
            "evidence": [
                capability(
                    root, inventory, "P5-B-E01", "traceable_answer_or_hold",
                    ("experiments/stage7/poc/poc.py", '"answer": case["answer"],'),
                    ("experiments/stage7/poc/runs/poc-judgments.jsonl", '"case_id":"POC-MISSING-EVIDENCE"'),
                )
            ],
            "observed_boundary": "The Stage 7 PoC produced a traceable answer/HOLD for fixed pre-authored questions. It did not accept a live user question or bind a new question to a currently visible physical subject.",
        },
        "P5-C": {
            "claim": rules["claims"]["P5-C"]["claim"],
            "evidence": [
                capability(
                    root, inventory, "P5-C-E01", "before_after_state",
                    ("experiments/stage5/v0.2-source/s5_walkthrough.py", '"state_before": {"baselines": 0},'),
                    ("docs/architecture/stage-5/v0.2/STAGE-5-MACHINE-RESULT.json", '"check": "proposal, execution, verdict and baseline all retained"'),
                )
            ],
            "observed_boundary": "A synthetic Stage 5 walkthrough retained explicit before/after state around a proposal, impact/evaluation path and governed baseline transition, and the cited retained check for that retention records its own passing outcome. It did not visibly select or modify a stable part against a live human expectation.",
        },
        "P5-D": {
            "claim": rules["claims"]["P5-D"]["claim"],
            "evidence": [],
            "observed_boundary": "No post-modification purpose/expectation percentage with a named numerator, denominator and limits was found in the complete declared Lane-B inventory.",
        },
        "P5-E": {
            "claim": rules["claims"]["P5-E"]["claim"],
            "evidence": [
                capability(
                    root, inventory, "P5-E-E01", "recorded_relationship_traversal",
                    ("experiments/stage5/v0.2-source/s5_walkthrough.py", 'impact = engine.call("C06.2", "R07", start="bolt diameter"'),
                    ("docs/architecture/stage-5/v0.2/STAGE-5-MACHINE-RESULT.json", '"check": "impact reaches every required effect"'),
                ),
                capability(
                    root, inventory, "P5-E-E02", "declared_completeness_limit",
                    ("experiments/stage5/v0.2-source/s5_walkthrough.py", 'checks.append(check("impact never claims world completeness", False,'),
                    ("docs/architecture/stage-5/v0.2/STAGE-5-MACHINE-RESULT.json", '"check": "impact never claims world completeness"'),
                ),
            ],
            "observed_boundary": "A synthetic change-triggered recorded-relationship traversal identified bounded affected records, marked a dependent evaluation stale and refused world completeness. The frozen top-grade token set is incomplete, including no separately bound explanation-path token for this run.",
        },
    }

    inventory_verification = verify_inventory(root, args.inventory)
    evidence_package = {
        "schema_version": "stage9-lane-b-evidence-package-v0.4",
        "status": "PRODUCER_ASSEMBLED_FOR_INDEPENDENT_RECOMPUTATION",
        "inventory": {
            "path": args.inventory.resolve().relative_to(root).as_posix(),
            "sha256": sha256(args.inventory),
            "file_count": len(inventory),
            "verification": inventory_verification,
        },
        "rules": {"path": args.rules.resolve().relative_to(root).as_posix(), "sha256": sha256(args.rules)},
        "claims": claims,
    }
    args.evidence_output.parent.mkdir(parents=True, exist_ok=True)
    args.evidence_output.write_bytes(canonical_bytes(evidence_package))

    results: dict[str, Any] = {}
    for claim_id, claim in claims.items():
        results[claim_id] = preflight.grade_claim(
            claim_id,
            claim["evidence"],
            rules,
            artifact_root=root,
            inventory_complete=inventory_verification["inventory_complete"],
        )
    result = {
        "schema_version": "stage9-lane-b-grade-result-v0.4",
        "status": "PRODUCER_COMPUTED_PENDING_ACCEPTANCE_INDEPENDENT_REPRODUCTION",
        "evidence_package": {
            "path": args.evidence_output.resolve().relative_to(root).as_posix(),
            "bytes": args.evidence_output.stat().st_size,
            "sha256": sha256(args.evidence_output),
        },
        "grades": results,
        "grade_counts": {
            grade: sum(1 for value in results.values() if value.get("grade") == grade)
            for grade in sorted({value.get("grade") for value in results.values() if value.get("grade")})
        },
        "red_count": sum(1 for value in results.values() if value.get("status") == "RED"),
        "inventory_complete_computed": inventory_verification["inventory_complete"],
        "acceptance_independent_reproduction": "PENDING",
    }
    args.result_output.write_bytes(canonical_bytes(result))
    print(json.dumps(result, sort_keys=True))
    return 0 if result["red_count"] == 0 else 2


if __name__ == "__main__":
    raise SystemExit(main())
