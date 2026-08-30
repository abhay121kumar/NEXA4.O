"""Run-2 v1.1 semantic-correction candidate verifier.

This module does not decide whether a predicate follows from quoted evidence. It
rechecks the mechanical grounding and enforces that all semantic verdicts remain
candidates pending an acceptance-independent human review. Scan-only observations
cannot be promoted into semantic absence claims.
"""

from __future__ import annotations

import copy
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("run2_assess_v10", HERE / "run2_assess_v10.py")
ENGINE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(ENGINE)

V10_PACKAGE = Path("experiments/stage9/recorded-reality-run-2/run-v1.0/RUN2-ASSERTIONS-v1.0.json")
CUSTODY = Path("evidence/stage-9/recorded-reality-run-2/source-custody/RUN2-CUSTODY-MANIFEST-v1.0.json")
OWNER_RECEIPT = Path("docs/research/purpose-to-reality/RECORDED-REALITY-RUN-2-OWNER-ACQUISITION-RECEIPT-2026-08-29.md")

EXPECTED_IDS = [f"R2A-{number:03d}" for number in range(1, 12)]
PENDING_REVIEW = "PENDING_ACCEPTANCE_INDEPENDENT_SEMANTIC_REVIEW"
PROMOTION_BLOCKED = "BLOCKED_PENDING_ACCEPTANCE_INDEPENDENT_SEMANTIC_REVIEW"

CORRECTED_009_PREDICATE = (
    "the declared scans establish only their exact measured zero-hit results; they do not "
    "establish the presence or absence of design-grade engine data as a semantic category"
)
CORRECTED_010_PREDICATE = (
    "the declared phrase scan and corpus MIME composition do not establish whether a virtual "
    "working design model exists in the corpus or elsewhere"
)


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def build_candidate(root: Path) -> dict[str, Any]:
    source_path = root / V10_PACKAGE
    source = ENGINE.load_json(source_path)
    assertions = copy.deepcopy(source["assertions"])
    for assertion in assertions:
        old_status = assertion.pop("status")
        assertion["candidate_evidence_verdict"] = old_status
        assertion["semantic_review_state"] = PENDING_REVIEW
        assertion["promotion_state"] = PROMOTION_BLOCKED

    by_id = {row["assertion_id"]: row for row in assertions}
    by_id["R2A-009"]["candidate_evidence_verdict"] = "UNDETERMINED"
    by_id["R2A-009"]["predicate"] = CORRECTED_009_PREDICATE
    by_id["R2A-009"]["limits"] = (
        "Only the exact regexes and per-source hit counts are mechanically established. "
        "No semantic absence, wider-world absence, legal-access, feasibility or gap conclusion follows."
    )
    by_id["R2A-010"]["candidate_evidence_verdict"] = "UNDETERMINED"
    by_id["R2A-010"]["predicate"] = CORRECTED_010_PREDICATE
    by_id["R2A-010"]["limits"] = (
        "Only the exact phrase count and MIME composition are mechanically established. "
        "Model existence, non-existence and the purpose-to-reality gap remain undetermined."
    )

    return {
        "schema_version": "run2-semantic-correction-candidate-v1.1",
        "package_state": "NOT_PROMOTABLE_PENDING_INDEPENDENT_SEMANTIC_REVIEW",
        "source_assertion_package": V10_PACKAGE.as_posix(),
        "source_assertion_package_sha256": sha256_file(source_path),
        "custody_manifest": CUSTODY.as_posix(),
        "owner_acquisition_receipt": OWNER_RECEIPT.as_posix(),
        "meaning": (
            "Mechanical grounding is rechecked. Candidate evidence verdicts are not final semantic "
            "judgments and cannot be promoted until an acceptance-independent reviewer responds."
        ),
        "assertions": assertions,
    }


def verify_candidate(root: Path, package: dict[str, Any]) -> dict[str, Any]:
    failures: list[dict[str, str]] = []
    source_path = root / package.get("source_assertion_package", "")
    if not source_path.is_file() or sha256_file(source_path) != package.get("source_assertion_package_sha256"):
        failures.append({"reason": "SOURCE_ASSERTION_PACKAGE_IDENTITY_MISMATCH"})

    receipt_path = root / package.get("owner_acquisition_receipt", "")
    if not receipt_path.is_file():
        failures.append({"reason": "OWNER_ACQUISITION_RECEIPT_MISSING"})
    else:
        receipt = receipt_path.read_text(encoding="utf-8")
        required_receipt_values = (
            "yes man i have actually dowloaded yes i have save those exact file",
            "9C9D75230B48A8E2C8C8DD5161DF4195B82206A93C29E93A7EAFC6C2E7572413",
            "086A9E691556289714560447CCD3B99506E32BB099B33859F39360E7D882AB50",
        )
        if any(value not in receipt for value in required_receipt_values):
            failures.append({"reason": "OWNER_ACQUISITION_RECEIPT_BINDING_MISMATCH"})

    if package.get("package_state") != "NOT_PROMOTABLE_PENDING_INDEPENDENT_SEMANTIC_REVIEW":
        failures.append({"reason": "PACKAGE_NOT_FAIL_CLOSED"})

    assertions = package.get("assertions")
    if not isinstance(assertions, list):
        return {"status": "FAIL", "failures": failures + [{"reason": "ASSERTIONS_NOT_LIST"}]}
    ids = [row.get("assertion_id") for row in assertions]
    if ids != EXPECTED_IDS:
        failures.append({"reason": "ASSERTION_SET_OR_ORDER_MISMATCH"})

    for row in assertions:
        aid = str(row.get("assertion_id"))
        if "status" in row:
            failures.append({"reason": "FINAL_STATUS_FIELD_FORBIDDEN", "assertion_id": aid})
        if row.get("semantic_review_state") != PENDING_REVIEW:
            failures.append({"reason": "SEMANTIC_REVIEW_NOT_PENDING", "assertion_id": aid})
        if row.get("promotion_state") != PROMOTION_BLOCKED:
            failures.append({"reason": "ASSERTION_PROMOTION_NOT_BLOCKED", "assertion_id": aid})
        verdict = row.get("candidate_evidence_verdict")
        if aid in {"R2A-001", "R2A-002", "R2A-003", "R2A-004", "R2A-005", "R2A-006", "R2A-007", "R2A-008"}:
            if verdict != "SUPPORTED":
                failures.append({"reason": "SOURCE_GROUNDED_CANDIDATE_VERDICT_CHANGED", "assertion_id": aid})
        if row.get("corpus_scans") and not row.get("evidence") and verdict != "UNDETERMINED":
            failures.append({"reason": "SCAN_ONLY_SEMANTIC_ABSENCE_FORBIDDEN", "assertion_id": aid})

    by_id = {row.get("assertion_id"): row for row in assertions}
    if by_id.get("R2A-009", {}).get("predicate") != CORRECTED_009_PREDICATE:
        failures.append({"reason": "R2A_009_BOUNDED_PREDICATE_MISMATCH"})
    if by_id.get("R2A-010", {}).get("predicate") != CORRECTED_010_PREDICATE:
        failures.append({"reason": "R2A_010_BOUNDED_PREDICATE_MISMATCH"})
    if by_id.get("R2A-011", {}).get("candidate_evidence_verdict") != "LEGAL_ACCESS_STATUS_UNDETERMINED":
        failures.append({"reason": "R2A_011_LEGAL_STATUS_OVERCLAIM"})

    custody = ENGINE.load_json(root / CUSTODY)
    legacy_assertions: list[dict[str, Any]] = []
    for row in assertions:
        legacy = copy.deepcopy(row)
        legacy["status"] = legacy.pop("candidate_evidence_verdict", None)
        legacy.pop("semantic_review_state", None)
        legacy.pop("promotion_state", None)
        legacy_assertions.append(legacy)
    mechanical = ENGINE.verify_assertions(root, custody, {"assertions": legacy_assertions})
    if mechanical["status"] != "PASS":
        failures.extend(
            {"reason": f"MECHANICAL_{row['reason']}", "detail": row.get("detail", "")}
            for row in mechanical["failures"]
        )

    return {
        "status": "PASS" if not failures else "FAIL",
        "assertions_checked": len(assertions),
        "quote_checks": mechanical.get("quote_checks", 0),
        "scan_checks": mechanical.get("scan_checks", 0),
        "failures": failures,
        "meaning": (
            "PASS means the candidate package is mechanically grounded and fail-closed pending "
            "independent semantic review. It does not mean the candidate predicates are semantically accepted."
        ),
    }


def write_candidate(root: Path, output: Path) -> dict[str, Any]:
    package = build_candidate(root)
    verification = verify_candidate(root, package)
    if verification["status"] != "PASS":
        raise RuntimeError(json.dumps(verification["failures"], sort_keys=True))
    package["build_time_verification"] = verification
    payload = (json.dumps(package, indent=2, sort_keys=True) + "\n").encode("utf-8")
    output.write_bytes(payload)
    return {
        "status": "BUILT_NOT_PROMOTABLE_PENDING_INDEPENDENT_SEMANTIC_REVIEW",
        "sha256": hashlib.sha256(payload).hexdigest().upper(),
        "assertions": len(package["assertions"]),
        "quote_checks": verification["quote_checks"],
        "scan_checks": verification["scan_checks"],
    }

