from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
from typing import Any


EXACT_PATHS = (
    "docs/experiments/runs/STAGE-4-AUTHORITATIVE-REGRESSION-RERUN-2026-08-08-output.json",
    "experiments/rerun_stage4_final_suite.py",
    "experiments/e6_interaction.py",
    "docs/experiments/runs/E6-RUN-1-output.txt",
    "experiments/e6_interaction_run2.py",
    "docs/experiments/runs/E6-RUN-2-output.txt",
    "experiments/e4_reconciliation.py",
    "docs/experiments/runs/E4-RUN-3-output.txt",
    "experiments/e4_reconciliation_run4.py",
    "docs/experiments/runs/E4-RUN-4-output.txt",
    "experiments/exp_cognitive_asymmetry.py",
    "docs/experiments/runs/COG-RUN-1-output.txt",
)


def collect_records(root: Path) -> list[dict[str, Any]]:
    root = root.resolve()
    paths: set[Path] = set()
    paths.update(path for path in (root / "docs/experiments").glob("STAGE-4-*") if path.is_file())
    for directory in (root / "docs/architecture/stage-5", root / "experiments/stage5", root / "experiments/stage7"):
        paths.update(path for path in directory.rglob("*") if path.is_file() and "__pycache__" not in path.parts)
    paths.update(path for path in (root / "docs/strategy").glob("STAGE-7-*") if path.is_file())
    for relative in EXACT_PATHS:
        path = (root / relative).resolve()
        path.relative_to(root)
        if not path.is_file():
            raise FileNotFoundError(relative)
        paths.add(path)
    records: list[dict[str, Any]] = []
    for path in sorted(paths, key=lambda value: value.relative_to(root).as_posix()):
        payload = path.read_bytes()
        records.append({
            "path": path.relative_to(root).as_posix(),
            "bytes": len(payload),
            "sha256": hashlib.sha256(payload).hexdigest().upper(),
        })
    return records


def read_inventory(path: Path) -> tuple[list[dict[str, Any]], list[str]]:
    records: list[dict[str, Any]] = []
    errors: list[str] = []
    seen: set[str] = set()
    for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        try:
            row = json.loads(line)
        except json.JSONDecodeError:
            errors.append(f"line {line_number}: invalid JSON")
            continue
        if not isinstance(row, dict) or set(row) != {"path", "bytes", "sha256"}:
            errors.append(f"line {line_number}: invalid row shape")
            continue
        if row["path"] in seen:
            errors.append(f"line {line_number}: duplicate path {row['path']}")
        seen.add(row["path"])
        records.append(row)
    return records, errors


def aggregate_sha256(records: list[dict[str, Any]]) -> str:
    text = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in records)
    return hashlib.sha256(text.encode("utf-8")).hexdigest().upper()


def verify_inventory(root: Path, inventory_path: Path) -> dict[str, Any]:
    expected, schema_errors = read_inventory(inventory_path)
    observed = collect_records(root)
    expected_by_path = {row["path"]: row for row in expected}
    observed_by_path = {row["path"]: row for row in observed}
    missing_paths = sorted(set(expected_by_path) - set(observed_by_path))
    unexpected_paths = sorted(set(observed_by_path) - set(expected_by_path))
    identity_mismatches = sorted(
        path for path in set(expected_by_path) & set(observed_by_path)
        if expected_by_path[path] != observed_by_path[path]
    )
    inventory_complete = not schema_errors and not missing_paths and not unexpected_paths and not identity_mismatches
    return {
        "inventory_complete": inventory_complete,
        "declared_file_count": len(expected),
        "observed_file_count": len(observed),
        "declared_aggregate_sha256": aggregate_sha256(expected),
        "observed_aggregate_sha256": aggregate_sha256(observed),
        "schema_errors": schema_errors,
        "missing_paths": missing_paths,
        "unexpected_paths": unexpected_paths,
        "identity_mismatches": identity_mismatches,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--verify", type=Path)
    args = parser.parse_args()
    root = args.project_root.resolve()
    if (args.output is None) == (args.verify is None):
        parser.error("provide exactly one of --output or --verify")
    if args.output is not None:
        output = args.output.resolve()
        output.relative_to(root)
        records = collect_records(root)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text("".join(json.dumps(row, sort_keys=True, separators=(",", ":")) + "\n" for row in records), encoding="utf-8", newline="\n")
        result = {
            "status": "INVENTORY_WRITTEN",
            "file_count": len(records),
            "total_bytes": sum(row["bytes"] for row in records),
            "aggregate_sha256": aggregate_sha256(records),
            "inventory_path": output.relative_to(root).as_posix(),
            "inventory_sha256": hashlib.sha256(output.read_bytes()).hexdigest().upper(),
        }
        print(json.dumps(result, sort_keys=True))
        return 0
    verification = verify_inventory(root, args.verify.resolve())
    verification["status"] = "PASS" if verification["inventory_complete"] else "FAIL"
    print(json.dumps(verification, sort_keys=True))
    return 0 if verification["inventory_complete"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
