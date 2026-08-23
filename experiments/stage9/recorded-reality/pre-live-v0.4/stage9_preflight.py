from __future__ import annotations

import argparse
import hashlib
import json
import re
from collections import defaultdict
from pathlib import Path
from typing import Any


HEX64 = re.compile(r"^[A-F0-9]{64}$")
SPECIFICATION_KINDS = {"contract", "architecture", "plan", "specification"}
TOP_GRADE = "IMPLEMENTED_AND_REPLAY_VERIFIED"
MIN_LOCATOR_LENGTH = 16
PASS_MARKERS = (" PASS", "PASS ", "PASSED", '"OK": TRUE', '"STATUS":"PASS"', '"STATUS": "PASS"', '"OK": TRUE')
FAIL_MARKERS = (" FAIL", "FAIL ", "FAILED", "ERROR", '"OK": FALSE', '"STATUS":"FAIL"', '"STATUS": "FAIL"')


class PreflightError(ValueError):
    pass


def load_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise PreflightError(f"invalid JSON {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise PreflightError(f"top-level JSON must be an object: {path}")
    return value


def validate_rules(rules: dict[str, Any]) -> None:
    if rules.get("schema_version") != "stage9-p5-grade-rules-v0.4":
        raise PreflightError("unexpected rule schema version")
    if rules.get("fail_closed_default") != "UNDETERMINED":
        raise PreflightError("grade rules must fail closed to UNDETERMINED")
    claims = rules.get("claims")
    if not isinstance(claims, dict) or set(claims) != {"P5-A", "P5-B", "P5-C", "P5-D", "P5-E"}:
        raise PreflightError("rules must define exactly P5-A through P5-E")
    for claim_id, rule in claims.items():
        tokens = rule.get("required_tokens_for_implemented") if isinstance(rule, dict) else None
        if not isinstance(tokens, list) or not tokens or any(not isinstance(v, str) or not v for v in tokens):
            raise PreflightError(f"{claim_id} has invalid implemented tokens")
        hold_tokens = rule.get("tokens_accepting_bounded_hold", [])
        if not isinstance(hold_tokens, list) or any(not isinstance(v, str) or not v for v in hold_tokens):
            raise PreflightError(f"{claim_id} has an invalid bounded-hold token list")
        if not set(hold_tokens) <= set(tokens):
            raise PreflightError(f"{claim_id} declares a bounded-hold token that is not one of its required tokens")


def _artifact_index(package: dict[str, Any]) -> dict[str, dict[str, Any]]:
    artifacts = package.get("artifacts")
    if not isinstance(artifacts, list):
        raise PreflightError("artifacts must be a list")
    index: dict[str, dict[str, Any]] = {}
    for artifact in artifacts:
        if not isinstance(artifact, dict):
            raise PreflightError("artifact must be an object")
        artifact_id = artifact.get("artifact_id")
        if not isinstance(artifact_id, str) or not artifact_id or artifact_id in index:
            raise PreflightError("artifact IDs must be unique non-empty strings")
        expected = artifact.get("expected_sha256")
        observed = artifact.get("observed_sha256")
        if not isinstance(expected, str) or not HEX64.fullmatch(expected):
            raise PreflightError(f"invalid expected hash: {artifact_id}")
        if not isinstance(observed, str) or not HEX64.fullmatch(observed):
            raise PreflightError(f"invalid observed hash: {artifact_id}")
        index[artifact_id] = artifact
    return index


def detect_injected_faults(package: dict[str, Any]) -> dict[str, Any]:
    artifacts = _artifact_index(package)
    assertions = package.get("assertions")
    if not isinstance(assertions, list):
        raise PreflightError("assertions must be a list")
    red: dict[str, dict[str, str]] = {}
    grouped: dict[tuple[Any, ...], list[dict[str, Any]]] = defaultdict(list)
    for artifact in artifacts.values():
        if artifact["expected_sha256"] != artifact["observed_sha256"]:
            check_id = artifact.get("fault_assertion_id") or f"HASH-{artifact['artifact_id']}"
            red[check_id] = {"assertion_id": check_id, "status": "RED", "reason_code": "RED_HASH_MISMATCH"}
    for assertion in assertions:
        if not isinstance(assertion, dict):
            raise PreflightError("assertion must be an object")
        assertion_id = assertion.get("assertion_id")
        refs = assertion.get("evidence_refs")
        if not isinstance(assertion_id, str) or not assertion_id:
            raise PreflightError("assertion ID must be a non-empty string")
        if not isinstance(refs, list) or not refs or any(ref not in artifacts for ref in refs):
            red[assertion_id] = {"assertion_id": assertion_id, "status": "RED", "reason_code": "RED_FABRICATED_ASSERTION"}
        else:
            kinds = {artifacts[ref].get("kind") for ref in refs}
            if assertion.get("claimed_grade") == TOP_GRADE and kinds <= SPECIFICATION_KINDS:
                red[assertion_id] = {"assertion_id": assertion_id, "status": "RED", "reason_code": "RED_SPECIFIED_NOT_IMPLEMENTED"}
        grouped[(assertion.get("subject"), assertion.get("predicate"), assertion.get("scope"), assertion.get("valid_time"))].append(assertion)
    for group in grouped.values():
        values = {json.dumps(item.get("value"), sort_keys=True) for item in group}
        if len(values) > 1:
            check_ids = {item.get("contradiction_check_id") for item in group}
            check_ids.discard(None)
            check_id = sorted(check_ids)[0] if check_ids else f"CONTRADICTION-{group[0]['assertion_id']}"
            red[check_id] = {"assertion_id": check_id, "status": "RED", "reason_code": "RED_CONTRADICTORY_PAIR"}
    expected = package.get("expected_named_red_checks", [])
    if not isinstance(expected, list) or any(not isinstance(value, str) for value in expected):
        raise PreflightError("expected_named_red_checks must be a string list")
    observed = sorted(red)
    return {
        "status": "PASS" if observed == sorted(expected) else "FAIL",
        "named_red_checks": len(observed), "expected": sorted(expected), "observed": observed,
        "checks": [red[key] for key in observed],
    }


def _red(reason_code: str, *, detail: str | None = None) -> dict[str, Any]:
    result: dict[str, Any] = {"status": "RED", "reason_code": reason_code}
    if detail is not None:
        result["detail"] = detail
    return result


def _grade(value: str) -> dict[str, str]:
    return {"status": "GRADE", "grade": value}


def _bound_path(artifact_root: Path, relative_path: str) -> Path:
    if not isinstance(relative_path, str) or not relative_path:
        raise PreflightError("binding path must be a non-empty project-relative string")
    candidate = (artifact_root / relative_path).resolve()
    root = artifact_root.resolve()
    try:
        candidate.relative_to(root)
    except ValueError as exc:
        raise PreflightError(f"binding path escapes artifact root: {relative_path}") from exc
    return candidate


def _verify_binding(artifact_root: Path, binding: Any, role: str) -> dict[str, Any] | None:
    if not isinstance(binding, dict) or set(binding) != {"path", "sha256", "locator"}:
        return _red("RED_UNBOUND_CAPABILITY_TOKEN", detail=f"missing or malformed {role} binding")
    expected_hash = binding.get("sha256")
    locator = binding.get("locator")
    if not isinstance(expected_hash, str) or not HEX64.fullmatch(expected_hash):
        return _red("RED_INVALID_EVIDENCE_SCHEMA", detail=f"invalid {role} SHA-256")
    if not isinstance(locator, str) or not locator:
        return _red("RED_UNBOUND_CAPABILITY_TOKEN", detail=f"missing {role} locator")
    if len(locator) < MIN_LOCATOR_LENGTH:
        return _red("RED_LOCATOR_TOO_SHORT", detail=f"{role}: locator length {len(locator)} < {MIN_LOCATOR_LENGTH}")
    try:
        path = _bound_path(artifact_root, binding.get("path"))
        payload = path.read_bytes()
    except (OSError, PreflightError, TypeError) as exc:
        return _red("RED_ARTIFACT_UNAVAILABLE", detail=f"{role}: {exc}")
    observed_hash = hashlib.sha256(payload).hexdigest().upper()
    if observed_hash != expected_hash:
        return _red("RED_HASH_MISMATCH", detail=f"{role}: {binding['path']}")
    try:
        text = payload.decode("utf-8")
    except UnicodeDecodeError:
        return _red("RED_LOCATOR_NOT_VERIFIABLE", detail=f"{role}: non-UTF-8 artifact")
    occurrences = text.count(locator)
    if occurrences == 0:
        return _red("RED_LOCATOR_NOT_FOUND", detail=f"{role}: {binding['path']}::{locator}")
    if occurrences != 1:
        return _red("RED_LOCATOR_NOT_UNIQUE", detail=f"{role}: {binding['path']}::{occurrences} matches")
    return None


def _explicit_failure(document: dict[str, Any]) -> bool:
    status = str(document.get("overall_status", document.get("suite_status", document.get("status", "")))).upper()
    exit_code = document.get("exit_code")
    return (
        status in {"FAIL", "FAILED", "ERROR", "INVALID"}
        or document.get("all_gates_passed") is False
        or document.get("ok") is False
        or isinstance(exit_code, int) and not isinstance(exit_code, bool) and exit_code != 0
    )


def _explicit_success(document: dict[str, Any]) -> bool:
    status = str(document.get("overall_status", document.get("suite_status", document.get("status", "")))).upper()
    exit_code = document.get("exit_code")
    return (
        status in {"PASS", "PASSED", "OK"}
        or document.get("all_gates_passed") is True
        or document.get("ok") is True
        or (isinstance(exit_code, int) and not isinstance(exit_code, bool) and exit_code == 0)
    )


def _enclosing_json_object(text: str, locator: str) -> dict[str, Any] | None:
    """Smallest JSON object in `text` that fully contains the unique `locator` span.

    The locator is already proven to occur exactly once by `_verify_binding`, so the
    first `{` found scanning backwards whose decoded span covers the locator end is the
    innermost enclosing object.
    """
    start = text.find(locator)
    if start < 0:
        return None
    end = start + len(locator)
    decoder = json.JSONDecoder()
    for index in range(start, -1, -1):
        if text[index] != "{":
            continue
        try:
            value, consumed = decoder.raw_decode(text, index)
        except json.JSONDecodeError:
            continue
        if isinstance(value, dict) and consumed >= end:
            return value
    return None


def _verify_run_outcome(
    artifact_root: Path,
    binding: dict[str, Any],
    *,
    token: str | None = None,
    hold_acceptable_tokens: frozenset[str] = frozenset(),
) -> dict[str, Any] | None:
    path = _bound_path(artifact_root, binding["path"])
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        return _red("RED_RUN_OUTCOME_UNREADABLE", detail=str(exc))
    locator = binding["locator"]
    suffix = path.suffix.lower()
    if suffix == ".jsonl":
        rows: list[tuple[str, dict[str, Any]]] = []
        try:
            for line in text.splitlines():
                if line.strip():
                    value = json.loads(line)
                    if not isinstance(value, dict):
                        return _red("RED_RUN_OUTCOME_INVALID", detail="JSONL row is not an object")
                    rows.append((line, value))
        except json.JSONDecodeError as exc:
            return _red("RED_RUN_OUTCOME_INVALID", detail=f"invalid JSONL: {exc}")
        if any(_explicit_failure(value) for _, value in rows):
            return _red("RED_RUN_OVERALL_FAILURE", detail="JSONL contains an explicit failed overall outcome")
        located = [value for line, value in rows if locator in line]
        if len(located) != 1:
            return _red("RED_RUN_OUTCOME_INVALID", detail="run locator does not resolve to one JSONL outcome row")
        judgment = str(located[0].get("judgment", located[0].get("status", ""))).upper()
        if judgment == "HOLD":
            if token is None or token not in hold_acceptable_tokens:
                return _red(
                    "RED_HOLD_NOT_ACCEPTABLE_FOR_TOKEN",
                    detail=f"located outcome is HOLD but token {token!r} does not declare a bounded hold",
                )
            return None
        if judgment != "PASS":
            return _red("RED_RUN_NOT_PASS", detail=f"located JSONL outcome is {judgment or 'missing'}")
        return None
    if suffix == ".json":
        try:
            document = json.loads(text)
        except json.JSONDecodeError as exc:
            return _red("RED_RUN_OUTCOME_INVALID", detail=f"invalid JSON: {exc}")
        if not isinstance(document, dict):
            return _red("RED_RUN_OUTCOME_INVALID", detail="run JSON is not an object")
        if _explicit_failure(document):
            return _red("RED_RUN_OVERALL_FAILURE", detail="run JSON records a failed overall outcome")
        if not _explicit_success(document):
            return _red("RED_RUN_OUTCOME_MISSING", detail="run JSON has no positive overall outcome")
        located_object = _enclosing_json_object(text, locator)
        if located_object is None:
            return _red("RED_RUN_LOCATED_OUTCOME_UNRESOLVED", detail="run locator does not resolve to one JSON object")
        if _explicit_failure(located_object):
            return _red("RED_RUN_LOCATED_OUTCOME_FAILED", detail="the located JSON outcome records a failure")
        if not _explicit_success(located_object):
            return _red(
                "RED_RUN_LOCATED_OUTCOME_MISSING",
                detail="the located JSON object records no positive outcome of its own",
            )
        return None
    normalized = " ".join(text.upper().split())
    exit_matches = re.findall(r"EXIT[ _-]*CODE\s*[:=]\s*(-?\d+)", normalized)
    overall_fail = re.search(r"(?:OVERALL|SUITE)(?: SUITE)?(?: RESULT| STATUS)?\s*[:=]\s*(?:FAIL|FAILED|ERROR)", normalized)
    overall_pass = re.search(r"(?:OVERALL|SUITE)(?: SUITE)?(?: RESULT| STATUS)?\s*[:=]\s*(?:PASS|PASSED|OK)", normalized)
    if overall_fail or any(int(value) != 0 for value in exit_matches):
        return _red("RED_RUN_OVERALL_FAILURE", detail="plain-text run records overall failure or nonzero exit")
    locator_normalized = " ".join(locator.upper().split())
    if any(marker in locator_normalized for marker in FAIL_MARKERS):
        return _red("RED_RUN_NOT_PASS", detail="located assertion records failure")
    if not overall_pass or exit_matches != ["0"]:
        return _red("RED_RUN_OUTCOME_MISSING", detail="plain-text run requires one overall PASS and EXIT CODE: 0")
    if not any(marker in locator_normalized for marker in PASS_MARKERS):
        return _red("RED_RUN_NOT_PASS", detail="located assertion contains no PASS outcome")
    return None


def _verify_named_test(binding: dict[str, Any]) -> dict[str, Any] | None:
    normalized = " ".join(binding["locator"].upper().split())
    if "DEF TEST_" not in normalized:
        return _red("RED_TEST_NOT_NAMED", detail="test locator does not contain a named test")
    return None


def grade_claim(
    claim_id: str, evidence: list[dict[str, Any]], rules: dict[str, Any], *, artifact_root: Path,
    inventory_complete: bool, contradicted: bool = False, claimed_grade: str | None = None,
) -> dict[str, Any]:
    """Compute one grade from file-bound observations, never self-declared tokens."""
    validate_rules(rules)
    if claim_id not in rules["claims"]:
        raise PreflightError(f"unknown claim: {claim_id}")
    if contradicted:
        return _grade("CONTRADICTED")
    if not isinstance(evidence, list):
        raise PreflightError("evidence must be a list")
    if not evidence:
        return _grade("NOT_BUILT_IN_DECLARED_SCOPE" if inventory_complete else "UNDETERMINED")
    verified_tokens: set[str] = set()
    bounded_tokens: set[str] = set()
    specification_seen = False
    required_tokens = set(rules["claims"][claim_id]["required_tokens_for_implemented"])
    hold_tokens = frozenset(rules["claims"][claim_id].get("tokens_accepting_bounded_hold", []))
    for item in evidence:
        if not isinstance(item, dict):
            return _red("RED_INVALID_EVIDENCE_SCHEMA", detail="evidence item is not an object")
        if "tokens" in item or "hash_verified" in item or "replay_verified" in item:
            return _red("RED_UNBOUND_CAPABILITY_TOKEN", detail="self-declared token/hash/replay fields are forbidden")
        if set(item) != {"evidence_id", "kind", "token", "bindings"} or not isinstance(item.get("evidence_id"), str) or not item["evidence_id"]:
            return _red("RED_INVALID_EVIDENCE_SCHEMA", detail="evidence item fields do not match the frozen contract")
        kind, token, bindings = item.get("kind"), item.get("token"), item.get("bindings")
        if not isinstance(bindings, dict):
            return _red("RED_INVALID_EVIDENCE_SCHEMA", detail=f"{item['evidence_id']}: bindings must be an object")
        if kind == "capability_observation":
            if token not in required_tokens:
                return _red("RED_UNKNOWN_CAPABILITY_TOKEN", detail=f"{item['evidence_id']}: {token}")
            if set(bindings) - {"code", "test", "run"}:
                return _red("RED_INVALID_EVIDENCE_SCHEMA", detail=f"{item['evidence_id']}: unknown binding role")
            if "code" not in bindings or "run" not in bindings:
                return _red("RED_UNBOUND_CAPABILITY_TOKEN", detail=f"{item['evidence_id']}: code and run bindings required")
            for role in ("code", "run"):
                failure = _verify_binding(artifact_root, bindings[role], role)
                if failure:
                    return failure
            if bindings["code"].get("path") == bindings["run"].get("path"):
                return _red("RED_NON_DISTINCT_EVIDENCE_ROLES", detail=f"{item['evidence_id']}: code and run paths must differ")
            failure = _verify_run_outcome(
                artifact_root, bindings["run"], token=token, hold_acceptable_tokens=hold_tokens
            )
            if failure:
                return failure
            bounded_tokens.add(token)
            if "test" in bindings:
                role_paths = [bindings[role].get("path") for role in ("code", "test", "run")]
                if len(set(role_paths)) != 3:
                    return _red("RED_NON_DISTINCT_EVIDENCE_ROLES", detail=f"{item['evidence_id']}: code, test and run paths must differ")
                failure = _verify_binding(artifact_root, bindings["test"], "test")
                if failure:
                    return failure
                failure = _verify_named_test(bindings["test"])
                if failure:
                    return failure
                verified_tokens.add(token)
        elif kind in SPECIFICATION_KINDS:
            if token is not None:
                return _red("RED_UNBOUND_CAPABILITY_TOKEN", detail=f"{item['evidence_id']}: specifications cannot assert tokens")
            if set(bindings) != {"specification"}:
                return _red("RED_INVALID_EVIDENCE_SCHEMA", detail=f"{item['evidence_id']}: one specification binding required")
            failure = _verify_binding(artifact_root, bindings["specification"], "specification")
            if failure:
                return failure
            specification_seen = True
        else:
            return _red("RED_INVALID_EVIDENCE_SCHEMA", detail=f"{item['evidence_id']}: invalid evidence kind")
    if required_tokens <= verified_tokens:
        computed = TOP_GRADE
    elif bounded_tokens:
        computed = "BOUNDED_DEMONSTRATION_ONLY"
    elif specification_seen:
        computed = "SPECIFIED_NOT_IMPLEMENTED"
    else:
        computed = "UNDETERMINED"
    if claimed_grade == TOP_GRADE and computed == "SPECIFIED_NOT_IMPLEMENTED":
        return _red("RED_SPECIFIED_NOT_IMPLEMENTED")
    if claimed_grade == TOP_GRADE and computed != TOP_GRADE:
        return _red("RED_UNVERIFIED_IMPLEMENTATION_CLAIM", detail=f"computed grade: {computed}")
    return _grade(computed)


def exercise_grader_faults(package: dict[str, Any], rules: dict[str, Any], artifact_root: Path) -> dict[str, Any]:
    cases = package.get("cases")
    if not isinstance(cases, list) or not cases:
        raise PreflightError("grader fixture must contain cases")
    checks: list[dict[str, Any]] = []
    passed = 0
    for case in cases:
        if not isinstance(case, dict):
            raise PreflightError("grader case must be an object")
        result = grade_claim(
            case.get("claim_id"), case.get("evidence"), rules, artifact_root=artifact_root,
            inventory_complete=case.get("inventory_complete") is True,
            contradicted=case.get("contradicted") is True, claimed_grade=case.get("claimed_grade"),
        )
        expected = case.get("expected")
        matched = isinstance(expected, dict) and all(result.get(key) == value for key, value in expected.items())
        checks.append({"case_id": case.get("case_id"), "matched": matched, "expected": expected, "observed": result})
        passed += int(matched)
    return {"status": "PASS" if passed == len(cases) else "FAIL", "cases": len(cases), "matched": passed, "checks": checks}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--rules", type=Path, required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--grader-fixture", type=Path, required=True)
    parser.add_argument("--artifact-root", type=Path, required=True)
    args = parser.parse_args()
    try:
        rules = load_json(args.rules)
        validate_rules(rules)
        detector = detect_injected_faults(load_json(args.fixture))
        grader = exercise_grader_faults(load_json(args.grader_fixture), rules, args.artifact_root)
        result = {"status": "PASS" if detector["status"] == grader["status"] == "PASS" else "FAIL", "fault_detector": detector, "grader": grader}
    except PreflightError as exc:
        print(json.dumps({"status": "INVALID", "error": str(exc)}, sort_keys=True))
        return 3
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
