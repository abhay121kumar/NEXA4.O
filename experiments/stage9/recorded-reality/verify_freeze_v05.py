from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


RECIPE = {
    "algorithm": "SHA-256",
    "file_order": "files array order",
    "line_encoding": "UTF-8",
    "line_format": "path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF",
    "aggregate": "SHA-256 of concatenated line bytes",
}


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    manifest_path = args.manifest.resolve()
    manifest_path.relative_to(root)
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    failures: list[dict[str, str]] = []
    rows = manifest.get("files", [])
    observed_lines: list[str] = []
    if manifest.get("aggregate_recipe") != RECIPE:
        failures.append({"reason": "AGGREGATE_RECIPE_MISMATCH"})
    if manifest.get("status") != "FROZEN_BEFORE_V0.5_OVERLAY_STAGE9_OPEN":
        failures.append({"reason": "STATUS_MISMATCH"})
    if not isinstance(rows, list) or not rows:
        failures.append({"reason": "FILES_INVALID"})
        rows = []
    for row in rows:
        path = root / row["path"]
        if not path.is_file():
            failures.append({"path": row["path"], "reason": "UNAVAILABLE"})
            continue
        data = path.read_bytes()
        observed = digest(data)
        observed_lines.append(f"{row['path']}\0{len(data)}\0{observed}\n")
        if len(data) != row.get("bytes") or observed != row.get("sha256"):
            failures.append({"path": row["path"], "reason": "IDENTITY_MISMATCH"})
    total_bytes = sum(row.get("bytes", 0) for row in rows)
    if manifest.get("file_count") != len(rows):
        failures.append({"reason": "FILE_COUNT_MISMATCH"})
    if manifest.get("total_bytes") != total_bytes:
        failures.append({"reason": "TOTAL_BYTES_MISMATCH"})
    if digest("".join(observed_lines).encode("utf-8")) != manifest.get("aggregate_sha256"):
        failures.append({"reason": "AGGREGATE_MISMATCH"})
    result = {
        "status": "PASS" if not failures else "FAIL",
        "files_checked": len(observed_lines),
        "file_count_declared": manifest.get("file_count"),
        "total_bytes_declared": manifest.get("total_bytes"),
        "exact_recipe": "PASS" if manifest.get("aggregate_recipe") == RECIPE else "FAIL",
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if not failures else 2


if __name__ == "__main__":
    raise SystemExit(main())
