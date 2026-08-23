from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[3]
STAGE9 = ROOT / "experiments/stage9/recorded-reality"
OUTPUT = STAGE9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.2.json"


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def sha256_bytes(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


paths = [
    "docs/research/purpose-to-reality/STAGE-9-OWNER-DIRECTION-REPAIR-RERUN-2026-08-19.md",
    "docs/research/purpose-to-reality/STAGE-9-RECORDED-REALITY-EVIDENCE-BOUNDARY-v0.2.md",
    "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv",
    "experiments/stage9/recorded-reality/pre-live-v0.2/README.md",
    "experiments/stage9/recorded-reality/pre-live-v0.2/P5-GRADE-RULES-v0.2.json",
    "experiments/stage9/recorded-reality/pre-live-v0.2/PREFLIGHT-RESULT-v0.2.json",
    "experiments/stage9/recorded-reality/pre-live-v0.2/stage9_preflight.py",
    "experiments/stage9/recorded-reality/pre-live-v0.2/test_stage9_preflight.py",
    "experiments/stage9/recorded-reality/pre-live-v0.2/verify_freeze.py",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/injected-faults-v0.2.json",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader-injected-faults-v0.2.json",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_component.py",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_test.py",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_run.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_fail_run.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.2/fixtures/grader/synthetic_nonunique.txt",
    "experiments/stage9/recorded-reality/lane_a_grounding_v02.py",
    "experiments/stage9/recorded-reality/test_lane_a_grounding_v02.py",
    "experiments/stage9/recorded-reality/lane_b_inventory_v02.py",
    "experiments/stage9/recorded-reality/test_lane_b_inventory_v02.py",
    "experiments/stage9/recorded-reality/lane_b_grade_v02.py",
    "experiments/stage9/recorded-reality/stage9_result_v02.py",
    "experiments/stage9/recorded-reality/verify_stage9_result_v02.py",
    "experiments/stage9/recorded-reality/build_lane_a_assertions_v02.py",
    "experiments/stage9/recorded-reality/render_lane_a_visual_v02.py",
    "experiments/stage9/recorded-reality/run-v0.1/LANE-A-ASSERTIONS-v0.1.json",
    "experiments/stage9/recorded-reality/run-v0.1/work/lane-a-pages.jsonl",
    "experiments/stage9/recorded-reality/run-v0.2/LANE-A-ASSERTIONS-v0.2.json",
    "experiments/stage9/recorded-reality/run-v0.2/work/renders/S09-page-02.png",
    "experiments/stage9/recorded-reality/run-v0.2/lane-b-inventory.jsonl",
]
entries = []
for relative in paths:
    path = ROOT / relative
    payload = path.read_bytes()
    entries.append({"path": relative, "bytes": len(payload), "sha256": sha256_bytes(payload)})
aggregate = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in entries)
manifest = {
    "schema_version": "stage9-pre-run-freeze-manifest-v0.2",
    "status": "FROZEN_FROM_EXPLICIT_OWNER_REPAIR_DIRECTION_STAGE9_REMAINS_OPEN",
    "freeze_date": "2026-08-19",
    "owner_direction": {
        "verbatim": "Stage 9 stays open. Rerun after these fixes, then I will send the brief.",
        "date": "2026-08-19",
        "scope": "repair the independently reproduced defects and perform one v0.2 rerun",
        "does_not_authorize": ["Stage 9 closure", "Stage 10", "release or sending of the reproduction brief before the repaired rerun passes"],
    },
    "invalidated_history": {
        "version": "v0.1",
        "preserved": True,
        "semantic_result_may_support_current_result": False,
        "source_extraction_reuse": "PERMITTED_ONLY_WITH_NEW_SOURCE_HASH_AND_EXACT_QUOTE_VERIFICATION",
    },
    "files": entries,
    "file_count": len(entries),
    "total_bytes": sum(row["bytes"] for row in entries),
    "aggregate_sha256": sha256_bytes(aggregate.encode("utf-8")),
}
OUTPUT.write_bytes(canonical_bytes(manifest))
print(json.dumps({"status": manifest["status"], "files": len(entries), "aggregate_sha256": manifest["aggregate_sha256"], "manifest_sha256": sha256_bytes(OUTPUT.read_bytes())}, sort_keys=True))
