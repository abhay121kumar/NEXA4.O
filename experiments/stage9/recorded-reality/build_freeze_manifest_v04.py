from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[3]
STAGE9 = ROOT / "experiments/stage9/recorded-reality"
OUTPUT = STAGE9 / "STAGE-9-PRE-RUN-FREEZE-MANIFEST-v0.4.json"


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def digest(payload: bytes) -> str:
    return hashlib.sha256(payload).hexdigest().upper()


paths = [
    "docs/research/purpose-to-reality/STAGE-9-OWNER-DIRECTION-V0.4-RERUN-2026-08-20.md",
    "docs/research/purpose-to-reality/STAGE-9-RECORDED-REALITY-EVIDENCE-BOUNDARY-v0.4.md",
    "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv",
    "experiments/stage9/recorded-reality/pre-live-v0.4/README.md",
    "experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/PREFLIGHT-RESULT-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/DOMAIN-ERASURE-POLICY-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/domain_erasure_v04.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/test_domain_erasure_v04.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/build_grader_fixture_v04.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/build_preflight_result_v04.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/stage9_preflight.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/test_stage9_preflight.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/verify_freeze.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/injected-faults-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader-injected-faults-v0.4.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/inventory-complete-synthetic.jsonl",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_component.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_test.py",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_run.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_fail_run.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_mixed_run.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_nonunique.txt",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_run.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_failed_item_run.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_json_silent_item_run.json",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_judgments_pass.jsonl",
    "experiments/stage9/recorded-reality/pre-live-v0.4/fixtures/grader/synthetic_judgments_hold.jsonl",
    "experiments/stage9/recorded-reality/lane_a_extract.py",
    "experiments/stage9/recorded-reality/lane_a_grounding_v04.py",
    "experiments/stage9/recorded-reality/test_lane_a_grounding_v04.py",
    "experiments/stage9/recorded-reality/lane_b_inventory_v04.py",
    "experiments/stage9/recorded-reality/test_lane_b_inventory_v04.py",
    "experiments/stage9/recorded-reality/lane_b_grade_v04.py",
    "experiments/stage9/recorded-reality/build_lane_a_assertions_v04.py",
    "experiments/stage9/recorded-reality/render_lane_a_visual_v02.py",
    "experiments/stage9/recorded-reality/build_freeze_manifest_v04.py",
    "experiments/stage9/recorded-reality/start_run_v04.py",
    "experiments/stage9/recorded-reality/stage9_result_v04.py",
    "experiments/stage9/recorded-reality/verify_stage9_result_v04.py",
    "experiments/stage9/recorded-reality/run-v0.3/LANE-A-ASSERTIONS-v0.3.json",
]
entries = []
for relative in paths:
    payload = (ROOT / relative).read_bytes()
    entries.append({"path": relative, "bytes": len(payload), "sha256": digest(payload)})
lines = "".join(f"{row['path']}\0{row['bytes']}\0{row['sha256']}\n" for row in entries).encode("utf-8")
manifest = {
    "schema_version": "stage9-pre-run-freeze-manifest-v0.4",
    "status": "FROZEN_BEFORE_V0.4_RUN_STAGE9_OPEN",
    "freeze_created_at_utc": datetime.now(timezone.utc).isoformat().replace("+00:00", "Z"),
    "owner_direction": {
        "verbatim": "no need to tell to anyone now fix everything here and continue next step i already told you.",
        "date": "2026-08-20",
        "scope": "repair the four reviewed v0.3 defects (located run outcome, bounded-hold scoping, mechanical domain-erasure gate, predicate coverage) and perform one bounded v0.4 rerun",
        "does_not_authorize": ["Stage 9 closure", "Stage 10", "release of the reproduction brief", "new source acquisition"],
    },
    "aggregate_recipe": {
        "algorithm": "SHA-256",
        "file_order": "files array order",
        "line_encoding": "UTF-8",
        "line_format": "path + NUL + decimal byte length + NUL + uppercase SHA-256 + LF",
        "aggregate": "SHA-256 of concatenated line bytes",
    },
    "run_outputs_excluded": ["experiments/stage9/recorded-reality/run-v0.4/**"],
    "files": entries,
    "file_count": len(entries),
    "total_bytes": sum(row["bytes"] for row in entries),
    "aggregate_sha256": digest(lines),
}
OUTPUT.write_bytes(canonical_bytes(manifest))
print(json.dumps({"status": manifest["status"], "files": len(entries), "aggregate_sha256": manifest["aggregate_sha256"], "manifest_sha256": digest(OUTPUT.read_bytes())}, sort_keys=True))
