"""Synthetic-only C6 registry, exchange, and reproducibility preflight."""

from __future__ import annotations

import base64
import hashlib
import json
import re
import unicodedata
from typing import Any


EXPECTED_QUESTIONS = frozenset({
    "Q-SCALE-CONFIG", "Q-FANOUT", "Q-MISSED-IMPACT", "Q-FALSE-POSITIVE",
    "Q-TRAVERSAL-LATENCY", "Q-INVALIDATION", "Q-REEVALUATION-COST",
    "Q-RECOVERY-TIME", "Q-GROWTH", "Q-CONCURRENT-APPEND",
    "Q-CONFLICT-BEHAVIOR", "Q-BITEMPORAL-LATENCY", "Q-HISTORY-COST",
    "Q-CAPABILITY-ISOLATION", "Q-DETERMINISTIC-REPLAY",
    "Q-EVALUATOR-INDEPENDENCE", "Q-WORKSPACE-DELTA", "Q-DUPLICATE-DELIVERY",
    "Q-ISSUED-REPRODUCIBILITY", "Q-AUDIT-EXPORT",
})
MANDATORY_Q8 = frozenset({
    "Q-SCALE-CONFIG", "Q-FANOUT", "Q-MISSED-IMPACT", "Q-FALSE-POSITIVE",
    "Q-TRAVERSAL-LATENCY", "Q-INVALIDATION", "Q-REEVALUATION-COST",
    "Q-RECOVERY-TIME", "Q-GROWTH",
})
DISPOSITIONS = frozenset({"applicable", "deferred_scale", "conditional", "not_applicable"})
POST_RESULT_FIELDS = frozenset({
    "observed", "observations", "result", "verdict", "pass", "passed",
    "measured_value", "completed_at_utc", "post_result_disposition",
})
RULE = re.compile(r"^[a-z_]+ (?:<=|>=|==) [0-9.]+(?: AND [a-z_]+ (?:<=|>=|==) [0-9.]+)*$")


class PreflightError(ValueError):
    pass


def _object(value: Any, name: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise PreflightError(f"{name} must be an object")
    return value


def _array(value: Any, name: str) -> list[Any]:
    if not isinstance(value, list):
        raise PreflightError(f"{name} must be an array")
    return value


def validate_registry(registry: Any) -> dict[str, Any]:
    registry = _object(registry, "registry")
    if registry.get("status") != "PRE-REGISTERED-NOT-RUN":
        raise PreflightError("registry status must remain PRE-REGISTERED-NOT-RUN")
    questions = _array(registry.get("questions"), "questions")
    by_id: dict[str, dict[str, Any]] = {}
    for raw in questions:
        question = _object(raw, "question")
        forbidden = sorted(POST_RESULT_FIELDS & question.keys())
        if forbidden:
            raise PreflightError(f"post-result fields are forbidden: {', '.join(forbidden)}")
        question_id = question.get("question_id")
        if question_id in by_id:
            raise PreflightError(f"duplicate question_id: {question_id}")
        if question_id not in EXPECTED_QUESTIONS:
            raise PreflightError(f"unknown question_id: {question_id}")
        if question.get("mandatory_q8") is not (question_id in MANDATORY_Q8):
            raise PreflightError(f"mandatory_q8 classification mismatch: {question_id}")
        disposition = question.get("disposition")
        if disposition not in DISPOSITIONS:
            raise PreflightError(f"invalid disposition: {question_id}")
        reason = question.get("reason")
        evidence = question.get("evidence_refs")
        if not isinstance(reason, str) or not reason.strip():
            raise PreflightError(f"missing reason: {question_id}")
        if not isinstance(evidence, list) or not evidence or not all(isinstance(item, str) and item.strip() for item in evidence):
            raise PreflightError(f"missing evidence_refs: {question_id}")
        threshold = _object(question.get("threshold"), f"threshold:{question_id}")
        forbidden_threshold = sorted(POST_RESULT_FIELDS & threshold.keys())
        if forbidden_threshold:
            raise PreflightError(
                f"post-result threshold fields are forbidden: {', '.join(forbidden_threshold)}"
            )
        if not isinstance(threshold.get("metric"), str) or not threshold["metric"].strip():
            raise PreflightError(f"missing threshold metric: {question_id}")
        if not isinstance(threshold.get("rule"), str) or not RULE.fullmatch(threshold["rule"]):
            raise PreflightError(f"missing or non-executable threshold rule: {question_id}")
        if not isinstance(threshold.get("zero_tolerance"), bool):
            raise PreflightError(f"zero_tolerance must be boolean: {question_id}")
        if disposition == "not_applicable" and len(evidence) < 2:
            raise PreflightError(f"N/A requires reason and architecture evidence: {question_id}")
        if question.get("run_state") != "NOT_RUN":
            raise PreflightError(f"pre-registration run_state must remain NOT_RUN: {question_id}")
        if question.get("required_before_c9") is not True:
            raise PreflightError(f"question must remain required before C9: {question_id}")
        by_id[question_id] = question
    missing = sorted(EXPECTED_QUESTIONS - by_id.keys())
    if missing:
        raise PreflightError(f"missing benchmark questions: {', '.join(missing)}")
    return {
        "valid": True,
        "question_count": len(by_id),
        "mandatory_q8_count": sum(1 for item in by_id.values() if item["mandatory_q8"]),
        "run_state": "NOT_RUN",
        "c6_pass": False,
    }


def evaluate_threshold(rule: str, observations: Any) -> bool:
    observations = _object(observations, "observations")
    clauses = rule.split(" AND ")
    for clause in clauses:
        name, operator, raw_limit = clause.split(" ")
        value = observations.get(name)
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise PreflightError(f"missing numeric observation: {name}")
        limit = float(raw_limit)
        passed = {"<=": value <= limit, ">=": value >= limit, "==": value == limit}[operator]
        if not passed:
            return False
    return True


def benchmark_fixture(payload: Any) -> dict[str, Any]:
    payload = _object(payload, "benchmark fixture")
    rule = payload.get("rule")
    if not isinstance(rule, str) or not RULE.fullmatch(rule):
        raise PreflightError("benchmark fixture requires an executable rule")
    passed = evaluate_threshold(rule, payload.get("observations"))
    return {"kind": "benchmark", "pass": passed, "rule": rule}


def _decode(value: Any, name: str) -> bytes:
    if not isinstance(value, str):
        raise PreflightError(f"{name} must be base64 text")
    try:
        return base64.b64decode(value, validate=True)
    except ValueError as exc:
        raise PreflightError(f"invalid base64: {name}") from exc


def _sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def validate_exchange(payload: Any) -> dict[str, Any]:
    payload = _object(payload, "exchange fixture")
    failures: list[str] = []
    markers: list[str] = []
    attachment_ids: set[str] = set()
    for raw in _array(payload.get("attachments"), "attachments"):
        item = _object(raw, "attachment")
        item_id = item.get("attachment_id")
        if not isinstance(item_id, str) or not item_id or item_id in attachment_ids:
            raise PreflightError("attachment_id must be unique and non-empty")
        attachment_ids.add(item_id)
        kind = item.get("format")
        if kind not in {"PDF", "CFB"}:
            raise PreflightError(f"unsupported attachment format: {kind}")
        admitted = _decode(item.get("admitted_base64"), f"{item_id}.admitted_base64")
        exported = _decode(item.get("exported_base64"), f"{item_id}.exported_base64")
        if item.get("declared_bytes") != len(admitted) or item.get("declared_sha256") != _sha(admitted):
            failures.append(f"ADMISSION_IDENTITY:{item_id}")
        if admitted != exported:
            failures.append(f"ROUND_TRIP_BYTES:{item_id}")
        if kind == "PDF" and (not isinstance(item.get("page_count"), int) or item["page_count"] <= 0):
            failures.append(f"PDF_PAGE_INVENTORY:{item_id}")
        if kind == "PDF" and not admitted.startswith(b"%PDF-"):
            failures.append(f"PDF_SIGNATURE:{item_id}")
        if kind == "CFB" and (not isinstance(item.get("sheet_inventory"), list) or not item["sheet_inventory"]):
            failures.append(f"CFB_SHEET_INVENTORY:{item_id}")
        if kind == "CFB" and not admitted.startswith(bytes.fromhex("D0CF11E0A1B11AE1")):
            failures.append(f"CFB_SIGNATURE:{item_id}")
        for field in ("unsupported_features", "lossy_features"):
            values = item.get(field)
            if not isinstance(values, list):
                raise PreflightError(f"explicit {field} array required: {item_id}")
            for value in values:
                if not isinstance(value, str) or not value.strip():
                    raise PreflightError(f"invalid {field} marker: {item_id}")
                markers.append(f"{item_id}:{field}:{value}")

    for raw in _array(payload.get("normalized_exports"), "normalized_exports"):
        export = _object(raw, "normalized export")
        export_id = export.get("export_id")
        if export.get("format") not in {"JSON", "CSV"}:
            raise PreflightError(f"normalized export format must be JSON or CSV: {export_id}")
        required = export.get("required_fields")
        records = export.get("records")
        if not isinstance(required, list) or not required or len(required) != len(set(required)):
            raise PreflightError(f"required_fields must be a unique non-empty array: {export_id}")
        marker_fields = {"schema_version", "stable_id", "unsupported", "lossy"}
        if not marker_fields.issubset(required):
            raise PreflightError(f"normalized export omits mandatory identity/loss markers: {export_id}")
        if not isinstance(records, list):
            raise PreflightError(f"records must be an array: {export_id}")
        for index, record in enumerate(records):
            if not isinstance(record, dict):
                raise PreflightError(f"record must be an object: {export_id}:{index}")
            missing = sorted(set(required) - record.keys())
            if missing:
                failures.append(f"NORMALIZED_FIELD_DROP:{export_id}:{index}:{','.join(missing)}")
            elif not isinstance(record["unsupported"], list) or not isinstance(record["lossy"], list):
                failures.append(f"NORMALIZED_MARKER_TYPE:{export_id}:{index}")
        first = _decode(export.get("first_bytes_base64"), f"{export_id}.first")
        second = _decode(export.get("second_bytes_base64"), f"{export_id}.second")
        if first != second:
            failures.append(f"NORMALIZED_NONDETERMINISM:{export_id}")

    audit = _object(payload.get("audit_packet"), "audit_packet")
    artifacts: dict[str, str] = {}
    for raw in _array(audit.get("artifacts"), "audit_packet.artifacts"):
        artifact = _object(raw, "audit artifact")
        ref_id = artifact.get("ref_id")
        data = _decode(artifact.get("bytes_base64"), f"audit:{ref_id}")
        if not isinstance(ref_id, str) or not ref_id or ref_id in artifacts:
            raise PreflightError("audit artifact ref_id must be unique and non-empty")
        actual = _sha(data)
        artifacts[ref_id] = actual
        if artifact.get("sha256") != actual:
            failures.append(f"AUDIT_ARTIFACT_HASH:{ref_id}")
    for raw in _array(audit.get("references"), "audit_packet.references"):
        reference = _object(raw, "audit reference")
        ref_id = reference.get("ref_id")
        if ref_id not in artifacts:
            failures.append(f"AUDIT_REFERENCE_MISSING:{ref_id}")
        elif reference.get("expected_sha256") != artifacts[ref_id]:
            failures.append(f"AUDIT_REFERENCE_HASH:{ref_id}")
    failures = sorted(set(failures))
    return {"kind": "exchange", "pass": not failures, "failures": failures, "explicit_markers": sorted(markers)}


def _semantic(value: Any) -> tuple[str, ...]:
    values = _array(value, "semantic_set")
    normalized = []
    for item in values:
        if not isinstance(item, str) or not item.strip():
            raise PreflightError("semantic set values must be non-empty strings")
        normalized.append(" ".join(unicodedata.normalize("NFKC", item).casefold().split()))
    if len(normalized) != len(set(normalized)):
        raise PreflightError("semantic set contains duplicates after normalization")
    return tuple(sorted(normalized))


def validate_reproducibility(payload: Any) -> dict[str, Any]:
    payload = _object(payload, "reproducibility fixture")
    interpretation_equal = _semantic(payload.get("interpretation_run_a")) == _semantic(payload.get("interpretation_run_b"))
    governed_equal = _decode(payload.get("governed_run_a_base64"), "governed_run_a") == _decode(payload.get("governed_run_b_base64"), "governed_run_b")
    failures = []
    if not interpretation_equal:
        failures.append("INTERPRETATION_SEMANTIC_DIVERGENCE")
    if not governed_equal:
        failures.append("GOVERNED_BYTE_DIVERGENCE")
    return {"kind": "reproducibility", "pass": not failures, "interpretation_semantic_equal": interpretation_equal, "governed_byte_equal": governed_equal, "failures": failures}


def evaluate_document(payload: Any) -> dict[str, Any]:
    payload = _object(payload, "input")
    kind = payload.get("kind")
    if kind == "registry":
        return {"kind": "registry", **validate_registry(payload.get("registry"))}
    if kind == "benchmark":
        return benchmark_fixture(payload)
    if kind == "exchange":
        return validate_exchange(payload)
    if kind == "reproducibility":
        return validate_reproducibility(payload)
    raise PreflightError("kind must be registry, benchmark, exchange, or reproducibility")
