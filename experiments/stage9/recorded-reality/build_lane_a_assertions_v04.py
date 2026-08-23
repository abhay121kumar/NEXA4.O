from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
from typing import Any


def canonical_bytes(value: Any) -> bytes:
    return (json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n").encode("utf-8")


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--index", type=Path, required=True)
    parser.add_argument("--run-receipt", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    for path in (args.base, args.index, args.run_receipt, args.output):
        path.resolve().relative_to(root)

    package = json.loads(args.base.read_text(encoding="utf-8"))
    assertions = {row["assertion_id"]: row for row in package["assertions"]}
    with (root / "evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv").open("r", encoding="utf-8-sig", newline="") as stream:
        sources = {row["source_id"]: row for row in csv.DictReader(stream)}

    def text_evidence(source_id: str, page: int, identity: str, quote: str, support: str) -> dict[str, Any]:
        source = sources[source_id]
        return {
            "source_id": source_id,
            "path": source["relative_path"],
            "sha256": source["sha256"],
            "identity_revision": identity,
            "page": page,
            "locator": f"PDF page {page}",
            "evidence_class": "PDF_TEXT_EXTRACT",
            "verbatim_quote": quote,
            "support": support,
        }

    def cover(assertion_id: str, terms: list[str], interpretation: str | None = None) -> None:
        assertions[assertion_id]["predicate_terms_covered"] = terms
        if interpretation is not None:
            assertions[assertion_id]["declared_interpretation"] = interpretation

    scan_0941 = {
        "regex": r"(?i)\b0?941\b",
        "expected_hits": [
            {"source_id": "S01", "page": 61, "matches": 1},
            {"source_id": "S02", "page": 9, "matches": 1},
            {"source_id": "S07", "page": 2, "matches": 1},
            {"source_id": "S08", "page": 304, "matches": 1},
            {"source_id": "S08", "page": 309, "matches": 2},
            {"source_id": "S08", "page": 310, "matches": 2},
            {"source_id": "S08", "page": 311, "matches": 4},
        ],
        "meaning": "All 0941 string hits in the frozen eight-source text index are enumerated; human semantic review remains required.",
    }

    register_row_quote = (
        "SPIRE SIH Double Pin allocation Pin 7 \nbundle C3\n11-Apr-05Major\nSIH SVM Inter\n941\nDPU\n"
        "Information only NCR from ESTEC"
    )
    assertions["A-001"]["evidence"] = [text_evidence(
        "S02", 9, "NCR status register V9",
        register_row_quote,
        "The quoted span carries the C3 pin-7 double-allocation title together with the date, severity, area, number and class fields recorded beside it.",
    )]
    cover(
        "A-001",
        ["SPIRE SIH Double Pin allocation Pin 7", "bundle C3", "Major", "941", "Information only"],
        "The register is a table and its extracted text interleaves column values, so severity Major, area SIH SVM Inter, number 941 and class Information only are attributed to this title by adjacency in the extraction order rather than by an explicit row delimiter. A reviewer must confirm that row grouping visually.",
    )
    assertions["A-002"]["evidence"] = [
        text_evidence(
            "S07", 2, "HP-2-ASED-IC-0016 issue 2.1",
            "2.1 03.08.06 All Implementation of :",
            "The issue-2.1 row is headed by the quoted implementation wording.",
        ),
        text_evidence(
            "S07", 2, "HP-2-ASED-IC-0016 issue 2.1",
            "HP-121432-CASA-NC-0941 \n- SPIRE SIH Double Pin Allocation Pin 7 Bundle C3 (PFM \n & EQM)",
            "The same row lists CASA-NC-0941 with the quoted description.",
        ),
        text_evidence(
            "S07", 2, "HP-2-ASED-IC-0016 issue 2.1",
            "Update Pin Allocation List according current development \nstatus",
            "The same row separately records the quoted pin-allocation update.",
        ),
    ]
    cover(
        "A-002",
        [
            "Implementation of :",
            "HP-121432-CASA-NC-0941",
            "SPIRE SIH Double Pin Allocation Pin 7 Bundle C3",
            "Update Pin Allocation List according current development status",
        ],
        "The three quotes are separate lines of one issue-history row; grouping them as one row is read from the extracted layout order rather than from an explicit delimiter.",
    )
    group_quote = (
        "inconsistencies found during this exercise, which had impact on the cryo harness\n"
        "hardware, finally led to the raise of four NCRs ( HP-121432-ASED-NC-0896, 0941,\n"
        "0995 and 0999 ). The dispositions of this NCRs were reflected in the next up-dates of\n"
        "the EICD database and the related modifications of the EQM and PFM cryo harness\n"
        "hardware have been implemented."
    )
    assertions["A-003"]["evidence"] = [text_evidence(
        "S01", 61, "HP-2-ASED-TN-0113 issue 2.1", group_quote,
        "The technical note makes the quoted group-level NCR and implementation statement.",
    )]
    assertions["A-004"]["evidence"] = [
        text_evidence("S02", 9, "NCR status register V9", "SPIRE SIH Double Pin allocation Pin 7 \nbundle C3", "The register uses the ASED identifier context."),
        text_evidence("S07", 2, "HP-2-ASED-IC-0016 issue 2.1", "HP-121432-CASA-NC-0941 \n- SPIRE SIH Double Pin Allocation Pin 7 Bundle C3 (PFM \n & EQM)", "The issue history uses the CASA identifier."),
    ]
    assertions["A-004"]["corpus_scan"] = scan_0941
    assertions["A-005"]["evidence"] = [
        text_evidence("S02", 9, "NCR status register V9", "SPIRE SIH Double Pin allocation Pin 7 \nbundle C3", "The NCR title is present, but this quote contains no individual closure statement."),
        text_evidence("S01", 61, "HP-2-ASED-TN-0113 issue 2.1", group_quote, "The disposition wording is collective rather than an NCR-0941-specific closure record."),
    ]
    assertions["A-005"]["corpus_scan"] = scan_0941
    assertions["A-006"]["evidence"] = [text_evidence(
        "S05", 10, "HP-2-ASED-MN-1012",
        "Decision whether cryostat can be closed:  19.07.2005, evening.",
        "The wording is a planned future decision point, not a recorded approval.",
    )]
    open_work_quote = (
        "The following work has to be done prior to closure of the CVV: \n \n"
        "1. Fix copper tape with conductive glue / Kapton tape on open JFET connectors (EMI \n"
        "protection).  \n2. Clearance between SPIRE level 3 straps and OBA is very close. Take photos and measure \n"
        "gap with feeler gauge. ASED thermal engineer to review."
    )
    assertions["A-007"]["evidence"] = [
        text_evidence("S06", 5, "HP-2-ASED-MN-1018", open_work_quote, "The record enumerates the outstanding work items before closure."),
        text_evidence("S06", 5, "HP-2-ASED-MN-1018", "SIH mating and the instrument warm functional test after mating have been successfully performed.", "The record separately states the successful warm test."),
    ]
    cover(
        "A-007",
        [
            "prior to closure of the CVV",
            "1. Fix copper tape",
            "2. Clearance between SPIRE level 3 straps",
            "successfully performed",
        ],
        "The count of two outstanding items is read from the enumeration inside the quote; the quote ends where the next numbered heading begins.",
    )
    assertions["A-008"]["evidence"] = [
        text_evidence("S08", 323, "HP-2-ASED-TN-0124 issue 2.0", "The small exceedance could be accepted by the instrument and the NCR \ncould be closed.", "NC-2379 is described as capable of closure, not as already closed in this sentence."),
        text_evidence("S08", 323, "HP-2-ASED-TN-0124 issue 2.0", "The NCR HP-112 000-ASED- NC- 2449 was raised and is under discussion with the SPIRE \ninstrument.", "NC-2449 is explicitly under discussion."),
        text_evidence("S08", 323, "HP-2-ASED-TN-0124 issue 2.0", "Consequently the related NCR (HP-121432-ASED-NC-0697) was closed and in addition covered by the \nRFD HP-2-ASED-RD-0030.", "NC-0697 is explicitly stated as closed."),
    ]
    render_relative = "experiments/stage9/recorded-reality/run-v0.4/work/renders/S09-page-02.png"
    if not (root / render_relative).is_file():
        raise RuntimeError(f"the declared visual render is missing: {render_relative}")
    assertions["A-009"]["status"] = "UNDETERMINED(IMAGE_ONLY_REVISION_C_NOT_TEXT_GROUNDED)"
    assertions["A-009"]["safe_to_promote_to_stage10"] = False
    assertions["A-009"]["predicate"] = "may show retained revision C followed by retained revision E, but revision-C identity is not text-grounded in the frozen extraction"
    assertions["A-009"]["limitations_and_missing_evidence"] = "Revision C is a human visual observation from an image-only page. It is not converted into source text, OCR authority, supersession proof, NCR-0941 closure or current physical configuration."
    assertions["A-009"]["evidence"] = [
        {
            "source_id": "S09",
            "path": sources["S09"]["relative_path"],
            "sha256": sources["S09"]["sha256"],
            "identity_revision": "claimed HP-2-ASED-ID-0081-01 revision C; visual observation only",
            "page": 2,
            "locator": "PDF page 2",
            "evidence_class": "VISUAL_RENDER_OBSERVATION_UNVERIFIED",
            "verbatim_quote": None,
            "support": "A human visual read sees a drawing change list labelled issue C; the extracted source page has zero characters.",
            "render": {
                "path": render_relative,
                "sha256": sha256(root / render_relative),
            },
        },
        text_evidence("S10", 2, "HP-2-ASED-ID-0081-01 revision E", "HP-2-ASED-ID-0081-01-0E: Cryostat Harness CVV  External CCH & SIH", "The later retained change-list page is text-grounded as revision E."),
    ]
    assertions["A-010"]["evidence"] = [text_evidence(
        "S01", 57, "HP-2-ASED-TN-0113 issue 2.1",
        "• double pin assignment\n• number of used / defined pins\n• correct opposite connector (gender / pin number; except\ndummy with 0 pin)",
        "The technical note lists these historical database checks verbatim.",
    )]

    cover("A-003", ["four NCRs", "0941", "dispositions of this NCRs were reflected"])
    cover("A-004", ["SPIRE SIH Double Pin allocation Pin 7", "HP-121432-CASA-NC-0941"])
    cover("A-005", ["SPIRE SIH Double Pin allocation Pin 7", "dispositions of this NCRs were reflected"])
    cover("A-006", ["Decision whether cryostat can be closed", "19.07.2005"])
    cover("A-008", ["could be closed", "is under discussion", "was closed"])
    cover("A-009", ["HP-2-ASED-ID-0081-01-0E"])
    cover("A-010", ["double pin assignment", "number of used / defined pins", "correct opposite connector"])

    package["schema_version"] = "stage9-lane-a-assertions-v0.4"
    package["status"] = "V0.4_PRODUCER_ASSEMBLED_AFTER_BOUND_RUN_START"
    package["run_start_receipt"] = {
        "path": args.run_receipt.resolve().relative_to(root).as_posix(),
        "sha256": sha256(args.run_receipt),
    }
    package["derived_from_invalidated_history"] = {
        "path": args.base.resolve().relative_to(root).as_posix(),
        "sha256": sha256(args.base),
        "meaning": "Assertion wording was retained for audit continuity; every v0.2 evidence binding is newly and independently checked.",
    }
    package["source_index"] = {
        "path": args.index.resolve().relative_to(root).as_posix(),
        "sha256": sha256(args.index),
        "authority_boundary": "Navigation and extracted text only; original source PDFs remain authority.",
    }
    package["subset_sufficiency"]["status"] = "ASSUMPTION_TO_BE_TESTED"
    package["subset_sufficiency"]["reason"] = "The eight-source subset is hypothesized to be sufficient for this bounded classification; the v0.3 run tests that assumption and does not treat it as established in advance."
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(canonical_bytes(package))
    print(json.dumps({"status": package["status"], "assertions": len(assertions), "sha256": sha256(args.output)}, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
