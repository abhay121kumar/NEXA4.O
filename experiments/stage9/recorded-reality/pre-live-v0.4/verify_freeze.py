from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


EXPECTED_RECIPE = {
    "algorithm": "SHA-256",
    "file_order": "files array order",
    "line_encoding": "UTF-8",
    "line_format": "path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF",
    "aggregate": "SHA-256 of concatenated line bytes",
}

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--project-root", type=Path, required=True)
    args = parser.parse_args()

    root = args.project_root.resolve()
    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
    entries = manifest["files"]
    observed_lines: list[str] = []
    failures: list[dict[str, object]] = []
    for entry in entries:
        relative = entry["path"]
        candidate = (root / relative).resolve()
        try:
            candidate.relative_to(root)
            payload = candidate.read_bytes()
        except (ValueError, OSError) as exc:
            failures.append({"path": relative, "reason": "UNAVAILABLE_OR_OUTSIDE_ROOT", "detail": str(exc)})
            continue
        digest = hashlib.sha256(payload).hexdigest().upper()
        if len(payload) != entry["bytes"] or digest != entry["sha256"]:
            failures.append({
                "path": relative,
                "reason": "IDENTITY_MISMATCH",
                "expected_bytes": entry["bytes"],
                "observed_bytes": len(payload),
                "expected_sha256": entry["sha256"],
                "observed_sha256": digest,
            })
        observed_lines.append(f"{relative}\0{len(payload)}\0{digest}\n")

    aggregate = hashlib.sha256("".join(observed_lines).encode("utf-8")).hexdigest().upper()
    if aggregate != manifest["aggregate_sha256"]:
        failures.append({
            "path": "<aggregate>", "reason": "AGGREGATE_MISMATCH",
            "expected_sha256": manifest["aggregate_sha256"], "observed_sha256": aggregate,
        })
    if manifest.get("aggregate_recipe") != EXPECTED_RECIPE:
        failures.append({
            "path": "<aggregate_recipe>",
            "reason": "AGGREGATE_RECIPE_MISSING_OR_CHANGED",
            "expected": EXPECTED_RECIPE,
            "observed": manifest.get("aggregate_recipe"),
        })
    result = {
        "status": "PASS" if not failures and len(entries) == manifest["file_count"] else "FAIL",
        "files_checked": len(observed_lines),
        "declared_files": manifest["file_count"],
        "aggregate_sha256": aggregate,
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
