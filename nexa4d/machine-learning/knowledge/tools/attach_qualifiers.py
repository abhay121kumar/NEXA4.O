# NEXA knowledge from documents, correction stage 3 (2026-11-16): evidence attachment, without a model.
#
# Written at the owner's Requirement 13, decision 2 ("Implement structural scope, qualifier roles and explicit
# qualifier-to-claim relationships. A qualifier can apply to another qualifier. Cue words alone must not establish
# semantic attachment. Ambiguous relationships remain uncertain."), and the owner's stage-3 instruction of the evening:
# every qualifier keeps its source span, structural unit, role, target and attachment status; it may qualify a claim or
# another qualifier, with several targets where the source requires them; its role and target come from its grammatical
# and structural place, never from its cue word alone; conditions, exceptions, restrictions, purposes, explanations and
# the rest stay distinct; a negation stays with the exact words it negates; an ambiguous relation stays uncertain; every
# accepted relation has its evidence and a valid target; nothing derived is added.
#
# For every sentence unit of a document's structure tree (stage 1), with the forms of stage 2:
#   1. Prose or not: table-like runs, drawing and caption text, recognition fragments and units that may hold several
#      sentences stay visible with the reason, and are not analysed as claims.
#   2. Qualifiers inside the sentence: parentheses (exact spans); cue words of the policy, each kept only where its
#      grammatical test passes ("where" after a noun narrows the noun, after a comma it is a condition; an exclusion is
#      a definitional limit in a definition, an exception after a comma, a restriction joined to the words before it);
#      the extent of each from what it takes (a clause, a phrase, a relative clause) and the sentence's own punctuation.
#   3. Claims: what is left is the sentence's claim material; it is split into claims only where the sentence's own
#      grammar joins two clauses that each have a form (";", "and"/"but"/"so" before a clause, a sentence break that
#      stage 1 did not cut after "etc.").
#   4. Targets: a qualifier inside another qualifies it; a phrase-level qualifier qualifies the words it follows; a
#      clause-level one qualifies the claim of its own part of the sentence, and stays uncertain, with every candidate,
#      where the sentence's structure allows more than one.
#   5. Across units: a proviso, a note, a footnote, an explanation and a sentence that opens "However", "Provided that"
#      or "This does not apply" qualify only claims inside their structural scope (the block they stand in, before
#      them, before any new clause, item or heading); several candidates leave them uncertain. A "However" sentence that
#      states its own obligation is a separate claim, not a qualification.
#   6. Negations: each negating word with the exact words it negates and the claim or qualifier it stands in.
# Nothing here asks a model, names a document or a building part, or changes stage 1 or stage 2; nothing reads its
# output yet. Usage: python attach_qualifiers.py [--only <pattern>]  (writes builds/knowledge/attachment/<id>.attachment.json)
import argparse
import hashlib
import json
import re
import sys
from datetime import datetime
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import classify_units as cu  # noqa: E402  (stage 2: forms, readings, the document's conventions)
import document_structure as ds  # noqa: E402  (stage 1: the structure tree)

ROOT = HERE.parents[2]
POLICY_FILE = HERE / "attachment-policy.json"
OUT = ROOT / "builds" / "knowledge" / "attachment"
SCHEMA = "nexa.qualifier-attachment.v1"
POLICY = json.loads(POLICY_FILE.read_text(encoding="utf-8"))
DEGREE = cu.DEGREE
WW = POLICY["where_when"]
SUBJECTS = set(POLICY["subject_openers"])
SYMMETRIC, ASYMMETRIC = set(POLICY["coordinators"]["symmetric"]), set(POLICY["coordinators"]["asymmetric"])
COORDINATORS = SYMMETRIC | ASYMMETRIC
CUES = [(cu.phrase(c["words"]), c, k) for k, c in enumerate(POLICY["cues"])]
OPENERS = {name: re.compile(p, re.I if name == "note" else 0) for name, p in POLICY["sentence_openers"].items()}
NEGATOR = re.compile(POLICY["negators"], re.I)
NOT_NEGATIONS = [re.compile(r"(?<![A-Za-z])" + p, re.I) for p in POLICY["not_negations"]]
BOUND_NEGATION = re.compile(POLICY["bound_negations"], re.I)
DEPENDENCY_WORDS = re.compile(POLICY["dependency_words"])
RELAXATION = re.compile(r"(?<![A-Za-z])(?:" + "|".join(POLICY["relaxation_words"]) + r")(?![A-Za-z])", re.I)
SENTENCE_BREAK = re.compile(r"(?<![A-Za-z])(?:" + "|".join(POLICY["abbreviations_that_can_end_a_sentence"]) + r")\.\s+(?=[A-Z][a-z])")
NRP = POLICY["not_reliable_prose"]
SPACED_LETTERS = re.compile(NRP["spaced_letters"])
MEASUREMENT = re.compile(NRP["measurement"], re.I)
CAPTION_START = re.compile(NRP["caption_start"])
PHRASE_LEVEL = {"illustration", "inclusion", "enumeration", "restatement", "detail", "dependency", "selector", "modifier",
                "restriction", "definitional limit"}
LIST_ROLES = {"illustration", "inclusion", "enumeration", "dependency", "condition", "exception", "restriction", "definitional limit",
              "scope", "modifier"}
SHORT_CONTINUATION = {"illustration", "inclusion", "enumeration", "dependency"}   # only lists of names go on over short parts
NOT_BEFORE_A_NEW_SUBJECT = set(POLICY["words_after_which_a_determiner_does_not_open_a_subject"])
TAKES_AN_OBJECT = {"for", "of", "to", "than", "as", "in", "with", "by", "from", "on", "at", "under", "per", "including", "excluding",
                   "except", "notwithstanding", "regardless", "irrespective", "despite"}
INNER_CAPTION = re.compile(NRP["caption_inside"])
OBLIGING = {"requirement", "prohibition", "recommendation", "recommendation against"}
RELEASE = set(POLICY["release_types"])
PUNCT_BREAK = re.compile(r"[,;:(\[]")


# ---------------------------------------------------------------- words around a place

def word_before(text, a):
    """The word just before position a, and the non-space characters between that word and a."""
    m = re.search(r"([A-Za-z][A-Za-z'’\-]*)([^A-Za-z]*)$", text[:a])
    if not m:
        return "", text[:a].strip()
    return m.group(1), m.group(2).strip()


def word_after(text, b):
    m = re.match(r"[^A-Za-z]*([A-Za-z][A-Za-z'’\-]*)", text[b:])
    return m.group(1) if m else ""


def parentheticals(text):
    """Every balanced pair of brackets, outermost and inner, as (start, end); list labels ("(a)", "(iv)", "(1)") and
    plural marks ("(s)") are no parentheses of meaning."""
    out, stack = [], []
    for k, ch in enumerate(text):
        if ch in "([":
            stack.append(k)
        elif ch in ")]" and stack:
            a = stack.pop()
            inner = text[a + 1:k].strip()
            unit = a > 0 and (text[a - 1] == "/" or text[a - 1].isdigit())       # "3m3/(h·m2)": part of a unit
            label = re.fullmatch(r"[ivxlc]{1,5}|\d{1,3}[A-Za-z]{0,2}|[A-Za-z]{1,2}\d{0,2}", inner)   # "(a)", "(iv)", "(2B)": labels
            if len(inner) > 1 and not unit and not label:
                out.append((a, k + 1))
    return sorted(out)


def inside(a, b, span):
    return span[0] <= a and b <= span[1]


# ---------------------------------------------------------------- one sentence

class Sentence:
    """The analysis of one sentence unit: its prose status, qualifiers, claims and negations."""

    def __init__(self, doc, node, ancestors, block, lead_record, page_facts):
        self.doc, self.node, self.block = doc, node, block
        s = doc.s
        self.text, self.spans = cu.unit_text(s, node)
        self.flat = " ".join(self.text.split())
        self.segs = [(sid, a, b) for sid, a, b, _ in cu.segments_of(s, node, self.spans)] or [(None, 0, len(self.text))]
        self.forms = []      # (a, b, entry, readings, basis) of every form that has a reading
        self.not_forms = []
        for a, b, entry in cu.forms_in(self.text):
            if entry["reads_as"]:
                readings, basis = doc.reading(entry)
                self.forms.append((a, b, entry, readings, basis))
            else:
                self.not_forms.append((a, b, entry))
        # a caption inside the sentence means it runs into a table or a drawing: only the words before it are prose
        inner = [m.start() for m in INNER_CAPTION.finditer(self.text) if m.start() > 0 and self.text[:m.start()].strip()]
        self.limit = inner[0] if inner else len(self.text)
        self.forms = [f for f in self.forms if f[0] < self.limit]
        self.degree_forms = [(a, b) for a, b, _, readings, _ in self.forms if set(readings) & DEGREE]
        self.opener = self.find_opener()
        self.qualifiers, self.claims, self.negations = [], [], []
        self.ancestors, self.lead_record = ancestors, lead_record
        self.prose, self.why_not = self.reliable(page_facts)
        if self.prose:
            self.find_qualifiers()
            self.find_claims()
            self.find_targets()
            self.find_negations()

    # -- 1. prose or not
    def reliable(self, page_facts):
        words = re.findall(r"[A-Za-z]{2,}", self.flat)
        tokens = self.flat.split()
        numbers = [t for t in tokens if re.search(r"\d", t)]
        for page, _, _ in self.node["locations"]:
            facts = page_facts.get(page) or {}
            if facts.get("read_by") == "character recognition" and (facts.get("confidence") or 0) < NRP["least_recognition_confidence_of_a_page"]:
                return False, f"read by character recognition from a page whose words average {facts.get('confidence')} (under {NRP['least_recognition_confidence_of_a_page']})"
        completes_a_lead_in = bool(self.lead_record and self.lead_record.get("claims")) and self.is_first_of_item()
        if len(words) < NRP["least_words"] and not completes_a_lead_in:
            return False, f"a fragment of {len(words)} word(s), not a sentence"
        if tokens and len(numbers) / len(tokens) > NRP["most_share_of_numbers"]:
            return False, "a run of values (table-like): read by the table stage"
        if SPACED_LETTERS.search(self.flat):
            return False, "page decoration (spaced letters) stands in its text"
        if CAPTION_START.match(self.flat):
            return False, "the text of a drawing or a table, opening with its caption"
        measures = MEASUREMENT.findall(self.flat)
        if len(measures) >= NRP["least_measurements_of_labels"] and not self.degree_forms:
            return False, f"labels of a drawing or a table: {len(measures)} measurements and no form"
        if len(self.flat) > NRP["most_characters"]:
            return False, f"possibly several sentences: {len(self.flat)} characters that the structure did not cut"
        if not self.forms and len(tokens) <= 8 and not re.search(r"[.?!:;]\W*$", self.flat):
            return False, "heading-like: short, without a form or an end mark"
        letters = re.findall(r"[A-Za-z]", self.flat)
        if len(tokens) >= 5 and letters and sum(ch.isupper() for ch in letters) / len(letters) > NRP["most_share_of_capitals"]:
            return False, "heading or form text: mostly capital letters"
        return True, None

    def find_opener(self):
        for name in ("proviso", "however", "note", "explanation", "release"):
            m = OPENERS[name].match(self.text)
            if m:
                end = m.end()
                if name == "release":      # its words are its own claim: nothing is set aside
                    return {"kind": name, "a": m.start(), "b": m.start(), "further": False}
                end += re.match(r"[\s,:;.\-–—]*", self.text[end:]).end()
                return {"kind": name, "a": m.start(), "b": end, "further": bool(OPENERS["further_proviso"].match(self.text))}
        return None

    # -- 2. qualifiers inside the sentence
    def clause_start(self, a):
        before = self.text[:a]
        if not before.strip():
            return True
        if self.opener and self.opener["b"] and not self.text[self.opener["b"]:a].strip():
            return True
        stripped = before.rstrip()
        if stripped.endswith((";", ":")):
            return True
        if any(m.end() == a for m in SENTENCE_BREAK.finditer(self.text)):
            return True
        word, punct = word_before(self.text, a)
        return word.lower() in COORDINATORS and not punct

    def segment_at(self, a):
        for seg in self.segs:
            if seg[1] <= a < seg[2]:
                return seg
        return self.segs[-1]

    def degree_inside(self, a, b):
        return [fa for fa, fb in self.degree_forms if a <= fa < b]

    def forms_inside(self, a, b):
        """Every form with a reading that starts between a and b (a claim's form of any type, not only one of degree:
        "shall be applicable", "can grow" also open a claim)."""
        return [fa for fa, _, _, _, _ in self.forms if a <= fa < b]

    def cue_hits(self):
        found = []
        for pattern, entry, order in CUES:
            for m in pattern.finditer(self.text):
                found.append((m.start(), -(m.end() - m.start()), order, m.end(), entry))
        found.sort(key=lambda f: f[:3])
        kept, end = [], -1
        for a, _, _, b, entry in found:
            if a < end:
                continue
            if self.opener and self.opener["a"] <= a < max(self.opener["b"], self.opener["a"] + 1) and self.opener["kind"] != "release":
                continue
            word, punct = word_before(self.text, a)
            after = word_after(self.text, b)
            words = " ".join(self.text[a:b].lower().split())
            if entry.get("not_after") and word.lower() in entry["not_after"] and not punct:
                continue
            following = " ".join(self.text[b:b + 40].split()).lower()
            if entry.get("except_followed_by") and any(following == w or following.startswith((w + " ", w + ",")) for w in entry["except_followed_by"]):
                continue
            if entry.get("except_followed_by_digit") and re.match(r"\s*\d", self.text[b:]):
                continue
            if entry.get("position") == "clause start" and not self.clause_start(a):
                continue
            if words in entry.get("after_punctuation_only", []) and not PUNCT_BREAK.search(punct or " "):
                continue
            if any(fa <= a < fb for fa, fb, *_ in self.forms):
                continue        # a cue word inside a form ("shall be provided") is part of the form
            kept.append((a, b, entry))
            end = b
        return kept

    def decide_role(self, a, b, entry):
        """The role of a cue by its grammatical place, with the evidence."""
        word, punct = word_before(self.text, a)
        role = entry["role"]
        if role == "where-when":
            low = word.lower()
            if self.text[a:b].lower() == "when" and low not in WW["nouns_of_time"]:
                return "condition", f"\"when\" opens a clause of time or circumstance (not after a noun of time): a condition"
            if self.text[a:b].lower() == "when":
                return "modifier", f"\"when\" follows the noun of time \"{word}\": it narrows that word"
            if word_after(self.text, b).lower() in WW["pronouns_after_a_conditional_where"]:
                return "condition", f"\"where {word_after(self.text, b)}\": a pronoun is its subject, so it sets a condition"
            if word and word[0].isupper() and "," in punct and low not in WW["words_before_a_condition"]:
                return "modifier", f"\"where\" follows the name \"{word}\" and a comma: it describes that place"
            if not word or PUNCT_BREAK.search(punct) or low in WW["words_before_a_condition"] or (len(low) > 4 and low.endswith("ed")) or low.endswith("ly"):
                return "condition", f"\"{self.text[a:b]}\" opens a clause after {'the start' if not word else repr(word + punct)}: a condition"
            if low in WW["nouns_of_circumstance"]:
                return "condition", f"\"{self.text[a:b]}\" follows the noun of circumstance \"{word}\": a condition"
            return "modifier", f"\"{self.text[a:b]}\" follows the word \"{word}\" with no break: it narrows that word"
        if role == "condition" and self.text[a:b].lower() == "for" and (re.match(r"\s+[A-Za-z]+ing\b", self.text[b:])
                                                                      or re.match(r"\s+(?:the\s+)?(?:" + "|".join(POLICY["for_purpose_nouns"]) + r")\b", self.text[b:], re.I)):
            return "purpose", f"\"For {word_after(self.text, b)}\" names what the claim is for: a purpose"
        if role == "exclusion":
            nxt = word_after(self.text, b).lower()
            if self.is_definition():
                return "definitional limit", f"\"{self.text[a:b]}\" inside a definition"
            if self.text[a:b].lower() == "except" and nxt in POLICY["exclusion"]["prepositions_after_except"]:
                return "exception", f"\"except {nxt}\" names a case where the claim does not apply"
            if not word or PUNCT_BREAK.search(punct):
                return "exception", f"\"{self.text[a:b]}\" stands after {'the start' if not word else 'a break'}: an exception"
            return "restriction", f"\"{self.text[a:b]}\" is joined to \"{word}\": it restricts the words before it"
        return role, f"\"{' '.join(self.text[a:b].split())}\" ({entry['takes']}) at its place"

    def is_definition(self):
        if any("definition" in readings for _, _, _, readings, _ in self.forms):
            return True
        where = self.doc.in_definitions_part(self.ancestors)
        return bool(where and self.block["attrs"].get("begins_with_term"))

    def extent(self, a, b, entry, parens):
        seg = self.segment_at(a)
        end = seg[2]
        enclosing = [p for p in parens if p[0] < a < p[1] - 1]
        if enclosing:
            end = min(end, min(p[1] for p in enclosing) - 1)
        breaks = [m.start() + 1 for m in SENTENCE_BREAK.finditer(self.text) if m.start() >= a]   # no qualifier crosses a sentence break
        if breaks:
            end = min(end, breaks[0])
        dash = re.search(r"\s[–—]\s", self.text[b:end])            # a spaced dash ends a phrase or a clause
        if dash:
            end = b + dash.start()
        resumes = re.search(r",?\s+but\s+(?:shall|should|must|may|can|will)\b", self.text[b:end])
        if resumes and entry["takes"] != "phrase":                 # "..., that is away from the room but shall not obstruct ..."
            end = b + resumes.start()
        k = self.segs.index(seg)
        how = "to the end of its part of the sentence"
        if entry["takes"] == "phrase" and self.forms_inside(b, end):
            # the phrase ends before a new noun phrase that opens the claim's subject without a comma ("In case of
            # high-rise buildings | the exterior open space ... shall be kept"); a determiner after a verb in -ing is
            # its object ("For ventilating the spaces"). Otherwise it ends at the claim's form, and where exactly is
            # not known
            for m in re.finditer(r"(?<![A-Za-z])([A-Za-z]+)(?![A-Za-z])", self.text[b:end]):
                word = m.group(1).lower()
                prev = word_before(self.text, b + m.start())[0].lower()
                if word in SUBJECTS and prev and prev not in NOT_BEFORE_A_NEW_SUBJECT and not prev.endswith("ing") and m.start() > 0:
                    return a, b + m.start(), "to where a new noun phrase opens the claim's subject"
            return a, min(self.forms_inside(b, end)), "not known: no comma or new noun phrase marks its end; cut before the claim's form"
        last_word = (re.findall(r"[A-Za-z]+", self.text[a:b]) or [""])[-1].lower()
        if not re.search(r"[A-Za-z0-9]", self.text[b:end]) and k + 1 < len(self.segs) and last_word in TAKES_AN_OBJECT:
            k += 1          # "For | other than low risk buildings": the phrase's words are in the next part
            end = self.segs[k][2]
            how = "with the next part, which holds its words"
        # a qualifier that opens a list and has not closed it ("such as window," / "if not opening on the front side,")
        # reaches over the short parts that continue the list, up to the part that closes it with "and" or "or"; only
        # roles that take lists do, and never across a form, a cue, a new subject or a parenthesis
        own = self.text[a:end]
        open_list = not re.search(r"(?<![A-Za-z])(?:and|or)(?![A-Za-z])", own)
        role = self.decide_role(a, b, entry)[0]
        while role in LIST_ROLES and not enclosing and k + 1 < len(self.segs) and end < len(self.text):
            _, na, nb = self.segs[k + 1]
            t = self.text[na:nb].strip()
            first = (re.match(r"[A-Za-z]+", t) or [""])[0].lower()
            if t[:1] in "([" and entry["takes"] != "phrase":
                # a parenthesis inside the clause ("Indian Standard (IS) Code or any other law"): the clause goes on
                close = next((p[1] for p in parens if p[0] == na + (len(self.text[na:nb]) - len(self.text[na:nb].lstrip()))), None)
                if close and not self.text[:na].rstrip().endswith(",") and not re.match(r"\s*[,;.:]", self.text[close:]):
                    nxt = next((x for x in range(k + 1, len(self.segs)) if self.segs[x][1] >= close), None)
                    if nxt is None:
                        break
                    seg_a, seg_b = self.segs[nxt][1], self.segs[nxt][2]
                    forms_there = self.degree_inside(seg_a, seg_b)
                    then = re.search(r"(?<![A-Za-z])then(?![A-Za-z])", self.text[seg_a:forms_there[0]]) if forms_there else None
                    if forms_there and then:
                        end, how = seg_a + then.start(), "over a parenthesis inside it, to the \"then\" that opens the claim"
                        break
                    if forms_there:
                        break
                    end, how, k = seg_b, "over a parenthesis inside it", nxt
                    continue
            if not open_list:
                break
            if not t or t[0] in "([" or self.degree_inside(na, nb) or self.starts_with_cue(na) or first in SUBJECTS or first in COORDINATORS:
                break
            if not self.text[:na].rstrip().endswith(","):
                break
            if re.search(r"(?<![A-Za-z])(?:and|or)(?![A-Za-z])", t) and len(re.findall(r"[A-Za-z0-9]+", t)) <= 8:
                end, how = nb, "over the parts that continue the list it opened, to the part that closes it"
                break
            if len(re.findall(r"[A-Za-z0-9]+", t)) > 5 or role not in SHORT_CONTINUATION:
                break
            end, how, k = nb, "over the short parts that continue the list it opened", k + 1
        return a, end, how

    def starts_with_cue(self, position):
        m = re.match(r"\s*", self.text[position:])
        start = position + m.end()
        return any(a == start for a, _, _ in self.cues)

    def find_qualifiers(self):
        parens = [p for p in parentheticals(self.text) if p[1] <= self.limit]
        self.cues = [c for c in self.cue_hits() if c[0] < self.limit]
        found = []
        # parentheses: exact spans; a cue just inside gives the role
        for pa, pb in parens:
            inner = next(((a, b, e) for a, b, e in self.cues if a == pa + 1 + (len(self.text[pa + 1:pb]) - len(self.text[pa + 1:pb].lstrip()))), None)
            if inner:
                role, basis = self.decide_role(*inner)
                found.append({"a": pa, "b": pb, "cue": inner, "role": role, "role_basis": basis + "; the parenthesis gives its extent", "extent_basis": "the parentheses"})
            else:
                role, basis = self.parenthesis_role(pa, pb)
                found.append({"a": pa, "b": pb, "cue": None, "role": role, "role_basis": basis, "extent_basis": "the parentheses"})
        taken = {f["cue"][0] for f in found if f["cue"]}
        # clause and relative cues first, then phrases (a phrase reaches over a clause that narrows its words)
        clauses, phrases = [], []
        for a, b, entry in self.cues:
            if a in taken:
                continue
            role, basis = self.decide_role(a, b, entry)
            start, end, how = self.extent(a, b, entry, parens)
            item = {"a": start, "b": end, "cue": (a, b, entry), "role": role, "role_basis": basis, "extent_basis": how}
            (phrases if entry["takes"] == "phrase" else clauses).append(item)
        for p in phrases:
            # a phrase holds no finite verb: it ends before one ("because of his stubborn courage | was called ...")
            aux = re.search(r"(?<![A-Za-z])(?:" + "|".join(POLICY["finite_auxiliaries"]) + r")(?![A-Za-z])", self.text[p["cue"][1]:p["b"]], re.I)
            if aux and not any(p["a"] < c["a"] <= p["cue"][1] + aux.start() < c["b"] for c in clauses):
                p["b"], p["extent_basis"] = p["cue"][1] + aux.start(), "to the finite verb that follows it"
            # a phrase ends where a clause of its own begins inside it ("for such assembly buildings | for which ...":
            # whether that clause narrows the phrase's last words or the whole is the target's question), unless the
            # clause is the phrase's own object ("regardless of | whether there are occupants"); and at the claim's
            # form that follows it ("excluding doors | shall not be less than")
            inner = [c["a"] for c in clauses if p["a"] < c["a"] < p["b"] and self.text[p["cue"][1]:c["a"]].strip()]
            if inner:
                p["b"], p["extent_basis"] = min(inner), "to where a clause of its own begins"
            stop = [fa for fa in self.forms_inside(p["cue"][1], p["b"]) if not any(c["a"] <= fa < c["b"] for c in clauses if c["a"] >= p["a"])]
            if stop and not p["extent_basis"].startswith("not known"):
                p["b"], p["extent_basis"] = min(stop), "to the form of the claim that follows it"
        found += clauses + phrases
        # a fronted clause not set off by a comma from the claim: its extent is not known
        for q in found:
            if q["extent_basis"] != "the parentheses":
                q["b"] = len(re.sub(r"(?:[\s,;:.—–-]|(?<![A-Za-z])(?:and|or|but)(?![A-Za-z]))+$", "", self.text[:q["b"]]))
        for q in found:
            q["b"] = min(q["b"], self.limit)
        found = [q for q in found if q["b"] > q["a"]]
        found.sort(key=lambda q: (q["a"], -q["b"]))
        # partial overlaps (two extents by rule that cross) are cut at the later start
        for i, q in enumerate(found):
            for r in found[i + 1:]:
                if q["a"] < r["a"] < q["b"] < r["b"]:
                    q["b"], q["extent_basis"] = r["a"], q["extent_basis"] + "; cut where the next qualifier starts"
        for k, q in enumerate(found, 1):
            q["id"] = f"{self.node['id']}:q{k}"
        for q in found:
            holders = [r for r in found if r is not q and r["a"] <= q["a"] and q["b"] <= r["b"] and (r["a"], r["b"]) != (q["a"], q["b"])]
            q["parent"] = min(holders, key=lambda r: r["b"] - r["a"])["id"] if holders else None
        self.qualifiers = found
        self.fronted_unsure = None
        own = [q for q in found if q["parent"] is None]
        outside = [fa for fa, fb in self.degree_forms if not any(q["a"] <= fa < q["b"] for q in own)]
        after_it = bool(own) and any(self.text[k].isalnum() and not any(q["a"] <= k < q["b"] for q in own) for k in range(own[0]["b"], self.limit))
        if own and not outside and not after_it and own[0]["a"] == self.first_word_at() and own[0]["cue"] and own[0]["cue"][2]["takes"] != "phrase":
            q = own[0]
            inner = [fa for fa in self.degree_inside(q["a"], q["b"])]
            if inner and q["extent_basis"] != "the parentheses":
                q["b"] = inner[0]
                q["extent_basis"] = "not known: the clause it opens is not set off from the claim by a comma; cut before the claim's form"
                self.fronted_unsure = q["id"]

    def first_word_at(self):
        start = self.opener["b"] if self.opener and self.opener["kind"] != "release" else 0
        m = re.search(r"[A-Za-z]", self.text[start:])
        return start + m.start() if m else 0

    def parenthesis_role(self, pa, pb):
        inner = [(a, b, readings, entry) for a, b, entry, readings, _ in self.forms if pa < a < pb]
        if any(set(readings) & RELEASE or "applicability" in readings for _, _, readings, entry in inner if "not" in entry["name"] or "need" in entry["name"] or entry["name"] in ("shall not apply",)):
            return "exception", "a parenthesis whose own form releases or says where the claim does not apply"
        if DEPENDENCY_WORDS.search(self.text[pa + 1:pb - 1]):
            return "dependency", "a parenthesis that names other text (a table, a diagram, a clause)"
        return "detail", "a parenthesis that adds detail to the words before it"

    # -- 3. claims
    def find_claims(self):
        n = self.limit
        covered = bytearray(len(self.text))
        for q in self.qualifiers:
            if q["parent"] is None:
                for k in range(q["a"], q["b"]):
                    covered[k] = 1
        if self.opener and self.opener["kind"] != "release":
            for k in range(self.opener["a"], self.opener["b"]):
                covered[k] = 1
        material = [k for k in range(n) if not covered[k] and self.text[k].isalnum()]
        if not material:
            self.claims, self.boundaries = [], []
            return
        boundaries = []      # (position, kind); a sentence break always splits, even where a qualifier opens the next sentence
        for m in SENTENCE_BREAK.finditer(self.text[:n]):
            boundaries.append((m.end(), "sentence break"))
        free = [fa for fa in self.forms_inside(0, n) if not covered[fa]]

        def forms_between(x, y):
            return [fa for fa in free if x <= fa < y]

        for m in re.finditer(r";\s*", self.text[:n]):
            if not covered[m.start()]:
                boundaries.append((m.end(), ";"))
        for m in re.finditer(r"(?<![A-Za-z])(and|or|nor|but|so|while|whereas|yet|then)(?![A-Za-z])", self.text[:n]):
            if covered[m.start()]:
                continue
            word, punct = word_before(self.text, m.start())
            after = word_after(self.text, m.end()).lower()
            at_part_start = "," in punct or not word
            clause_follows = after in SUBJECTS or any(a == m.end() + (len(self.text[m.end():]) - len(self.text[m.end():].lstrip())) for a, _, _ in self.cues)
            if at_part_start or clause_follows:
                boundaries.append((m.start(), m.group(1).lower()))
        for _, sa, sb in self.segs:
            if sa >= n:
                continue
            t = self.text[sa:sb]
            first = (re.match(r"\s*([A-Za-z]+)", t) or [None, ""])[1].lower()
            if first in SUBJECTS and self.text[:sa].rstrip().endswith(",") and not covered[sa + len(t) - len(t.lstrip())]:
                boundaries.append((sa + len(t) - len(t.lstrip()), "comma"))
        boundaries.sort()
        # a boundary splits claims only where each side has a form of its own, before it since the last split and after
        # it before the next sentence break (a sentence break always splits)
        breaks = [p for p, kind in boundaries if kind == "sentence break"] + [n]
        kept, last = [], 0
        for position, kind in boundaries:
            if position <= last:
                continue
            hard = next((p for p in breaks if p > position), n) if kind != "sentence break" else position
            if kind == "sentence break" or (forms_between(last, position) and forms_between(position, hard)):
                kept.append((position, kind))
                last = position
        self.boundaries = kept
        cuts = [0] + [p for p, _ in kept] + [n]
        claims = []
        for k in range(len(cuts) - 1):
            x, y = cuts[k], cuts[k + 1]
            pieces, start = [], None
            for i in range(x, y):
                if not covered[i] and start is None:
                    start = i
                if covered[i] and start is not None:
                    pieces.append((start, i))
                    start = None
            if start is not None:
                pieces.append((start, y))
            pieces = [(a, b) for a, b in pieces if re.search(r"[A-Za-z0-9]", self.text[a:b])]
            if not pieces:
                continue
            claims.append({"id": f"{self.node['id']}:c{len(claims) + 1}", "region": (x, y), "pieces": pieces,
                           "joined_by": kept[k - 1][1] if k > 0 else None})
        group = 0
        for c in claims:      # claims set apart by ";" or a sentence break are in different groups: no qualifier spans groups
            if c["joined_by"] in (";", "sentence break"):
                group += 1
            c["group"] = group
            self.fill_claim(c)
        self.claims = claims

    def fill_claim(self, c):
        def in_claim(a):
            return any(x <= a < y for x, y in c["pieces"])
        forms = [(a, b, entry, readings, basis) for a, b, entry, readings, basis in self.forms if in_claim(a)]
        c["forms"] = [{"form": entry["name"], "words": " ".join(self.text[a:b].split()), "type": cu.type_label(readings),
                       "at": cu.location_of(self.spans, a, b), "basis": basis} for a, b, entry, readings, basis in forms]
        hedges = [(m.start(), h) for pattern, h in cu.HEDGES for m in pattern.finditer(self.text) if in_claim(m.start())]
        types = {f["type"] for f in c["forms"]}
        if hedges and not any(set(r) & DEGREE for _, _, _, r, _ in forms):
            types.add("usual practice")
        c["hedges"] = [h for _, h in hedges]
        c["from_the_lead_in"] = []
        if c["id"].endswith(":c1") and self.lead_record and self.is_first_of_item():
            for lc in self.lead_record.get("claims", []):
                for f in lc["forms"]:
                    if set(f["type"].split(" or ")) & DEGREE:
                        c["from_the_lead_in"].append({**f, "from": lc["id"]})
            if not any(set(f["type"].split(" or ")) & DEGREE for f in c["forms"]):
                types |= {f["type"] for f in c["from_the_lead_in"]}
        if c["id"].endswith(":c1") and self.is_definition_entry():
            types.add("definition")
        c["types"] = sorted(types) or ["statement"]
        c["at"] = [loc for a, b in c["pieces"] for loc in cu.location_of(self.spans, a, b)]

    def is_first_of_item(self):
        s = self.doc.s
        paragraph = s.nodes[self.node["parent"]]
        return (self.block["type"] == "item" and paragraph["parent"] == self.block["id"]
                and next((c for c in self.block["children"] if s.nodes[c]["type"] == "paragraph"), None) == paragraph["id"]
                and next((c for c in paragraph["children"] if s.nodes[c]["type"] == "sentence"), None) == self.node["id"])

    def is_definition_entry(self):
        s = self.doc.s
        where = self.doc.in_definitions_part(self.ancestors)
        if not (where and self.block["attrs"].get("begins_with_term")):
            return False
        first_paragraph = next((c for c in self.block["children"] if s.nodes[c]["type"] == "paragraph"), None)
        paragraph = s.nodes[self.node["parent"]]
        return paragraph["id"] == first_paragraph and next((c for c in paragraph["children"] if s.nodes[c]["type"] == "sentence"), None) == self.node["id"]

    # -- 4. targets inside the sentence
    def find_targets(self):
        claims = self.claims
        for q in self.qualifiers:
            q["targets"], q["candidates"] = [], []
            if q["parent"]:
                q["targets"] = [{"id": q["parent"], "kind": "qualifier", "basis": f"it stands inside {q['parent']}"}]
                q["status"] = "attached"
                continue
            if not claims:
                q["status"], q["status_basis"] = "not attached", "its sentence has no claim of its own"
                continue
            region = next((c for c in claims if c["region"][0] <= q["a"] < c["region"][1]), claims[-1])
            k = claims.index(region)
            before = [o for o in self.qualifiers if o["parent"] is None and o is not q and o["b"] <= q["a"] and not self.text[o["b"]:q["a"]].strip(" ,;")]
            follows_qualifier = before[-1] if before and self.text[q["a"]:q["a"] + 1] in "([" else None
            if q["role"] in PHRASE_LEVEL:
                # it qualifies the words just before it: they stand in a qualifier or in the claim; a parenthesis just
                # before it is passed over ("fire resisting (in terms of integrity) (minimum E 30)": both describe
                # "fire resisting")
                start = q["a"]
                while True:
                    prev = [o for o in self.qualifiers if o is not q and o["b"] <= start and not self.text[o["b"]:start].strip(" ,")
                            and self.text[o["a"]:o["a"] + 1] in "(["]
                    if not prev:
                        break
                    start = min(o["a"] for o in prev)
                last = max((k for k in range(start) if self.text[k].isalnum()), default=None)
                holder = None if last is None else min((o for o in self.qualifiers if o is not q and o["a"] <= last < o["b"]),
                                                       key=lambda o: o["b"] - o["a"], default=None)
                after_a_qualifier = holder and self.text[q["a"]:q["a"] + 1] not in "([" and (
                    (q["role"] == "modifier" and holder["cue"] and holder["cue"][2]["takes"] == "phrase")
                    or (q["role"] in ("illustration", "inclusion") and holder["parent"] is None and holder["role"] not in PHRASE_LEVEL))
                if after_a_qualifier:
                    # "other than a door which provides light": the clause may narrow the phrase's last noun or what
                    # the phrase qualifies; the words do not settle which
                    wider = [t["id"] for t in holder["targets"]] or holder["candidates"]
                    self.unsure(q, [holder["id"]] + wider, f"a clause right after the phrase {holder['id']} may narrow its last words (\"{word_before(self.text, q['a'])[0]}\") or what that phrase qualifies")
                elif holder:
                    self.attach(q, holder["id"], "qualifier", f"it qualifies the words just before it (\"{word_before(self.text, q['a'])[0]}\"), which stand in {holder['id']}")
                else:
                    self.attach(q, region["id"], "claim", f"it qualifies the words just before it (\"{word_before(self.text, q['a'])[0]}\"), which stand in {region['id']}")
                continue
            if follows_qualifier:
                self.unsure(q, [follows_qualifier["id"], region["id"]], "a parenthesis right after another qualifier may qualify that qualifier or the claim; the structure does not settle which")
                continue
            if self.fronted_unsure == q["id"]:
                self.unsure(q, [region["id"]], "the clause it opens is not set off from the claim, so where it ends is not known")
                continue
            first_piece, last_piece = region["pieces"][0][0], region["pieces"][-1][1]
            if first_piece <= q["a"] < last_piece:
                self.attach(q, region["id"], "claim", f"it stands inside the claim {region['id']}")
            elif q["a"] < first_piece:
                after = claims[k + 1]["joined_by"] if k + 1 < len(claims) else None
                first_of_group = k == 0 or claims[k - 1]["group"] != region["group"]
                if first_of_group and after in SYMMETRIC:
                    same = [c["id"] for c in claims if c["group"] == region["group"]]
                    self.unsure(q, same, f"it opens a clause whose claims are joined by \"{after}\": it may qualify the first claim or all of them")
                else:
                    self.attach(q, region["id"], "claim", f"it opens the part of the sentence that holds {region['id']}")
            else:
                last_of_group = k == len(claims) - 1 or claims[k + 1]["group"] != region["group"]
                if last_of_group:
                    same = [c["id"] for c in claims if c["group"] == region["group"]]
                    if len(same) > 1 and region["joined_by"] in SYMMETRIC:
                        self.unsure(q, same, f"it ends a clause whose claims are joined by \"{region['joined_by']}\": it may qualify the last claim or all of them")
                    else:
                        self.attach(q, region["id"], "claim", f"it follows {region['id']} in the same part of the sentence")
                else:
                    nxt = claims[k + 1]
                    if nxt["joined_by"] == "comma":
                        self.unsure(q, [region["id"], nxt["id"]], "it stands between two claims that only a comma joins: it may qualify either")
                    else:
                        self.attach(q, region["id"], "claim", f"it follows {region['id']}, before \"{nxt['joined_by']}\" starts the next claim")
        for c in claims:
            c["qualified_by"] = [q["id"] for q in self.qualifiers if any(t["id"] == c["id"] for t in q["targets"])]
            c["possibly_qualified_by"] = [q["id"] for q in self.qualifiers if c["id"] in q["candidates"]]
        for q in self.qualifiers:
            q["forms"] = [{"form": entry["name"], "words": " ".join(self.text[a:b].split()), "type": cu.type_label(readings), "at": cu.location_of(self.spans, a, b)}
                          for a, b, entry, readings, _ in self.forms
                          if q["a"] <= a < q["b"] and not any(o["parent"] == q["id"] and o["a"] <= a < o["b"] for o in self.qualifiers)]
            q["of_words"] = word_before(self.text, q["a"])[0] if q["role"] in PHRASE_LEVEL else ""

    def attach(self, q, target, kind, basis):
        q["targets"] = [{"id": target, "kind": kind, "basis": basis}]
        q["status"] = "attached"

    def unsure(self, q, candidates, basis):
        q["targets"], q["candidates"], q["status"], q["status_basis"] = [], candidates, "uncertain", basis

    # -- 6. negations
    def find_negations(self):
        out = []
        for m in NEGATOR.finditer(self.text[:self.limit]):
            if any(p.match(self.text, m.start()) for p in NOT_NEGATIONS):
                continue
            holders = [q for q in self.qualifiers if q["a"] <= m.start() < q["b"]]
            holder = min(holders, key=lambda q: q["b"] - q["a"]) if holders else None
            claim = next((c for c in self.claims if any(x <= m.start() < y for x, y in c["pieces"])), None)
            in_id = holder["id"] if holder else (claim["id"] if claim else None)
            piece_end = next((y for c in self.claims for x, y in c["pieces"] if x <= m.start() < y), self.limit)
            limit_end = holder["b"] if holder else min(self.segment_at(m.start())[2], piece_end)
            form = next(((a, b, entry) for a, b, entry, _, _ in self.forms if a <= m.start() < b), None)
            bound = BOUND_NEGATION.match(self.text, m.start()) or next(((a, b) for a, b, entry in self.not_forms if entry.get("kind") == "a bound" and a <= m.start() < b), None)
            if bound:
                kind, scope_a = "bound", m.start()
            elif form:
                kind, scope_a = ("bound" if form[2].get("kind") == "a bound" else "deontic"), form[0]
            elif holder and holder["role"] == "restriction" and holder["cue"] and holder["cue"][2]["role"] == "restriction":
                kind, scope_a = "restriction", m.end()
            else:
                kind, scope_a = "content", m.end()
            seg_end = self.segment_at(m.start())[2]
            # a negation reaches to the end of its part of the sentence; inside a qualifier, to the qualifier's end
            # (a bound only to the end of its part: "not less than 3.66 m")
            scope_b = limit_end if (holder and kind != "bound") or kind == "deontic" else min(limit_end, seg_end)
            scope_b = len(self.text[:scope_b].rstrip(" ,;:.)"))
            if scope_b <= scope_a:
                scope_b = m.end()
            out.append({"at": cu.location_of(self.spans, m.start(), m.end()), "scope": cu.location_of(self.spans, scope_a, scope_b),
                        "kind": kind, "in": in_id, "a": m.start(), "b": scope_b})
        self.negations = out

    # -- the record
    def record(self):
        r = {"id": self.node["id"], "locations": self.node["locations"], "block": self.block["id"],
             "prose": {"reliable": self.prose, "why_not": self.why_not}}
        if self.prose and self.limit < len(self.text):
            r["prose"]["read_up_to"] = cu.location_of(self.spans, 0, self.limit)
            r["prose"]["not_read"] = {"at": cu.location_of(self.spans, self.limit, len(self.text)),
                                      "why": "a caption stands inside the sentence: the words after it are table or drawing text (stage 4)"}
        if self.opener:
            r["opener"] = {"kind": self.opener["kind"], "further": self.opener["further"],
                           "at": cu.location_of(self.spans, self.opener["a"], self.opener["b"]) if self.opener["b"] > self.opener["a"] else []}
        if not self.prose:
            return r
        r["claims"] = [{k: v for k, v in c.items() if k not in ("region", "pieces")} for c in self.claims]
        r["qualifiers"] = []
        for q in self.qualifiers:
            rec = {"id": q["id"], "at": cu.location_of(self.spans, q["a"], q["b"]), "unit": self.unit_of(q),
                   "cue": {"words": " ".join(self.text[q["cue"][0]:q["cue"][1]].split()), "at": cu.location_of(self.spans, q["cue"][0], q["cue"][1])} if q["cue"] else None,
                   "role": q["role"], "role_basis": q["role_basis"], "extent_basis": q["extent_basis"],
                   "extent_known": not q["extent_basis"].startswith("not known"),
                   "targets": q["targets"], "status": q["status"], "forms": q["forms"]}
            if q["candidates"]:
                rec["candidates"] = q["candidates"]
            if q.get("status_basis"):
                rec["status_basis"] = q["status_basis"]
            if q["of_words"]:
                rec["of_words"] = q["of_words"]
            r["qualifiers"].append(rec)
        r["negations"] = [{k: v for k, v in n.items() if k not in ("a", "b")} for n in self.negations]
        r["derived"] = []
        return r

    def unit_of(self, q):
        seg = self.segment_at(q["a"])
        return seg[0] or self.node["id"]


# ---------------------------------------------------------------- across units

def link_across(doc, analysed, order):
    """Qualifiers that stand as whole sentences or units, each with the claims inside its structural scope."""
    s = doc.s
    rec = {a.node["id"]: a for a in analysed}
    position = {sid: k for k, sid in enumerate(order)}
    out = []
    last_proviso = {}

    def claims_before(block_id, upto, stop_at_units=("proviso", "note")):
        """Claims of prose sentences inside a block, before a place, not inside provisos or notes of the block."""
        found = []
        for sid in order[:upto]:
            a = rec[sid]
            if not a.prose or not a.claims:
                continue
            chain = [x["id"] for x in a.ancestors]
            if block_id not in chain:
                continue
            between = chain[:chain.index(block_id)]
            if any(s.nodes[x]["type"] in stop_at_units for x in between):
                continue
            found.append(a)
        return found

    for a in analysed:
        if not a.prose:
            continue
        node = a.node
        unit_kind, unit = None, None
        for anc in a.ancestors:
            if anc["type"] in ("proviso", "note", "footnote"):
                unit_kind, unit = anc["type"], anc
                break
            if anc["type"] in ("clause", "item", "section", "document"):
                break
        opener = a.opener["kind"] if a.opener else None
        first_in_unit = unit is not None and first_sentence_of(s, unit) == node["id"]
        if unit is not None and not first_in_unit and opener is None and unit_kind != "proviso":
            continue        # a later sentence of a note or a footnote is part of it; the unit's relation is recorded once
        if unit is not None and not first_in_unit and opener is None:
            out.append({"id": f"{node['id']}:placement", "unit": node["id"], "kind": "proviso placement", "at": node["locations"],
                        "role": "placement uncertain", "status": "uncertain",
                        "status_basis": f"it stands inside a {unit_kind} unit ({unit['id']}) but does not open it: whether it belongs to the {unit_kind} or is a separate provision is not settled", "targets": [], "candidates": []})
            continue
        kind = opener or (unit_kind if first_in_unit else None)
        if not kind:
            continue
        own_types = {t for c in a.claims for t in c["types"]}
        text = a.flat
        relaxes = bool(own_types & RELEASE) or bool(RELAXATION.search(text))
        obliges = bool(own_types & OBLIGING)
        if kind == "explanation":
            role, role_basis = "explanation", "it opens with \"Explanation\""
        elif kind == "release":
            role, role_basis = "exception", "it says the provision before it does not apply or is not mandatory"
        elif kind == "however":
            if relaxes:
                role, role_basis = "exception", "a \"However\" sentence whose own claim releases or relaxes"
            elif obliges:
                role, role_basis = "contrast", "a \"However\" sentence that states its own provision: a separate claim, not a qualification"
            else:
                role, role_basis = "exception or separate claim", "a \"However\" sentence whose words do not show whether it qualifies the claim before it"
        elif kind in ("proviso",):
            role, role_basis = ("exception", "a proviso whose own claim releases or relaxes") if relaxes else \
                ("proviso", "a proviso that states its own provision: whether it adds to or replaces what it qualifies is not settled by its words") if obliges else \
                ("proviso", "a proviso; its effect is not marked by a form")
        else:   # note, footnote
            role, role_basis = ("exception", f"a {kind} whose own claim releases or relaxes") if relaxes else (kind if kind == "note" else "note", f"a {kind}; what it does is read from its own words")
        record = {"id": f"{node['id']}:as-{kind}", "unit": unit["id"] if (unit is not None and first_in_unit) else node["id"],
                  "at": unit["locations"] if (unit is not None and first_in_unit) else node["locations"], "kind": kind,
                  "role": role, "role_basis": role_basis, "targets": [], "candidates": []}
        if role == "contrast":
            prev = previous_claims(s, a, rec, order, position)
            record.update({"status": "not a qualifier", "status_basis": role_basis, "set_against": [c["id"] for c in prev]})
            out.append(record)
            continue
        if kind == "footnote":
            mark = unit["label"]
            holders = [x for x in analysed if x.prose and x.claims and any(m["mark"] == mark for m in x.node["attrs"].get("marks", []))]
            targets = [c["id"] for x in holders for c in x.claims]
            if len(holders) == 1:
                record.update({"targets": [{"id": t, "kind": "claim", "basis": f"its sentence carries the mark \"{mark}\""} for t in targets], "status": "attached"})
            elif holders:
                # several sentences carry the same mark (a mark used twice, or a star read inside a word by recognition):
                # which one the footnote explains is not settled
                record.update({"candidates": targets[:8], "status": "uncertain",
                               "status_basis": f"{len(holders)} sentences carry the mark \"{mark}\"; which one the footnote explains is not settled"})
            else:
                record.update({"status": "not attached", "status_basis": f"no sentence with a claim carries the mark \"{mark}\""})
            out.append(record)
            continue
        if unit is not None and first_in_unit and kind in ("proviso", "note"):
            parent = s.nodes[unit["parent"]]
            if a.opener and a.opener.get("further") and parent["id"] in last_proviso:
                previous = last_proviso[parent["id"]]
                record.update({"targets": previous["targets"], "candidates": previous["candidates"], "status": previous["status"],
                               "status_basis": "a further proviso qualifies what the proviso before it qualifies (the drafting form \"Provided further that\"); " + previous.get("status_basis", previous["targets"][0]["basis"] if previous["targets"] else "")})
                out.append(record)
                last_proviso[parent["id"]] = record
                continue
            candidates = [c["id"] for x in claims_before(parent["id"], position[node["id"]]) for c in x.claims]
            scope = f"the claims of {parent['id']} before the {kind}"
        else:
            prev = previous_claims(s, a, rec, order, position)
            candidates = [c["id"] for c in prev]
            scope = "the claims of the sentence before it in the same block"
        decide(record, candidates, scope)
        if unit is not None and kind == "proviso":
            last_proviso[s.nodes[unit["parent"]]["id"]] = record
        out.append(record)
    return out


CLAUSE_LEVEL_THROUGH = {"condition", "exception", "scope", "concession", "override"}


def through_lead_ins(s, analysed, by_id):
    """A qualifier of a list's lead-in claim that sets when or whether it applies ("Where the building is above 15 m,
    the following shall be provided: a. ...; b. ...") qualifies every item that completes that claim: the items' claims
    are added as further targets (the source requires several targets here: the items are the lead-in's own claim
    completed)."""
    for a in analysed:
        if not a.prose or not a.claims or s.nodes[a.node["parent"]]["attrs"].get("role") != "lead-in":
            continue
        items = []
        for b in analysed:
            if b.prose and b.claims and b.lead_record and b.lead_record["id"] == a.node["id"] and b.is_first_of_item():
                items.append(b.claims[0]["id"])
        if not items:
            continue
        for q in a.qualifiers:
            if q["parent"] is None and q["status"] == "attached" and q["role"] in CLAUSE_LEVEL_THROUGH and q["targets"][0]["kind"] == "claim":
                q["targets"] += [{"id": item, "kind": "claim", "basis": f"the item completes the lead-in's claim {q['targets'][0]['id']}, which this qualifies"} for item in items]


def decide(record, candidates, scope):
    if len(candidates) == 1:
        record.update({"targets": [{"id": candidates[0], "kind": "claim", "basis": f"the only claim in its scope ({scope})"}], "status": "attached"})
    elif candidates:
        record.update({"candidates": candidates[-8:], "status": "uncertain", "status_basis": f"{len(candidates)} claims in its scope ({scope}); its words do not name which"})
    else:
        record.update({"status": "not attached", "status_basis": f"no claim in its scope ({scope})"})


def first_sentence_of(s, unit):
    def walk(n):
        for c in n["children"]:
            child = s.nodes[c]
            if child["type"] == "sentence":
                return child["id"]
            if child["type"] == "paragraph":
                found = walk(child)
                if found:
                    return found
        return None
    return walk(unit)


def previous_claims(s, a, rec, order, position):
    """The claims of the nearest prose sentence before this one inside the same block (crossing paragraphs, passing
    over tables and captions, never over a new clause, item or heading). If a list stands between them, the lead-in's
    claims and the last item's claims are all candidates."""
    block_id = a.block["id"]
    k = position[a.node["id"]]
    passed_items = False
    for sid in reversed(order[:k]):
        b = rec[sid]
        chain = [x["id"] for x in b.ancestors]
        if block_id not in chain and b.block["id"] != block_id:
            break
        if b.block["id"] != block_id:
            passed_items = passed_items or b.block["type"] == "item"
            if b.prose and b.claims and not passed_items:
                continue
            if b.prose and b.claims:
                last_item = b.claims
                lead = next((rec[x] for x in reversed(order[:k]) if rec[x].block["id"] == block_id and rec[x].prose and rec[x].claims and position[x] < position[sid]), None)
                return (lead.claims if lead else []) + last_item
            continue
        if b.prose and b.claims:
            return b.claims
    return []


# ---------------------------------------------------------------- one document

def attach(structure, source, convention, marked=None, pages=None, page_facts=None):
    """Every sentence of a tree analysed (only those on the given pages when pages are given; the sentences of the
    blocks around them are analysed too, so that scope is whole)."""
    doc = cu.Document(structure, source, convention, marked)
    s = structure
    analysed, order, by_id = [], [], {}
    wanted_blocks = None
    if pages:
        wanted_blocks = set()
        for node in s.data["nodes"]:
            if node["type"] == "sentence" and any(loc[0] in pages for loc in node["locations"]):
                for anc in s.ancestors(node["id"]):
                    wanted_blocks.add(anc["id"])
    for node in s.data["nodes"]:
        if node["type"] != "sentence" or not node["locations"]:
            continue
        ancestors = s.ancestors(node["id"])
        block = next(x for x in ancestors if x["type"] in cu.BLOCKS)
        if wanted_blocks is not None and block["id"] not in wanted_blocks and not any(loc[0] in pages for loc in node["locations"]):
            continue
        lead = cu.lead_in_of(s, block) if block["type"] == "item" else None
        a = Sentence(doc, node, ancestors, block, by_id.get(lead["id"]).record() if lead is not None and lead["id"] in by_id else None, page_facts or {})
        analysed.append(a)
        order.append(node["id"])
        by_id[node["id"]] = a
    across = link_across(doc, analysed, order)
    through_lead_ins(s, analysed, by_id)
    records = [a.record() for a in analysed if not pages or any(loc[0] in pages for loc in a.node["locations"])]
    wanted = {r["id"] for r in records}
    across = [x for x in across if x["id"].split(":as-")[0].split(":placement")[0] in wanted]
    return {"sentences": records, "across_units": across}


def summary_of(result):
    out = {"sentences": len(result["sentences"]), "prose": 0, "not_reliable_prose": {}, "claims": 0, "claims_per_sentence": {},
           "qualifiers": 0, "roles": {}, "status": {}, "multiple_targets": 0, "negations": {}, "across_units": {}, "across_status": {}}
    for r in result["sentences"]:
        if not r["prose"]["reliable"]:
            why = r["prose"]["why_not"].split(":")[0][:40]
            out["not_reliable_prose"][why] = out["not_reliable_prose"].get(why, 0) + 1
            continue
        out["prose"] += 1
        out["claims"] += len(r["claims"])
        key = str(len(r["claims"]))
        out["claims_per_sentence"][key] = out["claims_per_sentence"].get(key, 0) + 1
        for q in r["qualifiers"]:
            out["qualifiers"] += 1
            out["roles"][q["role"]] = out["roles"].get(q["role"], 0) + 1
            out["status"][q["status"]] = out["status"].get(q["status"], 0) + 1
            out["multiple_targets"] += len(q["targets"]) > 1
        for n in r["negations"]:
            out["negations"][n["kind"]] = out["negations"].get(n["kind"], 0) + 1
    for x in result["across_units"]:
        out["across_units"][x["role"]] = out["across_units"].get(x["role"], 0) + 1
        out["across_status"][x["status"]] = out["across_status"].get(x["status"], 0) + 1
    return out


def attach_document(sid, pages=None):
    structure = ds.load(sid)
    convention = cu.conventions()[sid]
    text_pages, _ = ds.load_pages(sid)
    facts = {p["page"]: {"read_by": p.get("read_by"), "confidence": p.get("confidence")} for p in text_pages}
    marked = {}
    result = attach(structure, cu.sources()[sid], convention, marked, pages, facts)
    return structure, result


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    a = ap.parse_args()
    only = re.compile(a.only) if a.only else None
    OUT.mkdir(parents=True, exist_ok=True)
    for sid in sorted(cu.sources()):
        if only and not only.search(sid):
            continue
        if not (ds.OUT / f"{sid}.structure.json").exists():
            print(f"{sid}: no structure tree built; not analysed")
            continue
        _, result = attach_document(sid)
        record = {"schema": SCHEMA, "source": sid, "made": datetime.now().isoformat(timespec="seconds"),
                  "structure_sha256": sha(ds.OUT / f"{sid}.structure.json"), "attachment_policy_sha256": sha(POLICY_FILE),
                  "classification_policy_sha256": sha(cu.POLICY_FILE), "conventions_sha256": sha(cu.CONVENTIONS_FILE),
                  "summary": summary_of(result), **result}
        (OUT / f"{sid}.attachment.json").write_text(json.dumps(record, ensure_ascii=False), encoding="utf-8")
        sm = record["summary"]
        print(f"{sid}: {sm['sentences']} sentences, {sm['prose']} prose; {sm['claims']} claims; {sm['qualifiers']} qualifiers "
              f"{dict(sorted(sm['status'].items()))}; across units {dict(sorted(sm['across_status'].items()))}", flush=True)


if __name__ == "__main__":
    main()
