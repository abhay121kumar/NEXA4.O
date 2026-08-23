from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path
from typing import Any


TEXT_CLASS = "PDF_TEXT_EXTRACT"
VISUAL_CLASS = "VISUAL_RENDER_OBSERVATION_UNVERIFIED"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_index(path: Path) -> list[dict[str, Any]]:
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]


def verify_assertions(root: Path, package: dict[str, Any], index_rows: list[dict[str, Any]]) -> dict[str, Any]:
    pages = {(row["source_id"], row["page"]): row["text"] for row in index_rows}
    failures: list[dict[str, str]] = []
    quote_checks = 0
    visual_unverified = 0
    scan_checks = 0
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
                if not isinstance(quote, str) or len(quote) < 16:
                    failures.append({"assertion_id": assertion_id, "reason": "QUOTE_TOO_SHORT_OR_MISSING"})
                elif text is None:
                    failures.append({"assertion_id": assertion_id, "reason": "INDEX_PAGE_MISSING"})
                elif text.count(quote) != 1:
                    failures.append({"assertion_id": assertion_id, "reason": "QUOTE_NOT_EXACTLY_ONCE_ON_PAGE"})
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
        "corpus_scans_checked": scan_checks,
        "visual_observations_unverified": visual_unverified,
        "failures": failures,
        "meaning": "PASS verifies source identity, exact extracted-page quotes and declared scan coverage; it does not automate semantic judgment or convert visual observation into text evidence.",
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--assertions", type=Path, required=True)
    parser.add_argument("--index", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    package = json.loads(args.assertions.read_text(encoding="utf-8"))
    result = verify_assertions(root, package, load_index(args.index))
    print(json.dumps(result, sort_keys=True))
    return 0 if result["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())
