# NEXA knowledge from documents, step 2: every fetched document as text, page by page, with where each page came from.
#
# PDFs are read with PyMuPDF (already installed with C:\Python313; nothing is installed); the plain-text books are cut at
# their chapter headings, or every ~3000 characters where none. Writes builds/knowledge-sources/<id>.pages.jsonl, one
# line per page: {"source", "page", "text"}; and prints each document's pages, characters and licence lines.
# Usage: python extract_text.py
import json
import re
from pathlib import Path

import fitz  # PyMuPDF

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "builds" / "knowledge-sources"
LICENCE = re.compile(r"(open government licen[cs]e[^\n]{0,80}|crown copyright[^\n]{0,60}|public domain[^\n]{0,60}|copyright[^\n]{0,80})", re.I)


def pdf_pages(path):
    with fitz.open(path) as doc:
        for i, page in enumerate(doc, 1):
            yield i, page.get_text("text")


def text_pages(path):
    raw = path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    parts = re.split(r"\n(?=(?:CHAPTER|BOOK|SECTION)\s+[IVXLC\d]+\b)", raw)
    page = 0
    for part in parts:
        for k in range(0, len(part), 3000):
            page += 1
            yield page, part[k:k + 3000]


def main():
    fetched = json.loads((SRC / "fetched.json").read_text(encoding="utf-8"))["fetched"]
    for sid, f in fetched.items():
        path = ROOT / f["file"]
        pages = list(pdf_pages(path) if path.suffix == ".pdf" else text_pages(path))
        with open(SRC / f"{sid}.pages.jsonl", "w", encoding="utf-8", newline="\n") as out:
            for n, text in pages:
                out.write(json.dumps({"source": sid, "page": n, "text": text}, ensure_ascii=False) + "\n")
        head = "\n".join(t for _, t in pages[:6]) + "\n".join(t for _, t in pages[-3:])
        lic = sorted({m.group(1).strip()[:90] for m in LICENCE.finditer(head)})[:3]
        chars = sum(len(t) for _, t in pages)
        print(f"{sid}: {len(pages)} pages, {chars} characters; licence lines: {lic}")


if __name__ == "__main__":
    main()
