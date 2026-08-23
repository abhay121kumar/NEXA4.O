from __future__ import annotations

import argparse
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def parse_utc(value: str) -> datetime:
    return datetime.fromisoformat(value.replace("Z", "+00:00"))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--freeze-manifest", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    freeze = args.freeze_manifest.resolve()
    output = args.output.resolve()
    freeze.relative_to(root)
    output.relative_to(root)
    if output.exists():
        raise RuntimeError("run-start receipt already exists")
    manifest = json.loads(freeze.read_text(encoding="utf-8"))
    if manifest.get("status") != "FROZEN_BEFORE_V0.3_RUN_STAGE9_OPEN":
        raise RuntimeError("freeze manifest is not the v0.3 pre-run freeze")
    frozen_at = parse_utc(manifest["freeze_created_at_utc"])
    started = datetime.now(timezone.utc)
    if started <= frozen_at:
        raise RuntimeError("run start is not later than freeze")
    receipt = {
        "schema_version": "stage9-run-start-receipt-v0.3",
        "status": "RUN_STARTED_AFTER_FROZEN_CONTROLS",
        "freeze_manifest": {
            "path": freeze.relative_to(root).as_posix(),
            "sha256": sha256(freeze),
            "freeze_created_at_utc": manifest["freeze_created_at_utc"],
        },
        "run_started_at_utc": started.isoformat().replace("+00:00", "Z"),
        "ordering_check": "PASS",
        "python_no_bytecode_required": True,
        "scope": "one bounded v0.3 Stage 9 repair rerun; Stage 9 remains open",
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(canonical_bytes(receipt))
    print(json.dumps({"status": receipt["status"], "ordering_check": "PASS", "sha256": sha256(output)}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
