"""v0.2 runner: preserve v0.1, normalize PDF whitespace before semantic matching."""

import importlib.util
import sys
from pathlib import Path

ROOT = Path(r"D:\personal project\NEXA-4")
V1 = ROOT / "experiments/stage6/s6_source_semantic_audit_v0_1.py"

spec = importlib.util.spec_from_file_location("s6_ssa_v1", V1)
audit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)


def normalized_pdf_pages(key, pages):
    path = audit.ROOT / audit.SOURCES[key][0]
    reader = audit.PdfReader(str(path))
    return " ".join(" ".join((reader.pages[number - 1].extract_text() or "").split()) for number in pages).lower()


audit.pdf_pages = normalized_pdf_pages
audit.main()
