"""Read-only verifier for the frozen Run-2 typed semantic evaluation."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

import build_run2_typed_semantic_v10 as builder
import typed_semantic_engine_v10 as engine


def verify_freeze(root: Path, freeze_path: Path) -> dict:
    freeze = engine.load_object(freeze_path)
    if freeze.get("schema_version") != "run2-typed-semantic-controls-freeze-v1.0":
        raise engine.TypedSemanticError("FREEZE_SCHEMA_VERSION_MISMATCH")
    if freeze.get("status") != "FROZEN_BEFORE_MACHINE_EVALUATION":
        raise engine.TypedSemanticError("FREEZE_STATUS_MISMATCH")
    failures: list[dict[str, str]] = []
    for row in freeze.get("files", []):
        path = (root / row.get("path", "")).resolve()
        try:
            path.relative_to(root)
        except ValueError:
            failures.append({"reason": "FROZEN_PATH_OUTSIDE_PROJECT", "path": row.get("path", "")})
            continue
        if not path.is_file():
            failures.append({"reason": "FROZEN_FILE_MISSING", "path": row.get("path", "")})
            continue
        if path.stat().st_size != row.get("bytes"):
            failures.append({"reason": "FROZEN_BYTE_MISMATCH", "path": row["path"]})
        if engine.sha256_file(path) != row.get("sha256"):
            failures.append({"reason": "FROZEN_HASH_MISMATCH", "path": row["path"]})
    return {
        "status": "PASS" if not failures else "FAIL",
        "files_checked": len(freeze.get("files", [])),
        "failures": failures,
        "freeze_sha256": engine.sha256_file(freeze_path),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--freeze", type=Path, required=True)
    parser.add_argument("--result", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    freeze_path = args.freeze.resolve()
    result_path = args.result.resolve()
    freeze_path.relative_to(root)
    result_path.relative_to(root)
    freeze_result = verify_freeze(root, freeze_path)
    if freeze_result["status"] != "PASS":
        print(json.dumps({"status": "FAIL", "freeze": freeze_result}, indent=2, sort_keys=True))
        return 2
    observed = engine.load_object(result_path)
    engine.validate_package_shape(observed)
    expected = builder.build(root)
    comparison = engine.verify_generated(expected, observed)
    report = {
        "status": "PASS" if comparison["status"] == "PASS" else "FAIL",
        "freeze": freeze_result,
        "result_sha256": engine.sha256_file(result_path),
        "assertions": len(observed["assertions"]),
        "residuals": observed["residuals"],
        "machine_semantic_gate": "NO_HUMAN_RESIDUAL" if not observed["residuals"] else "RESIDUAL_REVIEW_REQUIRED",
        "comparison": comparison,
    }
    print(json.dumps(report, indent=2, sort_keys=True))
    return 0 if report["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
