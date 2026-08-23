from __future__ import annotations

import argparse
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main() -> int:
    parser = argparse.ArgumentParser(); parser.add_argument("--project-root", type=Path, required=True); parser.add_argument("--freeze-manifest", type=Path, required=True); parser.add_argument("--output", type=Path, required=True); args = parser.parse_args()
    root = args.project_root.resolve(); freeze = args.freeze_manifest.resolve(); output = args.output.resolve(); freeze.relative_to(root); output.relative_to(root)
    if output.exists(): raise RuntimeError("run-start receipt already exists")
    manifest = json.loads(freeze.read_text(encoding="utf-8")); frozen = datetime.fromisoformat(manifest["freeze_created_at_utc"].replace("Z", "+00:00")); started = datetime.now(timezone.utc)
    if manifest.get("status") != "FROZEN_BEFORE_V0.5_OVERLAY_STAGE9_OPEN" or started <= frozen: raise RuntimeError("invalid freeze or ordering")
    value = {"schema_version":"stage9-v0.5-overlay-run-start","status":"RUN_STARTED_AFTER_FROZEN_CONTROLS","freeze_manifest":{"path":freeze.relative_to(root).as_posix(),"sha256":digest(freeze),"freeze_created_at_utc":manifest["freeze_created_at_utc"]},"run_started_at_utc":started.isoformat().replace("+00:00","Z"),"ordering_check":"PASS","scope":"bounded v0.5 verification overlay over preserved v0.4 artifacts; no stronger grade"}
    output.parent.mkdir(parents=True, exist_ok=True); output.write_text(json.dumps(value,sort_keys=True,separators=(",",":"))+"\n",encoding="utf-8",newline="\n")
    print(json.dumps({"status":value["status"],"sha256":digest(output)},sort_keys=True)); return 0


if __name__ == "__main__": raise SystemExit(main())
