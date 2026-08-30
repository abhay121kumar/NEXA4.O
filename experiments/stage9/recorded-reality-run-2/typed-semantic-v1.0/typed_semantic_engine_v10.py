"""Domain-erased typed source-assertion engine.

The engine accepts only exact source spans, named captures and frozen transformation
rules. It generates structured predicates; it never accepts authored predicate prose.
"""

from __future__ import annotations

import copy
import hashlib
import json
import re
from pathlib import Path
from typing import Any

from pypdf import PdfReader


ALLOWED_RULES = {
    "SOURCE_LITERAL_CAPTURE",
    "FINITE_SCAN_NON_ENTAILMENT",
    "CLOSED_ROLE_ABSENCE",
}
FORBIDDEN_SPEC_KEYS = {"predicate", "generated_predicate", "typed_predicate", "expected_answer"}


class TypedSemanticError(ValueError):
    pass


def sha256_bytes(value: bytes) -> str:
    return hashlib.sha256(value).hexdigest().upper()


def sha256_file(path: Path) -> str:
    return sha256_bytes(path.read_bytes())


def canonical(value: Any) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def load_object(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise TypedSemanticError(f"INVALID_JSON:{path}:{exc}") from exc
    if not isinstance(value, dict):
        raise TypedSemanticError(f"JSON_ROOT_NOT_OBJECT:{path}")
    return value


def validate_no_authored_predicate(value: Any, path: str = "$") -> None:
    if isinstance(value, dict):
        for key, child in value.items():
            if key in FORBIDDEN_SPEC_KEYS:
                raise TypedSemanticError(f"AUTHORED_PREDICATE_FORBIDDEN:{path}.{key}")
            validate_no_authored_predicate(child, f"{path}.{key}")
    elif isinstance(value, list):
        for index, child in enumerate(value):
            validate_no_authored_predicate(child, f"{path}[{index}]")


def validate_spec(spec: dict[str, Any]) -> None:
    if spec.get("schema_version") != "typed-source-extraction-spec-v1.0":
        raise TypedSemanticError("SPEC_SCHEMA_VERSION_MISMATCH")
    assertions = spec.get("assertions")
    if not isinstance(assertions, list) or not assertions:
        raise TypedSemanticError("SPEC_ASSERTIONS_INVALID")
    validate_no_authored_predicate(spec)
    ids: list[str] = []
    for row in assertions:
        if not isinstance(row, dict):
            raise TypedSemanticError("SPEC_ASSERTION_NOT_OBJECT")
        aid = row.get("assertion_id")
        if not isinstance(aid, str) or not aid:
            raise TypedSemanticError("SPEC_ASSERTION_ID_INVALID")
        ids.append(aid)
        if row.get("rule_id") not in ALLOWED_RULES:
            raise TypedSemanticError(f"SPEC_RULE_INVALID:{aid}")
        if row["rule_id"] == "SOURCE_LITERAL_CAPTURE":
            bindings = row.get("bindings")
            if not isinstance(bindings, list) or not bindings:
                raise TypedSemanticError(f"LITERAL_BINDINGS_INVALID:{aid}")
            if not isinstance(row.get("operator_origin"), dict):
                raise TypedSemanticError(f"OPERATOR_ORIGIN_MISSING:{aid}")
            if not isinstance(row.get("argument_origins"), list) or not row["argument_origins"]:
                raise TypedSemanticError(f"ARGUMENT_ORIGINS_MISSING:{aid}")
    if len(ids) != len(set(ids)):
        raise TypedSemanticError("SPEC_DUPLICATE_ASSERTION_ID")


def source_text(path: Path, content_type: str, page: int | None) -> str:
    if content_type.startswith("application/pdf"):
        if not isinstance(page, int):
            raise TypedSemanticError(f"PDF_PAGE_REQUIRED:{path}")
        reader = PdfReader(path)
        if page < 1 or page > len(reader.pages):
            raise TypedSemanticError(f"PDF_PAGE_OUT_OF_RANGE:{path}:{page}")
        return reader.pages[page - 1].extract_text() or ""
    if page is not None:
        raise TypedSemanticError(f"NON_PDF_PAGE_FORBIDDEN:{path}:{page}")
    return path.read_text(encoding="utf-8", errors="replace")


def verify_binding(root: Path, source_map: dict[str, dict[str, Any]], binding: dict[str, Any]) -> dict[str, Any]:
    required = {"binding_id", "source_id", "exact_span", "capture_regex"}
    if not required.issubset(binding):
        raise TypedSemanticError(f"BINDING_REQUIRED_FIELD_MISSING:{binding.get('binding_id')}")
    source_id = binding["source_id"]
    if source_id not in source_map:
        raise TypedSemanticError(f"UNKNOWN_SOURCE_ID:{source_id}")
    source = source_map[source_id]
    path = (root / source["path"]).resolve()
    path.relative_to(root)
    if not path.is_file():
        raise TypedSemanticError(f"SOURCE_MISSING:{source_id}")
    if path.stat().st_size != source["bytes"] or sha256_file(path) != source["sha256"]:
        raise TypedSemanticError(f"SOURCE_IDENTITY_MISMATCH:{source_id}")
    text = source_text(path, source["content_type"], binding.get("page"))
    span = binding["exact_span"]
    if not isinstance(span, str) or len(span) < 12:
        raise TypedSemanticError(f"EXACT_SPAN_TOO_SHORT:{binding['binding_id']}")
    occurrences = text.count(span)
    if occurrences != 1:
        raise TypedSemanticError(
            f"EXACT_SPAN_NOT_ONCE:{binding['binding_id']}:{occurrences}"
        )
    try:
        pattern = re.compile(binding["capture_regex"], re.DOTALL)
    except (TypeError, re.error) as exc:
        raise TypedSemanticError(f"CAPTURE_REGEX_INVALID:{binding['binding_id']}:{exc}") from exc
    match = pattern.fullmatch(span)
    if match is None:
        raise TypedSemanticError(f"CAPTURE_REGEX_NOT_FULL_SPAN:{binding['binding_id']}")
    captures = match.groupdict()
    if not captures or any(value is None or value == "" for value in captures.values()):
        raise TypedSemanticError(f"CAPTURE_GROUP_EMPTY:{binding['binding_id']}")
    return {
        "binding_id": binding["binding_id"],
        "source_id": source_id,
        "page": binding.get("page"),
        "exact_span": span,
        "exact_span_sha256": sha256_bytes(span.encode("utf-8")),
        "capture_regex": binding["capture_regex"],
        "captures": captures,
    }


def typed_value(role: str, origin: dict[str, str], captures: dict[str, dict[str, str]]) -> dict[str, Any]:
    if not isinstance(role, str) or re.fullmatch(r"[a-z][a-z0-9_]*", role) is None:
        raise TypedSemanticError(f"TYPED_ROLE_INVALID:{role}")
    binding_id = origin.get("binding_id")
    group = origin.get("capture_group")
    if binding_id not in captures or group not in captures[binding_id]:
        raise TypedSemanticError(f"ORIGIN_NOT_CAPTURED:{role}:{binding_id}:{group}")
    return {
        "role": role,
        "value": captures[binding_id][group],
        "origin": {"binding_id": binding_id, "capture_group": group},
    }


def build_literal(root: Path, source_map: dict[str, dict[str, Any]], spec: dict[str, Any]) -> tuple[dict[str, Any], int, int]:
    verified = [verify_binding(root, source_map, row) for row in spec["bindings"]]
    ids = [row["binding_id"] for row in verified]
    if len(ids) != len(set(ids)):
        raise TypedSemanticError(f"DUPLICATE_BINDING_ID:{spec['assertion_id']}")
    captures = {row["binding_id"]: row["captures"] for row in verified}
    operator_spec = spec["operator_origin"]
    operator = typed_value("operator", operator_spec, captures)
    arguments = [
        typed_value(row["role"], row, captures) for row in spec["argument_origins"]
    ]
    qualifiers = [
        typed_value(row["role"], row, captures) for row in spec.get("qualifier_origins", [])
    ]
    source_ids = list(dict.fromkeys(row["source_id"] for row in verified))
    assertion = {
        "assertion_id": spec["assertion_id"],
        "rule_id": spec["rule_id"],
        "evidence_verdict": "SUPPORTED_AS_SOURCE_LITERAL",
        "typed_predicate": {
            "kind": "SOURCE_LITERAL_RECORD",
            "source_ids": source_ids,
            "operator": operator,
            "arguments": arguments,
            "qualifiers": qualifiers,
        },
        "evidence_bindings": verified,
        "limits": [
            "SOURCE_STATEMENT_ONLY",
            "PRESENT_WORLD_TRUTH_NOT_INFERRED",
            "APPROVAL_FEASIBILITY_AND_RELEASE_NOT_INFERRED",
        ],
    }
    capture_count = sum(len(row["captures"]) for row in verified)
    return assertion, len(verified), capture_count


def scan_source(root: Path, source: dict[str, Any], regex: str) -> int:
    try:
        pattern = re.compile(regex)
    except re.error as exc:
        raise TypedSemanticError(f"SCAN_REGEX_INVALID:{exc}") from exc
    path = (root / source["path"]).resolve()
    if source["content_type"].startswith("application/pdf"):
        return sum(
            len(pattern.findall(page.extract_text() or "")) for page in PdfReader(path).pages
        )
    return len(pattern.findall(path.read_text(encoding="utf-8", errors="replace")))


def rule_origin(binding_id: str, group: str) -> dict[str, str]:
    return {"binding_id": binding_id, "capture_group": group}


def rule_value(role: str, value: str, binding_id: str, group: str) -> dict[str, Any]:
    return {"role": role, "value": value, "origin": rule_origin(binding_id, group)}


def build_scan(root: Path, source_map: dict[str, dict[str, Any]], spec: dict[str, Any], scans: list[dict[str, Any]]) -> tuple[dict[str, Any], int, int]:
    if not scans:
        raise TypedSemanticError(f"SCAN_DEFINITION_MISSING:{spec['assertion_id']}")
    observations: list[dict[str, Any]] = []
    args: list[dict[str, Any]] = []
    for index, scan in enumerate(scans, start=1):
        observed = [
            {"source_id": source_id, "hits": scan_source(root, source, scan["regex"])}
            for source_id, source in source_map.items()
        ]
        if observed != scan.get("measured_hits"):
            raise TypedSemanticError(f"SCAN_MEASUREMENT_MISMATCH:{spec['assertion_id']}:{index}")
        binding_id = f"recomputed_scan_{index}"
        observation = {
            "binding_id": binding_id,
            "regex": scan["regex"],
            "measured_hits": observed,
        }
        observations.append(observation)
        args.append(rule_value("scan_observation", canonical(observation), binding_id, "regex_and_hits"))
    predicate = {
        "kind": "FINITE_SCAN_RESULT_ONLY",
        "source_ids": list(source_map),
        "operator": rule_value("operator", "FINITE_SCAN_RESULT_ONLY", "machine_rule", "rule_id"),
        "arguments": args,
        "qualifiers": [
            rule_value(
                "semantic_presence",
                "UNDETERMINED",
                "machine_rule",
                "fail_closed_result",
            )
        ],
    }
    assertion = {
        "assertion_id": spec["assertion_id"],
        "rule_id": spec["rule_id"],
        "evidence_verdict": "UNDETERMINED_SEMANTIC_PRESENCE",
        "typed_predicate": predicate,
        "evidence_bindings": observations,
        "limits": [
            "ZERO_HITS_ONLY_FOR_DECLARED_PATTERNS",
            "SEMANTIC_ABSENCE_NOT_INFERRED",
            "WIDER_WORLD_ABSENCE_NOT_INFERRED",
        ],
    }
    return assertion, len(observations), len(observations)


def build_role_boundary(source_map: dict[str, dict[str, Any]], spec: dict[str, Any], corpus_closed: bool) -> tuple[dict[str, Any], int, int]:
    if not corpus_closed:
        raise TypedSemanticError("ROLE_INVENTORY_NOT_CLOSED")
    required_role = spec.get("required_role")
    result = spec.get("undetermined_result")
    if not isinstance(required_role, str) or not required_role:
        raise TypedSemanticError("REQUIRED_ROLE_INVALID")
    if result != "LEGAL_ACCESS_STATUS_UNDETERMINED":
        raise TypedSemanticError("ROLE_ABSENCE_RESULT_MUST_REMAIN_UNDETERMINED")
    observed_roles = sorted(source["role"] for source in source_map.values())
    if required_role in observed_roles:
        raise TypedSemanticError("REQUIRED_ROLE_PRESENT")
    inventory = {
        "binding_id": "custody_role_inventory",
        "source_ids": list(source_map),
        "observed_roles": observed_roles,
        "required_role": required_role,
    }
    assertion = {
        "assertion_id": spec["assertion_id"],
        "rule_id": spec["rule_id"],
        "evidence_verdict": "LEGAL_ACCESS_STATUS_UNDETERMINED",
        "typed_predicate": {
            "kind": "MISSING_AUTHORITY_ROLE_BOUNDARY",
            "source_ids": list(source_map),
            "operator": rule_value("operator", "REQUIRED_ROLE_ABSENT", "machine_rule", "rule_id"),
            "arguments": [
                rule_value("required_role", required_role, "policy_spec", "required_role"),
                rule_value("observed_roles", canonical(observed_roles), "custody_role_inventory", "observed_roles"),
            ],
            "qualifiers": [
                rule_value("result", result, "policy_spec", "undetermined_result")
            ],
        },
        "evidence_bindings": [inventory],
        "limits": [
            "BOUND_TO_COMPLETE_ADMITTED_ROLE_INVENTORY",
            "EXTERNAL_LEGAL_STATE_NOT_INFERRED",
            "PERMISSION_OR_PROHIBITION_NOT_INFERRED",
        ],
    }
    return assertion, 1, len(observed_roles) + 1


def evaluate(
    root: Path,
    spec: dict[str, Any],
    source_map: dict[str, dict[str, Any]],
    scan_definitions: dict[str, list[dict[str, Any]]],
    corpus_closed: bool,
) -> dict[str, Any]:
    validate_spec(spec)
    assertions: list[dict[str, Any]] = []
    span_checks = capture_checks = 0
    residuals: list[dict[str, Any]] = []
    for row in spec["assertions"]:
        try:
            if row["rule_id"] == "SOURCE_LITERAL_CAPTURE":
                assertion, spans, captures = build_literal(root, source_map, row)
            elif row["rule_id"] == "FINITE_SCAN_NON_ENTAILMENT":
                assertion, spans, captures = build_scan(
                    root, source_map, row, scan_definitions.get(row.get("source_assertion_id"), [])
                )
            else:
                assertion, spans, captures = build_role_boundary(source_map, row, corpus_closed)
        except TypedSemanticError as exc:
            residuals.append({
                "assertion_id": row["assertion_id"],
                "reason": str(exc),
                "machine_evidence": {"rule_id": row["rule_id"]},
            })
            continue
        assertions.append(assertion)
        span_checks += spans
        capture_checks += captures
    failures = [] if not residuals else [
        {"reason": "UNRESOLVED_ASSERTION", "assertion_id": row["assertion_id"]}
        for row in residuals
    ]
    return {
        "schema_version": "typed-source-assertion-package-v1.0",
        "package_state": (
            "MACHINE_EVALUATION_COMPLETE_NO_SEMANTIC_PROMOTION"
            if not failures else "MACHINE_EVALUATION_RED"
        ),
        "assertions": assertions,
        "residuals": residuals,
        "evaluation": {
            "status": "PASS" if not failures else "FAIL",
            "assertions_checked": len(spec["assertions"]),
            "source_spans_checked": span_checks,
            "capture_groups_checked": capture_checks,
            "failures": failures,
        },
    }


def verify_generated(expected: dict[str, Any], observed: dict[str, Any]) -> dict[str, Any]:
    if canonical(expected) == canonical(observed):
        return {"status": "PASS", "failures": []}
    failures: list[dict[str, Any]] = []
    expected_rows = {row["assertion_id"]: row for row in expected.get("assertions", [])}
    observed_rows = {row.get("assertion_id"): row for row in observed.get("assertions", [])}
    if set(expected_rows) != set(observed_rows):
        failures.append({"reason": "ASSERTION_SET_MISMATCH"})
    for aid in sorted(set(expected_rows) & set(observed_rows)):
        if canonical(expected_rows[aid]) != canonical(observed_rows[aid]):
            failures.append({"reason": "GENERATED_ASSERTION_MISMATCH", "assertion_id": aid})
    if expected.get("residuals") != observed.get("residuals"):
        failures.append({"reason": "RESIDUAL_SET_MISMATCH"})
    if expected.get("evaluation") != observed.get("evaluation"):
        failures.append({"reason": "EVALUATION_MISMATCH"})
    return {"status": "FAIL", "failures": failures or [{"reason": "PACKAGE_METADATA_MISMATCH"}]}


def validate_package_shape(package: dict[str, Any]) -> None:
    if set(package) != {"schema_version", "package_state", "assertions", "residuals", "evaluation"}:
        raise TypedSemanticError("PACKAGE_TOP_LEVEL_SHAPE_INVALID")
    if package["schema_version"] != "typed-source-assertion-package-v1.0":
        raise TypedSemanticError("PACKAGE_SCHEMA_VERSION_MISMATCH")
    if not isinstance(package["assertions"], list) or not isinstance(package["residuals"], list):
        raise TypedSemanticError("PACKAGE_COLLECTION_TYPE_INVALID")
    for row in package["assertions"]:
        required = {
            "assertion_id", "rule_id", "evidence_verdict", "typed_predicate",
            "evidence_bindings", "limits",
        }
        if set(row) != required:
            raise TypedSemanticError(f"ASSERTION_SHAPE_INVALID:{row.get('assertion_id')}")
        predicate = row["typed_predicate"]
        if set(predicate) != {"kind", "source_ids", "operator", "arguments", "qualifiers"}:
            raise TypedSemanticError(f"PREDICATE_SHAPE_INVALID:{row['assertion_id']}")
        if predicate["kind"] not in {
            "SOURCE_LITERAL_RECORD", "FINITE_SCAN_RESULT_ONLY", "MISSING_AUTHORITY_ROLE_BOUNDARY"
        }:
            raise TypedSemanticError(f"PREDICATE_KIND_INVALID:{row['assertion_id']}")
        if (
            not isinstance(predicate["source_ids"], list)
            or not predicate["source_ids"]
            or len(predicate["source_ids"]) != len(set(predicate["source_ids"]))
        ):
            raise TypedSemanticError(f"PREDICATE_SOURCE_IDS_INVALID:{row['assertion_id']}")
        values = [predicate["operator"], *predicate["arguments"], *predicate["qualifiers"]]
        for value in values:
            if not isinstance(value, dict) or set(value) != {"role", "value", "origin"}:
                raise TypedSemanticError(f"TYPED_VALUE_SHAPE_INVALID:{row['assertion_id']}")
            if re.fullmatch(r"[a-z][a-z0-9_]*", value.get("role", "")) is None:
                raise TypedSemanticError(f"TYPED_VALUE_ROLE_INVALID:{row['assertion_id']}")
            if not isinstance(value.get("value"), str) or not value["value"]:
                raise TypedSemanticError(f"TYPED_VALUE_EMPTY:{row['assertion_id']}")
            origin = value.get("origin")
            if (
                not isinstance(origin, dict)
                or set(origin) != {"binding_id", "capture_group"}
                or not all(isinstance(origin[key], str) and origin[key] for key in origin)
            ):
                raise TypedSemanticError(f"TYPED_VALUE_ORIGIN_INVALID:{row['assertion_id']}")
        expected_verdict = {
            "SOURCE_LITERAL_CAPTURE": "SUPPORTED_AS_SOURCE_LITERAL",
            "FINITE_SCAN_NON_ENTAILMENT": "UNDETERMINED_SEMANTIC_PRESENCE",
            "CLOSED_ROLE_ABSENCE": "LEGAL_ACCESS_STATUS_UNDETERMINED",
        }.get(row["rule_id"])
        if row["evidence_verdict"] != expected_verdict:
            raise TypedSemanticError(f"EVIDENCE_VERDICT_RULE_MISMATCH:{row['assertion_id']}")
        if not row["limits"]:
            raise TypedSemanticError(f"LIMITS_EMPTY:{row['assertion_id']}")
        if not all(isinstance(limit, str) and limit for limit in row["limits"]):
            raise TypedSemanticError(f"LIMIT_VALUE_INVALID:{row['assertion_id']}")
    for residual in package["residuals"]:
        if not isinstance(residual, dict) or set(residual) != {"assertion_id", "reason", "machine_evidence"}:
            raise TypedSemanticError("RESIDUAL_SHAPE_INVALID")
    evaluation = package["evaluation"]
    if set(evaluation) != {
        "status", "assertions_checked", "source_spans_checked", "capture_groups_checked", "failures"
    }:
        raise TypedSemanticError("EVALUATION_SHAPE_INVALID")


def mutation_copy(package: dict[str, Any]) -> dict[str, Any]:
    return copy.deepcopy(package)
