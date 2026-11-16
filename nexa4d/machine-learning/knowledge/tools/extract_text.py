# NEXA knowledge from documents, step 2: every fetched document as text, page by page, with where each page came from.
#
# PDFs are read with PyMuPDF (already installed with C:\Python313; nothing is installed); the plain-text books are cut at
# their chapter headings, or every ~3000 characters where none. The documents are read from resources/documents/ (each
# one's place comes from resources/sources.json, through document_records.py). Writes builds/knowledge/document-text/<id>.pages.jsonl, one
# line per page: {"source", "page", "text", "read_by"}; and prints each document's pages, characters and licence lines.
#
# Added 2026-11-16 at the owner's word (Requirement 8: "scanned-page and web-page extraction are approved with conditions"):
#   - A PDF page that holds no text of its own (a scan) is read from its picture by the character-recognition program
#     already on this machine (Tesseract, found on the PATH; nothing is installed). The page's picture is kept
#     (builds/knowledge/document-text/page-images/<id>/page-NNN.jpg) and the page's line says "read_by": "character
#     recognition", its picture, the mean confidence of its words, and the confidence of every token that holds a digit
#     or a technical sign, so a measurement read with low confidence can stay uncertain until a person has checked it
#     against the picture. Nothing is corrected or guessed here.
#   - A saved web page (.html) is read as its own text: the page's reading matter only (not its menus, header or
#     footer), its headings kept as lines of their own and a table's cells kept apart with " | ". The page's source and
#     rights are in its record (resources/sources.json); this step copies nothing out of builds/.
# Usage: python extract_text.py [--only <pattern of manifest ids>]     (without --only every document is read again)
import argparse
import html.parser
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

import fitz  # PyMuPDF

sys.path.insert(0, str(Path(__file__).resolve().parent))
import document_records  # noqa: E402  (this folder's own module: what was obtained, from resources/sources.json)

ROOT = Path(__file__).resolve().parents[3]
TEXT = ROOT / "builds" / "knowledge" / "document-text"    # what is made from it (resources rule 3)
IMAGES = TEXT / "page-images"                              # the picture of every page read by character recognition
LICENCE = re.compile(r"(open government licen[cs]e[^\n]{0,80}|crown copyright[^\n]{0,60}|public domain[^\n]{0,60}|copyright[^\n]{0,80}|all rights reserved[^\n]{0,40})", re.I)
RECOGNISER = shutil.which("tesseract")
OWN_TEXT, RECOGNISED, WEB_TEXT = "the file's own text", "character recognition", "the web page's own text"
# A page with fewer characters than this of its own is taken as a scan (the agent's choice, 2026-11-16: every page of
# the six scanned digests has 0 characters; a blank or picture page of a text PDF has under 100).
LEAST_OWN_CHARACTERS = 100
PICTURE_DPI = 300   # the resolution Tesseract's own documentation recommends for printed text
TECHNICAL = re.compile(r"[\d°%×²³/]")   # a token that holds a digit or a technical sign: its confidence is kept


def recognised_page(page, sid, number):
    """The page's picture is saved and read by the recognition program: its text, and how sure each word was."""
    folder = IMAGES / sid
    folder.mkdir(parents=True, exist_ok=True)
    picture = folder / f"page-{number:03d}.jpg"
    page.get_pixmap(dpi=PICTURE_DPI).save(str(picture), jpg_quality=85)
    answer = subprocess.run([RECOGNISER, str(picture), "stdout", "-l", "eng", "--psm", "3", "tsv"], capture_output=True, timeout=600)
    lines, words, last = [], [], None
    for row in answer.stdout.decode("utf-8", "replace").splitlines()[1:]:
        cells = row.split("\t")
        if len(cells) < 12 or not cells[11].strip():
            continue
        try:
            confidence = float(cells[10])
        except ValueError:
            continue
        if confidence < 0:
            continue
        where = (cells[2], cells[3], cells[4])           # block, paragraph, line
        if where != last:
            lines.append(("\n\n" if last and where[:2] != last[:2] else "\n" if last else "") + cells[11])
            last = where
        else:
            lines.append(" " + cells[11])
        words.append((cells[11], confidence))
    text = "".join(lines)
    mean = round(sum(c for _, c in words) / len(words), 1) if words else 0.0
    return text, {"read_by": RECOGNISED, "picture": picture.relative_to(ROOT).as_posix(), "confidence": mean, "words": len(words),
                  "technical_tokens": [[w, round(c, 1)] for w, c in words if TECHNICAL.search(w)]}


def pdf_pages(path, sid):
    with fitz.open(path) as doc:
        for i, page in enumerate(doc, 1):
            text = page.get_text("text")
            if len(text.strip()) < LEAST_OWN_CHARACTERS and RECOGNISER and page.get_images():
                read, facts = recognised_page(page, sid, i)
                if len(read.strip()) > len(text.strip()):
                    yield i, read, facts
                    continue
            yield i, text, {"read_by": OWN_TEXT}


def text_pages(path, sid):
    raw = path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    parts = re.split(r"\n(?=(?:CHAPTER|BOOK|SECTION)\s+[IVXLC\d]+\b)", raw)
    page = 0
    for part in parts:
        for k in range(0, len(part), 3000):
            page += 1
            yield page, part[k:k + 3000], {"read_by": OWN_TEXT}


class ReadingMatter(html.parser.HTMLParser):
    """The text a person reads on a web page: blocks apart, headings marked, table cells apart; no menus or scripts."""
    LEFT_OUT = {"script", "style", "nav", "header", "footer", "aside", "form", "noscript", "svg", "button", "select", "iframe"}
    BLOCKS = {"p", "div", "li", "tr", "section", "article", "table", "ul", "ol", "blockquote", "figcaption", "dt", "dd", "br", "figure", "caption"}
    HEADINGS = {"h1", "h2", "h3", "h4", "h5", "h6"}

    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.left_out, self.inside_main, self.has_main, self.parts = 0, 0, False, []

    def handle_starttag(self, tag, attrs):
        if tag == "main":
            self.inside_main += 1
            self.has_main = True
        if tag in self.LEFT_OUT:
            self.left_out += 1
        elif tag in self.HEADINGS:
            self.parts.append("\n\n\x02")
        elif tag in self.BLOCKS:
            self.parts.append("\n\n" if tag != "br" else "\n")

    def handle_endtag(self, tag):
        if tag == "main":
            self.inside_main = max(0, self.inside_main - 1)
        if tag in self.LEFT_OUT:
            self.left_out = max(0, self.left_out - 1)
        elif tag in ("td", "th"):
            self.parts.append(" | ")
        elif tag in self.HEADINGS or tag in self.BLOCKS:
            self.parts.append("\n\n")

    def handle_data(self, data):
        if not self.left_out and (self.inside_main or not self.has_main):
            self.parts.append(data)


def html_pages(path, sid):
    raw = path.read_text(encoding="utf-8", errors="replace")
    reader = ReadingMatter()
    reader.has_main = bool(re.search(r"<main[\s>]", raw, re.I))   # when the page marks its reading matter, only that is read
    reader.feed(raw)
    blocks = [" ".join(b.split()) for b in re.split(r"\n\s*\n", "".join(reader.parts))]
    blocks = [b for b in blocks if b.strip("\x02 |")]
    page, held = 0, []
    for block in blocks + [None]:
        heading = block is not None and block.startswith("\x02")
        size = sum(len(b) for b in held)
        if held and (block is None or size > 3000 or (heading and size > 800)):
            page += 1
            yield page, "\n\n".join(held), {"read_by": WEB_TEXT}
            held = []
        if block is not None:
            held.append(block.lstrip("\x02 ").rstrip(" |"))


READERS = {".pdf": pdf_pages, ".html": html_pages, ".htm": html_pages}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="", help="read only the documents whose manifest id matches this pattern")
    a = ap.parse_args()
    only = re.compile(a.only) if a.only else None
    fetched = document_records.fetched_documents(ROOT)
    TEXT.mkdir(parents=True, exist_ok=True)
    if not RECOGNISER:
        print("no character-recognition program was found on this machine: a scanned page stays without text")
    for sid, f in fetched.items():
        if only and not only.search(sid):
            continue
        path = ROOT / f["file"]
        pages = list(READERS.get(path.suffix.lower(), text_pages)(path, sid))
        with open(TEXT / f"{sid}.pages.jsonl", "w", encoding="utf-8", newline="\n") as out:
            for n, text, facts in pages:
                out.write(json.dumps({"source": sid, "page": n, "text": text, **facts}, ensure_ascii=False) + "\n")
        head = "\n".join(t for _, t, _ in pages[:6]) + "\n".join(t for _, t, _ in pages[-3:])
        lic = sorted({m.group(1).strip()[:90] for m in LICENCE.finditer(head)})[:3]
        chars = sum(len(t) for _, t, _ in pages)
        scans = [facts for _, _, facts in pages if facts["read_by"] == RECOGNISED]
        how = f"; {len(scans)} page(s) read by character recognition, mean confidence {round(sum(s['confidence'] for s in scans) / len(scans), 1)}" if scans else ""
        print(f"{sid}: {len(pages)} pages, {chars} characters{how}; licence lines: {lic}", flush=True)


if __name__ == "__main__":
    main()
