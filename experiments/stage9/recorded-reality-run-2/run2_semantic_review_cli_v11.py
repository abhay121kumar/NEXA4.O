"""Automated-preflight CLI for the Run-2 v1.1 semantic review.

The machine performs every deterministic check before presenting any question. The
reviewer supplies only predicate-to-evidence and overall-boundary judgments.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("run2_candidate_v11", HERE / "run2_candidate_v11.py")
CANDIDATE_ENGINE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(CANDIDATE_ENGINE)

JUDGMENTS = {"ACCEPT", "CORRECT", "REVIEWER_HOLD"}
BOUNDARY_JUDGMENTS = {"PASS", "HOLD"}


class ReviewError(ValueError):
    pass


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_object(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise ReviewError(f"INVALID_JSON:{path}:{exc}") from exc
    if not isinstance(value, dict):
        raise ReviewError(f"JSON_ROOT_NOT_OBJECT:{path}")
    return value


def project_path(root: Path, raw: str) -> Path:
    if not isinstance(raw, str) or not raw:
        raise ReviewError("INVALID_PROJECT_PATH")
    candidate = (root / raw).resolve()
    try:
        candidate.relative_to(root)
    except ValueError as exc:
        raise ReviewError(f"PATH_OUTSIDE_PROJECT:{raw}") from exc
    return candidate


def validate_config(config: dict[str, Any]) -> None:
    required_strings = (
        "schema_version", "reviewer_id", "candidate_path", "candidate_sha256",
        "custody_manifest_path", "workflow_rule_path",
    )
    for key in required_strings:
        if not isinstance(config.get(key), str) or not config[key]:
            raise ReviewError(f"CONFIG_REQUIRED_STRING:{key}")
    if config["schema_version"] != "run2-semantic-review-config-v1.1":
        raise ReviewError("CONFIG_SCHEMA_VERSION_MISMATCH")
    if config["reviewer_id"] != "Abhay":
        raise ReviewError("REVIEWER_ID_MISMATCH")
    expected = [f"R2A-{number:03d}" for number in range(1, 12)]
    if config.get("assertion_ids") != expected:
        raise ReviewError("CONFIG_ASSERTION_SET_MISMATCH")


def automated_preflight(root: Path, config_path: Path, freeze_path: Path) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    root = root.resolve()
    config_path = config_path.resolve()
    freeze_path = freeze_path.resolve()
    config_path.relative_to(root)
    freeze_path.relative_to(root)
    config = load_object(config_path)
    validate_config(config)
    freeze = load_object(freeze_path)
    if freeze.get("schema_version") != "run2-semantic-review-controls-freeze-v1.1":
        raise ReviewError("FREEZE_SCHEMA_VERSION_MISMATCH")
    if freeze.get("status") != "FROZEN_BEFORE_REVIEW_SESSION":
        raise ReviewError("FREEZE_STATUS_MISMATCH")

    failures: list[str] = []
    frozen_paths: set[Path] = set()
    files = freeze.get("files")
    if not isinstance(files, list) or not files:
        raise ReviewError("FREEZE_FILES_INVALID")
    for row in files:
        if not isinstance(row, dict):
            failures.append("FREEZE_FILE_ROW_INVALID")
            continue
        path = project_path(root, row.get("path"))
        frozen_paths.add(path)
        if not path.is_file():
            failures.append(f"REQUIRED_FILE_MISSING:{row.get('path')}")
            continue
        if path.stat().st_size != row.get("bytes"):
            failures.append(f"BYTE_LENGTH_MISMATCH:{row.get('path')}")
        if sha256_file(path) != row.get("sha256"):
            failures.append(f"SHA256_MISMATCH:{row.get('path')}")
    if config_path not in frozen_paths:
        failures.append("CONFIG_NOT_BOUND_BY_FREEZE")

    candidate_path = project_path(root, config["candidate_path"])
    custody_path = project_path(root, config["custody_manifest_path"])
    workflow_rule_path = project_path(root, config["workflow_rule_path"])
    for label, path in (
        ("CANDIDATE", candidate_path), ("CUSTODY", custody_path), ("WORKFLOW_RULE", workflow_rule_path)
    ):
        if path not in frozen_paths:
            failures.append(f"{label}_NOT_BOUND_BY_FREEZE")
    if candidate_path.is_file() and sha256_file(candidate_path) != config["candidate_sha256"]:
        failures.append("CANDIDATE_CONFIG_HASH_MISMATCH")
    if failures:
        raise ReviewError("AUTOMATED_PREFLIGHT_RED:" + "|".join(failures))

    candidate = load_object(candidate_path)
    candidate_result = CANDIDATE_ENGINE.verify_candidate(root, candidate)
    if candidate_result.get("status") != "PASS":
        reasons = ",".join(row.get("reason", "UNKNOWN") for row in candidate_result.get("failures", []))
        raise ReviewError(f"CANDIDATE_MECHANICAL_VERIFICATION_RED:{reasons}")
    if candidate.get("package_state") != "NOT_PROMOTABLE_PENDING_INDEPENDENT_SEMANTIC_REVIEW":
        raise ReviewError("CANDIDATE_NOT_FAIL_CLOSED")
    ids = [row.get("assertion_id") for row in candidate.get("assertions", [])]
    if ids != config["assertion_ids"]:
        raise ReviewError("CANDIDATE_ASSERTION_SET_MISMATCH")

    custody = load_object(custody_path)
    source_map = {row.get("source_id"): row for row in custody.get("sources", [])}
    if set(source_map) != {"R2-S01", "R2-S02", "R2-S03"}:
        raise ReviewError("CUSTODY_SOURCE_SET_MISMATCH")

    preflight = {
        "status": "PASS",
        "verified_at_utc": utc_now(),
        "freeze_sha256": sha256_file(freeze_path),
        "config_sha256": sha256_file(config_path),
        "candidate_sha256": sha256_file(candidate_path),
        "frozen_files_checked": len(files),
        "assertions_checked": candidate_result["assertions_checked"],
        "quote_checks": candidate_result["quote_checks"],
        "scan_checks": candidate_result["scan_checks"],
        "source_hashes_checked": len(source_map),
        "meaning": "All deterministic checks passed; semantic predicates remain unjudged.",
    }
    return config, candidate, {"preflight": preflight, "source_map": source_map}


def parse_judgment(raw: str, allowed: set[str]) -> tuple[str, str]:
    name, separator, reason = raw.strip().partition(" ")
    normalized = name.upper()
    if normalized not in allowed or not separator or not reason.strip():
        raise ReviewError("INVALID_JUDGMENT_OR_MISSING_REASON")
    return normalized, reason.strip()


def new_session(config: dict[str, Any], preflight: dict[str, Any]) -> dict[str, Any]:
    return {
        "schema_version": "run2-semantic-review-session-v1.1",
        "reviewer_id": config["reviewer_id"],
        "candidate_path": config["candidate_path"],
        "candidate_sha256": config["candidate_sha256"],
        "preflight": preflight,
        "started_at_utc": utc_now(),
        "judgments": [],
        "boundary_judgment": None,
        "session_state": "IN_PROGRESS",
    }


def load_or_start_session(path: Path, config: dict[str, Any], preflight: dict[str, Any]) -> dict[str, Any]:
    if not path.exists():
        return new_session(config, preflight)
    session = load_object(path)
    if session.get("schema_version") != "run2-semantic-review-session-v1.1":
        raise ReviewError("CHECKPOINT_SCHEMA_MISMATCH")
    if session.get("reviewer_id") != config["reviewer_id"]:
        raise ReviewError("CHECKPOINT_REVIEWER_MISMATCH")
    if session.get("candidate_sha256") != config["candidate_sha256"]:
        raise ReviewError("CHECKPOINT_CANDIDATE_MISMATCH")
    ids = [row.get("assertion_id") for row in session.get("judgments", [])]
    if ids != config["assertion_ids"][: len(ids)] or len(ids) != len(set(ids)):
        raise ReviewError("CHECKPOINT_JUDGMENT_SEQUENCE_INVALID")
    return session


def atomic_write(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(value, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temporary.replace(path)


def evidence_paths(root: Path, assertion: dict[str, Any], source_map: dict[str, Any]) -> list[Path]:
    seen: set[str] = set()
    paths: list[Path] = []
    for row in assertion.get("evidence", []):
        source_id = row.get("source_id")
        if source_id in seen:
            continue
        seen.add(source_id)
        source = source_map.get(source_id)
        if not source:
            raise ReviewError(f"UNKNOWN_SOURCE_FOR_REVIEW:{source_id}")
        paths.append(project_path(root, source["path"]))
    return paths


def default_launcher(path: Path) -> None:
    startfile = getattr(os, "startfile", None)
    if os.name != "nt" or startfile is None:
        raise ReviewError("WINDOWS_VIEWER_UNAVAILABLE")
    try:
        startfile(str(path))
    except OSError as exc:
        raise ReviewError(f"SOURCE_VIEWER_LAUNCH_FAILED:{path}:{exc}") from exc


def show_assertion(assertion: dict[str, Any]) -> None:
    print("\n" + "=" * 72)
    print(f"{assertion['assertion_id']} | candidate verdict: {assertion['candidate_evidence_verdict']}")
    print(f"Subject: {assertion['subject']}")
    print(f"Predicate: {assertion['predicate']}")
    print(f"Limits: {assertion['limits']}")
    for evidence in assertion.get("evidence", []):
        page = f" page {evidence['page']}" if "page" in evidence else " retained HTML"
        print(f"Evidence: {evidence['source_id']}{page}")
        print(f"Quote: {evidence['verbatim_quote']}")
    for scan in assertion.get("corpus_scans", []):
        print(f"Scan: {scan['regex']} -> {scan['measured_hits']}")
    if assertion.get("corpus_composition"):
        print(f"Corpus composition: {assertion['corpus_composition']}")


def run(
    root: Path,
    config_path: Path,
    freeze_path: Path,
    checkpoint_path: Path,
    output_path: Path,
    *,
    launcher: Callable[[Path], None] = default_launcher,
) -> int:
    root = root.resolve()
    checkpoint_path = checkpoint_path.resolve()
    output_path = output_path.resolve()
    checkpoint_path.relative_to(root)
    output_path.relative_to(root)
    config, candidate, context = automated_preflight(root, config_path, freeze_path)
    preflight = context["preflight"]
    print(
        "AUTOMATED PREFLIGHT PASS — "
        f"{preflight['frozen_files_checked']} frozen files, "
        f"{preflight['source_hashes_checked']} source hashes, "
        f"{preflight['assertions_checked']} assertions, "
        f"{preflight['quote_checks']} quotes, {preflight['scan_checks']} scans."
    )
    print("Human task begins now: semantic predicate-to-evidence judgment only.")
    session = load_or_start_session(checkpoint_path, config, preflight)
    assertions = candidate["assertions"]
    while len(session["judgments"]) < len(assertions):
        assertion = assertions[len(session["judgments"])]
        show_assertion(assertion)
        paths = evidence_paths(root, assertion, context["source_map"])
        if paths:
            input("Press Enter to open the cited retained source automatically.\n")
            for path in paths:
                launcher(path)
        while True:
            raw = input("Judgment [ACCEPT reason | CORRECT reason | REVIEWER_HOLD reason | OPEN | ABORT]: ").strip()
            if raw.upper() == "ABORT":
                atomic_write(checkpoint_path, session)
                print("Stopped. Locked semantic judgments remain in the project-local checkpoint.")
                return 3
            if raw.upper() == "OPEN" and paths:
                for path in paths:
                    launcher(path)
                continue
            try:
                judgment, reason = parse_judgment(raw, JUDGMENTS)
            except ReviewError as exc:
                print(str(exc))
                continue
            session["judgments"].append({
                "assertion_id": assertion["assertion_id"],
                "judgment": judgment,
                "reason": reason,
                "recorded_at_utc": utc_now(),
            })
            atomic_write(checkpoint_path, session)
            break

    if session.get("boundary_judgment") is None:
        print("\nBoundary judgment: do the combined time, family/variant, present-state, design-grade, feasibility, manufacturability, legal-access and release limits prevent overclaim?")
        while True:
            try:
                judgment, reason = parse_judgment(input("Boundary [PASS reason | HOLD reason]: "), BOUNDARY_JUDGMENTS)
            except ReviewError as exc:
                print(str(exc))
                continue
            session["boundary_judgment"] = {
                "judgment": judgment,
                "reason": reason,
                "recorded_at_utc": utc_now(),
            }
            break

    session["reviewer_declaration"] = (
        "I used only the three retained sources, made no edits, and made these judgments myself."
    )
    session["completed_at_utc"] = utc_now()
    session["session_state"] = "COMPLETE_NOT_A_RUN2_CLOSURE"
    atomic_write(checkpoint_path, session)
    atomic_write(output_path, session)
    print(f"Semantic review complete. Canonical output: {output_path}")
    print("Run 2 remains open pending mechanical validation of this receipt and the owner's closure decision.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--freeze", type=Path, required=True)
    parser.add_argument("--checkpoint", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--preflight-only", action="store_true")
    args = parser.parse_args()
    try:
        if args.preflight_only:
            _, _, context = automated_preflight(
                args.project_root.resolve(), args.config.resolve(), args.freeze.resolve()
            )
            print(json.dumps(context["preflight"], indent=2, sort_keys=True))
            return 0
        if args.checkpoint is None or args.output is None:
            raise ReviewError("CHECKPOINT_AND_OUTPUT_REQUIRED_FOR_REVIEW_SESSION")
        return run(args.project_root, args.config, args.freeze, args.checkpoint, args.output)
    except (OSError, ReviewError, ValueError) as exc:
        print(f"AUTOMATED PREFLIGHT/SESSION RED: {exc}")
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
