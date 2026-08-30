"""Run 2 assertion builder (sample-population file: contains subject vocabulary).

Authors the bounded recorded-reality assertions for the approved purpose subject and
verifies every one against the frozen corpus through the generic engine before
anything is written. Fails closed on any mismatch.
"""

from __future__ import annotations

import argparse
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

SCAN_DRAWING = {"regex": r"(?i)engineering\s+drawing|blueprint",
                "measured_hits": [{"source_id": "R2-S01", "hits": 0}, {"source_id": "R2-S02", "hits": 0}, {"source_id": "R2-S03", "hits": 0}],
                "meaning": "no engineering-drawing/blueprint reference in the approved corpus"}
SCAN_CAD = {"regex": r"(?i)\b3D\s*model\b|\bCAD\b|\bSTEP\s+file\b|\bCATIA\b|\bdigital\s+twin\b",
            "measured_hits": [{"source_id": "R2-S01", "hits": 0}, {"source_id": "R2-S02", "hits": 0}, {"source_id": "R2-S03", "hits": 0}],
            "meaning": "no bounded CAD/3D-model/digital-twin term in the approved corpus (word-boundary match; an unbounded 'CAD' regex was rejected during control design because it matched hex strings inside asset URLs)"}
SCAN_TOL = {"regex": r"(?i)tolerance|dimensional\s+spec",
            "measured_hits": [{"source_id": "R2-S01", "hits": 0}, {"source_id": "R2-S02", "hits": 0}, {"source_id": "R2-S03", "hits": 0}],
            "meaning": "no tolerance/dimensional-specification language in the approved corpus"}
SCAN_VIRTUAL = {"regex": r"(?i)virtual\s+model|virtual\s+engine",
                "measured_hits": [{"source_id": "R2-S01", "hits": 0}, {"source_id": "R2-S02", "hits": 0}, {"source_id": "R2-S03", "hits": 0}],
                "meaning": "no virtual-model/virtual-engine reference in the approved corpus"}

ASSERTIONS: list[dict[str, Any]] = [
    {
        "assertion_id": "R2A-001", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "F-35A power plant",
        "predicate": "is officially recorded as one Pratt & Whitney F135-PW-100 turbofan engine",
        "evidence": [{"source_id": "R2-S01", "page": 2,
                      "verbatim_quote": "Power Plant: One Pratt & Whitney \nF135-PW-100 turbofan engine"}],
        "limits": "An F-35A fact-sheet line; it does not establish F-35B/F-35C configuration, present-day fleet configuration, or design-grade data.",
    },
    {
        "assertion_id": "R2A-002", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "R2-S01 identity record",
        "predicate": "is time-bounded, declared current as of 24 March 2023",
        "evidence": [{"source_id": "R2-S01", "page": 1, "verbatim_quote": "Current as of March 24, 2023"}],
        "limits": "Bounds the validity time of R2A-001/R2A-003; later changes are not covered by this corpus.",
    },
    {
        "assertion_id": "R2A-003", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "published F-35A power-plant thrust figure",
        "predicate": "is recorded as 43,000 pounds in the official fact sheet",
        "evidence": [{"source_id": "R2-S01", "page": 2, "verbatim_quote": "Thrust:\n 43,000 pounds"}],
        "limits": "A published figure, not a measurement, test condition or performance map. Rating basis (wet/dry, condition) is not stated in the record.",
    },
    {
        "assertion_id": "R2A-004", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "independent official corroboration of the engine identity",
        "predicate": "GAO records that the F-35 has a single F135 engine built by Pratt & Whitney",
        "evidence": [{"source_id": "R2-S03", "page": 6,
                      "verbatim_quote": "The F-35 has a highly advanced single engine (F135 engine), which is \nbuilt by Pratt & Whitney."}],
        "limits": "Corroborates identity as of the July 2022 report; not configuration detail or present state.",
    },
    {
        "assertion_id": "R2A-005", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "F-35 aircraft family",
        "predicate": "officially comprises three variants: F-35A, F-35B and F-35C",
        "evidence": [{"source_id": "R2-S03", "page": 9,
                      "verbatim_quote": "three variants of the F-35 aircraft: F-35A, F-35B, and F-35C"}],
        "limits": "Family structure as recorded in July 2022.",
    },
    {
        "assertion_id": "R2A-006", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "engine commonality across variants",
        "predicate": "GAO records the three variants share the same basic engine design, with variations supporting the F-35B's short take-off and vertical landing capability",
        "evidence": [{"source_id": "R2-S03", "page": 10,
                      "verbatim_quote": "The three F-35 variants have the same basic engine design with some \nvariations to support the short take-off and vertical landing capability for \nthe F-35B."}],
        "limits": "High-level commonality statement; the specific variations are not detailed in this corpus at design grade.",
    },
    {
        "assertion_id": "R2A-007", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "manufacturer statement of fleet-wide engine use",
        "predicate": "the manufacturer publicly states that more than 1,300 F135 engines power all three F-35 variants",
        "evidence": [{"source_id": "R2-S02",
                      "verbatim_quote": "more than 1,300 of which currently power all three variants of the global F-35 Lightning II fighter aircraft fleet"}],
        "limits": "A manufacturer marketing statement at retrieval time (23 August 2026); it cannot establish government acceptance, configuration or airworthiness.",
    },
    {
        "assertion_id": "R2A-008", "lane": "SUBJECT_SPECIFIC", "status": "SUPPORTED",
        "subject": "manufacturer thrust-class statement",
        "predicate": "the manufacturer publicly states the F135 delivers more than 40,000 lbs of thrust",
        "evidence": [{"source_id": "R2-S02", "verbatim_quote": "With more than 40,000 lbs. of thrust"}],
        "limits": "Consistent with the official 43,000-pound figure in R2A-003 (both exceed 40,000); differing precision between a marketing floor and an official figure is not a contradiction.",
    },
    {
        "assertion_id": "R2A-009", "lane": "ACCESS_LEGAL", "status": "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS",
        "subject": "design-grade engine data (drawings, CAD/3D models, tolerances, dimensional specifications)",
        "predicate": "is not present in the approved three-source corpus",
        "evidence": [],
        "corpus_scans": [SCAN_DRAWING, SCAN_CAD, SCAN_TOL],
        "limits": "Absence from this bounded corpus only. It is not a statement that such data does not exist elsewhere, nor a legal conclusion about its availability.",
    },
    {
        "assertion_id": "R2A-010", "lane": "ACCESS_LEGAL", "status": "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS",
        "subject": "an existing virtual working design model of the purpose subject",
        "predicate": "is not recorded in the approved corpus, whose artifacts are documents, not models",
        "evidence": [],
        "corpus_scans": [SCAN_VIRTUAL],
        "grounded_in_corpus_composition": True,
        "corpus_composition": {"source_count": 3, "content_types": ["application/pdf", "text/html"]},
        "limits": "Absence from this bounded corpus only; the wider world was not searched and no claim about it is made.",
    },
    {
        "assertion_id": "R2A-011", "lane": "ACCESS_LEGAL", "status": "LEGAL_ACCESS_STATUS_UNDETERMINED",
        "subject": "the legal/export status of detailed engine design data",
        "predicate": "cannot be classified from this corpus, which by frozen design admits no access-status authority source",
        "evidence": [],
        "grounded_in_corpus_composition": True,
        "corpus_composition": {"source_count": 3, "content_types": ["application/pdf", "text/html"]},
        "limits": "The approved source list deliberately omitted a legal authority; absence of detail is therefore never promoted to a restriction or permission claim.",
    },
]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    args.output.resolve().relative_to(root)
    custody = ENGINE.load_json(root / "evidence/stage-9/recorded-reality-run-2/source-custody/RUN2-CUSTODY-MANIFEST-v1.0.json")
    package = {
        "schema_version": "run2-recorded-reality-assertions-v1.0",
        "purpose_subject": "the approved Stage-8 corrected purpose's engine subject",
        "lanes_note": "BACKGROUND lane intentionally empty: no interpretive background was needed.",
        "assertions": ASSERTIONS,
    }
    verification = ENGINE.verify_assertions(root, custody, package)
    if verification["status"] != "PASS":
        raise SystemExit(f"fail-closed: {json.dumps(verification['failures'])}")
    package["build_time_verification"] = verification
    payload = (json.dumps(package, indent=2, sort_keys=True) + "\n").encode("utf-8")
    args.output.write_bytes(payload)
    print(json.dumps({"status": "BUILT_AND_VERIFIED", "assertions": len(ASSERTIONS),
                      "quote_checks": verification["quote_checks"], "scan_checks": verification["scan_checks"],
                      "sha256": hashlib.sha256(payload).hexdigest().upper()}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
