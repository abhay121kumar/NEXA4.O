from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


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


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    output = args.output.resolve()
    output.relative_to(root)

    paths: set[Path] = set()
    paths.update(path for path in (root / "docs/experiments").glob("STAGE-4-*") if path.is_file())
    for directory in (root / "docs/architecture/stage-5", root / "experiments/stage5", root / "experiments/stage7"):
        paths.update(path for path in directory.rglob("*") if path.is_file() and "__pycache__" not in path.parts)
    paths.update(path for path in (root / "docs/strategy").glob("STAGE-7-*") if path.is_file())
    for relative in EXACT_PATHS:
        path = (root / relative).resolve()
        if not path.is_file():
            raise FileNotFoundError(relative)
        paths.add(path)

    records: list[dict[str, object]] = []
    for path in sorted(paths, key=lambda value: value.relative_to(root).as_posix()):
        relative = path.relative_to(root).as_posix()
        payload = path.read_bytes()
        records.append({"path": relative, "bytes": len(payload), "sha256": hashlib.sha256(payload).hexdigest().upper()})

    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", encoding="utf-8", newline="\n") as stream:
        for record in records:
            stream.write(json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n")
    aggregate_text = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in records)
    result = {
        "status": "PASS",
        "inventory_complete": True,
        "file_count": len(records),
        "total_bytes": sum(int(row["bytes"]) for row in records),
        "aggregate_sha256": hashlib.sha256(aggregate_text.encode("utf-8")).hexdigest().upper(),
        "inventory_path": output.relative_to(root).as_posix(),
        "inventory_bytes": output.stat().st_size,
        "inventory_sha256": hashlib.sha256(output.read_bytes()).hexdigest().upper(),
    }
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
