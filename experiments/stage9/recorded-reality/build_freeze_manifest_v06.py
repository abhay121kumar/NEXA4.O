from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "experiments/stage9/recorded-reality/STAGE-9-V0.6-TOKEN-PRESENTATION-FREEZE-MANIFEST.json"
PATHS = [
    "docs/research/purpose-to-reality/STAGE-9-OWNER-DIRECTION-V0.6-TOKEN-LEVEL-CORRECTION-2026-08-20.md",
    "docs/research/purpose-to-reality/STAGE-9-INDEPENDENT-REPRODUCTION-REPLY-ABHAY-COMPLETE-2026-08-20.md",
    "experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
    "experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json",
    "experiments/stage9/recorded-reality/run-v0.4/LANE-B-GRADE-RESULT-v0.4.json",
    "experiments/stage9/recorded-reality/lane_b_token_presentation_v06.py",
    "experiments/stage9/recorded-reality/test_lane_b_token_presentation_v06.py",
    "experiments/stage9/recorded-reality/verify_lane_b_token_presentation_v06.py",
    "experiments/stage9/recorded-reality/verify_freeze_v06.py",
    "experiments/stage9/recorded-reality/build_freeze_manifest_v06.py",
]


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


rows = []
for relative in PATHS:
    data = (ROOT / relative).read_bytes()
    rows.append({"path": relative, "bytes": len(data), "sha256": digest(data)})
lines = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in rows).encode("utf-8")
manifest = {
    "schema_version": "stage9-v0.6-token-presentation-freeze",
    "status": "FROZEN_BEFORE_V0.6_TOKEN_PRESENTATION",
    "freeze_created_at_utc": datetime.now(timezone.utc).isoformat().replace("+00:00", "Z"),
    "aggregate_recipe": "SHA-256(path + NUL + decimal bytes + NUL + uppercase SHA-256 + LF) in files-array order",
    "files": rows,
    "file_count": len(rows),
    "total_bytes": sum(row["bytes"] for row in rows),
    "aggregate_sha256": digest(lines),
    "does_not_authorize": ["new evidence", "stronger grade", "Stage 9 closure", "Stage 10"],
}
OUT.write_text(json.dumps(manifest, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8", newline="\n")
print(json.dumps({"status": manifest["status"], "files": len(rows), "manifest_sha256": digest(OUT.read_bytes())}, sort_keys=True))
