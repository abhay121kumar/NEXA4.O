from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


RECIPE = "SHA-256(path + NUL + decimal bytes + NUL + uppercase SHA-256 + LF) in files-array order"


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
    rows = manifest.get("files", [])
    failures: list[str] = []
    observed_lines: list[str] = []
    if manifest.get("status") != "FROZEN_BEFORE_V0.6_TOKEN_PRESENTATION":
        failures.append("STATUS_MISMATCH")
    if manifest.get("aggregate_recipe") != RECIPE:
        failures.append("RECIPE_MISMATCH")
    if not isinstance(rows, list) or not rows:
        failures.append("FILES_INVALID")
        rows = []
    for row in rows:
        path = root / row["path"]
        if not path.is_file():
            failures.append(f"UNAVAILABLE:{row['path']}")
            continue
        data = path.read_bytes()
        observed = digest(data)
        observed_lines.append(f"{row['path']}\0{len(data)}\0{observed}\n")
        if len(data) != row.get("bytes") or observed != row.get("sha256"):
            failures.append(f"IDENTITY_MISMATCH:{row['path']}")
    if manifest.get("file_count") != len(rows):
        failures.append("FILE_COUNT_MISMATCH")
    if manifest.get("total_bytes") != sum(row.get("bytes", 0) for row in rows):
        failures.append("TOTAL_BYTES_MISMATCH")
    if digest("".join(observed_lines).encode("utf-8")) != manifest.get("aggregate_sha256"):
        failures.append("AGGREGATE_MISMATCH")
    result = {
        "status": "PASS" if not failures else "FAIL",
        "files_checked": len(observed_lines),
        "file_count_declared": manifest.get("file_count"),
        "exact_recipe": manifest.get("aggregate_recipe") == RECIPE,
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if not failures else 2


if __name__ == "__main__":
    raise SystemExit(main())
