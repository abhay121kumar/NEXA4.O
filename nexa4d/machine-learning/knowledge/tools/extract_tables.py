# NEXA knowledge from documents, correction stage 4 (2026-11-16): tables, without a model.
#
# Written at the owner's Requirement 13, decision 5 ("Preserve the raw table and create a traceable normalized
# representation. Do not silently merge cells, correct suspected printing errors or join tables across pages. Apply
# structural checks appropriate to each table and hold ambiguous values uncertain.") and the stage-4 instruction of the
# night of 2026-11-16. Separate from the reading tool: nothing in stages 1 to 3 is changed, and nothing reads this
# output yet.
#
# For every page of a document:
#   1. Find tables: the PDF library's ruled-line finder on every page; its text-alignment finder only where stage 1
#      already signals a table (a table-like run); on a scanned page, rows and columns from the recognised words'
#      positions inside a stage-1 table-like run. A box of one row or one column is recorded as no table.
#   2. Raw table: every cell with the page's own words inside its box (never the library's text), its box in PDF
#      points (or picture pixels), its row and column, its span over the grid (merged cells), blank or not, its
#      footnote marks, and its places in the page text - so a cell traces to the page as prose does.
#   3. Check against the page: words inside the table but in no cell, words crossing a ruled line, the library's own
#      text of a cell differing from the page's words, a grid that does not add up; each doubt goes to the cells it
#      touches. A table found by the library is a candidate, not a proof.
#   4. Normalized table, separate and pointing back to raw cells: a caption row or a note row inside the table; the
#      header rows and each column's inherited header path (merged header cells cover their columns); the label
#      columns and each row's label path (a merged label covers its rows; a group shown only by layout is uncertain);
#      every value with its unit from the cell, the column's header or the caption (said which), bounds, ranges,
#      brackets, dashes; conditions from headers and labels; footnote marks linked to their notes in the cell or
#      below the table; proposed corrections kept apart, never applied.
#   5. Across pages: a table joins the one on the page before only when it opens its page, the other ends its page,
#      and at least two signals of content agree; otherwise the join is uncertain, and nothing is merged.
# Usage: python extract_tables.py [--only <pattern>] [--pages N,M]   (writes builds/knowledge/tables/<id>.tables.json)
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import unicodedata
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import document_records  # noqa: E402
import document_structure as ds  # noqa: E402  (stage 1: the table-like runs and captions that signal a table)

ROOT = HERE.parents[2]
POLICY_FILE = HERE / "table-policy.json"
POLICY = json.loads(POLICY_FILE.read_text(encoding="utf-8"))
OUT = ROOT / "builds" / "knowledge" / "tables"
SCHEMA = "nexa.tables.v1"
RECOGNISED = "character recognition"
V = POLICY["values"]
NUMBER = re.compile(V["number"])
UNIT = re.compile(r"\s*(" + "|".join(V["units"]) + r")(?![A-Za-z])")
HEADER_UNIT = re.compile(V["unit_words_in_headers"], re.I)
CAPTION_UNIT = re.compile(r"\(\s*(m\s*[2²]|sq\.?\s?m|mm|m|INR|Rs\.?|%)\s*\)\s*$", re.I)   # "(m2)" may come as "(m 2 )"
DASH = re.compile(V["dash"])
LABEL = re.compile(V["label_before_a_number"])
BRACKETED = re.compile(V["alternative_in_brackets"])
MARK = re.compile(V["marks"])
AMOUNT_MARK = re.compile(V["amount_mark"])
LIGATURE_LETTERS = {c["printed"][0] for c in POLICY["corrections"] if c["kind"] == "font ligature"}
SERIAL = re.compile(POLICY["header"]["serial"], re.I)
LETTER_ROW = re.compile(POLICY["header"]["letter_row"], re.I)
CAPTION = re.compile(POLICY["finding"]["caption"])
CONTINUED = re.compile(POLICY["finding"]["continued_caption"], re.I)
RANGE_WORDS = re.compile(r"(?i)\b(?:up\s*to|upto|above|below|more\s+than|less\s+than|exceeding|not\s+more\s+than|not\s+exceeding|and\s+above|beyond)\b")
BOUND_WORDS = sorted(((w, k) for k, ws in V["bounds"].items() for w in ws), key=lambda x: -len(x[0].replace("\\", "")))
BOUND_BEFORE = [(re.compile(r"(?i)(?<![A-Za-z])" + w + r"(?:\s+[A-Za-z]+){0,3}\s*$"), k) for w, k in BOUND_WORDS]
BOUND_AFTER = re.compile(r"(?i)^[^\d]{0,15}?\((max|min)\.?\)")
CORRECTIONS = [(re.compile(c["printed"]), c) for c in POLICY["corrections"]]


def pdf_library():
    sys.path.insert(0, str(ROOT.parent / ".tools" / "pymupdf"))   # the PDF library on this machine (as extract_text.py reads)
    import pymupdf  # noqa: E402
    return pymupdf


def flat(text):
    return " ".join(text.split())


# ---------------------------------------------------------------- the page's own words, placed in its text

def page_words(page, stored, pymupdf):
    """The page's words in order with their boxes and their places in the stored page text (both come from the same
    PDF text, so they agree); a word that cannot be placed keeps its box and no place. The boxes are turned into the
    page as it is shown: on a page printed sideways (Pahal page 23, rotation 90) the library gives the words unturned
    and the tables turned, and the two must meet."""
    turn = page.rotation_matrix
    out, cursor = [], 0
    for x0, y0, x1, y1, word, block, line, number in page.get_text("words"):
        r = pymupdf.Rect(x0, y0, x1, y1) * turn if page.rotation else pymupdf.Rect(x0, y0, x1, y1)
        box = (r.x0, r.y0, r.x1, r.y1)
        at = stored.find(word, cursor)
        if at == -1 or at - cursor > 200:
            out.append({"t": word, "box": box, "key": (block, line, number), "a": None, "b": None})
            continue
        cursor = at + len(word)
        out.append({"t": word, "box": box, "key": (block, line, number), "a": at, "b": at + len(word)})
    return out


def drawn_rules(page, pymupdf):
    """The page's drawings as the PDF library's table finder takes them (its "paths"), turned into the page as shown,
    with every upright four-sided shape given as a box. The library splits a four-sided shape into its four sides
    always, and takes only a box under 3 points across as one rule at its middle; on a page printed sideways every box
    comes as a four-sided shape, so each hairline gave two rules 0.3 points apart and a small mark between two rules
    gave two more, and the library's snapping chained the rules either side of a shaded column into one rule in the
    middle of it, leaving a column with no cells (Pahal page 23). Curves are no rules and are left out."""
    turn = page.rotation_matrix if page.rotation else None
    out = []
    for d in page.get_drawings():
        items = []
        for it in d["items"]:
            if it[0] == "re":
                r = pymupdf.Rect(it[1]) * turn if turn else pymupdf.Rect(it[1])
                items.append(("re", r, 1))
            elif it[0] == "qu":
                q = pymupdf.Quad(it[1]) * turn if turn else pymupdf.Quad(it[1])
                items.append(("re", q.rect, 1) if q.is_rectangular else ("qu", q))
            elif it[0] == "l":
                p1, p2 = pymupdf.Point(it[1]), pymupdf.Point(it[2])
                items.append(("l", p1 * turn, p2 * turn) if turn else ("l", p1, p2))
        if items:
            out.append({**d, "items": items, "rect": pymupdf.Rect(d["rect"]) * turn if turn else pymupdf.Rect(d["rect"])})
    return out


def overprinted(words):
    """Pairs of different words drawn over each other on one line: more than the policy's share of the smaller box under
    the other, their middles at one height ("4168" under "4168.69" on Pahal page 23: both are in the PDF's text, the
    picture shows one). Words on two lines whose tall boxes overlap are not drawn over each other (the compendium's
    page 85)."""
    cfg = POLICY["checks"]
    out = []
    for i, a in enumerate(words):
        for b in words[i + 1:]:
            ha, hb = a["box"][3] - a["box"][1], b["box"][3] - b["box"][1]
            if abs((a["box"][1] + a["box"][3]) / 2 - (b["box"][1] + b["box"][3]) / 2) > cfg["overprint_same_line_share"] * min(ha, hb):
                continue
            small = a if (a["box"][2] - a["box"][0]) * ha <= (b["box"][2] - b["box"][0]) * hb else b
            big = b if small is a else a
            if share_inside(small["box"], big["box"]) > cfg["overprint_share"]:
                out.append((a, b))
    return out


def drawn_twice(words):
    """Words the PDF draws twice in one place - the same word, each side of its box within the policy's distance of the
    other's (every word of Pahal page 15 is drawn twice): the page shows it once. Returns the words to read and the
    second drawings, which the cell records and does not read."""
    near = POLICY["checks"]["drawn_twice_within_points"]
    kept, twice = [], []
    for w in words:
        same = any(k["t"] == w["t"] and all(abs(k["box"][i] - w["box"][i]) <= near for i in range(4)) for k in kept)
        (twice if same else kept).append(w)
    return kept, twice


def comparable(text):
    """Text for comparing two readings of one cell: ligatures spelt out ("ﬁ" as "fi"), control characters and spaces
    dropped."""
    return "".join(ch for ch in unicodedata.normalize("NFKC", text) if not ch.isspace() and unicodedata.category(ch) != "Cc")


def texts_agree(library, page):
    """The library's own text of a cell (letters by their middles) and the page's words in it (words by their middles)
    agree when they hold the same letters, or differ only by a few letters at an edge where a word runs over the cell's
    line ("100 MM THIC" for "100 MM THICK", Pahal page 108)."""
    a, b = comparable(library), comparable(page)
    if sorted(a) == sorted(b):
        return True
    short, long_ = sorted((a, b), key=len)
    return bool(short) and short in long_ and len(long_) - len(short) <= POLICY["checks"]["edge_letters"]


def unreadable(text):
    """A cell's text drawn in a font with no proper character map comes out as letters of the Latin Extended and Greek
    blocks ("ǆƚĞŶƐŝŽŶ" for "Extension", Pahal pages 164 and 184): more than the policy's share of its letters there,
    leaving out the ligature letters that have proposed corrections."""
    letters = [ch for ch in text if ch.isalpha() and ch not in LIGATURE_LETTERS]
    odd = sum(1 for ch in letters if 0x0100 <= ord(ch) <= 0x024F or 0x0370 <= ord(ch) <= 0x03FF)
    return bool(letters) and odd / len(letters) > POLICY["checks"]["unreadable_share"]


def text_grid_refused(raw, run_range):
    """Why a table made by the text-alignment finder is not the page's table, or None. It is refused when most of its
    words lie outside the stage-1 table-like run that prompted the search (the run's box took in prose or a drawing
    round it: the NCERT masonry book's page with figure captions, Approved Document M's page 37), or when its columns
    cut through more than the policy's share of its words (drawings and lists cut into columns: Pahal page 175, the
    index of Approved Document B); a ruled table is never refused this way, its lines are drawn on the page."""
    cfg = POLICY["checks"]
    a, b = run_range
    words = cut = in_run = 0
    for c in raw["cells"]:
        n = len(c["text"].split())
        words += n
        cut += sum(1 for d in c["doubts"] if "crosses a line" in d)
        chars = sum(y - x for _, x, y in c["at"])
        inside = sum(max(0, min(y, b) - max(x, a)) for _, x, y in c["at"])
        in_run += n * (inside / chars if chars else 0)
    if not words:
        return "found by text alignment, with no words in it"
    if in_run / words < cfg["text_grid_least_run_share"]:
        return (f"found by text alignment, but {1 - in_run / words:.0%} of its words lie outside the stage-1 table-like run that prompted the "
                f"search: prose or a drawing round the run")
    if cut / words > cfg["text_grid_most_cut_share"]:
        return f"found by text alignment, but its column lines cut through {cut / words:.0%} of its words: the columns found are not the page's"
    return None


def centre_in(box, area):
    cx, cy = (box[0] + box[2]) / 2, (box[1] + box[3]) / 2
    return area[0] <= cx <= area[2] and area[1] <= cy <= area[3]


def share_inside(box, area):
    w = max(0.01, box[2] - box[0]) * max(0.01, box[3] - box[1])
    ix = max(0.0, min(box[2], area[2]) - max(box[0], area[0]))
    iy = max(0.0, min(box[3], area[3]) - max(box[1], area[1]))
    return ix * iy / w


def places(page_no, words):
    """Page locations [page, start, end] of a run of words, joined where only spaces lie between them."""
    spans = []
    for w in words:
        if w["a"] is None:
            continue
        if spans and w["a"] - spans[-1][2] <= 2:
            spans[-1][2] = w["b"]
        else:
            spans.append([page_no, w["a"], w["b"]])
    return spans


def visual_order(words):
    """Words in reading order on the page: by visual line (centres within half a word's height), then left to right.
    A PDF may split one printed line into pieces ("Area" and "7.5sq.m" set apart by a tab); the visual line keeps them."""
    if not words:
        return []
    heights = sorted(w["box"][3] - w["box"][1] for w in words)
    tolerance = max(1.0, heights[len(heights) // 2] / 2)
    lines = []
    for w in sorted(words, key=lambda w: ((w["box"][1] + w["box"][3]) / 2, w["box"][0])):
        cy = (w["box"][1] + w["box"][3]) / 2
        if lines and abs(cy - lines[-1][0]) <= tolerance:
            lines[-1][1].append(w)
        else:
            lines.append([cy, [w]])
    return [sorted(ws, key=lambda w: w["box"][0]) for _, ws in lines]


def lines_of(words):
    return [" ".join(w["t"] for w in line) for line in visual_order(words)]


# ---------------------------------------------------------------- raw tables

def raw_from_library(t, table_id, page_no, words):
    """The raw grid of a table the PDF library found: cells, spans, the page's own words in each, and the checks."""
    rows = t.rows
    n_rows, n_cols = len(rows), t.col_count
    col_x0 = [min((r.cells[j][0] for r in rows if j < len(r.cells) and r.cells[j]), default=None) for j in range(n_cols)]
    cells, grid = [], [[None] * n_cols for _ in range(n_rows)]
    library_text = t.extract()
    for r, row in enumerate(rows):
        for c in range(n_cols):
            box = row.cells[c] if c < len(row.cells) else None
            if box is None or grid[r][c] is not None:
                continue
            col_span = 1 + sum(1 for j in range(c + 1, n_cols) if col_x0[j] is not None and col_x0[j] < box[2] - 1)
            row_span = 1 + sum(1 for i in range(r + 1, n_rows) if rows[i].bbox[1] < box[3] - 1)
            every = [w for w in words if centre_in(w["box"], box)]
            inside, twice = drawn_twice(every)
            cid = f"{table_id}:r{r}c{c}"
            lines = lines_of(inside)
            text = " ".join(lines)
            cell = {"id": cid, "row": r, "column": c, "row_span": row_span, "column_span": col_span, "box": [round(v, 2) for v in box],
                    "text": text, "lines": lines, "blank": not text.strip(), "at": places(page_no, inside),
                    "marks": [m.group(1) for m in MARK.finditer(text)], "doubts": []}
            if twice:
                cell["drawn_twice"] = [{"word": w["t"], "at": places(page_no, [w])} for w in twice]
            lib = flat(library_text[r][c] or "") if r < len(library_text) and c < len(library_text[r]) else ""
            text_every = " ".join(lines_of(every))
            if not any(texts_agree(lib, x) for x in (text, text_every)) and not (not lib and not text.strip()):
                cell["doubts"].append(f"the library's own text of this cell differs from the page's words in it: \"{lib[:80]}\"")
            if unreadable(text):
                cell["doubts"].append("its letters are not readable: the PDF's font gives no proper character for them (as printed: "
                                      f"\"{flat(text)[:40]}\")")
            for w in inside:
                if share_inside(w["box"], box) < POLICY["checks"]["word_inside_share"]:
                    cell["doubts"].append(f"the word \"{w['t']}\" crosses a line of this cell")
            for a, b in overprinted(inside):
                cell["doubts"].append(f"the words \"{a['t']}\" and \"{b['t']}\" are drawn over each other in one place: the page shows one of them")
            cells.append(cell)
            for i in range(r, min(n_rows, r + row_span)):
                for j in range(c, min(n_cols, c + col_span)):
                    grid[i][j] = cid
    taken = {id(w) for c in cells for w in words if centre_in(w["box"], c["box"])}
    outside = [w["t"] for w in words if centre_in(w["box"], t.bbox) and id(w) not in taken]
    holes = [[i, j] for i in range(n_rows) for j in range(n_cols) if grid[i][j] is None]
    checks = {"words_inside_the_table_but_in_no_cell": outside, "grid_positions_in_no_cell": holes,
              "cells_with_doubts": sum(1 for c in cells if c["doubts"])}
    return {"box": [round(v, 2) for v in t.bbox], "rows": n_rows, "columns": n_cols, "coordinates": "PDF points",
            "cells": cells, "grid": grid}, checks


def raw_from_recognition(table_id, page_no, words, page_width):
    """The raw grid of a table on a scanned page: one row per recognised line, cells split at wide gaps, columns by
    the cells' left edges. Coordinates in pixels of the page picture."""
    gap = POLICY["recognition"]["least_gap_share"] * page_width
    set_aside = []
    keys = sorted({w["key"][:3] for w in words}, key=lambda k: min(w["box"][1] for w in words if w["key"][:3] == k))
    kept = []
    for n, key in enumerate(keys):
        text = " ".join(w["t"] for w in words if w["key"][:3] == key)
        if not re.search(r"[A-Za-z0-9]", text):
            set_aside.append({"text": text, "why": "a rule or a mark of the scan: no letter or digit"})
        elif n == 0 and re.search(r":\s*-?\s*$", text):
            set_aside.append({"text": text, "why": "the lead-in sentence before the table (it ends with a colon)"})
        else:
            kept.append(key)
    words = [w for w in words if w["key"][:3] in kept]
    rows = []
    for key in kept:
        line = sorted((w for w in words if w["key"][:3] == key), key=lambda w: w["box"][0])
        groups = [[line[0]]]
        for w in line[1:]:
            if w["box"][0] - groups[-1][-1]["box"][2] > gap:
                groups.append([w])
            else:
                groups[-1].append(w)
        rows.append(groups)
    starts = sorted(g[0]["box"][0] for row in rows for g in row)
    columns = []
    for x in starts:
        if not columns or x - columns[-1][-1] > gap:
            columns.append([x])
        else:
            columns[-1].append(x)
    lefts = [min(c) for c in columns]
    n_cols = len(lefts)
    cells, grid = [], [[None] * n_cols for _ in rows]
    for r, groups in enumerate(rows):
        for g in groups:
            c = max(j for j in range(n_cols) if lefts[j] <= g[0]["box"][0] + gap / 2)
            box = (min(w["box"][0] for w in g), min(w["box"][1] for w in g), max(w["box"][2] for w in g), max(w["box"][3] for w in g))
            cid = f"{table_id}:r{r}c{c}"
            text = " ".join(w["t"] for w in g)
            low = [w for w in g if w.get("confidence", 100) < POLICY["recognition"]["least_confidence"]]
            cell = {"id": cid, "row": r, "column": c, "row_span": 1, "column_span": 1, "box": [round(v, 1) for v in box], "text": text,
                    "lines": [text], "blank": False, "at": places(page_no, g), "marks": [m.group(1) for m in MARK.finditer(text)],
                    "confidence": [round(w.get("confidence", 0), 1) for w in g],
                    "doubts": [f"read by character recognition with low confidence: {[(w['t'], round(w['confidence'])) for w in low]}"] if low else []}
            if grid[r][c] is not None:
                cell["doubts"].append("two groups of words fall in the same column of this row")
                cid = cell["id"] = cid + "b"
            cells.append(cell)
            grid[r][c] = cid
    for r in range(len(rows)):
        for c in range(n_cols):
            if grid[r][c] is None:
                cid = f"{table_id}:r{r}c{c}"
                cells.append({"id": cid, "row": r, "column": c, "row_span": 1, "column_span": 1, "box": None, "text": "", "lines": [],
                              "blank": True, "at": [], "marks": [], "doubts": []})
                grid[r][c] = cid
    box = [min(w["box"][0] for w in words), min(w["box"][1] for w in words), max(w["box"][2] for w in words), max(w["box"][3] for w in words)]
    checks = {"words_inside_the_table_but_in_no_cell": [], "grid_positions_in_no_cell": [], "cells_with_doubts": sum(1 for c in cells if c["doubts"]),
              "lines_set_aside": set_aside}
    return {"box": [round(v, 1) for v in box], "rows": len(rows), "columns": n_cols, "coordinates": "pixels of the page picture (300 dots per inch)",
            "cells": cells, "grid": grid}, checks


def recognised_words(picture, stored):
    """The recognised words of a scanned page with their boxes and confidences (the recognition program run again on
    the page picture), placed in the stored text in order."""
    program = shutil.which("tesseract") or r"C:\Program Files\Tesseract-OCR\tesseract.exe"
    answer = subprocess.run([program, str(picture), "stdout", "-l", "eng", "--psm", "3", "tsv"], capture_output=True, timeout=600)
    out, cursor = [], 0
    for row in answer.stdout.decode("utf-8", "replace").splitlines()[1:]:
        f = row.split("\t")
        if len(f) < 12 or not f[11].strip():
            continue
        try:
            conf = float(f[10])
        except ValueError:
            continue
        if conf < 0:
            continue
        word = f[11]
        left, top, width, height = (int(f[k]) for k in (6, 7, 8, 9))
        at = stored.find(word, cursor)
        w = {"t": word, "box": (left, top, left + width, top + height), "key": (int(f[2]), int(f[3]), int(f[4]), int(f[5])),
             "confidence": conf, "a": None, "b": None}
        if at != -1 and at - cursor <= 200:
            w["a"], w["b"] = at, at + len(word)
            cursor = at + len(word)
        out.append(w)
    return out


# ---------------------------------------------------------------- normalized tables

def value_like(text):
    t = flat(text)
    if not t or RANGE_WORDS.search(t):
        return False
    if re.fullmatch(r"[\W]*[\d.,]+[\W\d.,]*", t.replace("*", "")):
        return True
    return any(UNIT.match(t, m.end()) for m in NUMBER.finditer(t))


def counts_up(texts):
    """Serial numbers: whole numbers (with an optional dot or brackets) that go up by one."""
    numbers = []
    for t in texts:
        m = re.fullmatch(r"\(?(\d{1,3})[.)]?\)?", t)
        if not m:
            return False
        numbers.append(int(m.group(1)))
    return len(numbers) >= 2 and all(b == a + 1 for a, b in zip(numbers, numbers[1:]))


def parse_range(text):
    """Lower and upper ends read only from the words that bound them; nothing else is inferred."""
    out = {}
    for spec in POLICY["ranges"]:
        pattern = re.compile(r"(?i)" + spec["words"].replace("(N)", r"(\d+(?:\.\d+)?)"))
        for m in pattern.finditer(text):
            value = float(m.group(1))
            if spec.get("lower") and "lower" not in out:
                out["lower"], out["lower_inclusive"] = value, spec["inclusive"]
            if spec.get("upper") and "upper" not in out:
                out["upper"], out["upper_inclusive"] = value, spec["inclusive"]
    if out:
        unit = UNIT.match(text, max(m.end() for m in NUMBER.finditer(text)))
        if unit:
            out["unit"] = unit.group(1)
    return out


def note_lines(cell):
    """The lines of a cell that are a note inside it: a line opening with a mark, and the lines after it up to the
    next line that opens with one of the cell's own labels ("*If there are two rooms the Second room shall / be min.
    7.5sqm. / Width 2.4m": the note is the first two)."""
    lines = [flat(ln) for ln in cell["lines"]]
    labels = {ln.split()[0] for ln in lines if ln and not MARK.match(ln) and LABEL.match(ln) and ln[0].isupper()}
    out, inside = {}, None
    for k, ln in enumerate(lines):
        if MARK.match(ln) and len(ln) > 3:
            inside = k
            out[k] = k
        elif inside is not None and ln and ln.split()[0] not in labels:
            out[k] = inside
        else:
            inside = None
    return out


def parse_values(cell):
    """The values of one data cell, line by line: label, number, unit as printed, bound, brackets, marks."""
    text = flat(cell["text"])
    if cell["blank"]:
        return "blank", []
    if DASH.match(text):
        return "dash", [{"dash": text, "meaning": "not stated by the table"}]
    values = []
    lines = cell["lines"] or [text]
    in_note = note_lines(cell)
    body = " ".join(flat(ln) for k, ln in enumerate(lines) if k not in in_note)       # a note inside the cell is not counted
    is_text = len(body.split()) > V["words_in_a_text_cell"]
    for k, line in enumerate(lines):
        line = flat(line)
        if k in in_note:
            continue                     # a note inside the cell ("*If there are two rooms ..."): linked as a footnote
        label = None if is_text else LABEL.match(line)
        for m in NUMBER.finditer(line):
            v = {"line": k, "number": float(m.group(1).replace(",", "")), "printed": m.group(1)}
            after = m.end()
            mark = re.match(r"\s*(\*{1,3}|†|‡)", line[after:])
            if mark:                                   # "1.0* m": the mark stands between the number and its unit
                v["mark"] = mark.group(1)
                after += mark.end()
            amount = AMOUNT_MARK.match(line, after)
            if amount:                                 # "137,472/-": a whole amount of money, no unit
                v["printed_after"] = amount.group(0).strip()
                after = amount.end()
            unit = UNIT.match(line, after)
            if unit:
                v["unit"] = unit.group(1)
            if label and m.start() >= label.end() - 1:
                v["label"] = label.group(1).strip()
            alt = BRACKETED.match(line[m.start():])
            if alt and float(alt.group(2)) != v["number"]:
                v["bracketed"] = float(alt.group(2))
            before = line[max(0, m.start() - 40):m.start()]
            bound = next((k2 for p, k2 in BOUND_BEFORE if p.search(before)), None)
            after_bound = BOUND_AFTER.match(line[after:])
            if bound:
                v["bound"] = bound
            elif after_bound:
                v["bound"] = "at most" if after_bound.group(1).lower() == "max" else "at least"
            if is_text:
                v.pop("label", None)
                v["in_text"] = True
            values.append(v)
        bracketed = {v.get("bracketed") for v in values}
        values = [v for v in values if not (v["number"] in bracketed and v.get("line") == k and "(" in line[:line.find(v["printed"])])]
    kind = "text" if is_text else ("values" if values else "words")
    return kind, values


def normalize(raw, caption_text, below_lines):
    cells = {c["id"]: c for c in raw["cells"]}
    grid = raw["grid"]
    n_rows, n_cols = raw["rows"], raw["columns"]
    out = {"caption_row": None, "note_rows": [], "header_rows": [], "stub_columns": [], "columns": [], "rows": [], "cells": [],
           "footnotes": [], "doubts": []}

    def cell_at(r, c):
        return cells[grid[r][c]] if grid[r][c] else None

    def row_cells(r):
        seen, outl = set(), []
        for c in range(n_cols):
            x = cell_at(r, c)
            if x and x["id"] not in seen:
                seen.add(x["id"])
                outl.append(x)
        return outl

    first = 0

    def wide_text(r):
        """The one cell with words in a row, when it spans most of the table (a caption or a note across it)."""
        rc = [x for x in row_cells(r) if not x["blank"]]
        return rc[0] if len(rc) == 1 and rc[0]["column_span"] >= 0.6 * n_cols else None

    top = wide_text(0) if n_rows else None
    if top and CAPTION.match(flat(top["text"])):
        caption_cells = [top]
        r = top["row"] + top["row_span"]
        while r < n_rows and wide_text(r) and not CAPTION.match(flat(wide_text(r)["text"])):
            caption_cells.append(wide_text(r))            # a caption that wraps into a second row
            r = wide_text(r)["row"] + wide_text(r)["row_span"]
        out["caption_row"] = {"cells": [x["id"] for x in caption_cells], "text": " ".join(flat(x["text"]) for x in caption_cells)}
        first = r
    data_end = n_rows
    for r in range(n_rows - 1, first, -1):
        rc = row_cells(r)
        if len(rc) == 1 and rc[0]["column_span"] == n_cols and re.match(r"(?i)\W*notes?\b", flat(rc[0]["text"])):
            out["note_rows"].append({"cell": rc[0]["id"], "text": flat(rc[0]["text"])})
            data_end = r
        else:
            break
    # header rows: from the top, rows before the first row that holds a serial number in its first cell or a value
    # in a column after the first; a row of (a), (b), (c) is a header row
    header = []
    for r in range(first, data_end):
        rc = row_cells(r)
        texts = [flat(x["text"]) for x in rc if not x["blank"]]
        if texts and all(LETTER_ROW.match(t) for t in texts) and header:
            header.append(r)
            continue
        first_text = flat(cell_at(r, 0)["text"]) if cell_at(r, 0) else ""
        if (first_text and SERIAL.match(first_text)) or any(value_like(x["text"]) for x in rc if x["column"] > 0):
            break
        header.append(r)
    if len(header) >= data_end - first:
        header = header[:1] if header else []
    out["header_rows"] = header
    data_rows = [r for r in range(first, data_end) if r not in header]
    # label (stub) columns: from the left, columns whose data cells are mostly words, or serial numbers that count up
    # by one ("1.", "2.", "3" ...; a column of values "2, 3, 4.5, 6, 9" does not)
    stubs = []
    for c in range(n_cols):
        texts = [flat(cell_at(r, c)["text"]) for r in data_rows if cell_at(r, c) and cell_at(r, c)["column"] == c and not cell_at(r, c)["blank"]]
        if not texts:
            if stubs or c == 0:
                stubs.append(c)
                continue
            break
        values = sum(1 for t in texts if value_like(t))
        if values / len(texts) < 0.4 or counts_up(texts):
            stubs.append(c)
        else:
            break
    while stubs and stubs[-1] >= n_cols - 1:
        stubs.pop()
    out["stub_columns"] = stubs
    # columns: header paths inherited from the header cells that cover them (a merged header covers its columns)
    for c in range(n_cols):
        path, origin = [], []
        for r in header:
            x = cell_at(r, c)
            if x and not x["blank"] and x["id"] not in origin:
                path.append(flat(x["text"]))
                origin.append(x["id"])
        col = {"column": c, "header_path": path, "from": origin}
        unit = None
        for text, cid in zip(reversed(path), reversed(origin)):
            m = HEADER_UNIT.search(text)
            if m:
                unit = {"unit": m.group(1), "from": cid, "where": "the column's header"}
                break
        if not unit and caption_text and c not in stubs:
            m = CAPTION_UNIT.search(caption_text)
            if m:
                unit = {"unit": re.sub(r"\s+", "", m.group(1)), "from": "caption", "where": "the table's caption"}
        if unit:
            col["unit"] = unit
        conditions = [{"words": text, "range": parse_range(text), "from": cid} for text, cid in zip(path, origin) if RANGE_WORDS.search(text) and parse_range(text)]
        if conditions:
            col["conditions"] = conditions
        out["columns"].append(col)
    # rows: label paths from the label columns (a merged label covers its rows); a group shown only by layout (a
    # heading row with a serial and no values, then rows with no serial) is recorded as uncertain
    group = None
    for r in data_rows:
        path, origin = [], []
        for c in stubs:
            x = cell_at(r, c)
            if x and not x["blank"] and x["id"] not in origin:
                path.append(flat(x["text"]))
                origin.append(x["id"])
        merged_from_above = [cell_at(r, c)["id"] for c in stubs if cell_at(r, c) and cell_at(r, c)["row"] < r]
        rc = row_cells(r)
        has_values = any(value_like(x["text"]) for x in rc if x["column"] not in stubs)
        first_text = flat(cell_at(r, stubs[0])["text"]) if stubs and cell_at(r, stubs[0]) else ""
        row = {"row": r, "label_path": path, "from": origin}
        if merged_from_above:
            row["label_by_merged_cell"] = merged_from_above
        if first_text and SERIAL.match(first_text) and not has_values and len(path) > 1:
            group = {"label": path[-1], "from": origin[-1]}
        elif group and stubs and (cell_at(r, stubs[0]) is None or cell_at(r, stubs[0])["blank"]) and has_values:
            row["group_by_layout"] = {**group, "status": "uncertain: shown only by layout (no merged cell or line marks it)"}
        elif first_text and SERIAL.match(first_text):
            group = None
        conditions = [{"words": t, "range": parse_range(t), "from": o} for t, o in zip(path, origin) if RANGE_WORDS.search(t) and parse_range(t)]
        if conditions:
            row["conditions"] = conditions
        out["rows"].append(row)
    # data cells: values with units (the cell's own, else its columns'), each with where it came from; a cell that
    # spans several grid columns takes the header path and unit of all of them
    columns = {col["column"]: col for col in out["columns"]}
    for r in data_rows:
        for x in row_cells(r):
            if x["row"] != r or x["column"] in stubs:
                continue
            kind, values = parse_values(x)
            spans = list(range(x["column"], x["column"] + x["column_span"]))
            path, origin = [], []
            for c in spans:
                for text, cid in zip(columns[c]["header_path"], columns[c]["from"]):
                    if cid not in origin:
                        path.append(text)
                        origin.append(cid)
            unit = next((columns[c]["unit"] for c in spans if columns[c].get("unit")), None)
            for v in values:
                if "number" in v and "unit" not in v and unit:
                    v["unit"] = unit["unit"]
                    v["unit_from"] = unit["where"]
                elif "unit" in v:
                    v["unit_from"] = "the cell"
                    if unit and flat(unit["unit"]).lower() != flat(v["unit"]).lower():
                        # "50%" under "(%age of total plot area)": the cell's unit as printed, and the column's beside it
                        v["column_unit"], v["column_unit_from"] = unit["unit"], unit["where"]
            doubts = list(x["doubts"])
            labels = [v.get("label") for v in values if v.get("label")]
            repeated = sorted({lab for lab in labels if labels.count(lab) > 1})
            if repeated:
                # "Door Ways (habitable rooms) (Kitchen, bath, W.C.)" with Width, Height, Height, Width: which value
                # goes with which part of the row is shown only by the lines' height
                doubts.append(f"the cell repeats the label(s) {repeated}: which value goes with which part of the row's label is shown only by where the lines stand")
            out["cells"].append({"cell": x["id"], "row": r, "columns": spans, "rows": list(range(r, r + x["row_span"])), "kind": kind,
                                 "header_path": path, "header_from": origin, "values": values, "status": "uncertain" if doubts else "read",
                                 "doubts": doubts})
    # column groups: a header cell over several columns (not the label columns) makes a group ("Open platform" over
    # quantity, unit, rate, amount). A cell in a data row over at least half of a group's columns is a label inside
    # the group ("min 3" dia bamboo posts", "Total"); the group's values in its row and the rows after it, up to the
    # group's next label, may belong to that label rather than to the table's label of their row (Pahal page 23: the
    # right-hand list's labels stand above their values). Both labels are kept and those value cells are uncertain.
    by_cell = {c["cell"]: c for c in out["cells"]}
    rows_by_number = {row["row"]: row for row in out["rows"]}
    out["column_groups"] = []
    for r in header:
        lower = [h for h in header if h > r]
        for g in row_cells(r):
            span = set(range(g["column"], g["column"] + g["column_span"]))
            if g["row"] != r or len(span) < 2 or g["blank"] or span & set(stubs) or not lower:
                continue
            # the group's own columns: the different header cells under it in the lowest header row ("rate" over two
            # grid columns is one column of the group, and no group of its own)
            under = {}
            for c in sorted(span):
                x = cell_at(lower[-1], c)
                if x and not x["blank"] and x["row"] > r:
                    under.setdefault(x["id"], set()).add(c)
            if len(under) < 2:
                continue
            group = {"header": flat(g["text"]), "from": g["id"], "columns": sorted(span), "sub_columns": list(under), "labels_inside": []}

            def sub_columns_covered(x):
                cols = set(range(x["column"], x["column"] + x["column_span"]))
                return sum(1 for cs in under.values() if cs & cols)
            label = None
            for dr in data_rows:
                inside = [x for x in row_cells(dr) if x["row"] == dr and set(range(x["column"], x["column"] + x["column_span"])) <= span]
                labels_here = [x for x in inside if not x["blank"] and sub_columns_covered(x) > len(under) / 2]
                if labels_here:
                    label = labels_here[0]
                    group["labels_inside"].append({"cell": label["id"], "text": flat(label["text"]), "row": dr})
                    entry = by_cell.get(label["id"])
                    if entry:
                        entry["role"] = f"a label inside the column group \"{group['header']}\""
                        entry["status"] = "uncertain"
                        entry["doubts"].append(f"it spans {sub_columns_covered(label)} of the {len(under)} columns under \"{group['header']}\": read as a label of that group, not as a value of the row")
                if not label:
                    continue
                for x in inside:
                    entry = by_cell.get(x["id"])
                    if x is label or x["blank"] or not entry:
                        continue
                    row_label = " ".join(rows_by_number[dr]["label_path"]) if dr in rows_by_number else ""
                    where = "in the same row" if label["row"] == dr else f"in the row {label['row']} above"
                    entry["label_inside_its_column_group"] = {"text": flat(label["text"]), "cell": label["id"], "where": where,
                                                              "row_label": row_label, "status": "uncertain: which of the two labels it belongs to is shown only by layout"}
                    entry["status"] = "uncertain"
                    entry["doubts"].append(f"the group \"{group['header']}\" has a label of its own {where} (\"{flat(label['text'])[:50]}\"): the value may belong to it rather than to the row's label (\"{row_label[:50]}\")")
            out["column_groups"].append(group)
    # footnotes: a mark in a cell, its note inside the same cell or below the table
    for x in raw["cells"]:
        in_note = note_lines(x)
        for k, line in enumerate(x["lines"]):
            if k in in_note:
                continue
            for m in MARK.finditer(line):
                mark = m.group(1)
                starts = [j for j, s in in_note.items() if j == s and j > k and flat(x["lines"][j]).startswith(mark)]
                note = {"cell": x["id"], "mark": mark}
                if starts:
                    body = " ".join(flat(x["lines"][j]) for j in sorted(in_note) if in_note[j] == starts[0])
                    note.update({"note": body[len(mark):].strip(), "where": "inside the same cell", "status": "linked"})
                else:
                    below = [ln for ln in below_lines if ln["text"].startswith(mark) and not ln["text"].startswith(mark + mark[:1])]
                    if len(below) == 1:
                        note.update({"note": below[0]["text"][len(mark):].strip(), "at": below[0]["at"], "where": "below the table", "status": "linked"})
                    elif below:
                        note.update({"candidates": [b["text"][:80] for b in below], "status": "uncertain: several notes below the table carry this mark"})
                    else:
                        note.update({"status": "not found: no note with this mark inside the cell or below the table on its page"})
                out["footnotes"].append(note)
    return out


def proposals_for(text):
    """Proposed corrections of a text, each with its rule; none is applied."""
    out = []
    for pattern, rule in CORRECTIONS:
        for m in pattern.finditer(text):
            proposed = m.expand(rule["proposed"]) if "\\" in rule["proposed"] else rule["proposed"]
            out.append({"printed": m.group(0), "proposed": proposed, "kind": rule["kind"], "why": rule["why"], "status": "proposed, not applied"})
    return out


def corrections_of(raw):
    return [{"cell": x["id"], **pr} for x in raw["cells"] for pr in proposals_for(x["text"])]


# ---------------------------------------------------------------- a document

def captions_on(words):
    """Lines of the page that open with a table caption, with their boxes."""
    lines = {}
    for w in words:
        lines.setdefault(w["key"][:2], []).append(w)
    out = []
    for ws in lines.values():
        text = " ".join(w["t"] for w in ws)
        if CAPTION.match(text):
            out.append({"text": text, "box": (min(w["box"][0] for w in ws), min(w["box"][1] for w in ws), max(w["box"][2] for w in ws), max(w["box"][3] for w in ws)),
                        "words": ws})
    return out


def line_above(words, box, page_no):
    """The nearest line of text just above a table and over its width: a title with no "Table N" ("Cost breakup",
    Pahal page 23) or a sentence that leads into the table; kept as uncertain, never used for units."""
    lines = {}
    for w in words:
        if w["box"][3] <= box[1] + 2 and box[1] - w["box"][3] <= POLICY["finding"]["title_above_within_points"] and w["box"][0] < box[2] and w["box"][2] > box[0]:
            lines.setdefault(w["key"][:2], []).append(w)
    if not lines:
        return None
    ws = sorted(max(lines.values(), key=lambda ws: max(w["box"][3] for w in ws)), key=lambda w: w["box"][0])
    text = flat(" ".join(w["t"] for w in ws))
    out = {"text": text, "at": places(page_no, ws), "where": "the line just above the table",
           "status": "uncertain: it carries no \"Table\" label; it may be the table's title or a sentence leading into it"}
    if proposals_for(text):
        out["corrections"] = proposals_for(text)
    return out


def lines_below(words, box, page_no):
    lines = {}
    for w in words:
        if w["box"][1] >= box[3] - 1:
            lines.setdefault(w["key"][:2], []).append(w)
    return [{"text": " ".join(w["t"] for w in ws), "at": places(page_no, ws), "top": min(w["box"][1] for w in ws)}
            for ws in sorted(lines.values(), key=lambda ws: min(w["box"][1] for w in ws))]


def runs_by_page(structure):
    """Each stage-1 table-like run once per page, as the stretch of page text from its first line to its last (a run
    keeps one location per line)."""
    out = {}
    for n in structure.data["nodes"]:
        if n["type"] == "table-like" and n["locations"]:
            pages = {}
            for page, a, b in n["locations"]:
                lo, hi = pages.get(page, (a, b))
                pages[page] = (min(lo, a), max(hi, b))
            for page, (a, b) in pages.items():
                out.setdefault(page, []).append((a, b, n["id"]))
    return out


def extract_document(sid, pages=None):
    pymupdf = pdf_library()
    text_pages, _ = ds.load_pages(sid)
    stored = {p["page"]: p for p in text_pages}
    runs = runs_by_page(ds.load(sid))
    with pymupdf.open(ROOT / document_records.fetched_documents(ROOT)[sid]["file"]) as pdf:
        return extract_pages(pymupdf, pdf, sid, stored, runs, pages)


def extract_pages(pymupdf, pdf, sid, stored, runs, pages=None):
    """The tables of an open PDF: stored maps a page number to its stored page ({"text", "read_by", "picture"}), runs
    a page number to its stage-1 table-like runs (page text start, end, run id). Pages written in a test come here too."""
    tables, not_tables, failures = [], [], []
    for page in pdf:
        number = page.number + 1
        if pages and number not in pages:
            continue
        p = stored.get(number)
        if not p:
            continue
        try:
            found, set_aside = page_tables(pymupdf, page, number, p, sid, runs)
        except Exception as error:          # a page that cannot be read is recorded, and the other pages are read
            failures.append({"page": number, "error": f"{type(error).__name__}: {error}"})
            continue
        tables += found
        not_tables += set_aside
    continuations = link_continuations(tables)
    for link in continuations:
        if link["status"] == "continues":
            inherit_header(tables, link)
    return {"tables": tables, "continuations": continuations, "not_tables": not_tables, "failures": failures}


def page_tables(pymupdf, page, number, p, sid, runs):
    """The tables of one page and the boxes set aside as no table."""
    tables, not_tables = [], []
    if p.get("read_by") == RECOGNISED:
        return recognised_tables(sid, number, p, runs.get(number, [])), []
    words = page_words(page, p["text"], pymupdf)
    rules = drawn_rules(page, pymupdf)
    least_rows, least_columns = POLICY["finding"]["least_rows"], POLICY["finding"]["least_columns"]
    found = []
    for t in page.find_tables(strategy=POLICY["finding"]["ruled_mode"], paths=rules).tables:
        if t.row_count >= least_rows and t.col_count >= least_columns:
            found.append((t, "ruled lines"))
        else:
            not_tables.append({"page": number, "box": [round(v, 1) for v in t.bbox], "why": f"a ruled box of {t.row_count} row(s) and {t.col_count} column(s): no table"})
    margin = POLICY["finding"]["ruled_region_margin_points"]
    for a, b, run_id in runs.get(number, []):
        inside = [w for w in words if w["a"] is not None and a <= w["a"] < b]
        if not inside:
            continue
        region = (min(w["box"][0] for w in inside) - 2, min(w["box"][1] for w in inside) - 2, max(w["box"][2] for w in inside) + 2, max(w["box"][3] for w in inside) + 2)
        if any(share_inside(region, t.bbox) > 0.5 for t, _ in found):
            continue
        wider = (region[0] - margin, region[1] - margin, region[2] + margin, region[3] + margin)
        shaded = [t for t in page.find_tables(strategy="lines", clip=wider, paths=rules).tables
                  if t.row_count >= least_rows and t.col_count >= least_columns and share_inside(region, t.bbox) > 0.5]
        if shaded:
            found += [(t, f"ruled lines and shaded boxes inside the stage-1 table-like run {run_id}") for t in shaded]
            continue
        for t in page.find_tables(strategy="text", clip=region).tables:
            if t.row_count < least_rows or t.col_count < least_columns:
                continue
            # the text-alignment finder draws its columns where words line up; checked against the page before use
            refused = text_grid_refused(raw_from_library(t, "check", number, words)[0], (a, b))
            if refused:
                not_tables.append({"page": number, "box": [round(v, 1) for v in t.bbox], "why": refused, "run": run_id})
            else:
                found.append((t, f"text alignment inside the stage-1 table-like run {run_id}"))
    caps = captions_on(words)
    with_words = []
    for t, how in found:
        if any(not c["blank"] for c in raw_from_library(t, "check", number, words)[0]["cells"]):
            with_words.append((t, how))
        else:                       # the NCERT brick-bond diagrams, figures of the earthquake tips, Pahal's drawings
            not_tables.append({"page": number, "box": [round(v, 1) for v in t.bbox], "why": "a grid with no words in its cells: a drawing or a frame"})
    built = []
    for k, (t, how) in enumerate(sorted(with_words, key=lambda f: (f[0].bbox[1], f[0].bbox[0]))):
        table_id = f"{sid}:p{number}t{k + 1}"
        raw, checks = raw_from_library(t, table_id, number, words)
        built.append((t, how, table_id, raw, checks))
    # A table found inside another: if it lies within one cell of the other (a frame, or a box of the page's
    # layout), both are kept and the cell is marked; if it runs across several cells, it is a part of the
    # larger table found again, and is set aside.
    dropped = set()
    for i, (ti, _, idi, rawi, checksi) in enumerate(built):
        for j, (tj, _, idj, rawj, _) in enumerate(built):
            if i == j or i in dropped or j in dropped or share_inside(tuple(tj.bbox), tuple(ti.bbox)) < 0.9:
                continue
            if share_inside(tuple(ti.bbox), tuple(tj.bbox)) >= 0.9 and len(rawj["cells"]) > len(rawi["cells"]):
                continue      # the same box twice: the one with more cells is the outer one
            holder = [c for c in rawi["cells"] if share_inside(tuple(tj.bbox), tuple(c["box"])) >= 0.9]
            crossed = [c for c in rawi["cells"] if share_inside(tuple(c["box"]), tuple(tj.bbox)) > 0.1]
            if holder or not crossed:
                where = holder[0]["id"] if holder else "a place of its grid with no cell"
                checksi.setdefault("tables_inside", []).append({"table": idj, "inside": where})
                if holder:
                    holder[0]["doubts"].append(f"the table {idj} stands inside this cell: its words are that table's")
                checks_j = built[j][4]
                checks_j["inside_the_table"] = {"table": idi, "cell": where}
            else:
                dropped.add(j)
                not_tables.append({"page": number, "box": rawj["box"], "why": f"a part of the larger table {idi} found again on its own: it runs across {len(crossed)} of its cells"})
    for i, (t, how, table_id, raw, checks) in enumerate(built):
        if i in dropped:
            continue
        above = [c for c in caps if c["box"][3] <= t.bbox[1] + 2 and t.bbox[1] - c["box"][3] <= POLICY["finding"]["caption_above_within_points"]
                 and c["box"][0] < t.bbox[2] and c["box"][2] > t.bbox[0]]
        caption = None
        if above:
            c = max(above, key=lambda c: c["box"][3])
            caption = {"text": flat(c["text"]), "at": places(number, c["words"]), "where": "above the table"}
        signals = {"found_by": how, "caption_above": bool(above),
                   "stage_1_table_like_run": any(share_inside((w["box"]), t.bbox) > 0.5 for a, b, _ in runs.get(number, []) for w in words if w["a"] is not None and a <= w["a"] < b)}
        done = finish(table_id, [number], raw, checks, caption, lines_below(words, t.bbox, number), signals, page.rect)
        if not done["caption"]:
            done["line_above"] = line_above(words, tuple(t.bbox), number)
        tables.append(done)
    return tables, not_tables


def recognised_tables(sid, number, p, runs):
    """Tables of a scanned page: inside each stage-1 table-like run, rows and columns from the recognised words."""
    if not runs:
        return []
    picture = ROOT / p.get("picture", "") if p.get("picture") else None
    if not picture or not picture.exists():
        return []
    words = recognised_words(picture, p["text"])
    out = []
    width = max((w["box"][2] for w in words), default=2480)
    for k, (a, b, run_id) in enumerate(runs, 1):
        inside = [w for w in words if w["a"] is not None and a <= w["a"] < b]
        if len(inside) < 2:
            continue
        table_id = f"{sid}:p{number}t{k}"
        raw, checks = raw_from_recognition(table_id, number, inside, width)
        if raw["columns"] < POLICY["finding"]["least_columns"]:
            continue
        signals = {"found_by": f"recognised words aligned in rows and columns inside the stage-1 table-like run {run_id}", "caption_above": False,
                   "stage_1_table_like_run": True}
        out.append(finish(table_id, [number], raw, checks, None, [], signals, None))
    return out


def finish(table_id, pages, raw, checks, caption, below, signals, rect):
    caption_text = caption["text"] if caption else None
    normalized = normalize(raw, caption_text, below)
    if normalized["caption_row"] and not caption:
        caption = {"text": normalized["caption_row"]["text"], "from": normalized["caption_row"]["cells"], "where": "inside the table (its first rows)"}
        caption_text = caption["text"]
        normalized = normalize(raw, caption_text, below)
    proposals = corrections_of(raw)
    if proposals:
        normalized["corrections"] = proposals
        for pr in proposals:
            for c in normalized["cells"]:
                if c["cell"] == pr["cell"]:
                    c["status"] = "uncertain"
                    c["doubts"].append(f"a proposed correction stands beside it: \"{pr['printed']}\" -> \"{pr['proposed']}\" ({pr['kind']}); the value is read as printed")
            for row in normalized["rows"]:
                if pr["cell"] in row["from"]:
                    corrected = flat(" ".join(row["label_path"])).replace(pr["printed"], pr["proposed"])
                    row.setdefault("readings_under_proposed_corrections", []).append({"label": corrected, "range": parse_range(corrected),
                                                                                       "status": "rests on a proposed correction: uncertain"})
    return {"id": table_id, "pages": pages, "signals": signals, "caption": caption, "box": raw["box"],
            "page_height": round(rect.height, 1) if rect is not None else None, "raw": raw, "checks": checks, "normalized": normalized}


def link_continuations(tables):
    """A table on page N+1 continues one on page N only when the first ends its page, the second opens its page, and
    at least two signals of content agree; a new caption without "contd" stops it; otherwise the join is uncertain."""
    cfg = POLICY["continuation"]
    links = []
    by_page = {}
    for t in tables:
        by_page.setdefault(t["pages"][0], []).append(t)
    for page, here in sorted(by_page.items()):
        nxt = by_page.get(page + 1)
        if not nxt or not here[-1]["page_height"]:
            continue
        a, b = here[-1], nxt[0]
        height = a["page_height"]
        ends = a["box"][3] >= (1 - cfg["foot_share"]) * height
        opens = b["box"][1] <= cfg["head_share"] * height
        if not (ends and opens):
            continue
        signals, against = [], []
        xa = sorted({round(c["box"][0]) for c in a["raw"]["cells"] if c["box"]})
        xb = sorted({round(c["box"][0]) for c in b["raw"]["cells"] if c["box"]})
        if a["raw"]["columns"] == b["raw"]["columns"] and len(xa) == len(xb) and all(abs(p - q) <= cfg["column_tolerance_points"] for p, q in zip(xa, xb)):
            signals.append("the same columns at the same places")
        serial_a = last_serial(a)
        serial_b = first_serial(b)
        if serial_a is not None and serial_b is not None and serial_b == serial_a + 1:
            signals.append(f"the serial numbers go on ({serial_a:g} then {serial_b:g})")
        if not b["normalized"]["header_rows"]:
            signals.append("its first row is no header")
        elif a["normalized"]["header_rows"] and header_texts(a) == header_texts(b):
            signals.append("it repeats the header of the table before")
        if b["caption"]:
            if CONTINUED.search(b["caption"]["text"]):
                signals.append("its caption says it continues")
            else:
                against.append(f"a new caption: \"{b['caption']['text'][:60]}\"")
        status = "continues" if len(signals) >= cfg["least_content_signals"] and not against else "uncertain"
        links.append({"from": a["id"], "to": b["id"], "position": ["the first ends its page", "the second opens its page"],
                      "signals": signals, "against": against, "status": status})
    return links


def serials(t):
    out = []
    stubs = t["normalized"]["stub_columns"]
    for row in t["normalized"]["rows"]:
        if stubs and row["from"]:
            first = next((c for c in t["raw"]["cells"] if c["id"] == row["from"][0]), None)
            if first and first["column"] == stubs[0]:
                m = re.match(r"^\(?(\d{1,3})[.)]?\)?$", flat(first["text"]))
                if m:
                    out.append(float(m.group(1)))
    return out


def last_serial(t):
    s = serials(t)
    return s[-1] if s else None


def first_serial(t):
    s = serials(t)
    return s[0] if s else None


def header_texts(t):
    return [col["header_path"] for col in t["normalized"]["columns"]]


def inherit_header(tables, link):
    """The continuing part takes the header paths of the part before it, each pointing to that part's header cells."""
    a = next(t for t in tables if t["id"] == link["from"])
    b = next(t for t in tables if t["id"] == link["to"])
    if b["normalized"]["header_rows"]:
        return
    for ca, cb in zip(a["normalized"]["columns"], b["normalized"]["columns"]):
        cb["header_path"], cb["from"] = list(ca["header_path"]), list(ca["from"])
        cb["inherited_from"] = a["id"]
        for key in ("unit", "conditions"):
            if key in ca:
                cb[key] = ca[key]
    b["normalized"]["header_inherited_from"] = a["id"]
    if not b["caption"] and a["caption"]:
        b["caption"] = {**a["caption"], "inherited_from": a["id"]}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--pages", default="")
    a = ap.parse_args()
    only = re.compile(a.only) if a.only else None
    pages = {int(x) for x in a.pages.split(",") if x} or None
    OUT.mkdir(parents=True, exist_ok=True)
    fetched = document_records.fetched_documents(ROOT)
    for sid in sorted(fetched):
        if only and not only.search(sid):
            continue
        if not fetched[sid]["file"].lower().endswith(".pdf") or not (ds.OUT / f"{sid}.structure.json").exists():
            continue
        began = datetime.now()
        result = extract_document(sid, pages)
        record = {"schema": SCHEMA, "source": sid, "made": datetime.now().isoformat(timespec="seconds"), "policy_sha256": sha(POLICY_FILE),
                  "tool_sha256": sha(Path(__file__)), "structure_sha256": sha(ds.OUT / f"{sid}.structure.json"), **result}
        (OUT / f"{sid}.tables.json").write_text(json.dumps(record, ensure_ascii=False), encoding="utf-8")
        n = len(result["tables"])
        cells = sum(len(t["raw"]["cells"]) for t in result["tables"])
        doubts = sum(t["checks"]["cells_with_doubts"] for t in result["tables"])
        joins = [x["status"] for x in result["continuations"]]
        seconds = (datetime.now() - began).total_seconds()
        print(f"{sid}: {n} tables, {cells} raw cells ({doubts} with doubts); {len(result['not_tables'])} boxes that are no table; "
              f"joins {joins}; pages that failed {len(result['failures'])}; {seconds:.0f} s", flush=True)


if __name__ == "__main__":
    main()
