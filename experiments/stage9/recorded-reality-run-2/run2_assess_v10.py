"""Run 2 recorded-reality verification engine (universal contract file).

Verifies that every material assertion is grounded in the frozen custody corpus:
a cited document page (freshly re-extracted from the authoritative bytes) or the
retained raw bytes of a text source must contain the exact quote exactly once, the
cited file must match its custody hash, and declared corpus scans must reproduce
their measured hit counts. Nothing here authors content; it only verifies.
"""

from __future__ import annotations

import hashlib
import json
import re
from pathlib import Path
from typing import Any

from pypdf import PdfReader


ALLOWED_STATUSES = {
    "SUPPORTED", "DISPUTED", "CONTRADICTED", "SUPERSEDED", "UNDETERMINED",
    "MISSING_IN_APPROVED_CORPUS", "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS",
    "PUBLIC_ACCESS_RESTRICTED_BY_CITED_AUTHORITY",
    "PROPRIETARY_OR_LICENSED_ACCESS_REQUIRED", "LEGAL_ACCESS_STATUS_UNDETERMINED",
}
ALLOWED_LANES = {"SUBJECT_SPECIFIC", "BACKGROUND", "ACCESS_LEGAL"}
MIN_QUOTE = 16


class AssessError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise AssessError(f"expected object: {path}")
    return value


def extract_page(path: Path, one_based_page: int) -> str:
    reader = PdfReader(path)
    if one_based_page < 1 or one_based_page > len(reader.pages):
        raise AssessError(f"page out of range: {path.name} p{one_based_page}")
    return reader.pages[one_based_page - 1].extract_text() or ""


def verify_evidence(root: Path, custody: dict[str, Any], evidence: dict[str, Any]) -> list[dict[str, str]]:
    failures: list[dict[str, str]] = []
    sources = {s["source_id"]: s for s in custody["sources"]}
    sid = evidence.get("source_id")
    if sid not in sources:
        return [{"reason": "UNKNOWN_SOURCE_ID", "detail": str(sid)}]
    src = sources[sid]
    path = root / src["path"]
    if not path.is_file() or sha256_file(path) != src["sha256"]:
        return [{"reason": "SOURCE_IDENTITY_MISMATCH", "detail": src["path"]}]
    quote = evidence.get("verbatim_quote")
    if not isinstance(quote, str) or len(quote) < MIN_QUOTE:
        return [{"reason": "QUOTE_TOO_SHORT_OR_MISSING", "detail": sid}]
    if src["content_type"].startswith("application/pdf"):
        page = evidence.get("page")
        if not isinstance(page, int):
            return [{"reason": "PAGE_REQUIRED_FOR_PDF", "detail": sid}]
        text = extract_page(path, page)
        n = text.count(quote)
        if n != 1:
            failures.append({"reason": "QUOTE_NOT_EXACTLY_ONCE_ON_FRESH_PAGE", "detail": f"{sid} p{page}: {n} matches"})
    else:
        text = path.read_text(encoding="utf-8", errors="replace")
        n = text.count(quote)
        if n != 1:
            failures.append({"reason": "QUOTE_NOT_EXACTLY_ONCE_IN_RETAINED_BYTES", "detail": f"{sid}: {n} matches"})
    return failures


def run_corpus_scan(root: Path, custody: dict[str, Any], scan: dict[str, Any]) -> list[dict[str, str]]:
    try:
        pattern = re.compile(scan["regex"])
    except (KeyError, re.error) as exc:
        return [{"reason": "INVALID_SCAN_REGEX", "detail": str(exc)}]
    observed: list[dict[str, Any]] = []
    for src in custody["sources"]:
        path = root / src["path"]
        if src["content_type"].startswith("application/pdf"):
            reader = PdfReader(path)
            hits = sum(len(pattern.findall(page.extract_text() or "")) for page in reader.pages)
        else:
            hits = len(pattern.findall(path.read_text(encoding="utf-8", errors="replace")))
        observed.append({"source_id": src["source_id"], "hits": hits})
    if observed != scan.get("measured_hits"):
        return [{"reason": "SCAN_HITS_MISMATCH", "detail": json.dumps({"observed": observed, "declared": scan.get("measured_hits")})}]
    return []


def verify_assertions(root: Path, custody: dict[str, Any], package: dict[str, Any]) -> dict[str, Any]:
    failures: list[dict[str, str]] = []
    ids: set[str] = set()
    quote_checks = scan_checks = 0
    lanes: dict[str, int] = {}
    for assertion in package.get("assertions", []):
        aid = assertion.get("assertion_id")
        if not isinstance(aid, str) or not aid or aid in ids:
            failures.append({"reason": "INVALID_OR_DUPLICATE_ID", "detail": str(aid)})
            continue
        ids.add(aid)
        if assertion.get("status") not in ALLOWED_STATUSES:
            failures.append({"reason": "INVALID_STATUS", "detail": aid})
        lane = assertion.get("lane")
        if lane not in ALLOWED_LANES:
            failures.append({"reason": "INVALID_LANE", "detail": aid})
        else:
            lanes[lane] = lanes.get(lane, 0) + 1
        evidence_rows = assertion.get("evidence", [])
        scans = assertion.get("corpus_scans", [])
        if not evidence_rows and not scans and not assertion.get("grounded_in_corpus_composition"):
            failures.append({"reason": "UNGROUNDED_ASSERTION", "detail": aid})
        for evidence in evidence_rows:
            result = verify_evidence(root, custody, evidence)
            if result:
                failures.extend({**row, "assertion_id": aid} for row in result)
            else:
                quote_checks += 1
        for scan in scans:
            result = run_corpus_scan(root, custody, scan)
            if result:
                failures.extend({**row, "assertion_id": aid} for row in result)
            else:
                scan_checks += 1
        if assertion.get("grounded_in_corpus_composition"):
            declared = assertion.get("corpus_composition", {})
            actual = {
                "source_count": len(custody["sources"]),
                "content_types": sorted({s["content_type"].split(";")[0] for s in custody["sources"]}),
            }
            if declared != actual:
                failures.append({"reason": "CORPUS_COMPOSITION_MISMATCH", "assertion_id": aid,
                                 "detail": json.dumps({"declared": declared, "actual": actual})})
        for banned in ("design_conclusion", "feasibility_conclusion", "gap_conclusion"):
            if banned in assertion:
                failures.append({"reason": "FORBIDDEN_CONCLUSION_FIELD", "assertion_id": aid, "detail": banned})
    return {
        "status": "PASS" if not failures else "FAIL",
        "assertions_present": len(ids),
        "quote_checks": quote_checks,
        "scan_checks": scan_checks,
        "lane_counts": lanes,
        "failures": failures,
        "meaning": (
            "PASS verifies source identity against custody hashes, exact single-occurrence quotes "
            "against freshly extracted authoritative bytes, measured scan counts, and corpus-composition "
            "grounding. It does not perform semantic judgment."
        ),
    }
