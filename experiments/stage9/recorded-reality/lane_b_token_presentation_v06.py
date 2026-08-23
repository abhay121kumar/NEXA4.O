from __future__ import annotations

import argparse
import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


TARGETS = ("P5-A", "P5-B", "P5-C", "P5-E")
ACCEPTED = "P5-D"
EXPECTED_SOURCE_HASHES = {
    "rules": "0961EEA93F96591213B236C09A22B5F06099A1242E6A51A25B808DB688598CBB",
    "package": "1F5CA3421C58612116EFB6375C749FF97404D71AB42DC959953C883E718CDE29",
    "grades": "3C96210A56F292DDDF1B7E4B698DF7F9F1EB11AE732AFBA344466D19F33E1D60",
    "reviewer_reply": "24776C8C7A14BCC528957AEC81F31B908309C68E4AE987DAE90D8E2A8656B575",
}


class PresentationError(ValueError):
    pass


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise PresentationError(f"expected JSON object: {path}")
    return value


def build_payload(
    rules: dict[str, Any], package: dict[str, Any], grades: dict[str, Any], reviewer_text: str
) -> dict[str, Any]:
    rule_claims = rules.get("claims", {})
    package_claims = package.get("claims", {})
    prior_grades = grades.get("grades", {})
    if set(package_claims) != set(rule_claims):
        raise PresentationError("claim population differs between rules and evidence package")
    for claim_id in TARGETS:
        if f"**{claim_id} — HOLD.**" not in reviewer_text:
            raise PresentationError(f"reviewer HOLD missing for {claim_id}")
    if f"**{ACCEPTED} — PASS.**" not in reviewer_text:
        raise PresentationError("reviewer PASS missing for P5-D")

    revised: dict[str, Any] = {}
    for claim_id in TARGETS:
        required = rule_claims[claim_id].get("required_tokens_for_implemented")
        evidence = package_claims[claim_id].get("evidence")
        if not isinstance(required, list) or not required or len(required) != len(set(required)):
            raise PresentationError(f"required tokens invalid for {claim_id}")
        if not isinstance(evidence, list) or not evidence:
            raise PresentationError(f"evidence invalid for {claim_id}")
        evidenced = [item.get("token") for item in evidence]
        if any(not isinstance(token, str) for token in evidenced) or len(evidenced) != len(set(evidenced)):
            raise PresentationError(f"evidence tokens invalid for {claim_id}")
        unknown = sorted(set(evidenced) - set(required))
        if unknown:
            raise PresentationError(f"unknown evidence tokens for {claim_id}: {unknown}")
        if prior_grades.get(claim_id, {}).get("grade") != "BOUNDED_DEMONSTRATION_ONLY":
            raise PresentationError(f"unexpected prior grade for {claim_id}")
        missing = [token for token in required if token not in evidenced]
        if not missing:
            raise PresentationError(f"{claim_id} has no missing token and is not eligible for this correction")
        count = len(evidenced)
        total = len(required)
        revised[claim_id] = {
            "claim": package_claims[claim_id]["claim"],
            "reviewer_verdict": "HOLD",
            "prior_grade_presentation": "BOUNDED_DEMONSTRATION_ONLY",
            "prior_grade_claim_level_promotion": "WITHDRAWN_AFTER_INDEPENDENT_HOLD",
            "required_tokens": required,
            "evidenced_tokens": evidenced,
            "missing_tokens": missing,
            "evidenced_token_count": count,
            "required_token_count": total,
            "evidence_ids": [item["evidence_id"] for item in evidence],
            "observed_boundary": package_claims[claim_id]["observed_boundary"],
            "claim_level_status": "DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED",
            "claim_level_promotable": False,
            "presentation": (
                f"{count} of {total} required tokens have bounded evidence; "
                "the claim's distinctive behavior is undemonstrated. The retained items are "
                "token-level foundation evidence only, not a demonstrated claim."
            ),
        }

    if prior_grades.get(ACCEPTED, {}).get("grade") != "NOT_BUILT_IN_DECLARED_SCOPE":
        raise PresentationError("unexpected P5-D grade")
    return {
        "schema_version": "stage9-lane-b-token-presentation-v0.6",
        "status": "TOKEN_LEVEL_CORRECTION_PENDING_ABHAY_RECHECK",
        "vision_boundary": "HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY",
        "correction_scope": list(TARGETS),
        "revised_entries": revised,
        "accepted_unchanged": {
            "Lane-A": "10/10 assertions independently accepted",
            "P5-D": "NOT_BUILT_IN_DECLARED_SCOPE independently accepted",
        },
        "grade_strength_change": "NONE",
        "evidence_change": "NONE",
        "stage9_closed": False,
        "stage10_authorized": False,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--freeze-manifest", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--manifest-output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    freeze_path = args.freeze_manifest.resolve()
    output = args.output.resolve()
    manifest_output = args.manifest_output.resolve()
    for path in (freeze_path, output, manifest_output):
        path.relative_to(root)
    freeze = load_json(freeze_path)
    frozen_at = datetime.fromisoformat(freeze["freeze_created_at_utc"].replace("Z", "+00:00"))
    generated_at = datetime.now(timezone.utc)
    if freeze.get("status") != "FROZEN_BEFORE_V0.6_TOKEN_PRESENTATION" or generated_at <= frozen_at:
        raise PresentationError("freeze-before-run failed")

    source_paths = {
        "rules": root / "experiments/stage9/recorded-reality/pre-live-v0.4/P5-GRADE-RULES-v0.4.json",
        "package": root / "experiments/stage9/recorded-reality/run-v0.4/LANE-B-EVIDENCE-PACKAGE-v0.4.json",
        "grades": root / "experiments/stage9/recorded-reality/run-v0.4/LANE-B-GRADE-RESULT-v0.4.json",
        "reviewer_reply": root / "docs/research/purpose-to-reality/STAGE-9-INDEPENDENT-REPRODUCTION-REPLY-ABHAY-COMPLETE-2026-08-20.md",
    }
    observed_hashes = {name: digest(path.read_bytes()) for name, path in source_paths.items()}
    if observed_hashes != EXPECTED_SOURCE_HASHES:
        raise PresentationError(f"source identity mismatch: {observed_hashes}")
    payload = build_payload(
        load_json(source_paths["rules"]),
        load_json(source_paths["package"]),
        load_json(source_paths["grades"]),
        source_paths["reviewer_reply"].read_text(encoding="utf-8"),
    )
    value = {
        **payload,
        "generated_at_utc": generated_at.isoformat().replace("+00:00", "Z"),
        "freeze_manifest": {
            "path": freeze_path.relative_to(root).as_posix(),
            "sha256": digest(freeze_path.read_bytes()),
        },
        "source_hashes": observed_hashes,
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(value, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8", newline="\n")
    manifest = {
        "schema_version": "stage9-v0.6-token-presentation-run-manifest",
        "status": value["status"],
        "output": {
            "path": output.relative_to(root).as_posix(),
            "bytes": output.stat().st_size,
            "sha256": digest(output.read_bytes()),
        },
        "source_hashes": observed_hashes,
        "freeze_manifest_sha256": digest(freeze_path.read_bytes()),
        "stage9_closed": False,
        "stage10_authorized": False,
    }
    manifest_output.write_text(json.dumps(manifest, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps({"status": value["status"], "revised_entries": len(value["revised_entries"]), "output_sha256": manifest["output"]["sha256"], "manifest_sha256": digest(manifest_output.read_bytes())}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
