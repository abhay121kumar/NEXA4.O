from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path
from typing import Any

from pypdf import PdfReader


TEXT_CLASS = "PDF_TEXT_EXTRACT"
VISUAL_CLASS = "VISUAL_RENDER_OBSERVATION_UNVERIFIED"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_index(path: Path) -> list[dict[str, Any]]:
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]


def _extract_pdf_page(path: Path, one_based_page: int) -> str:
    reader = PdfReader(path)
    if one_based_page < 1 or one_based_page > len(reader.pages):
        raise ValueError(f"page out of range: {one_based_page}")
    return reader.pages[one_based_page - 1].extract_text() or ""


def _normalise(text: str) -> str:
    return " ".join(text.split()).casefold()


def verify_assertions(
    root: Path,
    package: dict[str, Any],
    index_rows: list[dict[str, Any]],
    *,
    page_extractor=None,
) -> dict[str, Any]:
    extractor = page_extractor or _extract_pdf_page
    pages = {(row["source_id"], row["page"]): row["text"] for row in index_rows}
    failures: list[dict[str, str]] = []
    quote_checks = 0
    visual_unverified = 0
    scan_checks = 0
    predicate_terms_checked = 0
    fresh_extracts: dict[tuple[str, int], str] = {}
    assertion_ids: set[str] = set()
    for assertion in package.get("assertions", []):
        assertion_id = assertion.get("assertion_id")
        if not isinstance(assertion_id, str) or not assertion_id or assertion_id in assertion_ids:
            failures.append({"assertion_id": str(assertion_id), "reason": "INVALID_OR_DUPLICATE_ASSERTION_ID"})
            continue
        assertion_ids.add(assertion_id)
        evidence_rows = assertion.get("evidence", [])
        if not isinstance(evidence_rows, list) or not evidence_rows:
            failures.append({"assertion_id": assertion_id, "reason": "EVIDENCE_MISSING"})
            continue
        for evidence in evidence_rows:
            path = root / evidence.get("path", "")
            if not path.is_file() or sha256(path) != evidence.get("sha256"):
                failures.append({"assertion_id": assertion_id, "reason": "SOURCE_IDENTITY_MISMATCH"})
                continue
            evidence_class = evidence.get("evidence_class")
            if evidence_class == TEXT_CLASS:
                quote = evidence.get("verbatim_quote")
                page_key = (evidence.get("source_id"), evidence.get("page"))
                text = pages.get(page_key)
                fresh_text = None
                if isinstance(page_key[0], str) and isinstance(page_key[1], int):
                    if page_key not in fresh_extracts:
                        try:
                            fresh_extracts[page_key] = extractor(path, page_key[1])
                        except Exception as exc:
                            failures.append({"assertion_id": assertion_id, "reason": f"FRESH_PDF_EXTRACTION_FAILED:{type(exc).__name__}"})
                    fresh_text = fresh_extracts.get(page_key)
                if not isinstance(quote, str) or len(quote) < 16:
                    failures.append({"assertion_id": assertion_id, "reason": "QUOTE_TOO_SHORT_OR_MISSING"})
                elif text is None:
                    failures.append({"assertion_id": assertion_id, "reason": "INDEX_PAGE_MISSING"})
                elif fresh_text is None:
                    pass
                elif text != fresh_text:
                    failures.append({"assertion_id": assertion_id, "reason": "DERIVED_INDEX_PAGE_MISMATCH"})
                elif fresh_text.count(quote) != 1:
                    failures.append({"assertion_id": assertion_id, "reason": "QUOTE_NOT_EXACTLY_ON_FRESH_PDF_PAGE"})
                else:
                    quote_checks += 1
            elif evidence_class == VISUAL_CLASS:
                visual_unverified += 1
                if evidence.get("verbatim_quote") is not None:
                    failures.append({"assertion_id": assertion_id, "reason": "VISUAL_EVIDENCE_CANNOT_CLAIM_TEXT_QUOTE"})
                if not str(assertion.get("status", "")).startswith("UNDETERMINED("):
                    failures.append({"assertion_id": assertion_id, "reason": "VISUAL_ONLY_EVIDENCE_CANNOT_SUPPORT_PROMOTABLE_STATUS"})
                if assertion.get("safe_to_promote_to_stage10") is not False:
                    failures.append({"assertion_id": assertion_id, "reason": "VISUAL_ONLY_ASSERTION_MUST_NOT_BE_PROMOTABLE"})
                render = evidence.get("render")
                if not isinstance(render, dict):
                    failures.append({"assertion_id": assertion_id, "reason": "VISUAL_RENDER_BINDING_MISSING"})
                else:
                    render_path = root / render.get("path", "")
                    if not render_path.is_file() or sha256(render_path) != render.get("sha256"):
                        failures.append({"assertion_id": assertion_id, "reason": "VISUAL_RENDER_IDENTITY_MISMATCH"})
            else:
                failures.append({"assertion_id": assertion_id, "reason": "UNKNOWN_EVIDENCE_CLASS"})
        quotes = [
            row.get("verbatim_quote")
            for row in evidence_rows
            if isinstance(row, dict) and row.get("evidence_class") == TEXT_CLASS and isinstance(row.get("verbatim_quote"), str)
        ]
        interpretation = assertion.get("declared_interpretation")
        if interpretation is not None and (not isinstance(interpretation, str) or len(interpretation.strip()) < 40):
            failures.append({"assertion_id": assertion_id, "reason": "DECLARED_INTERPRETATION_NOT_STATED"})
        terms = assertion.get("predicate_terms_covered")
        if quotes:
            if not isinstance(terms, list) or not terms or any(not isinstance(term, str) or not term.strip() for term in terms):
                failures.append({"assertion_id": assertion_id, "reason": "PREDICATE_TERMS_MISSING_OR_MALFORMED"})
            else:
                quoted = " || ".join(_normalise(quote) for quote in quotes)
                for term in terms:
                    predicate_terms_checked += 1
                    if _normalise(term) not in quoted:
                        failures.append(
                            {"assertion_id": assertion_id, "reason": "PREDICATE_TERM_NOT_IN_ANY_VERBATIM_QUOTE", "term": term}
                        )
        elif terms is not None:
            failures.append({"assertion_id": assertion_id, "reason": "PREDICATE_TERMS_WITHOUT_TEXT_EVIDENCE"})
        scan = assertion.get("corpus_scan")
        if scan is not None:
            scan_checks += 1
            try:
                pattern = re.compile(scan["regex"])
            except (KeyError, re.error):
                failures.append({"assertion_id": assertion_id, "reason": "INVALID_CORPUS_SCAN_REGEX"})
                continue
            observed = [
                {"source_id": row["source_id"], "page": row["page"], "matches": len(pattern.findall(row["text"]))}
                for row in index_rows if pattern.search(row["text"])
            ]
            if observed != scan.get("expected_hits"):
                failures.append({"assertion_id": assertion_id, "reason": "CORPUS_SCAN_HITS_MISMATCH"})
    return {
        "status": "PASS" if not failures else "FAIL",
        "assertions_present": len(assertion_ids),
        "exact_text_quotes_checked": quote_checks,
        "fresh_pdf_pages_reextracted": len(fresh_extracts),
        "corpus_scans_checked": scan_checks,
        "predicate_terms_checked": predicate_terms_checked,
        "visual_observations_unverified": visual_unverified,
        "failures": failures,
        "meaning": "PASS verifies source identity, re-extracts every cited text page from the source PDF, compares it byte-for-byte as Unicode text with the pinned index page, checks the exact quote and declared scan coverage, and requires every declared predicate term to appear inside a verbatim quote rather than only in a paraphrase. It does not automate semantic judgment or convert visual observation into text evidence.",
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--assertions", type=Path, required=True)
    parser.add_argument("--index", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    package = json.loads(args.assertions.read_text(encoding="utf-8"))
    expected_index_hash = package.get("source_index", {}).get("sha256")
    if expected_index_hash != sha256(args.index):
        print(json.dumps({"status": "FAIL", "failures": [{"reason": "INDEX_IDENTITY_MISMATCH"}]}, sort_keys=True))
        return 2
    result = verify_assertions(root, package, load_index(args.index))
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
