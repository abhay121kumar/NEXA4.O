# NEXA knowledge from documents: the document structure tree (correction stage 1, 2026-11-16; the owner's Requirement
# 13, decision 1: "Build the shared structure tree with document-level logical relationships and page-level evidence
# locations. Preserve original text spans. Sentence segments must not automatically become independent claims.").
#
# From a document's extracted pages (builds/knowledge/document-text/<id>.pages.jsonl) this builds ONE tree for the
# whole document: clauses (by their dotted numbers, accepted only in sequence), list items (accepted only as sequences:
# a, b, c ... / i, ii ... / 1, 2 ...), lead-ins, provisos, notes, footnotes and the marks that point to them,
# unnumbered headings, paragraphs, sentences and sentence segments. Every unit carries its page-level locations as
# spans of the ORIGINAL page text - [page, start, end], offsets into that page's stored "text" - so a unit that runs
# over a page break has one location on each page. Running headers, footers and page numbers ("furniture") and
# table-like runs are units of their own, kept visible and never read as sentences. Marker candidates that were not
# accepted are listed with the reason. Every non-blank character of every page belongs to exactly one leaf unit; the
# build checks this and reports any character that does not.
#
# The tree records STRUCTURE only. Nothing here decides what a unit means or which claim a qualifier belongs to (that
# is the attachment stage), and a sentence segment is a unit to point at, never a claim by itself. No model is used.
# The written forms it recognises are data (document-structure-policy.json); nothing names a document or a building part.
#
# Writes builds/knowledge/document-structure/<id>.structure.json.
# Usage: python document_structure.py [--only <pattern of document ids>]
import argparse
import bisect
import difflib
import hashlib
import json
import re
import sys
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TEXT = ROOT / "builds" / "knowledge" / "document-text"
OUT = ROOT / "builds" / "knowledge" / "document-structure"
POLICY_FILE = Path(__file__).resolve().parent / "document-structure-policy.json"
POLICY = json.loads(POLICY_FILE.read_text(encoding="utf-8"))
SCHEMA = "nexa.document-structure.v1"
LEAF_TYPES = ("sentence", "label", "heading", "furniture", "table-like")
ABBREVIATIONS = set(POLICY["abbreviations"])
NOT_AFTER_CLAUSE = set(POLICY["not_after_a_clause_number"])

# ---------------------------------------------------------------- list markers and their sequences

ROMAN_STEPS = ((1000, "m"), (900, "cm"), (500, "d"), (400, "cd"), (100, "c"), (90, "xc"), (50, "l"), (40, "xl"),
               (10, "x"), (9, "ix"), (5, "v"), (4, "iv"), (1, "i"))


def to_roman(number):
    out = ""
    for value, letters in ROMAN_STEPS:
        while number >= value:
            out += letters
            number -= value
    return out


def roman_value(word):
    """The value of a roman numeral written canonically (i, iv, xcix, ciii ...), else None."""
    word = word.lower()
    if not word or any(ch not in "ivxlcdm" for ch in word):
        return None
    values = {"i": 1, "v": 5, "x": 10, "l": 50, "c": 100, "d": 500, "m": 1000}
    total = 0
    for k, ch in enumerate(word):
        value = values[ch]
        total += -value if k + 1 < len(word) and values[word[k + 1]] > value else value
    return total if total > 0 and to_roman(total) == word else None


def styles_of(label):
    """Every list style a marker's label can belong to, with its ordinal in that style: [(style, ordinal)]."""
    if label.isdigit():
        return [("number", int(label))]
    if not label.isalpha() or not (label.islower() or label.isupper()):
        return []
    case = "lower" if label.islower() else "upper"
    out = []
    if len(label) == 1:
        out.append((f"letter-{case}", ord(label.lower()) - 96))
    value = roman_value(label)
    if value:
        out.append((f"roman-{case}", value))
    return out


def form_of(raw):
    """How a marker is written: '(x)', 'x)' or 'x.'."""
    raw = raw.strip()
    return "(x)" if raw.startswith("(") else "x)" if raw.endswith(")") else "x."


# ---------------------------------------------------------------- pages, furniture, table-like runs, the stream

def load_pages(sid):
    file = TEXT / f"{sid}.pages.jsonl"
    with file.open(encoding="utf-8") as lines:
        pages = [json.loads(line) for line in lines]
    return sorted(pages, key=lambda p: p["page"]), hashlib.sha256(file.read_bytes()).hexdigest()


def page_lines(page):
    lines, offset = [], 0
    parts = page["text"].split("\n")
    for k, part in enumerate(parts):
        lines.append({"page": page["page"], "index": k, "start": offset, "end": offset + len(part), "text": part,
                      "last": k == len(parts) - 1})
        offset += len(part) + 1
    return lines


def furniture_key(text):
    return re.sub(r"[^a-z#]+", "", re.sub(r"\d+", "#", text.lower()))


def find_furniture(lines_by_page):
    """Lines that repeat (exactly or nearly) at the top or bottom of pages, and lines that are only a page number."""
    p = POLICY["furniture"]
    candidates = {}
    for page, lines in lines_by_page.items():
        nonblank = [line["index"] for line in lines if line["text"].strip()]
        candidates[page] = sorted(set(nonblank[:p["top_lines"]] + nonblank[-p["bottom_lines"]:]))
    counts = {}
    for page, indexes in candidates.items():
        for key in {furniture_key(lines_by_page[page][i]["text"]) for i in indexes}:
            if key:
                counts[key] = counts.get(key, 0) + 1
    found, ordered = {}, sorted(candidates)
    for position, page in enumerate(ordered):
        for i in candidates[page]:
            text = lines_by_page[page][i]["text"]
            if re.fullmatch(r"\s*[-–(\[]?\s*\d{1,4}\s*[-–)\]]?\s*", text):
                found[(page, i)] = "a page number"
                continue
            key = furniture_key(text)
            # a repeat counts only when the line has words: a bare number ("4.11") that tops many pages is a clause
            # number, and only a plain page number (matched above) is furniture without words
            if len(re.sub(r"[^a-z]", "", key)) < 4 or len(text.split()) > p["most_words"]:
                continue
            if counts.get(key, 0) >= p["least_pages"]:
                found[(page, i)] = f"repeats at the top or bottom of {counts[key]} pages"
                continue
            near = []
            window = ordered[max(0, position - p["near_match_window_pages"]):position + p["near_match_window_pages"] + 1]
            for other in window:
                if other != page and any(difflib.SequenceMatcher(None, key, furniture_key(lines_by_page[other][j]["text"])).ratio()
                                         >= p["near_match"] for j in candidates[other]):
                    near.append(other)
            if len(near) + 1 >= p["least_pages"]:
                found[(page, i)] = f"repeats nearly at the top or bottom of pages {sorted(near + [page])}"
    return found


LEADING_MARKER = re.compile(r"^\s*(?:\d{1,2}(?:\.\d{1,3}){1,4}\.?(?=\s+[A-Z])|\([A-Za-z0-9]{1,12}\)|[A-Za-z0-9]{1,12}[.)](?!\d))\s*")


def value_line(text):
    """A line that reads as a table value: a few tokens holding a number, or mostly figures ("1.5", "Upto 12",
    "14.50sq.m", "Height 2.40m"); a list mark at its start does not count."""
    text = LEADING_MARKER.sub("", text, count=1).strip()
    if not re.search(r"\d", text):
        return False
    letters_and_digits = re.sub(r"\s", "", text)
    return len(text.split()) <= 3 or sum(ch.isdigit() for ch in text) >= 0.3 * len(letters_and_digits)


def find_table_like(lines_by_page, furniture):
    """Runs of short lines most of which read as table values: a table laid out one cell per line. A dotted number
    alone on its line with a capitalised line after it ("4.12" / "Parapet") is a clause number, not a value. Each run
    stays on its page; joining runs across pages is the table stage's decision, not this one's."""
    p = POLICY["table_like"]
    runs = []
    for page in sorted(lines_by_page):
        run = []

        def close():
            if len(run) >= p["least_run"]:
                values, counted = 0, 0
                for k, line in enumerate(run):
                    if not value_line(line["text"]):
                        continue
                    values += 1
                    following = run[k + 1]["text"].strip() if k + 1 < len(run) else ""
                    if not (re.fullmatch(r"\s*\d{1,2}(?:\.\d{1,3}){1,4}\.?\s*", line["text"]) and following[:1].isupper()):
                        counted += 1
                if values / len(run) >= p["least_share_with_digits"] and counted >= p["least_value_lines"]:
                    runs.append(list(run))
            run.clear()

        for line in lines_by_page[page]:
            if (page, line["index"]) in furniture or not line["text"].strip():
                continue
            if len(line["text"].strip()) <= p["most_line_length"]:
                run.append(line)
            else:
                close()
        close()
    return runs


class Stream:
    """The document's text with furniture and table-like runs taken out, as one string; every character maps back to
    its page and its offset in that page's original text (or to nothing, for the line breaks this class adds)."""

    def __init__(self):
        self.parts, self.chunks, self.length = [], [], 0
        self.lines = []           # (stream start, stream end without its newline)
        self.page_starts = set()  # indexes in self.lines of the first kept line of each page
        self.gaps = []            # (stream position, table-like run index)

    def add_line(self, line, page_start=False):
        mapped = len(line["text"]) + (0 if line["last"] else 1)
        if mapped:
            self.chunks.append((self.length, self.length + mapped, line["page"], line["start"]))
        if page_start:
            self.page_starts.add(len(self.lines))
        self.lines.append((self.length, self.length + len(line["text"])))
        self.parts.append(line["text"] + "\n")
        self.length += len(line["text"]) + 1

    def add_gap(self, run_index):
        self.gaps.append((self.length, run_index))
        self.parts.append("\n")
        self.length += 1

    def finish(self, pages):
        self.text = "".join(self.parts)
        self.starts = [c[0] for c in self.chunks]
        self.page_text = {p["page"]: p["text"] for p in pages}

    def locations(self, a, b):
        """The page-level locations of the stream span [a, b): [[page, start, end], ...] in the original page texts,
        trimmed of surrounding blanks; pieces that touch on the same page are joined."""
        out = []
        i = max(0, bisect.bisect_right(self.starts, a) - 1)
        while i < len(self.chunks) and self.chunks[i][0] < b:
            s0, s1, page, p0 = self.chunks[i]
            lo, hi = max(a, s0), min(b, s1)
            if lo < hi:
                start, end = p0 + lo - s0, p0 + hi - s0
                if out and out[-1][0] == page and out[-1][2] == start:
                    out[-1][2] = end
                else:
                    out.append([page, start, end])
            i += 1
        trimmed = []
        for page, start, end in out:
            text = self.page_text[page]
            while start < end and text[start].isspace():
                start += 1
            while end > start and text[end - 1].isspace():
                end -= 1
            if start < end:
                trimmed.append([page, start, end])
        return trimmed


# ---------------------------------------------------------------- markers

CLAUSE_RE = re.compile(r"(?m)^[ \t]*(\d{1,2}(?:\.\d{1,3}){1,4})\.?(?=[ \t]|$)")
ITEM_LINE_RE = re.compile(r"(?m)^[ \t]*(\(([A-Za-z]{1,12}|\d{1,2})\)|([A-Za-z]{1,12}|\d{1,2})[.)])(?=[ \t]|$)")
ITEM_INLINE_RE = re.compile(r"(?<=[.:;—–)])[ \t]+(\(([A-Za-z]{1,12}|\d{1,2})\)|([A-Za-z]{1,12}|\d{1,2})[.)])(?=[ \t]+[\"“‘(A-Z])")
PROVISO_RE = re.compile(POLICY["proviso_opener"])
NOTE_RE = re.compile(POLICY["note_opener"])
MARKS = "|".join(re.escape(m) for m in sorted(POLICY["footnote_marks"], key=len, reverse=True))
FOOTNOTE_LINE_RE = re.compile(rf"(?m)^[ \t]*({MARKS})[ \t]*(?=[A-Za-z(“\"])")
MARK_REF_RE = re.compile(rf"(?<=[0-9A-Za-z%])({MARKS})(?=[\s,;:.)]|$)")
SENTENCE_END_RE = re.compile(r"[.?!][\"”’)\]]*(?=\s+[\"“‘(\[]?[A-Z0-9*•])|(?<=[a-z]{2})\.(?=[A-Z][a-z])")
TOKEN_BEFORE_RE = re.compile(r"([A-Za-z][A-Za-z.]*|\d+)$")
CUE_RE = re.compile(r"\b(?:" + "|".join(re.escape(c) for c in sorted(POLICY["segment_cues"], key=len, reverse=True)) + r")\b", re.I)
INLINE_HEADING_RE = re.compile(POLICY["inline_heading"])
CAPTION_RE = re.compile(r"^(?:" + "|".join(re.escape(w) for w in POLICY["caption_words"]) + r")\.?\s*(?:No\.?\s*)?[0-9A-Z][0-9A-Za-z.\-]*", re.I)
TERM_COLON_RE = re.compile(r"^([A-Z][A-Za-z0-9 /\-()’']{0,60}?)\s*:\s+\S")
QUOTED_MEANS_RE = re.compile(r"^[“\"‘']([^”\"’']{1,70})[”\"’']\s*(?:,\s*)?(?:means|shall mean|—|-|:)")


def preceded_by_break(text, position):
    """True when the text before position (ignoring blanks) is a line start or ends with sentence punctuation."""
    k = position - 1
    while k >= 0 and text[k] in " \t":
        k -= 1
    return k < 0 or text[k] in "\n.:;—–)"


def next_token(text, position):
    m = re.match(r"[ \t]*([^\s]+)", text[position:position + 40])
    return m.group(1).lower().rstrip(".,;:") if m else ""


def find_candidates(stream):
    text, out = stream.text, []
    for m in CLAUSE_RE.finditer(text):
        token = next_token(text, m.end())
        number = tuple(int(x) for x in m.group(1).split("."))
        kind = "clause" if token not in NOT_AFTER_CLAUSE and not re.match(r"[)%×x]", token) else "clause-refused"
        out.append({"pos": m.start(1), "end": m.end(), "kind": kind, "label": m.group(1), "number": number,
                    "why": "a unit or a range follows the number" if kind == "clause-refused" else ""})
    for regex, where in ((ITEM_LINE_RE, "line start"), (ITEM_INLINE_RE, "inline")):
        for m in regex.finditer(text):
            label = m.group(2) or m.group(3)
            if not styles_of(label):          # an ordinary word ending a line ("Authority.") is never a list mark
                continue
            out.append({"pos": m.start(1), "end": m.end(1), "kind": "item", "label": m.group(1).strip(), "value": label,
                        "form": form_of(m.group(1)), "where": where})
    for m in PROVISO_RE.finditer(text):
        if preceded_by_break(text, m.start()):
            out.append({"pos": m.start(), "end": m.start(), "kind": "proviso", "label": m.group(0)})
    for m in NOTE_RE.finditer(text):
        if preceded_by_break(text, m.start()) and text[m.start()].isupper():
            out.append({"pos": m.start(), "end": m.end(), "kind": "note", "label": m.group(0).strip()})
    for m in FOOTNOTE_LINE_RE.finditer(text):
        out.append({"pos": m.start(1), "end": m.end(), "kind": "footnote", "label": m.group(1)})
    return out


def follows(last, number, most_jump):
    """True when the clause number comes next after the last one: its first child, or the next sibling at some level
    (up to most_jump numbers missing), followed by first children."""
    if last is None:
        return False
    if number == last + (1,):
        return True
    for k in range(len(last)):
        if len(number) >= k + 1 and number[:k] == last[:k] and 1 <= number[k] - last[k] <= most_jump \
                and all(x == 1 for x in number[k + 1:]):
            return True
    return False


def accept_clauses(candidates):
    """Decides every clause candidate in order; returns {position: (accepted, note)}."""
    p = POLICY["clause_numbers"]
    clauses = [c for c in candidates if c["kind"] == "clause"]
    decided, last = {}, None
    for k, c in enumerate(clauses):
        ahead = clauses[k + 1:k + 1 + p["lookahead"]]
        if follows(last, c["number"], p["most_jump"]):
            decided[c["pos"]] = (True, "")
            last = c["number"]
        elif any(follows(c["number"], d["number"], p["most_jump"]) for d in ahead):
            decided[c["pos"]] = (True, "" if last is None else f"numbering resumed after {'.'.join(map(str, last))}")
            last = c["number"]
        else:
            decided[c["pos"]] = (False, f"not in sequence after {'.'.join(map(str, last)) if last else 'the start'}, and no clause number after it follows it")
    return decided


# ---------------------------------------------------------------- headings

def heading_lines(stream, taken):
    """Stream lines that stand alone as unnumbered headings: short, not ending a sentence-part with a comma or
    semicolon, starting with a capital; the line before ends a sentence or a block (or there is none); the next line
    starts with a capital or a marker."""
    text, out = stream.text, []
    most = POLICY["heading"]["most_words"]
    lines = stream.lines
    for k, (a, b) in enumerate(lines):
        line = text[a:b].strip()
        if not line or any(a <= t < b for t in taken) or len(line.split()) > most:
            continue
        if not line[0].isupper() or line[-1] in ",;:—–-" or re.search(r"\d", line) and sum(ch.isdigit() for ch in line) * 3 > len(line):
            continue
        if not re.search(r"[A-Za-z]{3}", line):         # a stray letter left by recognition ("I") is never a heading
            continue
        before = next((text[x:y].strip() for x, y in reversed(lines[:k]) if text[x:y].strip()), None)
        # a page start counts as a break before the line (the blank lines at page edges are not kept in the stream)
        blank_before = (k > 0 and not text[lines[k - 1][0]:lines[k - 1][1]].strip()) or k in stream.page_starts
        after = next((text[x:y].strip() for x, y in lines[k + 1:] if text[x:y].strip()), None)
        blank_after = k + 1 < len(lines) and not text[lines[k + 1][0]:lines[k + 1][1]].strip()
        if line[-1] in ".?!" and not (blank_before and blank_after):
            continue
        if before is not None and not blank_before and before[-1] not in ".?!:":
            continue
        next_start = next((x for x, y in lines[k + 1:] if text[x:y].strip()), None)
        after_is_mark = next_start is not None and any(next_start <= t < next_start + 12 for t in taken)
        if after is None or not (after[0].isupper() or after[0] in "(“\"‘•" or after_is_mark):
            continue
        out.append((a + (len(text[a:b]) - len(text[a:b].lstrip())), a + len(text[a:b].rstrip())))
    return out


# ---------------------------------------------------------------- sentences and segments

def sentence_spans(text, a, b):
    out, start = [], a
    for m in SENTENCE_END_RE.finditer(text, a, b):
        dot = m.start()
        if text[dot] == ".":
            token = TOKEN_BEFORE_RE.search(text[start:dot])
            word = token.group(1) if token else ""
            if word.lower().rstrip(".") in ABBREVIATIONS or (len(word) == 1 and word.isupper()):
                continue
            # a number after the stop starts a sentence only when the word after it does ("Act. 1948 shall apply"
            # is one sentence; "... level. 2. The ..." is two)
            after = re.match(r"\s+[\"“‘(\[]?(\d[\d.,]*)\s*(\S)", text[m.end():m.end() + 40])
            if after and after.group(2).islower():
                continue
        end = m.end() if m.group(0) != "." or text[dot + 1:dot + 2].isspace() or dot + 1 >= b else dot + 1
        if text[start:end].strip():
            out.append((start, end))
        start = end
    if text[start:b].strip():
        out.append((start, b))
    return out


def segment_spans(text, a, b):
    cuts = set()
    for m in re.finditer(r"[,;]", text[a:b]):
        cuts.add(a + m.end())
    for m in re.finditer(r"\(", text[a:b]):
        cuts.add(a + m.start())
    for m in re.finditer(r"\)", text[a:b]):
        cuts.add(a + m.end())
    for m in CUE_RE.finditer(text, a, b):
        cuts.add(m.start())
    out, previous = [], a
    for point in sorted(p for p in cuts if a < p < b) + [b]:
        if text[previous:point].strip():
            out.append((previous, point))
        previous = point
    return out


# ---------------------------------------------------------------- the tree

class Builder:
    def __init__(self, sid, pages=None):
        """pages: [{"page": n, "text": ...}] given directly (tests); otherwise the document's extracted pages."""
        self.sid = sid
        if pages is None:
            self.pages, self.text_sha = load_pages(sid)
        else:
            self.pages = sorted(pages, key=lambda p: p["page"])
            self.text_sha = hashlib.sha256(json.dumps(self.pages, ensure_ascii=False).encode("utf-8")).hexdigest()
        self.lines_by_page = {p["page"]: page_lines(p) for p in self.pages}
        self.nodes = []          # node dicts with stream spans (s, e) while building
        self.rejected = []

    def node(self, kind, s, e, parent, label="", attrs=None):
        n = {"type": kind, "s": s, "e": e, "parent": parent, "label": label, "attrs": attrs or {}, "children": []}
        self.nodes.append(n)
        if parent is not None:
            parent["children"].append(n)
        return n

    def build(self):
        furniture = find_furniture(self.lines_by_page)
        table_runs = find_table_like(self.lines_by_page, furniture)
        in_table = {(line["page"], line["index"]): k for k, run in enumerate(table_runs) for line in run}
        first_of_run = {(run[0]["page"], run[0]["index"]): k for k, run in enumerate(table_runs)}
        stream = Stream()
        for page in self.pages:
            lines = self.lines_by_page[page["page"]]
            filled = [line["index"] for line in lines if line["text"].strip()]
            first_kept = True
            for line in lines:
                key = (line["page"], line["index"])
                # blank lines before the first and after the last words of a page are layout, not paragraph breaks:
                # a sentence that runs over the page break stays one sentence
                if not filled or line["index"] < filled[0] or line["index"] > filled[-1]:
                    continue
                if key in furniture:
                    continue
                if key in in_table:
                    if key in first_of_run:
                        stream.add_gap(first_of_run[key])
                    continue
                stream.add_line(line, page_start=first_kept)
                first_kept = False
        stream.finish(self.pages)
        self.stream = stream
        text = stream.text

        root = self.node("document", 0, len(text), None, self.sid)
        for (page, index), why in sorted(furniture.items()):
            line = self.lines_by_page[page][index]
            self.node("furniture", None, None, root, attrs={"why": why, "locations": [[page, line["start"], line["end"]]]})

        candidates = find_candidates(stream)
        clause_decisions = accept_clauses(candidates)
        taken = {c["pos"] for c in candidates if c["kind"] in ("clause", "item", "note", "footnote", "proviso")}
        events = []
        for c in candidates:
            if c["kind"] == "clause-refused":
                self.reject(c, c["why"])
            elif c["kind"] == "clause":
                ok, note = clause_decisions[c["pos"]]
                if ok:
                    events.append(dict(c, note=note))
                else:
                    self.reject(c, note)
            else:
                events.append(c)
        for a, b in heading_lines(stream, taken):
            events.append({"pos": a, "end": b, "kind": "heading", "label": text[a:b]})
        for m in INLINE_HEADING_RE.finditer(text):
            events.append({"pos": m.start(1), "end": m.end(), "kind": "heading", "label": " ".join(m.group(1).split()), "inline": True})
        for position, run_index in stream.gaps:
            events.append({"pos": position, "end": position, "kind": "table-like", "run": run_index})
        priority = {"clause": 0, "note": 1, "proviso": 2, "footnote": 3, "item": 4, "heading": 5, "table-like": 6}
        events.sort(key=lambda ev: (ev["pos"], priority[ev["kind"]]))
        # an inline item and a proviso or note found at the same place: keep the structural one only once
        self.place(events, root, table_runs)
        self.text_nodes(root)
        return self.finish(root, furniture, table_runs)

    def reject(self, c, why):
        self.rejected.append({"kind": c["kind"].replace("-refused", ""), "label": c["label"],
                              "locations": self.stream.locations(c["pos"], max(c["end"], c["pos"] + len(c["label"]))), "why": why})

    def place(self, events, root, table_runs):
        """Walks the events in order, keeping the open containers and the open lists, and makes the block nodes."""
        open_stack = [root]
        lists = []               # {"style", "form", "last", "container": node}
        accepted = []
        for k, ev in enumerate(events):
            kind = ev["kind"]
            if kind == "clause":
                while len(open_stack) > 1:
                    top = open_stack[-1]
                    if top["type"] == "clause" and ev["number"][:len(top["attrs"]["number"])] == tuple(top["attrs"]["number"]) \
                            and len(ev["number"]) > len(top["attrs"]["number"]):
                        break
                    # a group heading ("Glazing in small panes" before 5.6 and 5.7) holds the clauses of its depth
                    if top["type"] == "section" and top["attrs"].get("groups_depth") == len(ev["number"]):
                        break
                    open_stack.pop()
                n = self.node("clause", ev["pos"], None, open_stack[-1], ev["label"], {"number": list(ev["number"])})
                if ev.get("note"):
                    n["attrs"]["sequence_note"] = ev["note"]
                open_stack.append(n)
            elif kind == "heading" and open_stack[-1]["type"] == "item" and "heading_end" not in open_stack[-1]["attrs"] \
                    and not self.stream.text[open_stack[-1]["attrs"]["label_end"]:ev["pos"]].strip():
                # a list mark standing alone with a heading line under it ("2." then "Types of Door/Window") is a
                # numbered heading: the line is the item's heading, and the list stays open for the next number
                open_stack[-1]["attrs"]["heading_start"] = ev["pos"]
                open_stack[-1]["attrs"]["heading_end"] = ev["end"]
                open_stack[-1]["attrs"]["heading"] = ev["label"].strip()
                open_stack[-1]["attrs"]["heading_form"] = "inline" if ev.get("inline") else "line"
            elif kind == "heading" and CAPTION_RE.match(ev["label"].strip()):
                # a caption (Table, Figure, Diagram ... and a number) is a one-line label inside the block it stands
                # in; the text after it goes on belonging to that block
                self.node("caption", ev["pos"], ev["end"], open_stack[-1], ev["label"].strip())
            elif kind == "heading":
                caption = False
                nxt = events[k + 1] if k + 1 < len(events) else None
                group = (not caption and nxt is not None and nxt["kind"] == "clause"
                         and not self.stream.text[ev["end"]:nxt["pos"]].strip())
                if group:
                    # a heading followed at once by a numbered clause groups the clauses of that depth: it stands where
                    # that clause would stand, and ends any earlier group or clause that could not hold the clause
                    while len(open_stack) > 1:
                        top = open_stack[-1]
                        if top["type"] == "clause" and nxt["number"][:len(top["attrs"]["number"])] == tuple(top["attrs"]["number"]) \
                                and len(nxt["number"]) > len(top["attrs"]["number"]):
                            break
                        open_stack.pop()
                else:
                    # any other heading stays inside the clause or group it stands in; it ends only an earlier plain
                    # section, an item or a note
                    # a numbered heading holds the line headings under it ("2. Types ..." holds "Sizes"); an inline
                    # title ('... buildings.—') is a sibling of an earlier inline-titled item, never inside it
                    while len(open_stack) > 1 and not (open_stack[-1]["type"] == "clause" or
                                                       (open_stack[-1]["type"] == "section" and open_stack[-1]["attrs"].get("groups_depth")) or
                                                       (open_stack[-1]["type"] == "item" and "heading" in open_stack[-1]["attrs"]
                                                        and not (ev.get("inline") and open_stack[-1]["attrs"].get("heading_form") == "inline"))):
                        open_stack.pop()
                n = self.node("section", ev["pos"], None, open_stack[-1], ev["label"].strip())
                n["attrs"]["heading_end"] = ev["end"]
                n["attrs"]["heading_form"] = "inline" if ev.get("inline") else "line"
                if caption:
                    n["attrs"]["kind"] = "caption"
                if group:
                    n["attrs"]["groups_depth"] = len(nxt["number"])
                open_stack.append(n)
            elif kind == "item":
                choice = self.choose_list(ev, events[k + 1:], lists, open_stack)
                if choice is None:
                    self.reject(ev, "not the next mark of an open list, and not the first mark of a new one")
                    continue
                style, ordinal, entry = choice
                if entry is not None:
                    while open_stack[-1] is not entry["container"] and len(open_stack) > 1:
                        open_stack.pop()
                    del lists[lists.index(entry) + 1:]
                    entry["last"] = ordinal
                else:
                    # a list that restarts at 1 in the style and form of an open list is a new sequence beside it,
                    # never inside its items: the old list closes and the new one starts in the same container
                    same = next((e for e in reversed(lists) if e["style"] == style and e["form"] == ev["form"]), None)
                    if same is not None:
                        while open_stack[-1] is not same["container"] and len(open_stack) > 1:
                            open_stack.pop()
                        del lists[lists.index(same):]
                    entry = {"style": style, "form": ev["form"], "last": ordinal, "container": open_stack[-1]}
                    lists.append(entry)
                n = self.node("item", ev["pos"], None, entry["container"], ev["label"],
                              {"style": style, "ordinal": ordinal, "form": ev["form"], "found_at": ev["where"]})
                if ev.get("jump_note"):
                    n["attrs"]["sequence_note"] = ev["jump_note"]
                n["attrs"]["label_end"] = ev["end"]
                open_stack.append(n)
            elif kind == "note":
                # a note stands where the document puts it: inside the open item if there is one (Odisha writes notes
                # inside definitions); the next mark of an outer list closes it. A note never holds another note.
                while len(open_stack) > 1 and open_stack[-1]["type"] == "note":
                    open_stack.pop()
                n = self.node("note", ev["pos"], None, open_stack[-1], ev["label"], {"label_end": ev["end"]})
                open_stack.append(n)
            elif kind == "proviso":
                self.node("proviso", ev["pos"], None, open_stack[-1], ev["label"])
            elif kind == "footnote":
                holder = next((n for n in reversed(open_stack) if n["type"] in ("clause", "section", "note", "document")), root)
                self.node("footnote", ev["pos"], None, holder, ev["label"], {"mark": ev["label"], "label_end": ev["end"]})
            elif kind == "table-like":
                run = table_runs[ev["run"]]
                locations = [[line["page"], line["start"], line["end"]] for line in run]
                self.node("table-like", ev["pos"], ev["pos"], open_stack[-1],
                          attrs={"locations": locations, "lines": len(run), "why": "a run of short lines, most holding digits: read by the table stage"})
            # every open list whose container has been closed is closed too
            lists[:] = [entry for entry in lists if any(entry["container"] is n for n in open_stack)]
            accepted.append(ev)
        # each block's own text runs from its mark to the next block's mark; a table-like run or a caption splits the
        # text of the block it stands in, and the text after it goes on belonging to that block
        blocks = sorted((n for n in self.nodes if n["type"] in ("clause", "section", "item", "note", "proviso", "footnote")), key=lambda n: n["s"])
        splitters = [n for n in self.nodes if n["type"] in ("table-like", "caption")]
        starts = sorted({n["s"] for n in blocks} | {n["s"] for n in splitters})
        for n in blocks:
            later = [s for s in starts if s > n["s"]]
            n["e"] = later[0] if later else len(self.stream.text)
        root["own_end"] = min([n["s"] for n in blocks] + [n["s"] for n in splitters] + [len(self.stream.text)])
        self.after_tables = []
        for t in splitters:
            later = [s for s in starts if s > t["s"]]
            end = later[0] if later else len(self.stream.text)
            begin = t["e"] if t["type"] == "caption" else t["s"]
            if self.stream.text[begin:end].strip():
                self.after_tables.append((t["parent"], begin, end))

    def choose_list(self, ev, ahead, lists, open_stack):
        """The list a mark continues or starts. When it could continue more than one, the choice under which the next
        marks also fit is taken (Odisha's '(c)' after '(xcix)' is roman one hundred; after '(b)' it is the letter c)."""
        options = []
        for style, ordinal in styles_of(ev["value"]):
            for entry in reversed(lists):
                if entry["style"] == style and entry["form"] == ev["form"] and entry["last"] + 1 == ordinal:
                    options.append((style, ordinal, entry))
                    break
        for style, ordinal in styles_of(ev["value"]):
            if ordinal == 1:
                options.append((style, ordinal, None))
        if not options:
            # a numbering slip in the document (a number missed or misprinted): the mark continues an open list of
            # its style and form after a jump of at most most_jump, ONLY when the next mark continues it in turn
            jump = POLICY["clause_numbers"]["most_jump"]
            nxt = next((e for e in ahead if e["kind"] == "item"), None)
            for style, ordinal in styles_of(ev["value"]):
                for entry in reversed(lists):
                    if entry["style"] == style and entry["form"] == ev["form"] and 2 <= ordinal - entry["last"] <= jump + 1 and nxt \
                            and nxt["form"] == ev["form"] and any(s2 == style and o2 == ordinal + 1 for s2, o2 in styles_of(nxt["value"])):
                        ev["jump_note"] = f"list numbering jumps from {entry['last']} to {ordinal}; the next mark continues it"
                        return style, ordinal, entry
            return None
        if len(options) == 1:
            return options[0]
        nexts = [e for e in ahead if e["kind"] == "item"][:3]

        def fits(option):
            state = [dict(entry) for entry in lists]
            style, ordinal, entry = option
            if entry is not None:
                k = lists.index(entry)
                state = state[:k + 1]
                state[k]["last"] = ordinal
            else:
                state.append({"style": style, "form": ev["form"], "last": ordinal})
            score = 0
            for e in nexts:
                matched = False
                for s2, o2 in styles_of(e["value"]):
                    for k2 in range(len(state) - 1, -1, -1):
                        if state[k2]["style"] == s2 and state[k2]["form"] == e["form"] and state[k2]["last"] + 1 == o2:
                            state = state[:k2 + 1]
                            state[k2]["last"] = o2
                            matched = True
                            break
                    if matched:
                        break
                    if o2 == 1:
                        state.append({"style": s2, "form": e["form"], "last": 1})
                        matched = True
                        break
                score += matched
            return score

        return max(options, key=lambda option: (fits(option), option[2] is not None))

    def text_nodes(self, root):
        """Gives every block its own text pieces (label, heading, paragraphs), its sentences and their segments."""
        text = self.stream.text
        blocks = [n for n in self.nodes if n["type"] in ("clause", "section", "item", "note", "proviso", "footnote")]
        jobs = [(root, 0, root["own_end"])]
        for n in blocks:
            start = n["s"]
            if n["type"] in ("clause", "item", "note", "footnote"):
                label_end = n["attrs"].get("label_end") or (start + len(n["label"]))
                if n["type"] == "clause":
                    label_end = start + len(n["label"])
                    if text[label_end:label_end + 1] == ".":
                        label_end += 1
                self.node("label", start, label_end, n)
                start = label_end
                if n["type"] == "clause":
                    start = self.clause_heading(n, start)
                if n["type"] == "item" and "heading_start" in n["attrs"]:
                    self.node("heading", n["attrs"].pop("heading_start"), n["attrs"]["heading_end"], n)
                    start = n["attrs"]["heading_end"]
            if n["type"] == "section":
                self.node("heading", n["s"], n["attrs"]["heading_end"], n)
                start = n["attrs"]["heading_end"]
            jobs.append((n, start, n["e"]))
        jobs += self.after_tables
        for c in (n for n in self.nodes if n["type"] == "caption"):
            self.node("heading", c["s"], c["e"], c)
        for owner, a, b in jobs:
            first_child_item = min((c["s"] for c in owner["children"] if c["type"] == "item"), default=None)
            for number, (pa, pb) in enumerate(self.paragraphs(text, a, b)):
                role = "lead-in" if first_child_item is not None and pb <= first_child_item else "body"
                holder, attrs = owner, {"role": role}
                if owner["type"] == "item" and number > 0:
                    # where blocks are separated by blank lines, an item keeps its first paragraph; a later paragraph
                    # belongs to the item's container, recorded as following the item (which one it belongs to is
                    # the attachment stage's question)
                    holder, attrs = owner["parent"], {"role": "body", "follows_item": owner}
                paragraph = self.node("paragraph", pa, pb, holder, attrs=attrs)
                for sa, sb in sentence_spans(text, pa, pb):
                    sentence = self.node("sentence", sa, sb, paragraph)
                    marks = [{"mark": m.group(1), "at": self.stream.locations(m.start(1), m.end(1))} for m in MARK_REF_RE.finditer(text, sa, sb)]
                    if marks:
                        sentence["attrs"]["marks"] = marks
                    for ga, gb in segment_spans(text, sa, sb):
                        cue = CUE_RE.match(text, ga + (len(text[ga:gb]) - len(text[ga:gb].lstrip())))
                        self.node("segment", ga, gb, sentence, attrs={"cue": cue.group(0).lower()} if cue else {})
            if owner["type"] in ("clause", "item"):
                body = text[a:b].strip()
                m = TERM_COLON_RE.match(body) or QUOTED_MEANS_RE.match(body)
                if m:
                    owner["attrs"]["begins_with_term"] = m.group(1).strip()

    def clause_heading(self, clause, start):
        """A clause's own heading: the rest of its number's line when short and not a sentence, or the next line when
        the number stands alone and that line is short and not a sentence."""
        text = self.stream.text
        line_end = text.find("\n", start)
        line_end = len(text) if line_end == -1 else line_end
        rest = text[start:line_end].strip()

        def heading_like(words):
            return 0 < len(words.split()) <= POLICY["heading"]["most_words"] and words[-1] not in ".,;:?!" and words[0].isupper()

        def next_starts_capital(position):
            m = re.match(r"\s*(\S)", text[position:])
            return bool(m) and (m.group(1).isupper() or m.group(1).isdigit())

        if rest and heading_like(rest) and next_starts_capital(line_end):
            a = start + (len(text[start:line_end]) - len(text[start:line_end].lstrip()))
            self.node("heading", a, a + len(rest), clause)
            clause["attrs"]["heading"] = rest
            return line_end
        if not rest:
            next_end = text.find("\n", line_end + 1)
            next_end = len(text) if next_end == -1 else next_end
            following = text[line_end + 1:next_end].strip()
            if following and heading_like(following) and next_starts_capital(next_end) and line_end + 1 < clause["e"]:
                a = line_end + 1 + (len(text[line_end + 1:next_end]) - len(text[line_end + 1:next_end].lstrip()))
                self.node("heading", a, a + len(following), clause)
                clause["attrs"]["heading"] = following
                return next_end
        return start

    @staticmethod
    def paragraphs(text, a, b):
        out, start = [], a
        for m in re.finditer(r"\n[ \t]*\n", text[a:b]):
            if text[start:a + m.start()].strip():
                out.append((start, a + m.start()))
            start = a + m.end()
        if text[start:b].strip():
            out.append((start, b))
        return out

    def finish(self, root, furniture, table_runs):
        """Gives ids in document order, turns stream spans into page locations, and checks that every non-blank
        character of every page belongs to exactly one leaf unit."""
        order = []

        def walk(n):
            order.append(n)
            for c in sorted(n["children"], key=lambda c: (c["s"] if c["s"] is not None else -1, c["type"] != "label")):
                walk(c)

        walk(root)
        for k, n in enumerate(order):
            n["id"] = f"{self.sid}:u{k}"
        nodes = []
        for n in order:
            if "locations" in n["attrs"]:
                locations = n["attrs"].pop("locations")
            elif n["type"] == "document":
                locations = []
            else:
                locations = self.stream.locations(n["s"], n["e"])
            for key in ("label_end", "heading_end"):
                n["attrs"].pop(key, None)
            if isinstance(n["attrs"].get("follows_item"), dict):
                n["attrs"]["follows_item"] = n["attrs"]["follows_item"]["id"]
            nodes.append({"id": n["id"], "type": n["type"], "label": n["label"], "parent": n["parent"]["id"] if n["parent"] else None,
                          "children": [c["id"] for c in sorted(n["children"], key=lambda c: (c["s"] if c["s"] is not None else -1, c["type"] != "label"))],
                          "locations": locations, "attrs": n["attrs"]})
        covered = {p["page"]: bytearray(len(p["text"])) for p in self.pages}
        for n in nodes:
            if n["type"] in LEAF_TYPES:
                for page, start, end in n["locations"]:
                    for k in range(start, end):
                        covered[page][k] += 1
        not_covered, twice = [], []
        for p in self.pages:
            text = p["text"]
            for k, ch in enumerate(text):
                if ch.isspace():
                    continue
                if covered[p["page"]][k] == 0:
                    not_covered.append((p["page"], k))
                elif covered[p["page"]][k] > 1:
                    twice.append((p["page"], k))
        summary = {}
        for n in nodes:
            summary[n["type"]] = summary.get(n["type"], 0) + 1
        return {"schema": SCHEMA, "source": self.sid, "made": datetime.now().isoformat(timespec="seconds"),
                "text_sha256": self.text_sha, "policy_sha256": hashlib.sha256(POLICY_FILE.read_bytes()).hexdigest(),
                "pages": len(self.pages), "summary": summary,
                "coverage": {"characters_in_no_leaf": len(not_covered), "characters_in_two_leaves": len(twice),
                             "first_not_covered": [list(x) for x in not_covered[:10]], "first_twice": [list(x) for x in twice[:10]]},
                "rejected_marks": self.rejected, "nodes": nodes}


# ---------------------------------------------------------------- reading a built tree

class Structure:
    """A built tree with its pages: the text of any unit, its parents and children, and the unit at a place."""

    def __init__(self, data, pages):
        self.data = data
        self.nodes = {n["id"]: n for n in data["nodes"]}
        self.page_text = {p["page"]: p["text"] for p in pages}

    def text(self, node_id):
        return " ".join(self.page_text[page][start:end] for page, start, end in self.nodes[node_id]["locations"])

    def ancestors(self, node_id):
        out, n = [], self.nodes[node_id]
        while n["parent"]:
            n = self.nodes[n["parent"]]
            out.append(n)
        return out

    def of_type(self, kind, page=None):
        return [n for n in self.nodes.values() if n["type"] == kind and (page is None or any(loc[0] == page for loc in n["locations"]))]

    def at(self, page, offset, kind="sentence"):
        for n in self.nodes.values():
            if n["type"] == kind and any(loc[0] == page and loc[1] <= offset < loc[2] for loc in n["locations"]):
                return n
        return None


def build(sid, pages=None):
    return Builder(sid, pages).build()


def structure_of(sid, pages):
    """Builds a tree from pages given directly and returns it ready to read (used by tests)."""
    return Structure(build(sid, pages), sorted(pages, key=lambda p: p["page"]))


def load(sid):
    data = json.loads((OUT / f"{sid}.structure.json").read_text(encoding="utf-8"))
    pages, _ = load_pages(sid)
    return Structure(data, pages)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    only = re.compile(a.only) if a.only else None
    for file in sorted(TEXT.glob("*.pages.jsonl")):
        sid = file.name.replace(".pages.jsonl", "")
        if only and not only.search(sid):
            continue
        data = build(sid)
        (OUT / f"{sid}.structure.json").write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
        c = data["coverage"]
        print(f"{sid}: {data['pages']} pages; " + ", ".join(f"{k} {v}" for k, v in sorted(data["summary"].items())) +
              f"; marks not accepted {len(data['rejected_marks'])}; characters in no unit {c['characters_in_no_leaf']}, in two {c['characters_in_two_leaves']}", flush=True)


if __name__ == "__main__":
    main()
