"""Read-only semantic-indicator audit of the frozen Stage 6 retained corpus."""

import hashlib
import json
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, r"D:\personal project\NEXA-4\.tools\pdf")
from pypdf import PdfReader

ROOT = Path(r"D:\personal project\NEXA-4")
SPEC = ROOT / "docs/strategy/STAGE-6-SOURCE-SEMANTIC-AUDIT-SPEC-v0.1.md"
SPEC_HASH = "99BB80F5083D76FF50A4D88F719FE8E23FFFC916BD800B5B25DB47C4C6EFF901"
SOURCES = {
    "knowledge": ("evidence/stage-6/desk-research/catia-v5-knowledge-advisor-official-doc.pdf", "9C0608DE25C8A885E23CBB9A957E2E04AD886081B0EE9CF1155F47F779F8EB81"),
    "assembly": ("evidence/stage-6/desk-research/catia-v5-assembly-design-official-doc.pdf", "18FDCBA71820BA89E8E7DA5CD28D6CEFB43BABA399DC2E0EDE29B4CADE208384"),
    "product": ("evidence/stage-6/desk-research/catia-v5-product-structure-official-doc.pdf", "A11CCBF695A6ABF3936A9EA1DBFB0AEC38B14BD34C7F2C390A12E17B264EA590"),
    "change": ("evidence/stage-6/desk-research/plm-engineering-change-process-user-guide.pdf", "D0FBF0EE570BD261EF6B89729B96B69CFB89054E3EE613B0D921C88C06B91944"),
    "simjeb": ("evidence/stage-6/simjeb/SimJEB_sample_files.zip", "CE91D436CC29F6C1E51AA7EE7EC6174D054F7D8370006AD15EAE97DA37C1C62F"),
    "mbse": ("evidence/stage-6/desk-research/nasa-hdbk-1009-systems-modeling-mbse.pdf", "DF5720495485E5D97EAE2F8FA7861428BC803FA4599E33F36955FDC1CB41CCD7")
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def pdf_pages(key, pages):
    path = ROOT / SOURCES[key][0]
    reader = PdfReader(str(path))
    return " ".join((reader.pages[number - 1].extract_text() or "") for number in pages).lower()


def contains_all(text, indicators):
    return all(indicator in text for indicator in indicators)


def main():
    if sha(SPEC) != SPEC_HASH:
        raise RuntimeError("frozen specification hash mismatch")
    for _, (relative, expected) in SOURCES.items():
        if sha(ROOT / relative) != expected:
            raise RuntimeError(f"source hash mismatch: {relative}")
    knowledge = pdf_pages("knowledge", [16, 19, 20])
    assembly = pdf_pages("assembly", [32, 34])
    product = pdf_pages("product", [10, 34, 217])
    change = pdf_pages("change", [3, 6])
    mbse = pdf_pages("mbse", [12, 30])
    with zipfile.ZipFile(ROOT / SOURCES["simjeb"][0]) as archive:
        simjeb = archive.read("README_sample_files.txt").decode("utf-8").lower()
    checks = {
        "SSA-01": contains_all(knowledge, ["rule", "check", "no longer valid"]),
        "SSA-02": contains_all(assembly, ["replace component", "broken constraint"]),
        "SSA-03": contains_all(product, ["reference", "instance", "bill of material"]),
        "SSA-04": contains_all(change, ["engineering change order", "affected items", "released"]),
        "SSA-05": contains_all(simjeb, [".stp", ".fem", "length: mm"]),
        "SSA-06": contains_all(mbse, ["structure", "behavior", "requirements", "parametrics", "verification"])
    }
    controls = {
        "SSA-01": "hydrogen-neutrino" not in knowledge,
        "SSA-02": "hydrogen-neutrino" not in assembly,
        "SSA-03": "hydrogen-neutrino" not in product,
        "SSA-04": "hydrogen-neutrino" not in change,
        "SSA-05": "hydrogen-neutrino" not in simjeb,
        "SSA-06": "hydrogen-neutrino" not in mbse
    }
    if not all(checks.values()) or not all(controls.values()):
        raise RuntimeError(json.dumps({"checks": checks, "controls": controls}, sort_keys=True))
    print(json.dumps({"checks": checks, "negative_controls": controls, "source_hashes_verified": len(SOURCES), "result": "PASS"}, sort_keys=True, separators=(",", ":")))


if __name__ == "__main__":
    main()
