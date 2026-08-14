"""Validate the public C6 state overlay against frozen thresholds and run evidence."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


class ReconciliationError(ValueError):
    pass


def _sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def validate(project: Path, registry: Any) -> dict[str, Any]:
    if not isinstance(registry, dict) or registry.get("registry_version") != "0.2":
        raise ReconciliationError("registry v0.2 required")

    loaded = {}
    for field in ("threshold_registry", "result_manifest"):
        binding = registry.get(field)
        if not isinstance(binding, dict):
            raise ReconciliationError(f"missing binding: {field}")
        path = project / binding.get("path", "")
        if not path.is_file():
            raise ReconciliationError(f"bound file missing: {field}")
        if path.stat().st_size != binding.get("bytes") or _sha256(path) != binding.get("sha256"):
            raise ReconciliationError(f"bound file identity mismatch: {field}")
        loaded[field] = json.loads(path.read_text(encoding="utf-8"))

    thresholds = loaded["threshold_registry"]
    manifest = loaded["result_manifest"]
    threshold_ids = [item["question_id"] for item in thresholds["questions"]]
    result_by_id = {item["question_id"]: item for item in manifest["results"]}
    current = registry.get("questions")
    if not isinstance(current, list) or len(current) != 20:
        raise ReconciliationError("exactly 20 current question states required")
    if [item.get("question_id") for item in current] != threshold_ids:
        raise ReconciliationError("question order/identity differs from threshold registry")
    if set(result_by_id) != set(threshold_ids):
        raise ReconciliationError("result manifest does not cover threshold registry")

    for item in current:
        result = result_by_id[item["question_id"]]
        if item.get("run_state") != result.get("state") or item.get("verdict") != result.get("verdict"):
            raise ReconciliationError(f"state/verdict mismatch: {item['question_id']}")

    counts = {
        "total": len(current),
        "run": sum(item["run_state"] == "RUN" for item in current),
        "pass": sum(item["verdict"] == "PASS" for item in current),
        "fail": sum(item["verdict"] == "FAIL" for item in current),
        "not_applicable": sum(item["run_state"] == "NOT_APPLICABLE" for item in current),
        "blocked_not_run": sum(item["run_state"] == "BLOCKED_NOT_RUN" for item in current),
        "c6_pass": False,
    }
    if counts != registry.get("summary") or counts != manifest.get("summary") | {"c6_pass": False}:
        raise ReconciliationError("summary mismatch")

    conflict = next(item for item in current if item["question_id"] == "Q-CONFLICT-BEHAVIOR")
    if "single-writer" not in conflict.get("scope_note", "") or "two" not in conflict.get("scope_note", ""):
        raise ReconciliationError("conflict pass scope note missing")
    return {"valid": True, "question_count": 20, "summary": counts}
