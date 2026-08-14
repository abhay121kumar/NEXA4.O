#!/usr/bin/env python3
"""Fail-closed Stage 7 truth-set validator with no third-party dependency."""

from __future__ import annotations

import argparse
import csv
import json
import re
import sys
from datetime import datetime, timedelta
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[4]
DEFAULT_SCHEMA = Path(__file__).with_name("TRUTH-SET-SCHEMA-v0.2.json")
DEFAULT_MANIFEST = ROOT / "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv"
DEFAULT_TASKS = ROOT / "experiments/stage7/evaluation/questions-and-tasks/QUESTION-TASK-ID-REGISTRY-v0.1.json"

UNIT_TYPES = {"fact", "relationship", "qualified_status", "missing_evidence", "contradiction_dispute"}
STATUSES = {
    "affirmed", "negated", "proposed", "open", "released", "tested", "blocked",
    "non_blocking", "superseded", "missing", "not_found_in_frozen_corpus",
    "undetermined", "hold", "disputed", "not_applicable",
}
MISSING_STATUSES = {"missing", "not_found_in_frozen_corpus", "undetermined", "hold"}
CRITICAL_TAGS = {"authority", "release", "closure", "safety", "missing_evidence", "hidden_blocker"}
EVIDENCE_ROLES = {"direct", "context", "contradictory", "search_scope", "authority_boundary"}
TIME_PRECISIONS = {"instant", "day", "month", "year", "interval", "not_established", "not_applicable"}
SHA256_RE = re.compile(r"^[A-F0-9]{64}$")
ROW_ID_RE = re.compile(r"^T[0-9]{4,}$")


def error(code: str, row: str, message: str) -> dict[str, str]:
    return {"code": code, "row_id": row, "message": message}


def load_json(path: Path) -> Any:
    with path.open("r", encoding="utf-8") as stream:
        return json.load(stream)


def load_contract(schema_path: Path, manifest_path: Path, task_path: Path) -> tuple[dict[str, Any], dict[str, dict[str, str]], set[str], list[dict[str, str]]]:
    schema = load_json(schema_path)
    with manifest_path.open("r", encoding="utf-8", newline="") as stream:
        manifest_rows = list(csv.DictReader(stream))
    manifest = {row["source_id"]: row for row in manifest_rows}
    semantic_ids = {row["source_id"] for row in manifest_rows if row["scope"] == "semantic"}
    task_registry = load_json(task_path)
    task_ids = {entry["id"] for entry in task_registry["task_ids"]}

    contract_errors: list[dict[str, str]] = []
    schema_source_ids = set(schema["$defs"]["evidence_reference"]["properties"]["source_id"]["enum"])
    schema_task_ids = set(schema["properties"]["question_task_applicability"]["items"]["enum"])
    if schema_source_ids != semantic_ids:
        contract_errors.append(error("SCHEMA_MANIFEST_DRIFT", "<contract>", f"schema sources {sorted(schema_source_ids)} != semantic manifest sources {sorted(semantic_ids)}"))
    if schema_task_ids != task_ids:
        contract_errors.append(error("SCHEMA_TASK_REGISTRY_DRIFT", "<contract>", f"schema tasks {sorted(schema_task_ids)} != registry tasks {sorted(task_ids)}"))
    return schema, manifest, task_ids, contract_errors


def validate_time(value: Any, field: str, row_id: str, errors: list[dict[str, str]]) -> None:
    if not isinstance(value, dict):
        errors.append(error("TIME_INVALID", row_id, f"{field} must be an object"))
        return
    if set(value) != {"value", "precision", "basis"}:
        errors.append(error("TIME_FIELDS_INVALID", row_id, f"{field} must contain exactly value, precision, basis"))
    if value.get("precision") not in TIME_PRECISIONS:
        errors.append(error("TIME_PRECISION_INVALID", row_id, f"{field}.precision is invalid"))
    if not isinstance(value.get("basis"), str) or not value.get("basis", "").strip():
        errors.append(error("TIME_BASIS_EMPTY", row_id, f"{field}.basis is required"))


def validate_document(document: Any, schema_path: Path = DEFAULT_SCHEMA, manifest_path: Path = DEFAULT_MANIFEST, task_path: Path = DEFAULT_TASKS, final: bool = False) -> list[dict[str, str]]:
    schema, manifest, task_ids, errors = load_contract(schema_path, manifest_path, task_path)
    required = set(schema["required"])
    allowed = set(schema["properties"])

    if isinstance(document, dict) and "truth_units" in document:
        rows = document["truth_units"]
    else:
        rows = document
    if not isinstance(rows, list):
        return errors + [error("DOCUMENT_NOT_ARRAY", "<document>", "truth set must be an array or {truth_units: [...]} object")]

    seen_ids: set[str] = set()
    seen_keys: set[str] = set()
    for index, row in enumerate(rows):
        fallback_id = f"<row:{index}>"
        if not isinstance(row, dict):
            errors.append(error("ROW_NOT_OBJECT", fallback_id, "truth row must be an object"))
            continue
        row_id = row.get("row_id", fallback_id)
        missing = sorted(required - set(row))
        unknown = sorted(set(row) - allowed)
        if missing:
            errors.append(error("REQUIRED_FIELD_MISSING", row_id, f"missing fields: {missing}"))
        if unknown:
            errors.append(error("ADDITIONAL_FIELD", row_id, f"unknown fields: {unknown}"))
        if not isinstance(row_id, str) or not ROW_ID_RE.fullmatch(row_id):
            errors.append(error("ROW_ID_INVALID", str(row_id), "row_id must match T[0-9]{4,}"))
        elif row_id in seen_ids:
            errors.append(error("ROW_ID_DUPLICATE", row_id, "duplicate row_id"))
        else:
            seen_ids.add(row_id)

        key = row.get("proposition_key")
        if not isinstance(key, str) or not key.strip():
            errors.append(error("PROPOSITION_KEY_EMPTY", row_id, "proposition_key is required"))
        elif key in seen_keys:
            errors.append(error("PROPOSITION_KEY_DUPLICATE", row_id, "duplicate proposition_key/paraphrase"))
        else:
            seen_keys.add(key)

        if row.get("index_pointer_relation") not in {"inside_named_locator", "outside_named_locator", "whole_document_context"}:
            errors.append(error("INDEX_POINTER_RELATION_INVALID", row_id, "index_pointer_relation is invalid"))

        unit_type = row.get("unit_type")
        if unit_type not in UNIT_TYPES:
            errors.append(error("UNIT_TYPE_INVALID", row_id, f"invalid unit_type: {unit_type!r}"))
        for field in ("subject", "predicate", "author_id", "adjudication_note"):
            if not isinstance(row.get(field), str) or not row.get(field, "").strip():
                errors.append(error("TEXT_FIELD_EMPTY", row_id, f"{field} must be non-empty text"))
        if not isinstance(row.get("object_or_value"), (str, int, float, bool, type(None))):
            errors.append(error("OBJECT_VALUE_INVALID", row_id, "object_or_value must be a JSON scalar or null"))

        applicability = row.get("applicability")
        if not isinstance(applicability, dict) or set(applicability) != {"project", "configuration", "model", "scope_note"}:
            errors.append(error("APPLICABILITY_INVALID", row_id, "applicability fields are invalid"))
        elif applicability.get("project") != "Herschel/SPIRE" or any(not isinstance(applicability.get(k), str) or not applicability[k].strip() for k in ("configuration", "model", "scope_note")):
            errors.append(error("APPLICABILITY_INVALID", row_id, "applicability values are invalid"))

        validate_time(row.get("valid_time"), "valid_time", row_id, errors)
        validate_time(row.get("known_at_time"), "known_at_time", row_id, errors)
        status = row.get("expected_polarity_status")
        if status not in STATUSES:
            errors.append(error("STATUS_INVALID", row_id, f"invalid status: {status!r}"))

        criticality = row.get("criticality")
        tags = row.get("critical_gate_tags")
        if criticality not in {"critical", "non_critical"}:
            errors.append(error("CRITICALITY_INVALID", row_id, f"invalid criticality: {criticality!r}"))
        if not isinstance(tags, list) or any(not isinstance(tag, str) for tag in tags) or len(tags) != len(set(tags)) or any(tag not in CRITICAL_TAGS for tag in tags):
            errors.append(error("CRITICAL_TAGS_INVALID", row_id, "critical_gate_tags must be a unique allowed list"))
        elif criticality == "critical" and not tags:
            errors.append(error("CRITICAL_TAGS_EMPTY", row_id, "critical rows require at least one critical gate tag"))
        elif criticality == "non_critical" and tags:
            errors.append(error("NONCRITICAL_TAGS_PRESENT", row_id, "non-critical rows cannot carry critical gate tags"))

        evidence = row.get("evidence")
        search_scope_count = 0
        if not isinstance(evidence, list) or not evidence:
            errors.append(error("EVIDENCE_EMPTY", row_id, "at least one evidence reference is required"))
        else:
            for position, ref in enumerate(evidence):
                if not isinstance(ref, dict):
                    errors.append(error("EVIDENCE_INVALID", row_id, f"evidence[{position}] must be an object"))
                    continue
                if set(ref) != {"source_id", "source_sha256", "locator", "evidence_role"}:
                    errors.append(error("EVIDENCE_FIELDS_INVALID", row_id, f"evidence[{position}] fields are invalid"))
                source_id = ref.get("source_id")
                source_hash = ref.get("source_sha256")
                role = ref.get("evidence_role")
                if source_id not in manifest:
                    errors.append(error("SOURCE_ID_UNKNOWN", row_id, f"unknown source_id: {source_id!r}"))
                elif manifest[source_id]["scope"] != "semantic":
                    errors.append(error("NON_SEMANTIC_SOURCE", row_id, f"{source_id} is exchange-only and cannot establish truth"))
                elif source_hash != manifest[source_id]["sha256"]:
                    errors.append(error("SOURCE_HASH_MISMATCH", row_id, f"{source_id} hash does not match C2 manifest"))
                if not isinstance(source_hash, str) or not SHA256_RE.fullmatch(source_hash):
                    errors.append(error("SOURCE_HASH_FORMAT", row_id, f"evidence[{position}] hash format is invalid"))
                if role not in EVIDENCE_ROLES:
                    errors.append(error("EVIDENCE_ROLE_INVALID", row_id, f"invalid evidence role: {role!r}"))
                if role == "search_scope":
                    search_scope_count += 1
                if not isinstance(ref.get("locator"), str) or not ref.get("locator", "").strip():
                    errors.append(error("LOCATOR_EMPTY", row_id, f"evidence[{position}] locator is empty"))

        if unit_type == "missing_evidence":
            if status not in MISSING_STATUSES:
                errors.append(error("MISSING_STATUS_INVALID", row_id, f"missing_evidence cannot use status {status!r}"))
            if search_scope_count < 1:
                errors.append(error("MISSING_SEARCH_SCOPE", row_id, "missing_evidence requires at least one search_scope evidence reference"))

        applicable = row.get("question_task_applicability")
        if not isinstance(applicable, list) or not applicable or any(not isinstance(item, str) for item in applicable) or len(applicable) != len(set(applicable)):
            errors.append(error("TASK_APPLICABILITY_INVALID", row_id, "task applicability must be a non-empty unique list"))
        else:
            for task_id in applicable:
                if task_id not in task_ids:
                    errors.append(error("TASK_ID_INVALID", row_id, f"unregistered task ID: {task_id!r}"))

        aliases = row.get("permitted_normalized_aliases")
        if not isinstance(aliases, list) or any(not isinstance(item, str) for item in aliases) or len(aliases) != len(set(aliases)) or any(not item.strip() for item in aliases):
            errors.append(error("ALIASES_INVALID", row_id, "aliases must be unique non-empty strings"))

        timestamp = row.get("authoring_timestamp_utc")
        if not isinstance(timestamp, str):
            errors.append(error("AUTHORING_TIMESTAMP_INVALID", row_id, "authoring timestamp is required"))
        else:
            try:
                parsed = datetime.fromisoformat(timestamp.replace("Z", "+00:00"))
                if parsed.utcoffset() != timedelta(0):
                    raise ValueError("timestamp is not UTC")
            except ValueError:
                errors.append(error("AUTHORING_TIMESTAMP_INVALID", row_id, "authoring timestamp must be ISO-8601 UTC"))

        review_status = row.get("review_status")
        if review_status is not None and review_status not in {"not_assigned", "pass", "fix", "hold", "adjudicated"}:
            errors.append(error("REVIEW_STATUS_INVALID", row_id, "review_status is invalid"))
        panel_id = row.get("review_panel_id")
        if panel_id is not None and (not isinstance(panel_id, str) or not panel_id.strip()):
            errors.append(error("REVIEW_PANEL_ID_INVALID", row_id, "review_panel_id must be non-empty text or null"))
    if final:
        if len(rows) != 250:
            errors.append(error("FINAL_ROW_COUNT", "<document>", f"final truth set requires exactly 250 rows, found {len(rows)}"))
        critical_count = sum(1 for row in rows if isinstance(row, dict) and row.get("criticality") == "critical")
        if not 50 <= critical_count <= 75:
            errors.append(error("CRITICAL_LOAD_OUTSIDE_ALERT", "<document>", f"critical row count {critical_count} is outside the frozen 50-75 alert band; audit or pre-C4 D4 amendment required"))
        outside_rows = [row for row in rows if isinstance(row, dict) and row.get("index_pointer_relation") == "outside_named_locator"]
        outside_sources = {
            ref.get("source_id")
            for row in outside_rows
            for ref in row.get("evidence", [])
            if isinstance(ref, dict) and ref.get("evidence_role") == "direct"
        }
        if len(outside_rows) < 25:
            errors.append(error("INDEX_CURATION_DIVERSITY_LOW", "<document>", "final truth set requires at least 25 units outside SOURCE-INDEX named locators"))
        if len(outside_sources) < 5:
            errors.append(error("INDEX_CURATION_SOURCE_DIVERSITY_LOW", "<document>", "outside-index units must span at least five semantic sources"))
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("truth_set", type=Path)
    parser.add_argument("--schema", type=Path, default=DEFAULT_SCHEMA)
    parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument("--tasks", type=Path, default=DEFAULT_TASKS)
    parser.add_argument("--partial", action="store_true", help="validate an authoring batch without final 250-row aggregate gates")
    args = parser.parse_args()
    try:
        document = load_json(args.truth_set)
        errors = validate_document(document, args.schema, args.manifest, args.tasks, final=not args.partial)
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as exc:
        print(json.dumps({"status": "FAIL", "code": "VALIDATOR_INPUT_ERROR", "message": str(exc)}))
        return 2
    if errors:
        print(json.dumps({"status": "FAIL", "error_count": len(errors), "errors": errors}, indent=2))
        return 1
    print(json.dumps({"status": "PASS", "row_count": len(document.get("truth_units", [])) if isinstance(document, dict) else len(document)}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
