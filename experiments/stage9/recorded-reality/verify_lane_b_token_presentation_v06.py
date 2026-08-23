from __future__ import annotations

import argparse
import hashlib
import json
from datetime import datetime
from pathlib import Path

from lane_b_token_presentation_v06 import EXPECTED_SOURCE_HASHES, build_payload, load_json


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
    manifest = load_json(manifest_path)
    output_path = root / manifest["output"]["path"]
    output = load_json(output_path)
    failures: list[str] = []
    if output_path.stat().st_size != manifest["output"].get("bytes") or digest(output_path.read_bytes()) != manifest["output"].get("sha256"):
        failures.append("OUTPUT_IDENTITY_MISMATCH")
    stage = root / "experiments/stage9/recorded-reality"
    freeze_path = stage / "STAGE-9-V0.6-TOKEN-PRESENTATION-FREEZE-MANIFEST.json"
    freeze = load_json(freeze_path)
    if digest(freeze_path.read_bytes()) != manifest.get("freeze_manifest_sha256"):
        failures.append("FREEZE_IDENTITY_MISMATCH")
    generated = datetime.fromisoformat(output["generated_at_utc"].replace("Z", "+00:00"))
    frozen = datetime.fromisoformat(freeze["freeze_created_at_utc"].replace("Z", "+00:00"))
    if generated <= frozen:
        failures.append("FREEZE_BEFORE_RUN_FAILED")
    source_paths = {
        "rules": root / "experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
        "package": root / "experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json",
        "grades": root / "experiments/stage9/recorded-reality/run-v0.4/LANE-B-GRADE-RESULT-v0.4.json",
        "reviewer_reply": root / "docs/research/purpose-to-reality/STAGE-9-INDEPENDENT-REPRODUCTION-REPLY-ABHAY-COMPLETE-2026-08-20.md",
    }
    observed_hashes = {name: digest(path.read_bytes()) for name, path in source_paths.items()}
    if observed_hashes != EXPECTED_SOURCE_HASHES or manifest.get("source_hashes") != observed_hashes or output.get("source_hashes") != observed_hashes:
        failures.append("SOURCE_IDENTITY_MISMATCH")
    expected = build_payload(
        load_json(source_paths["rules"]),
        load_json(source_paths["package"]),
        load_json(source_paths["grades"]),
        source_paths["reviewer_reply"].read_text(encoding="utf-8"),
    )
    observed_payload = {key: value for key, value in output.items() if key not in {"generated_at_utc", "freeze_manifest", "source_hashes"}}
    if observed_payload != expected:
        failures.append("PRESENTATION_RECOMPUTATION_MISMATCH")
    if output.get("stage9_closed") is not False or output.get("stage10_authorized") is not False:
        failures.append("FAIL_CLOSED_STATE_MISMATCH")
    result = {
        "status": "PASS" if not failures else "FAIL",
        "revised_entries": len(output.get("revised_entries", {})),
        "token_counts": {claim_id: [row["evidenced_token_count"], row["required_token_count"]] for claim_id, row in output.get("revised_entries", {}).items()},
        "claim_level_promotable": any(row.get("claim_level_promotable") is not False for row in output.get("revised_entries", {}).values()),
        "grade_strength_change": output.get("grade_strength_change"),
        "stage9_closed": output.get("stage9_closed"),
        "stage10_authorized": output.get("stage10_authorized"),
        "failures": failures,
    }
    print(json.dumps(result, sort_keys=True))
    return 0 if not failures else 2


if __name__ == "__main__":
    raise SystemExit(main())
