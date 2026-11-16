# NEXA knowledge from documents, correction stage 2 (2026-11-16): knowledge classification, without a model.
#
# Written at the owner's Requirement 13, decision 4 (docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md):
# "Separate provision type, discourse role and legal status. Do not classify an entire requirement as an example just
# because it contains "such as". Do not use a universal force-word precedence hierarchy. Use document-specific drafting
# conventions and keep unresolved legal interpretations explicit."
#
# Every sentence unit of a document's structure tree (document_structure.py, stage 1) gets three separate records:
#   provision     what its words do. Every form is kept with its place and the reading that applies in this document:
#                 the document's own stated convention first (drafting-conventions.json), else the plain English
#                 reading (classification-policy.json), and the record says which. No form outranks another: a
#                 sentence with several forms has several types; which form governs which claim is the attachment
#                 stage's question (stage 3), or stays open. A list item also carries the forms of its list's lead-in.
#   role          what the unit is in its text: from the tree (note, proviso, list item, lead-in, footnote), from the
#                 headings above it (an example section, the definitions part the document names) and from its own
#                 opening words. A list of examples inside a sentence ("such as ...") is recorded as a part of that
#                 sentence, never as the role of the whole sentence.
#   legal status  the source's standing (the manifest) and the status of the part the unit stands in, by the document's
#                 own conventions (England's approved documents say their law extracts are the text in a green box;
#                 those boxes are found in the PDF's own drawing), with every legal question that the words and the
#                 document leave open, each with who the document says decides it.
# Nothing here asks a model, names a document or a building part, or changes another tool; nothing reads its output yet.
# Usage: python classify_units.py [--only <pattern>]   writes builds/knowledge/classification/<id>.classification.json
import argparse
import hashlib
import json
import re
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import document_records  # noqa: E402  (this folder's module: where each document's file is)
import document_structure  # noqa: E402  (stage 1: the structure tree)

ROOT = HERE.parents[2]
POLICY_FILE = HERE / "classification-policy.json"
CONVENTIONS_FILE = ROOT / "machine-learning" / "knowledge" / "drafting-conventions.json"
MANIFEST_FILE = ROOT / "machine-learning" / "knowledge" / "sources-manifest.json"
OUT = ROOT / "builds" / "knowledge" / "classification"
SCHEMA = "nexa.knowledge-classification.v1"
POLICY = json.loads(POLICY_FILE.read_text(encoding="utf-8"))
ROLES = POLICY["roles"]
DEGREE = set(POLICY["types_with_a_degree"])
OWN_TEXT = "the file's own text"      # extract_text.py's mark of a page read from the PDF's own text
BLOCKS = ("clause", "section", "item", "note", "proviso", "footnote", "caption", "document")
NOT_CLASSIFIED_HERE = ("heading", "label", "furniture", "table-like")
PLAIN = "the plain English reading (classification-policy.json); the document states no convention for these words"


def phrase(words):
    """A phrase of the policy as a pattern: a space stands for any run of white space (a phrase may break over a line),
    and the phrase stands as whole words. The alternatives are grouped, so that every one of them stands as whole words
    (until stage 3, 2026-11-16, only the first and the last did: "if" matched inside "artificial")."""
    return re.compile(r"(?<![A-Za-z])(?:" + words.replace(" ", r"\s+") + r")(?![A-Za-z])", re.I)


FORMS = [(phrase(f["words"]), f, k) for k, f in enumerate(POLICY["forms"])]
HEDGES = [(phrase(h), h) for h in POLICY["hedges"]]
LIST_MARKERS = [(phrase(m["words"]), m) for m in ROLES["list_markers"]]
REMARKS = [phrase(r) for r in ROLES["remarks_on_standing"]]
OPINION = [phrase(o) for o in ROLES["opinion"]]
EXAMPLE_OPENER = re.compile(r"^\W*(?:" + "|".join(ROLES["example_openers"]) + r")(?![A-Za-z])")
EXPLANATION_OPENER = re.compile(r"^\W*(?:" + "|".join(ROLES["explanation_openers"]) + r")\s*[.:\-–—]")
CROSS_REFERENCE = re.compile(ROLES["cross_reference"])
REPORT = re.compile(ROLES["named_document"] + r"[^.;]{0,160}?(?<![A-Za-z])(?:" + "|".join(ROLES["reporting_verbs"]) + r")(?![A-Za-z])")
BLANK = re.compile(r"_{4,}|\.{8,}|…{3,}")      # a blank for the reader to fill: an exercise
IMPERATIVE = {mood: re.compile(r"^[\W\d]*(?:" + "|".join(words) + r")(?![A-Za-z])(?!\s+of\b)")
              for mood, words in POLICY["imperative_openers"].items() if mood != "why"}


def heading_pattern(words):
    return re.compile(r"(?<![A-Za-z])(?:" + "|".join(re.escape(w) for w in words) + r")(?![A-Za-z])", re.I)


EXAMPLE_HEADING = heading_pattern(ROLES["example_headings"])


# ---------------------------------------------------------------- the words of one unit

def unit_text(s, node):
    """The unit's text as the tree joins it, and where each piece stands: [(from, to, page, start on the page)]."""
    pieces, spans, at = [], [], 0
    for page, start, end in node["locations"]:
        if pieces:
            at += 1
        piece = s.page_text[page][start:end]
        spans.append((at, at + len(piece), page, start))
        pieces.append(piece)
        at += len(piece)
    return " ".join(pieces), spans


def location_of(spans, a, b):
    """Page locations [page, start, end] of the characters a..b of a unit's joined text."""
    out = []
    for lo, hi, page, start in spans:
        x, y = max(a, lo), min(b, hi)
        if x < y:
            out.append([page, start + (x - lo), start + (y - lo)])
    return out


def offset_in(spans, page, position):
    for lo, hi, p, start in spans:
        if p == page and start <= position <= start + (hi - lo):
            return lo + (position - start)
    return None


def forms_in(text):
    """Every provision form in the text, each read as a whole phrase: where two entries match at one place the longer
    phrase is read (\"shall not be less than\" is one phrase); a phrase that is no form (\"as the case may be\") is kept
    so that its words are not read as one. Returns [(start, end, policy entry)] in text order."""
    found = []
    for pattern, entry, order in FORMS:
        for m in pattern.finditer(text):
            found.append((m.start(), -(m.end() - m.start()), order, m.end(), entry))
    found.sort(key=lambda f: f[:3])
    kept, end = [], -1
    for start, _, _, stop, entry in found:
        if start >= end:
            kept.append((start, stop, entry))
            end = stop
    return kept


def type_label(readings):
    return " or ".join(readings)


# ---------------------------------------------------------------- the tree around a unit

def heading_of(s, node):
    for c in node["children"]:
        if s.nodes[c]["type"] == "heading":
            return " ".join(s.text(c).split())
    return node["attrs"].get("heading", "")


def first_place(node):
    loc = node["locations"][0] if node["locations"] else [0, 0, 0]
    return loc[0], loc[1]


def lead_in_of(s, item):
    """The last sentence of the lead-in paragraph that opens the list an item stands in, or None. The lead-in is the
    unit just before the list: walking back from the item over the list's earlier items, the first other unit must be
    a lead-in paragraph (a heading, a section or another paragraph between them means the list has no lead-in here;
    England K page 13: items a. and b. under "Performance" must not take the \"should\" of a paragraph two sections up)."""
    siblings = s.nodes[item["parent"]]["children"]
    lead = None
    for c in reversed(siblings[:siblings.index(item["id"])]):
        n = s.nodes[c]
        if n["type"] in ("item", "label"):
            continue
        if n["type"] == "paragraph" and n["attrs"].get("role") == "lead-in":
            lead = n
        break
    if not lead:
        return None
    sentences = [c for c in lead["children"] if s.nodes[c]["type"] == "sentence"]
    return s.nodes[sentences[-1]] if sentences else None


class Document:
    """One source as the classifier needs it: its tree, its manifest record, its drafting convention, and the
    characters its convention marks as a part of their own ({page: [(start, end, index of the marked part)]})."""

    def __init__(self, structure, source, convention, marked=None):
        self.s, self.source, self.convention = structure, source, convention
        self.marked = marked or {}
        part = convention.get("definitions_part") or {}
        self.definition_clause = part.get("clause")
        self.definition_heading = heading_pattern((part.get("headings") or []) + ROLES["definition_headings"])
        self.forms_stated = convention.get("forms_stated") or {}

    def reading(self, entry):
        """The reading of a form in this document: the document's own stated convention, else the plain one."""
        stated = self.forms_stated.get(entry["name"])
        if stated:
            return stated["reads_as"], f"the document's own words: \"{stated['words']}\" (page {stated['page']})"
        return entry["reads_as"], PLAIN

    def in_definitions_part(self, ancestors):
        for a in ancestors:
            if self.definition_clause and a["type"] == "clause" and (a["label"] == self.definition_clause or a["label"].startswith(self.definition_clause + ".")):
                return f"clause {self.definition_clause}, which the document names as its definitions"
            heading = heading_of(self.s, a)
            if heading and len(heading.split()) <= 8 and self.definition_heading.search(heading):
                return f"the part headed \"{heading}\""
        return None


# ---------------------------------------------------------------- provision

def provision_of(doc, node, text, spans, segments, ancestors, block, lead):
    s = doc.s
    forms, not_forms, doubts = [], [], []
    for a, b, entry in forms_in(text):
        at = location_of(spans, a, b)
        if not entry["reads_as"]:
            record = {"form": entry["name"], "kind": entry.get("kind", "not a provision form"), "at": at}
            not_forms.append(record)
            if entry.get("kind") == "a possible misprint":
                doubts.append(f"\"{' '.join(text[a:b].split())}\" may be a misprint ({entry['name']}); it is not corrected and not read as a form")
            continue
        readings, basis = doc.reading(entry)
        forms.append({"form": entry["name"], "words": " ".join(text[a:b].split()), "type": type_label(readings), "readings": readings, "at": at,
                      "a": a, "b": b, "basis": basis, "segment": segment_at(segments, a), "from": "own"})

    mood, opener = None, (0, 0)
    for name, pattern in IMPERATIVE.items():
        m = pattern.match(text)
        if m:
            mood = {"mood": "imperative", "negative": name == "do not", "at": location_of(spans, m.start(), m.end())}
            opener = (m.start(), m.end())

    # a hedge qualifies a form of its own part of the sentence; standing alone before a comma it qualifies the next
    # part with a form; with no form to qualify it marks usual practice (an imperative's opener, "Always use ...", is
    # the imperative, not a hedge)
    usual = []
    for pattern, hedge in HEDGES:
        for m in pattern.finditer(text):
            if opener[0] <= m.start() < opener[1]:
                continue
            seg = segment_at(segments, m.start())
            own = [f for f in forms if seg is not None and f["segment"] == seg]
            alone = seg is not None and not re.sub(r"[\W_]+", "", text[seg[1]:m.start()] + text[m.end():seg[2]])
            target = own or ([f for f in forms if f["a"] >= seg[2]][:1] if alone else [])
            if target:
                for f in target:
                    f.setdefault("qualified_by", []).append(hedge)
            else:
                usual.append({"form": hedge, "words": " ".join(text[m.start():m.end()].split()), "type": "usual practice", "readings": ["usual practice"],
                              "at": location_of(spans, m.start(), m.end()),
                              "basis": "a word of usual practice with no form to qualify (classification-policy.json, hedges)", "from": "own"})

    # an entry of the part a document names as its definitions: its first sentence holds the term and its meaning
    # (a later sentence of the entry, or text a misread number left inside it, is not a definition by place alone)
    definition = None
    where = doc.in_definitions_part(ancestors)
    first_paragraph = next((c for c in block["children"] if s.nodes[c]["type"] == "paragraph"), None)
    first_sentence = (s.nodes[node["parent"]]["id"] == first_paragraph and
                      next((c for c in s.nodes[node["parent"]]["children"] if s.nodes[c]["type"] == "sentence"), None) == node["id"])
    if where and block["attrs"].get("begins_with_term") and first_sentence:
        definition = {"type": "definition", "by": f"an entry of {where}, beginning with its term \"{block['attrs']['begins_with_term']}\""}

    # the forms of the list's lead-in that oblige, advise or permit reach the item's first sentence (the item completes
    # the lead-in's sentence: "Every room to be used as a kitchen shall have ... c. At least a window ..."); a later
    # sentence of the item stands on its own words, a question or an exercise asks and takes nothing, and a lead-in's
    # definition defines the lead-in's term, not the item
    inherited = []
    paragraph = s.nodes[node["parent"]]
    first_of_item = (paragraph["parent"] == block["id"] and
                     next((c for c in block["children"] if s.nodes[c]["type"] == "paragraph"), None) == paragraph["id"] and
                     next((c for c in paragraph["children"] if s.nodes[c]["type"] == "sentence"), None) == node["id"])
    flat = " ".join(text.split())
    asks = flat.rstrip(" \"”’)]").endswith("?") or bool(BLANK.search(flat))
    if block["type"] == "item" and lead is not None and first_of_item and not asks:
        lead_text, lead_spans = unit_text(s, lead)
        for a, b, entry in forms_in(lead_text):
            readings, basis = doc.reading(entry)
            if set(readings) & DEGREE:
                inherited.append({"form": entry["name"], "words": " ".join(lead_text[a:b].split()), "type": type_label(readings), "readings": readings,
                                  "at": location_of(lead_spans, a, b),
                                  "basis": basis, "from": f"the lead-in of its list ({lead['id']})"})

    all_forms = forms + usual + inherited
    types = sorted({f["type"] for f in all_forms})
    if definition:
        types = sorted(set(types) | {"definition"})
    if mood and not any(set(f["readings"]) & DEGREE for f in all_forms):
        types = sorted(set(types) | {"instruction"})
    if not types:
        types = ["statement"]
    ambiguous = [{"form": f["form"], "readings": f["readings"], "at": f["at"], "why": "the words alone do not settle which; the document states no convention that does"}
                 for f in forms + inherited if len(f["readings"]) > 1]
    for f in forms:
        f.pop("a"), f.pop("b")
        f["segment"] = f["segment"][0] if f["segment"] else None
    record = {"types": types, "several": len(types) > 1, "forms": forms + usual, "from_the_lead_in": inherited,
              "ambiguous": ambiguous, "not_forms": not_forms, "doubts": doubts}
    if definition:
        record["definition"] = definition
    if mood:
        record["mood"] = mood
    if len(types) > 1:
        record["several_why"] = "several forms in one sentence: which governs which claim is decided at the attachment stage, or stays open; no form outranks another"
    return record


def segment_at(segments, position):
    for seg in segments:
        if seg[1] <= position < seg[2]:
            return seg
    return None


def segments_of(s, node, spans):
    out = []
    for c in node["children"]:
        n = s.nodes[c]
        if n["type"] == "segment" and n["locations"]:
            page, start, end = n["locations"][0]
            a = offset_in(spans, page, start)
            b = offset_in(spans, n["locations"][-1][0], n["locations"][-1][2])
            if a is not None and b is not None:
                out.append((n["id"], a, b, n["attrs"].get("cue", "")))
    return out


# ---------------------------------------------------------------- role

def roles_of(doc, node, text, spans, segments, ancestors, block, paragraph, lead):
    s = doc.s
    roles = []

    def add(role, by, **more):
        if not any(r["role"] == role for r in roles):
            roles.append({"role": role, "by": by, **more})

    kinds = {"note": "note", "proviso": "proviso", "footnote": "footnote", "item": "list item", "caption": "caption"}
    add(kinds.get(block["type"], "main text"), f"the structure tree: it stands in a {block['type']} ({block['id']})")
    for a in ancestors:
        if a["type"] in ("note", "proviso", "footnote"):
            add(kinds[a["type"]], f"the structure tree: it stands inside a {a['type']} ({a['id']})")
    if paragraph["attrs"].get("role") == "lead-in":
        add("lead-in", "the structure tree: its paragraph opens the list after it")
    if paragraph["attrs"].get("follows_item"):
        add("follows a list item", f"the structure tree: its paragraph follows the item {paragraph['attrs']['follows_item']}")
    for a in ancestors:
        heading = heading_of(s, a)
        if heading and len(heading.split()) <= 8 and EXAMPLE_HEADING.search(heading):
            add("example", f"it stands under the heading \"{heading}\"")
    # a document's own marks of a role come first (a document-specific drafting convention); the plain openers apply
    # where the document has none for this unit
    own_mark = False
    for marker in doc.convention.get("role_markers") or []:
        if re.search(marker["pattern"], text):
            add(marker["role"], f"the document's own mark: {marker['basis']}")
            own_mark = True
    if EXAMPLE_OPENER.match(text) and not own_mark:
        add("example", "its own opening words")
    if EXPLANATION_OPENER.match(text) and not own_mark:
        add("explanation", "its own opening words")
    if lead is not None:
        lead_text, _ = unit_text(s, lead)
        if EXPLANATION_OPENER.match(lead_text):
            add("explanation", f"the lead-in of its list opens with an explanation ({lead['id']})")
        if EXAMPLE_OPENER.match(lead_text):
            add("example", f"the lead-in of its list opens with an example ({lead['id']})")
    flat = " ".join(text.split())
    if flat.rstrip(" \"”’)]").endswith("?"):
        add("question", "it ends with a question mark")
    elif BLANK.search(flat):
        add("question", "it holds a blank for the reader to fill (an exercise)")
    if any(p.search(text) for p in REMARKS):
        add("remark on the standing of other text", "its words say other text is indicative or illustrative only; which text is the attachment stage's question")
    if any(p.search(text) for p in OPINION):
        add("the author's own view", "the author speaks of their own view in the first person")
    if CROSS_REFERENCE.match(flat):
        add("cross-reference", "it only points at another part of the document")
    report = REPORT.search(flat)
    if report:
        named = re.match(ROLES["named_document"], report.group(0))
        add("report of another document's provision", "it says what another named document provides", document=named.group(0).strip() if named else "")
    lists = []
    for pattern, marker in LIST_MARKERS:
        for m in pattern.finditer(text):
            seg = segment_at(segments, m.start())
            lists.append({"marker": marker.get("name") or marker["words"].replace("\\", ""), "kind": marker["kind"], "at": location_of(spans, m.start(), m.end()),
                          "segment": seg[0] if seg else None})
    return roles, lists


# ---------------------------------------------------------------- legal status

def marked_share(doc, node):
    """How much of the unit stands inside each part its document's convention marks: {part index: share}."""
    total, inside = 0, {}
    for page, start, end in node["locations"]:
        ranges = doc.marked.get(page, [])
        text = doc.s.page_text[page]
        for k in range(start, end):
            if text[k].isspace():
                continue
            total += 1
            for a, b, part in ranges:
                if a <= k < b:
                    inside[part] = inside.get(part, 0) + 1
                    break
    return {part: n / total for part, n in inside.items()} if total else {}


def legal_status_of(doc, node, provision, roles):
    src, conv = doc.source, doc.convention
    default = conv["default_part"]
    part = {"status": default["status"], "kind": default["kind"], "basis": default["basis"]}
    partly = None
    for index, share in sorted(marked_share(doc, node).items(), key=lambda x: -x[1]):
        marked = conv["marked_parts"][index]
        if share >= 0.9:
            part = {"status": marked["status"], "kind": marked["kind"], "basis": marked["basis"]}
        elif share > 0.1:
            partly = {"status": marked["status"], "kind": marked["kind"], "share": round(share, 2)}
        break
    status = {"standing": src["standing"], "issuer": src.get("publisher", ""), "country": src.get("country", ""), "region": src.get("region", ""),
              "year": src.get("year"), "edition": src.get("status", ""), "part": part}
    if partly:
        status["partly_in"] = partly
    decided = conv.get("interpretation_by")
    if decided:
        status["interpretation_by"] = decided
    types, names = set(provision["types"]), {r["role"] for r in roles}
    unresolved = []
    for rule in POLICY["unresolved"]:
        w = rule["when"]
        if "part_kind" in w and part["kind"] not in w["part_kind"]:
            continue
        if "types_any" in w and not types & set(w["types_any"]):
            continue
        if "types_only" in w and types != set(w["types_only"]):
            continue
        if "roles_any" in w and not names & set(w["roles_any"]):
            continue
        if "roles_none" in w and names & set(w["roles_none"]):
            continue
        if w.get("ambiguous") and not provision["ambiguous"]:
            continue
        if w.get("partly_marked") and not partly:
            continue
        wanted = set(w.get("types_any", [])) or None
        forms = sorted({f["words"].lower() for f in provision["forms"] + provision["from_the_lead_in"]
                        if (wanted is None or f["type"] in wanted) and (not w.get("ambiguous") or len(f["readings"]) > 1)})
        role = next((r["role"] for r in roles if r["role"] in w.get("roles_any", [])), "")
        document = next((r.get("document", "") for r in roles if r["role"] == "report of another document's provision"), "")
        question = rule["question"].format(forms=", ".join(f"\"{f}\"" for f in forms), role=role, document=document or "another document",
                                           marked_status=(partly or {}).get("status", ""))
        entry = {"question": question}
        if decided and part["kind"] in ("binding", "model"):
            entry["decided_by"] = f"{decided['who']} (the document's own words, page {', '.join(str(p) for p in decided['pages'])})"
        unresolved.append(entry)
    status["unresolved"] = unresolved
    return status


# ---------------------------------------------------------------- one document

def classify(structure, source, convention, marked=None, pages=None):
    """Every sentence unit of a tree, classified (only those standing on the given pages, when pages are given)."""
    doc = Document(structure, source, convention, marked)
    s = structure
    sentences, counts = [], {}
    for node in s.data["nodes"]:
        if node["type"] in NOT_CLASSIFIED_HERE:
            counts[node["type"]] = counts.get(node["type"], 0) + 1
        if node["type"] != "sentence" or not node["locations"]:
            continue
        if pages and not any(loc[0] in pages for loc in node["locations"]):
            continue
        ancestors = s.ancestors(node["id"])
        paragraph = ancestors[0]
        block = next(a for a in ancestors if a["type"] in BLOCKS)
        lead = lead_in_of(s, block) if block["type"] == "item" else None
        text, spans = unit_text(s, node)
        segments = segments_of(s, node, spans)
        provision = provision_of(doc, node, text, spans, segments, ancestors, block, lead)
        roles, lists = roles_of(doc, node, text, spans, segments, ancestors, block, paragraph, lead)
        legal = legal_status_of(doc, node, provision, roles)
        sentences.append({"id": node["id"], "locations": node["locations"], "block": block["id"],
                          "provision": provision, "role": {"roles": roles, "lists_inside": lists}, "legal_status": legal})
    return {"sentences": sentences, "units_not_classified_here": counts}


def summary_of(sentences):
    out = {"sentences": len(sentences), "types": {}, "several_types": 0, "ambiguous": 0, "statement_only": 0, "roles": {},
           "part_kinds": {}, "with_unresolved_questions": 0, "unresolved_questions": {}, "with_doubts": 0}
    for r in sentences:
        p = r["provision"]
        for t in p["types"]:
            out["types"][t] = out["types"].get(t, 0) + 1
        out["several_types"] += p["several"]
        out["ambiguous"] += bool(p["ambiguous"])
        out["statement_only"] += p["types"] == ["statement"]
        out["with_doubts"] += bool(p["doubts"])
        for role in r["role"]["roles"]:
            out["roles"][role["role"]] = out["roles"].get(role["role"], 0) + 1
        kind = r["legal_status"]["part"]["kind"]
        out["part_kinds"][kind] = out["part_kinds"].get(kind, 0) + 1
        if r["legal_status"]["unresolved"]:
            out["with_unresolved_questions"] += 1
        for q in r["legal_status"]["unresolved"]:
            key = q["question"][:60]
            out["unresolved_questions"][key] = out["unresolved_questions"].get(key, 0) + 1
    return out


# ---------------------------------------------------------------- the parts a convention marks in a PDF

def is_green(fill, margin=0.02):
    r, g, b = fill[:3]
    return g > r + margin and g > b + margin


def touches_edge(rect, page):
    return rect.x0 <= 1 or rect.y0 <= 1 or rect.x1 >= page.rect.width - 1 or rect.y1 >= page.rect.height - 1


def overlap(a0, a1, b0, b1):
    return max(0.0, min(a1, b1) - max(a0, b0))


def marked_boxes(page, rule):
    """The boxes of one page that a convention marks: light boxes of the named colour that are headed by one of the
    named words (their own first word, or a dark bar of that colour just above them), and the boxes touching those.
    Boxes at the page's edge (page bands) and inside them are not boxes of the text."""
    gap = rule.get("touching_within", 3.0)
    light, dark, edge = [], [], []
    for d in page.get_drawings():
        fill, r = d.get("fill"), d["rect"]
        if not fill or len(fill) < 3 or rule["colour"] != "green" or not is_green(fill):
            continue
        if touches_edge(r, page):
            edge.append(r)
        elif min(fill[:3]) >= rule["light_at_least"]:
            light.append(r)
        elif max(fill[:3]) < rule["dark_below"]:
            dark.append(r)
    light = [r for r in light if not any(e.contains(r) for e in edge)]
    words = set(rule["headed_by_words"])

    def first_word(r):
        t = page.get_text("text", clip=r).split()
        return t[0] if t else ""

    bars = [b for b in dark if " ".join(page.get_text("text", clip=b).split()) in words]

    def under(r, bar):
        wide = overlap(r.x0, r.x1, bar.x0, bar.x1) >= 0.5 * min(r.width, bar.width)
        return wide and (abs(r.y0 - bar.y1) <= gap or bar.y0 - 1 <= r.y0 <= bar.y1 + gap)

    def touching(a, b):
        if a.intersects(b):
            return True
        vertical = (abs(a.y1 - b.y0) <= gap or abs(b.y1 - a.y0) <= gap) and overlap(a.x0, a.x1, b.x0, b.x1) > 0
        sideways = (abs(a.x1 - b.x0) <= gap or abs(b.x1 - a.x0) <= gap) and overlap(a.y0, a.y1, b.y0, b.y1) > 0
        return vertical or sideways

    chosen = [r for r in light if first_word(r) in words or any(under(r, b) for b in bars)]
    grown = True
    while grown:
        grown = False
        for r in light:
            if r not in chosen and any(touching(r, c) for c in chosen):
                chosen.append(r)
                grown = True
    return chosen


def words_inside(page, text, boxes, facts):
    """The character ranges of the page's text whose words stand inside the boxes. The page's words are found in its
    stored text in order (both come from the same PDF text, so they agree); a word not found is counted, not guessed."""
    ranges, cursor = [], 0
    for x0, y0, x1, y1, word, *_ in page.get_text("words"):
        at = text.find(word, cursor)
        if at == -1 or at - cursor > 200:
            facts["words_not_aligned"] += 1
            continue
        cursor = at + len(word)
        cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
        if any(b.x0 <= cx <= b.x1 and b.y0 <= cy <= b.y1 for b in boxes):
            if ranges and not text[ranges[-1][1]:at].strip():
                ranges[-1][1] = at + len(word)
            else:
                ranges.append([at, at + len(word)])
    return ranges


def marked_parts_in_pdf(path, convention, pages):
    """{page: [(start, end, part index)]} for the parts a convention marks by filled boxes, and what was found."""
    rules = [(k, p["found_by"]["filled_box"]) for k, p in enumerate(convention.get("marked_parts") or []) if "filled_box" in p.get("found_by", {})]
    facts = {"pages_with_marked_parts": 0, "characters_marked": 0, "words_not_aligned": 0, "pages_not_compared": []}
    if not rules:
        return {}, facts
    sys.path.insert(0, str(ROOT.parent / ".tools" / "pymupdf"))   # the PDF library on this machine (as extract_text.py reads)
    import pymupdf  # noqa: E402
    stored = {p["page"]: p for p in pages}
    marked = {}
    with pymupdf.open(path) as pdf:
        for page in pdf:
            number = page.number + 1
            p = stored.get(number)
            if not p or p.get("read_by", OWN_TEXT) != OWN_TEXT:
                continue
            if page.get_text("text") != p["text"]:
                facts["pages_not_compared"].append(number)
                continue
            for index, rule in rules:
                boxes = marked_boxes(page, rule)
                if boxes:
                    for a, b in words_inside(page, p["text"], boxes, facts):
                        marked.setdefault(number, []).append((a, b, index))
    facts["pages_with_marked_parts"] = len(marked)
    facts["characters_marked"] = sum(b - a for ranges in marked.values() for a, b, _ in ranges)
    return marked, facts


# ---------------------------------------------------------------- the collection

def conventions():
    data = json.loads(CONVENTIONS_FILE.read_text(encoding="utf-8"))
    by_source = {}
    for entry in data["conventions"]:
        for sid in entry["documents"]:
            if sid in by_source:
                raise ValueError(f"{sid} has two drafting-convention entries")
            by_source[sid] = entry
    return by_source


def sources():
    return {s["id"]: s for s in json.loads(MANIFEST_FILE.read_text(encoding="utf-8"))["sources"]}


def classify_document(sid, pages=None):
    """One document from its built tree (builds/knowledge/document-structure), its manifest record and convention."""
    structure = document_structure.load(sid)
    convention = conventions()[sid]
    text_pages, _ = document_structure.load_pages(sid)
    marked, facts = {}, None
    if convention.get("marked_parts"):
        path = ROOT / document_records.fetched_documents(ROOT)[sid]["file"]
        wanted = [p for p in text_pages if not pages or p["page"] in pages]
        marked, facts = marked_parts_in_pdf(path, convention, wanted)
    result = classify(structure, sources()[sid], convention, marked, pages)
    result["marked_parts_found"] = facts
    return structure, result


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    only = re.compile(a.only) if a.only else None
    known = sources()
    by_source = conventions()
    missing = sorted(set(known) - set(by_source))
    if missing:
        raise SystemExit(f"no drafting-convention entry for: {missing}")
    OUT.mkdir(parents=True, exist_ok=True)
    for sid in sorted(known):
        if only and not only.search(sid):
            continue
        if not (document_structure.OUT / f"{sid}.structure.json").exists():
            print(f"{sid}: no structure tree built; not classified")
            continue
        _, result = classify_document(sid)
        record = {"schema": SCHEMA, "source": sid, "made": datetime.now().isoformat(timespec="seconds"),
                  "structure_sha256": sha(document_structure.OUT / f"{sid}.structure.json"), "policy_sha256": sha(POLICY_FILE),
                  "conventions_sha256": sha(CONVENTIONS_FILE), "summary": summary_of(result["sentences"]),
                  "units_not_classified_here": result["units_not_classified_here"], "marked_parts_found": result["marked_parts_found"],
                  "sentences": result["sentences"]}
        (OUT / f"{sid}.classification.json").write_text(json.dumps(record, ensure_ascii=False), encoding="utf-8")
        sm = record["summary"]
        marks = record["marked_parts_found"]
        print(f"{sid}: {sm['sentences']} sentences; types {dict(sorted(sm['types'].items()))}; several {sm['several_types']}; ambiguous {sm['ambiguous']}; "
              f"with open legal questions {sm['with_unresolved_questions']}; parts {sm['part_kinds']}"
              + (f"; marked parts on {marks['pages_with_marked_parts']} pages ({marks['characters_marked']} characters, {marks['words_not_aligned']} words not aligned, pages not compared {marks['pages_not_compared'][:5]})" if marks else ""),
              flush=True)


if __name__ == "__main__":
    main()
