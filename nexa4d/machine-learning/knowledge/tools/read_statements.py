# NEXA knowledge from documents, step 4 corrected (2026-11-16): NEXA's own local model reads what ONE page of a document
# states about ONE subject, and every statement is checked against the source's own words before it is kept.
#
# Written at the owner's Requirements 7 and 8 (docs/roadmap/NEXA-KNOWLEDGE-FOUNDATION-FIRST-2026-11-16.md), beside the
# older read_requirements.py, which is not changed and whose output nothing here touches. Nothing in the product reads
# this tool's output. It is run on named test cases only; a bulk reading waits for the owner's word.
#
# One generic way for every subject (a part, a space, a topic), with nothing about any subject or document in the code;
# the word lists and thresholds are data (reading-policy.json), the facts about each source are data (the manifest).
#   1. PICK by source: a document whose standing the policy does not read by default (a historical book) is not read
#      unless the reading asks for it. No source is dropped for being foreign: it is read and classified.
#   2. COPY, then write: the model is given the whole page (with the end of the page before and the start of the next)
#      and for each thing the page states about the subject it first copies the sentence, then fills a form: the
#      thing, the nature of the statement, the condition, every exception, each number with its unit and bound.
#   3. EVIDENCE with its context: the copied words are found in the page; what is kept is the source's own whole
#      sentence(s), with the list's opening sentence, the clause's opening words, the table's title, a starred
#      footnote, a following "Provided ..." sentence and the references to diagrams, tables and clauses.
#   4. CHECKS without a model: the number is in the source words; its unit is beside it; its bound agrees with the
#      source's bound words; the statement holds no number the source does not; the nature's words are in the source
#      ("shall", "should", "may", "usually", "means") and the statement is not stronger than they are; every
#      exception word of the source sentence is carried; a table's numbers, a number read from a scan with low
#      confidence, and a reference to an older edition than one cited elsewhere stay uncertain.
#   5. CHECKS with the model, never alone: a blind second reading of the source words' nature (the model does not see
#      the statement), and a comparison of the statement with the source words (supported, same force, nothing left
#      out, same thing). A statement is accepted only when 4 and 5 both find nothing.
#   6. THE SOURCE'S AUTHORITY is taken from the manifest, never from the model, and is kept apart from the nature:
#      a requirement binds only as law in its own region; elsewhere it is that source's advice.
# Three piles: accepted, uncertain (with every reason), rejected (with every reason); and the pages that gave nothing.
# Usage: python read_statements.py --cases <cases.json> --set <name> [--model 7b] [--port 8113] [--only <case ids>]
#        python read_statements.py --pick <subject> [--most 12]       (no model: shows which pages would be read first)
import argparse
import difflib
import json
import re
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from read_requirements import MODELS, SERVER, ask, healthy  # noqa: E402  (the same runtime and way of asking; that tool is unchanged)

ROOT = Path(__file__).resolve().parents[3]
TEXT = ROOT / "builds" / "knowledge" / "document-text"
OUT = ROOT / "builds" / "knowledge" / "statements"
POLICY = json.loads((Path(__file__).resolve().parent / "reading-policy.json").read_text(encoding="utf-8"))
MANIFEST = {s["id"]: s for s in json.loads((ROOT / "machine-learning" / "knowledge" / "sources-manifest.json").read_text(encoding="utf-8"))["sources"]}
NATURES, BOUNDS, CUES = POLICY["natures"], POLICY["bounds"], POLICY["cue_words"]
FAMILY = {nature: family for family, natures in POLICY["nature_families"].items() for nature in natures}
RECOGNISED = "character recognition"
ACCEPTED, UNCERTAIN, REJECTED = "ACCEPTED", "UNCERTAIN", "REJECTED"
NOTED = "NOTED"   # a finding that is recorded and shown but does not decide the pile (the reason is in its detail)
NEIGHBOUR = 400      # characters of the page before and of the page after that are read with a page
_pages = {}


def flat(text):
    return " ".join(text.replace("­", "").split())


def pages_of(sid):
    if sid not in _pages:
        _pages[sid] = {p["page"]: p for p in (json.loads(line) for line in (TEXT / f"{sid}.pages.jsonl").open(encoding="utf-8"))}
    return _pages[sid]


def unit_of(sid, number):
    """One page as it is read: its own text between the end of the page before and the start of the next."""
    pages = pages_of(sid)
    page = pages[number]
    before = flat(pages[number - 1]["text"])[-NEIGHBOUR:] if number - 1 in pages else ""
    after = flat(pages[number + 1]["text"])[:NEIGHBOUR] if number + 1 in pages else ""
    main = flat(page["text"])
    whole = (before + " " if before else "") + main + (" " + after if after else "")
    start = len(before) + 1 if before else 0
    return {"source": sid, "page": number, "before": before, "main": main, "after": after, "whole": whole,
            "main_span": [start, start + len(main)], "read_by": page.get("read_by", "the file's own text"),
            "picture": page.get("picture"), "confidence": page.get("confidence"), "technical_tokens": page.get("technical_tokens", [])}


NOT_AN_END = {"fig", "figs", "no", "nos", "sq", "cu", "etc", "viz", "vs", "approx", "max", "min", "dr", "mr", "mrs", "sl", "cl", "para", "dia", "ht", "wt", "st", "rs", "i.e", "e.g", "ie", "eg"}


def sentence_spans(text):
    """Where each sentence of the text starts and ends. A list letter ("a."), a number ("12.") or a short form ("Fig.")
    does not end a sentence, so a clause with its lettered items stays whole."""
    spans, start = [], 0
    # an end mark before a capital, a number or a bracket; or the start of a lettered item ("a. In ...", "(xv) ...")
    # after any word; or a full stop set tight against the next sentence ("rooms.Usually", as scans and some PDFs give)
    ends = r"[.;?!]\s+(?=[A-Z0-9(\[“\"‘*•])|\s+(?=[a-z]\.\s+[A-Z(“\"])|\s+(?=\([a-z]{1,4}\)\s)|(?<=[a-z]{3})\.(?=[A-Z][a-z])"
    for m in re.finditer(ends, text):
        if text[m.start()].isspace():                 # a lettered item starts: the sentence before ends here
            if m.start() - start >= 2:
                spans.append((start, m.start()))
            start = m.end()
            continue
        if m.end() == m.start() + 1 and not text[m.start() + 1].isspace():   # the tight full stop
            spans.append((start, m.start() + 1))
            start = m.end()
            continue
        if text[m.start()] == ".":
            before = text[start:m.start()]
            word = re.search(r"([A-Za-z][A-Za-z.]*|\d+)$", before)
            w = word.group(1).lower() if word else ""
            marker = bool(re.search(r"(?:^|[\s(])[A-Za-z]$", before)) or bool(re.search(r"(?:^|[\s(])[ivxlc]{1,4}$", before))
            if w.isdigit() and re.search(r"(?:^|\s)\d{1,2}$", before):     # "12." before a numbered item
                continue
            if marker or w in NOT_AN_END:
                continue
        if m.start() + 1 - start >= 2:
            spans.append((start, m.start() + 1))
        start = m.end()
    if start < len(text):
        spans.append((start, len(text)))
    return spans


def locate(whole, spans, copied):
    """Where the copied words stand in the page: letter for letter, or as the source sentence they are nearest to.
    Returns (first sentence, last sentence, how it was found) or None."""
    c = flat(copied).strip(" \"“”'‘’")
    if len(c) < 12:
        return None
    at = whole.find(c)
    how = "letter for letter"
    if at == -1:
        at = whole.lower().find(c.lower())
        how = "letter for letter but for capitals"
    if at != -1:
        first = next(i for i, (s, e) in enumerate(spans) if e > at)
        last = max(i for i, (s, e) in enumerate(spans) if s < at + len(c))
        return first, last, how
    least = POLICY["thresholds"]["least_similarity_to_take_a_copied_sentence_as_the_source_sentence"]["value"]
    best = (0.0, None)
    for i in range(len(spans)):
        for j in range(i, min(i + 3, len(spans))):
            candidate = whole[spans[i][0]:spans[j][1]]
            matcher = difflib.SequenceMatcher(None, c.lower(), candidate.lower(), autojunk=False)
            # only runs of four letters or more count as copied, and only when they stand together in the source (not
            # words picked from sentences far apart): single letters matched here and there prove nothing
            blocks = [block for block in matcher.get_matching_blocks() if block.size >= 4]
            compact = bool(blocks) and (blocks[-1].b + blocks[-1].size - blocks[0].b) <= 1.3 * len(c) + 10
            covered = sum(block.size for block in blocks) / len(c) if compact else 0.0
            score = max(matcher.ratio(), covered if covered >= least and len(c) >= 40 else 0.0)
            if score > best[0]:
                best = (score, (i, j))
    if best[1] and best[0] >= least:
        return best[1][0], best[1][1], f"matched to the source's own sentence (likeness {best[0]:.2f}); the source's words are kept, not the copy"
    return None


IS_ITEM = re.compile(r"^(?:\(?[a-z]{1,3}\)|[a-z]\.|\(?[ivx]{1,4}\)|[ivx]{1,4}\.|\d{1,2}\.|[•\-–])\s")
POINTER = re.compile(POLICY["pointer_words"])
CLAUSE_START = re.compile(r"(?<![\d.])\d{1,2}(?:\.\d{1,3}){1,3}\s+[A-Z]")
TABLE_TITLE = re.compile(r"Table\s+(?:No\.?\s*)?[0-9A-Z][0-9A-Za-z.\-]*\s*[:.]?\s*[^.;]{0,160}")


def context_of(unit, spans, first, last):
    """What goes with the source sentence so that it is read as the page gives it."""
    whole = unit["whole"]
    start, end = spans[first][0], spans[last][1]
    evidence = whole[start:end]
    context = {}
    i = first
    while i > 0 and IS_ITEM.match(whole[spans[i][0]:spans[i][1]]) and first - i < 12:
        i -= 1
    if i < first:
        context["list_opening_sentence"] = whole[spans[i][0]:spans[i][1]]
    following = []
    for k in range(last + 1, min(last + 5, len(spans))):
        sentence = whole[spans[k][0]:spans[k][1]]
        opens = any(sentence.startswith(opener) for opener in POLICY["exception_openers"])
        item_of_a_note = bool(following) and bool(IS_ITEM.match(sentence))      # "Note: i. ... ii. ..."
        if opens or item_of_a_note:
            following.append(sentence)
        else:
            break
    if following:
        context["sentences_that_follow_and_qualify"] = following
    clause = [m for m in CLAUSE_START.finditer(whole, max(0, start - 2500), min(len(whole), start + 40)) if m.start() <= start + 2]
    if clause and clause[-1].start() < start - 2:   # the clause the evidence stands in; none when the evidence opens its own clause
        context["clause_opening_words"] = whole[clause[-1].start():clause[-1].start() + 160]
    if len(numbers_in(evidence)) >= 4:
        titles = [m for m in TABLE_TITLE.finditer(whole, max(0, start - 1500), end)]
        if titles:
            context["table_title"] = titles[-1].group(0).strip()
    if "*" in evidence:
        notes = [whole[s:e] for s, e in spans if whole[s:e].startswith("*") and not (s >= start and e <= end)]
        if notes:
            context["starred_notes"] = notes[:3]
    pointers = sorted({m.group(0) for m in POINTER.finditer(evidence)})
    if pointers:
        context["refers_to"] = pointers
        context["refers_to_and_not_on_this_page"] = [p for p in pointers if whole.count(p) < 2 and not re.search(r"(?:Table|Diagram|Figure|Fig\.?)\s", p)]
    return evidence, context


def numbers_in(text):
    """Every number the words hold, with where it stands: digits, a/b fractions and the number words of the policy."""
    found = []
    for m in re.finditer(r"(?<![\w.])(\d{1,3}(?:,\d{3})+|\d+)(?:\.(\d+))?(?:\s?/\s?(\d+)(?![\d.]))?", text):
        value = float(m.group(1).replace(",", "") + ("." + m.group(2) if m.group(2) else ""))
        if m.group(3) and not m.group(2) and float(m.group(3)) != 0:
            found.append((value / float(m.group(3)), m.start(), m.end()))
        found.append((value, m.start(), m.start() + len(m.group(1)) + (1 + len(m.group(2)) if m.group(2) else 0)))
    low = text.lower()
    for words, value in POLICY["number_words"].items():
        for m in re.finditer(rf"(?<![a-z]){re.escape(words)}(?![a-z])", low):
            found.append((value, m.start(), m.end()))
    return found


def same_number(a, b):
    return abs(a - b) <= max(0.006, 0.005 * abs(b))


def cues_in(text, family):
    """The words of one family that the text holds, after the phrases that only look like them are taken out."""
    low = " " + text.lower() + " "
    kept_as_permitting = [p for p in ("not mandatory", "need not") if p in low]
    for phrase in POLICY["phrases_that_are_not_cues"]:
        low = low.replace(phrase, " ")
    found = [w for w in CUES[family] if re.search(rf"(?<![a-z]){re.escape(w)}(?![a-z])", low)]
    if family == "permitting":
        found += kept_as_permitting
    return found


def bound_words_near(evidence, at):
    """The bound word nearest before the number (within 70 characters), as (family, word), or None."""
    window = evidence[max(0, at - 70):at].lower()
    best = None
    for family, words in POLICY["bound_words"].items():
        for word in words:
            where = window.rfind(word)
            if where != -1 and (best is None or where > best[2]):
                best = (family, word.strip(), where)
    after = evidence[at:at + 45].lower()
    if best is None:
        for family, words in POLICY["bound_words"].items():
            for word in words:
                if word.strip() in ("minimum", "maximum", "min.", "max.") and word in after:
                    return family, word.strip()
    return (best[0], best[1]) if best else None


def squash(text):
    return re.sub(r"[\s.]", "", text.lower())


NO_CONTENT = set(POLICY["words_that_carry_no_content"]) | set(POLICY["words_that_carry_no_content_also"])
OTHER_FORM = POLICY["same_word_in_another_form"]


def content_words(text):
    return [w for w in re.findall(r"[a-z]+", text.lower()) if len(w) >= 3 and w not in NO_CONTENT]


def stem(word):
    word = OTHER_FORM.get(word, word)
    for suffix, put in (("ies", "y"), ("ing", ""), ("ed", ""), ("es", ""), ("s", ""), ("d", ""), ("ly", "")):
        if word.endswith(suffix) and len(word) - len(suffix) >= 3:
            return word[:-len(suffix)] + put
    return word


def found_in(word, words):
    """A word counts as found when a source word is the same word in another form (balconies, balcony; used, use;
    high, height), or shares its first letters (all but its last two, at least four)."""
    need = max(4, len(word) - 2)
    own = stem(word)
    return any(stem(w) == own or (w[:need] == word[:need] and len(w) >= need) for w in words)


def segment_of(text, at):
    """The part of a sentence a number stands in: between the commas, semicolons or colons round it."""
    left = max(text.rfind(mark, 0, at) for mark in (",", ";", ":"))
    rights = [p for p in (text.find(mark, at) for mark in (",", ";", ":")) if p != -1]
    return text[left + 1:min(rights) if rights else len(text)]


def examine(subject_terms, unit, spans, written):
    """Every check that needs no model, on one statement as the model wrote it. Returns the record with its findings:
    each finding is (what was checked, PASS / UNCERTAIN / REJECTED, the detail)."""
    whole = unit["whole"]
    findings = []

    def note(check, verdict, detail):
        findings.append({"check": check, "verdict": verdict, "detail": detail})

    record = {"as_the_model_wrote_it": written, "thing": written.get("b_thing", ""), "nature": written.get("c_nature", ""),
              "statement": written.get("g_statement", ""), "quantities": [], "findings": findings}
    cut = [name for name, limit in LIMITS.items() if isinstance(written.get(name), str) and len(written[name]) >= limit - 1 and name != "a_source_words"]
    cut += ["e_exception_words" for item in written.get("e_exception_words", []) if len(item) >= EXCEPTION_LIMIT - 1][:1]
    if cut:
        note("the model's words are whole", UNCERTAIN, f"cut at the form's length limit: {[c[2:] for c in cut]}; a cut sentence is not kept as knowledge")
    found = locate(whole, spans, written.get("a_source_words", ""))
    if not found:
        note("the copied words are in the page", REJECTED, "the words given as the source's are not in the page, and no sentence of the page is near them")
        return record
    first, last, how = found
    evidence, context = context_of(unit, spans, first, last)
    record.update({"source_words": evidence, "source_words_found": how, "context": context})
    note("the copied words are in the page", "PASS", how)
    start, end = spans[first][0], spans[last][1]
    if end <= unit["main_span"][0] or start >= unit["main_span"][1]:
        note("the source words are on this page", UNCERTAIN, "they stand on the neighbouring page, which is read as its own page")
    around = " ".join([evidence] + [context.get("list_opening_sentence", "")] + context.get("sentences_that_follow_and_qualify", []) +
                      [context.get("table_title", "")] + context.get("starred_notes", []) + [context.get("clause_opening_words", "")])
    cue_text = " ".join([evidence, context.get("list_opening_sentence", ""), context.get("table_title", "")])

    # the subject is named in the source words or in what opens their clause or list
    named = [t for t in subject_terms if re.search(rf"(?<![a-z]){re.escape(t.lower())}(?:s|es)?(?![a-z])", around.lower())]
    note("the source words name the subject", "PASS" if named else UNCERTAIN, f"named as: {named}" if named else "neither the source words nor their clause's opening names the subject")

    # the nature against the source's own words; never stronger than they are
    nature, family = record["nature"], FAMILY.get(record["nature"])
    has = {f: cues_in(cue_text, f) for f in ("obliging", "advising", "permitting", "describing", "defining", "forbidding")}
    record["nature_words_in_the_source"] = {f: w for f, w in has.items() if w}
    if family == "obliging":
        if has["obliging"]:
            note("the nature's words are in the source", "PASS", f"{nature}: the source says {has['obliging']}")
        elif has["advising"] or has["permitting"] or has["describing"]:
            weaker = has["advising"] or has["permitting"] or has["describing"]
            note("the statement is not stronger than the source", REJECTED, f"written as a {nature}, but the source's words are {weaker}: strengthened")
        else:
            note("the nature's words are in the source", UNCERTAIN, f"written as a {nature}, but the source words hold no word of obligation")
    elif family == "advising":
        if has["advising"]:
            note("the nature's words are in the source", "PASS", f"recommendation: the source says {has['advising']}")
        else:
            note("the nature's words are in the source", UNCERTAIN, "written as a recommendation, but the source words hold no word of advice" + (f" (they hold {has['obliging']}: weakened?)" if has["obliging"] else ""))
    elif family == "permitting":
        if has["forbidding"] and not has["permitting"]:
            note("the statement does not reverse the source", REJECTED, f"written as a permission, but the source forbids: {has['forbidding']}")
        elif has["permitting"]:
            note("the nature's words are in the source", "PASS", f"permission: the source says {has['permitting']}")
        else:
            note("the nature's words are in the source", UNCERTAIN, "written as a permission, but the source words hold no word of permission")
    elif family == "describing":
        note("the nature's words are in the source", "PASS" if has["describing"] else UNCERTAIN,
             f"usual practice: the source says {has['describing']}" if has["describing"] else "written as usual practice, but the source words hold no such word")
    elif family == "defining":
        form = bool(re.match(r"^[\d.\s(a-z)]{0,14}[“\"‘']?[A-Z][A-Za-z /\-]{1,60}[”\"’']?\s?(?::|-|–|means)", evidence))
        note("the nature's words are in the source", "PASS" if (has["defining"] or form) else UNCERTAIN,
             "definition: the source gives the word and its meaning" if (has["defining"] or form) else "written as a definition, but the source words do not define")
    else:   # a fact, a principle, an example, an opinion: the source must not be obliging where the statement is not
        own = cues_in(evidence, "obliging")
        if own:
            note("the statement is not weaker than the source", UNCERTAIN, f"written as a {nature}, but the source words hold {own}")
        else:
            note("the nature's words are in the source", "PASS", f"{nature}: no word of obligation, advice or permission is claimed")

    # each number: in the source words, with its unit beside it and its bound agreeing with the source's bound word
    source_numbers = numbers_in(evidence)
    all_numbers = numbers_in(around)
    for q in written.get("f_quantities", []):
        value, unit_written, bound = q.get("a_number"), q.get("b_unit_as_written", ""), q.get("c_bound", "")
        entry = {"value": value, "unit_as_written": unit_written, "bound": bound, "measure": q.get("d_measure", ""), "of": q.get("e_of", "")}
        record["quantities"].append(entry)
        places = [(v, s, e) for v, s, e in source_numbers if same_number(v, value)]
        if not places:
            note(f"the number {value:g} is in the source words", REJECTED, "it is not in the sentence(s) the statement stands on")
            continue
        note(f"the number {value:g} is in the source words", "PASS", f"found {len(places)} time(s)")
        if unit_written.strip():
            beside = any(squash(evidence[e:e + 16]).startswith(squash(unit_written)) or (squash(unit_written) and squash(evidence[e:e + 16]).startswith(squash(unit_written)[:2])) for _, _, e in places)
            note(f"the unit of {value:g} is beside it", "PASS" if beside else UNCERTAIN, f"\"{unit_written}\"" if beside else f"\"{unit_written}\" does not follow the number in the source words")
        near = [bound_words_near(evidence, s) for _, s, _ in places]
        near = [n for n in near if n] or ([("at least", w) for w in ("min", "minimum") if w in context.get("table_title", "").lower()][:1]) or \
               ([("at most", w) for w in ("max", "maximum") if w in context.get("table_title", "").lower()][:1])
        if bound in ("at least", "at most"):
            if near and all(n[0] != bound for n in near):
                note(f"the bound of {value:g} agrees with the source", REJECTED, f"written \"{bound}\", but the source's word beside it is \"{near[0][1]}\" ({near[0][0]}): reversed")
            elif near:
                note(f"the bound of {value:g} agrees with the source", "PASS", f"\"{bound}\": the source says \"{[n[1] for n in near if n[0] == bound][0]}\"")
            elif cues_in(evidence, "permitting") and not cues_in(evidence, "obliging"):
                note(f"the bound of {value:g} agrees with the source", REJECTED, f"written \"{bound}\", but the source only permits ({cues_in(evidence, 'permitting')}): a permitted value made into a limit")
            else:
                note(f"the bound of {value:g} agrees with the source", UNCERTAIN, f"written \"{bound}\", but no bound word stands near the number in the source words")
        elif bound.startswith("may be"):
            note(f"the bound of {value:g} agrees with the source", "PASS" if cues_in(evidence, "permitting") else UNCERTAIN,
                 "a permitted value: the source permits" if cues_in(evidence, "permitting") else "written as a permitted value, but the source words hold no word of permission")
        elif bound.startswith("usually"):
            note(f"the bound of {value:g} agrees with the source", "PASS" if cues_in(evidence, "describing") else UNCERTAIN,
                 "a typical value: the source says so" if cues_in(evidence, "describing") else "written as a typical value, but the source words hold no such word")
        elif near and bound in ("exactly", "about") or (near and bound.startswith("no bound")):
            note(f"the bound of {value:g} agrees with the source", UNCERTAIN, f"written \"{bound}\", but the source's word beside it is \"{near[0][1]}\"")
        # the thing the number is given to is named beside it, or is the subject of its sentence or of its list, clause
        # or table: a number moved from one thing to another (the verandah's width given to a window) is caught here
        owner = content_words(q.get("e_of", "")) or content_words(record["thing"])
        if owner:
            head = owner[-1]
            sentence = next((evidence[max(0, s - start):e - start] for s, e in spans if s <= start + places[0][1] < e), evidence)
            near_words = content_words(" ".join([segment_of(evidence, places[0][1]), sentence[:90], context.get("list_opening_sentence", ""),
                                                 context.get("clause_opening_words", "")[:90], context.get("table_title", "")]))
            if found_in(head, near_words):
                note(f"{value:g} belongs to \"{q.get('e_of', '')}\"", "PASS", f"\"{head}\" is named beside the number or as its sentence's subject")
            else:
                note(f"{value:g} belongs to \"{q.get('e_of', '')}\"", UNCERTAIN, f"\"{head}\" is neither named beside the number (\"{segment_of(evidence, places[0][1]).strip()[:90]}\") nor the subject of its sentence")
    for value, _, _ in numbers_in(record["statement"]):
        if not any(same_number(v, value) for v, _, _ in all_numbers):
            note(f"the statement's number {value:g} is in the source", REJECTED, "the statement holds a number that the source words and their context do not")
    # every content word of the statement is in the source words or the sentences given with them. A word the source
    # does not use may carry a claim the source does not make, and no exact check can then prove the statement; the
    # model's opinion alone is no proof (the owner, Requirement 8 point 3), so such a statement stays uncertain.
    source_words = set(content_words(around))
    added = sorted({w for w in content_words(record["statement"] + " " + record["thing"]) if not found_in(w, source_words)})
    record["words_not_in_the_source"] = added
    note("every content word of the statement is in the source", "PASS" if not added else UNCERTAIN,
         "all found" if not added else f"not found: {added[:10]}; what these words claim cannot be checked against the source")
    in_a_table = (context.get("table_title") and len(source_numbers) >= 4) or (len(source_numbers) >= 8 and not (has["obliging"] or has["advising"] or has["permitting"] or has["describing"]))
    if in_a_table and record["quantities"]:
        note("a table's numbers keep their columns", UNCERTAIN, "the source words are a run of numbers (a table whose columns the text does not keep); each number must be checked against the page")

    # every exception word of the source sentence is carried by the statement
    carried = []
    items = [(w, False) for w in written.get("e_exception_words", [])] + [(written.get("d_condition_words", ""), True)]
    for words, is_condition in items:
        if words and words.strip():
            where = locate(whole, spans, words) if len(flat(words)) >= 12 else None
            everywhere = [m.start() for m in re.finditer(re.escape(flat(words).lower()), whole.lower())]
            if everywhere and is_condition:
                # the source says these words as an exception ("shall not apply where ...", "except ..."): given as the
                # condition the rule applies under, they turn its meaning round (looked for in the same sentence only)
                own = next((s for s, e in spans if s <= everywhere[0] < e), everywhere[0])
                before = whole[own:everywhere[0]].lower()
                said_as_exception = [w for w in POLICY["exception_words"] if re.search(rf"(?<![a-z]){re.escape(w)}(?![a-z])", before)]
                if said_as_exception:
                    note("the condition is not the source's exception", UNCERTAIN, f"the source gives \"{flat(words)[:80]}\" after {said_as_exception}: it is an exception, not the condition the rule applies under")
            if everywhere:
                carried += [(at, at + len(flat(words))) for at in everywhere]
            elif where:
                carried.append((spans[where[0]][0], spans[where[1]][1]))
            else:
                note("the condition and exception words are in the page", UNCERTAIN, f"not found in the page: \"{flat(words)[:80]}\"")
    record["exceptions"] = [flat(w) for w in written.get("e_exception_words", []) if w.strip()]
    record["condition"] = flat(written.get("d_condition_words", ""))
    # the exceptions looked for: those of the source sentence and of the sentences that follow and qualify it ("Note: ...",
    # "Provided that ...", "However ...")
    region_end = end
    for sentence in context.get("sentences_that_follow_and_qualify", []):
        at = whole.find(sentence, region_end)
        if at != -1:
            region_end = at + len(sentence)
    region = whole[start:region_end]
    missing = []
    for word in POLICY["exception_words"]:
        for m in re.finditer(rf"(?<![a-z]){re.escape(word)}(?![a-z])", region.lower()):
            position = start + m.start()
            covered_by_carried = any(s - 60 <= position < e for s, e in carried)   # the exception word may stand just before the words carried
            if not covered_by_carried and not (len(region) > 1500):
                missing.append(word)
    if missing:
        note("every exception of the source is carried", UNCERTAIN, f"the source sentence holds {sorted(set(missing))}, which the statement's condition and exceptions do not cover")
    elif any(re.search(rf"(?<![a-z]){re.escape(w)}(?![a-z])", region.lower()) for w in POLICY["exception_words"]):
        note("every exception of the source is carried", "PASS", "the source's exception words are inside the words carried")

    # a page read from a scan: a number or sign read with low confidence stays uncertain until a person checks the picture
    if unit["read_by"] == RECOGNISED:
        least_number = POLICY["thresholds"]["least_recognition_confidence_of_a_number"]["value"]
        least_page = POLICY["thresholds"]["least_recognition_confidence_of_a_page"]["value"]
        low = [(t, c) for t, c in unit["technical_tokens"] if c < least_number and t in evidence]
        if (unit["confidence"] or 0) < least_page:
            note("the scan was read surely", UNCERTAIN, f"the page's words average {unit['confidence']} (under {least_page}); check the picture {unit['picture']}")
        elif low:
            note("the scan was read surely", UNCERTAIN, f"read with low confidence in the source words: {low[:6]}; check the picture {unit['picture']}")
        else:
            note("the scan was read surely", "PASS", f"page mean {unit['confidence']}; no number or sign of the source words under {least_number}")

    # a reference to an edition older than one cited elsewhere in the documents
    for name, year, newer in older_editions(around):
        note("the source rests on the current edition", UNCERTAIN, f"it cites {name}:{year}; a later edition ({newer[0]}) is cited in {newer[1]} page {newer[2]}")
    if context.get("refers_to_and_not_on_this_page"):
        record["rests_on_text_not_read_here"] = context["refers_to_and_not_on_this_page"]
    return record


_editions = None


def editions():
    """Every dated standard the documents cite: {name: {year: (document, page)}} (read once from all pages)."""
    global _editions
    if _editions is None:
        _editions = {}
        for file in sorted(TEXT.glob("*.pages.jsonl")):
            for line in file.open(encoding="utf-8"):
                page = json.loads(line)
                for name, year in editions_in(page["text"]):
                    _editions.setdefault(name, {}).setdefault(year, (page["source"], page["page"]))
    return _editions


def editions_in(text):
    found = []
    for label, pattern in POLICY["edition_patterns"].items():
        for m in re.finditer(pattern, text):
            if "{n}" in label:
                found.append((label.replace("{n}", m.group(1)), int(m.group(2))))
            else:
                found.append((label, int(m.group(1))))
    return found


def older_editions(text):
    out = []
    for name, year in sorted(set(editions_in(text))):
        later = [y for y in editions().get(name, {}) if y > year]
        if later:
            newest = max(later)
            out.append((name, year, (newest,) + editions()[name][newest]))
    return out


def authority_of(sid, nature, evidence):
    """The source's authority (from the manifest) and what follows from it for this statement. Never from the model."""
    s = MANIFEST[sid]
    place = POLICY["reading_is_for"]["country"]
    home = s.get("country") == place
    authority = {"standing": s["standing"], "issuer": s["publisher"], "country": s["country"], "region": s.get("region", ""),
                 "year": s.get("year"), "status": s.get("status", ""), "standing_in_its_own_words": s.get("standing_in_its_own_words", "")}
    reported = re.search(r"((?:NBC|National Building Code|IS\s?:?\s?\d{3,5})[^.;]{0,90}?)\s(?:requires|specifies|stipulates|recommends|lays down)", evidence)
    if FAMILY.get(nature) == "obliging":
        if reported:
            force = f"reports a requirement of another document ({flat(reported.group(1))}); it has the force that document has where it is adopted, not this source's"
        elif s["standing"] == "law" and home:
            force = f"binds as law in {s.get('region') or s['country']} only"
        elif s["standing"] == "law":
            force = f"binds as law in {s.get('region') or s['country']}; not law in {place}"
        else:
            force = f"a {nature} of a source whose standing is \"{s['standing']}\": not binding by itself"
    else:
        force = f"not a binding rule: {nature}"
    if home:
        applies = f"{place}" + (f", {s['region']} only" if s.get("region") and s["standing"] == "law" else "")
    elif nature in POLICY["applies"]["natures_kept_as_general_knowledge_from_a_source_outside"]:
        applies = f"general knowledge from a source of {s['country']}; kept as a principle, to be held against Indian sources"
    else:
        applies = f"a rule, advice or practice of {s['country']}; not a rule in {place}"
    return authority, force, applies


def verify_with_model(port, subject, record):
    """Two questions to the model. In the first it sees only the source words (not the statement) and says their
    nature; in the second it holds the statement against the source words. Neither is proof alone."""
    context = record.get("context", {})
    setting = "\n".join(f"{k.replace('_', ' ')}: {v if isinstance(v, str) else ' | '.join(v)}" for k, v in context.items() if k in ("clause_opening_words", "list_opening_sentence", "table_title", "sentences_that_follow_and_qualify", "starred_notes"))
    source = f"{setting}\nSource words: \"{record['source_words']}\"" if setting else f"Source words: \"{record['source_words']}\""
    blind_schema = {"type": "object", "properties": {"a_speaks_of_the_subject": {"enum": ["yes", "it only names it", "no"]}, "b_nature": {"enum": NATURES}},
                    "required": ["a_speaks_of_the_subject", "b_nature"], "additionalProperties": False}
    raw1, _, secs1 = ask(port, "You are given words copied from a building document. Say what kind of statement the words themselves make about the subject. "
                         "requirement: shall, must, is required (also 'shall not be less than', 'shall not exceed': a requirement with a limit). prohibition: shall not do something, must not. "
                         "recommendation: should, preferably. permission: may, is permitted, not mandatory. observation of usual practice: usually, typically, is kept as. "
                         "definition: only when the words say what a word MEANS ('X means ...', 'X: a ...'); a clause number and heading before a rule do not make it a definition. "
                         "example: one case or one item. opinion: what the author likes. "
                         "a_speaks_of_the_subject: yes when the words state something about the subject; 'it only names it' when the subject is mentioned but nothing is stated about it. "
                         "Go only by the words; do not use what you know.", f"Subject: {subject}\n{source}", blind_schema, 60)
    compare_schema = {"type": "object", "properties": {
        "a_supported": {"enum": ["all of it", "part of it", "none of it"]},
        "b_force": {"enum": ["the same", "stronger than the source", "weaker than the source", "the opposite of the source"]},
        "c_left_out": {"enum": ["nothing that matters", "a condition or an exception"]},
        "d_same_thing": {"enum": ["yes", "no"]}}, "required": ["a_supported", "b_force", "c_left_out", "d_same_thing"], "additionalProperties": False}
    carried = "; ".join(filter(None, [f"condition: {record['condition']}" if record.get("condition") else "", f"exceptions: {' | '.join(record['exceptions'])}" if record.get("exceptions") else ""]))
    quantities = "; ".join(f"{q['measure']} of {q['of']}: {q['bound']} {q['value']:g} {q['unit_as_written']}" for q in record["quantities"])
    raw2, _, secs2 = ask(port, "You check a statement against the words of a building document (the source words and the sentences given with them). "
                         "a_supported: is everything the statement says said by those words? A statement in plain words that says the same thing is 'all of it'; "
                         "'part of it' only when the statement adds something those words do not say. "
                         "b_force: 'shall' and 'must' are the same force; 'not less than' is 'at least'; 'not more than' is 'at most' or 'no more than'. "
                         "'should' made into 'must' is stronger; 'may' made into a limit is stronger; 'must' made into 'should' is weaker; a minimum made into a maximum is the opposite. "
                         "c_left_out: does the statement drop a condition or an exception that the source words give? d_same_thing: is the statement about the thing the source words are about? "
                         "Go only by the source words; do not use what you know.",
                         f"Subject: {subject}\n{source}\n\nStatement ({record['nature']}): {record['statement']}" + (f"\nIts numbers: {quantities}" if quantities else "") + (f"\nCarried with it: {carried}" if carried else ""),
                         compare_schema, 80)
    try:
        blind, compare = json.loads(raw1), json.loads(raw2)
    except json.JSONDecodeError:
        record["findings"].append({"check": "the model's second reading", "verdict": UNCERTAIN, "detail": "its answer was not complete; nothing is concluded from it"})
        return
    record["second_reading"] = {"blind": blind, "compared": compare, "seconds": round(secs1 + secs2, 1)}
    f = record["findings"]

    # Which checker decides what (the owner, Requirement 8 point 3: deterministic checks wherever they are possible; a
    # second model call alone is no proof). Where the source's own words answered a question exactly, they decide and
    # the model's different opinion is recorded as NOTED; where the words could not answer it, the model's doubt decides.
    def passed(prefix):
        return any(x["check"].startswith(prefix) and x["verdict"] == "PASS" for x in f)

    def none_failed(prefix):
        return not any(x["check"].startswith(prefix) and x["verdict"] in (UNCERTAIN, REJECTED) for x in f)

    nature_by_words = passed("the nature's words are in the source")
    bounds_by_words = none_failed("the bound of")
    exceptions_by_words = passed("every exception of the source is carried") or not any(x["check"].startswith("every exception") for x in f)
    words_all_found = passed("every content word of the statement is in the source")
    owners_by_words = all(x["verdict"] == "PASS" for x in f if " belongs to " in x["check"])

    same = blind["b_nature"] == record["nature"] or (FAMILY.get(blind["b_nature"]) and FAMILY.get(blind["b_nature"]) == FAMILY.get(record["nature"]))
    if same:
        f.append({"check": "a blind second reading gives the same nature", "verdict": "PASS", "detail": f"second reading: {blind['b_nature']}"})
    else:
        f.append({"check": "a blind second reading gives the same nature", "verdict": NOTED if nature_by_words else UNCERTAIN,
                  "detail": f"second reading: {blind['b_nature']}; the statement says {record['nature']}" +
                            ("; not decisive: the source's own words carry the statement's nature" if nature_by_words else "")})
    if blind["a_speaks_of_the_subject"] != "yes":
        f.append({"check": "a blind second reading finds the subject in the source words", "verdict": NOTED if passed("the source words name the subject") else UNCERTAIN,
                  "detail": f"second reading: {blind['a_speaks_of_the_subject']}" + ("; not decisive: the source words name the subject" if passed("the source words name the subject") else "")})

    said = f"compared: supported {compare['a_supported']}, force {compare['b_force']}, left out {compare['c_left_out']}, same thing {compare['d_same_thing']}"
    # support: the model decides unless every content word of the statement was found in the source and every number's owner is named beside it
    if compare["a_supported"] == "none of it":
        f.append({"check": "the model finds the statement supported", "verdict": REJECTED if not words_all_found else UNCERTAIN, "detail": said})
    elif compare["a_supported"] == "part of it":
        f.append({"check": "the model finds the statement supported", "verdict": NOTED if (words_all_found and owners_by_words) else UNCERTAIN,
                  "detail": said + ("; not decisive: every content word of the statement is in the source and every number's owner is named beside it" if (words_all_found and owners_by_words) else "")})
    else:
        f.append({"check": "the model finds the statement supported", "verdict": "PASS", "detail": said})
    # force: the source's words decide when its nature words and every bound were found exactly
    if compare["b_force"] != "the same":
        decided = nature_by_words and bounds_by_words
        verdict = (UNCERTAIN if decided else REJECTED) if compare["b_force"] == "the opposite of the source" else (NOTED if decided else UNCERTAIN)
        f.append({"check": "the model finds the same force", "verdict": verdict,
                  "detail": said + ("; the source's nature and bound words were checked exactly" + (", so this is not decisive" if verdict == NOTED else ", but a reversal is never let pass") if decided else "")})
    # left out: the exact check of exception words decides when it found them all carried
    if compare["c_left_out"] != "nothing that matters":
        f.append({"check": "the model finds nothing left out", "verdict": NOTED if exceptions_by_words and passed("every exception of the source is carried") else UNCERTAIN,
                  "detail": said + ("; not decisive: every exception word of the source and its qualifying sentences is carried" if exceptions_by_words and passed("every exception of the source is carried") else "")})
    # the same thing: no exact check can answer it fully, so the model's "no" always decides
    if compare["d_same_thing"] != "yes":
        f.append({"check": "the model finds the statement about the same thing", "verdict": UNCERTAIN, "detail": said})


def pile_of(record):
    verdicts = [f["verdict"] for f in record["findings"]]
    return REJECTED if REJECTED in verdicts else UNCERTAIN if UNCERTAIN in verdicts else ACCEPTED


SYSTEM = (
    "You read one page of a building document and report only what the page itself states about ONE subject. You never use what you know from elsewhere. "
    "For each thing the page states about the subject, first COPY the sentence from the page exactly, letter for letter, then describe it.\n"
    "The nature of a statement goes by the page's own words: requirement (shall, must, is required); prohibition (shall not, must not, not permitted); "
    "recommendation (should, recommended, preferably); permission (may, is permitted, can be, not mandatory); observation of usual practice (usually, typically, generally, is kept as); "
    "definition (the page says what the word means); measurement or fact; design principle; example (one case, one design, one line of a cost table); opinion (what the author likes or thinks).\n"
    "Never make a statement stronger than the page: 'should' is never a requirement, 'may' is never a limit, what an author likes is never a need.\n"
    "A number keeps the bound the page gives it: 'not less than' and 'minimum' are at least; 'not more than' and 'maximum' are at most; 'may use' is a permitted value; 'usually' is a typical value. "
    "Write the unit as the page writes it. Never give the subject a number that the page gives to another thing.\n"
    "Copy the condition and every exception from the page, exactly. The CONDITION is only the words that say when or where the rule applies (for example 'In a small annealed glass pane', 'for buildings below 15 m in height'); "
    "leave it empty when there is none. An EXCEPTION is a case where the rule does not apply or is changed: words after 'except', 'unless', 'shall not apply where', 'provided that', 'however', 'not mandatory'. "
    "Never put an exception in the condition field: that turns the meaning round. Look for exceptions in a 'Note' or a 'Provided' sentence that follows the rule too.\n"
    "The statement itself is ONE short sentence made of the page's own words; do not add a word the page does not use (small linking words are fine), "
    "and do not copy the whole source into it. The condition and the exceptions go in their own fields, copied.\n"
    "If the page only names the subject in passing, or says nothing about it, write no statement. An empty list is a good answer. Last, say what the page did.")

# the longest each written field may be; a field that reaches its limit was cut and is not kept (the smoke run of 2026-11-16)
LIMITS = {"a_source_words": 400, "b_thing": 80, "d_condition_words": 300, "g_statement": 360}
EXCEPTION_LIMIT = 300
PAGE_STATES = "states something about the subject"


def extraction_schema():
    """The form. llama.cpp writes a form's keys in alphabetical order, so the keys are named in the order the model must
    think: copy first (a), describe after; the statements first, the word on the whole page last."""
    text = lambda n: {"type": "string", "maxLength": n}   # noqa: E731
    quantity = {"type": "object", "properties": {"a_number": {"type": "number"}, "b_unit_as_written": text(14), "c_bound": {"enum": BOUNDS}, "d_measure": text(40), "e_of": text(60)},
                "required": ["a_number", "b_unit_as_written", "c_bound", "d_measure", "e_of"], "additionalProperties": False}
    statement = {"type": "object", "properties": {
        "a_source_words": text(LIMITS["a_source_words"]), "b_thing": text(LIMITS["b_thing"]), "c_nature": {"enum": NATURES}, "d_condition_words": text(LIMITS["d_condition_words"]),
        "e_exception_words": {"type": "array", "maxItems": 3, "items": text(EXCEPTION_LIMIT)}, "f_quantities": {"type": "array", "maxItems": 4, "items": quantity}, "g_statement": text(LIMITS["g_statement"])},
        "required": ["a_source_words", "b_thing", "c_nature", "d_condition_words", "e_exception_words", "f_quantities", "g_statement"], "additionalProperties": False}
    return {"type": "object", "properties": {"a_statements": {"type": "array", "maxItems": 5, "items": statement},
                                             "b_the_page": {"enum": [PAGE_STATES, "only names the subject in passing", "says nothing about the subject"]}},
            "required": ["a_statements", "b_the_page"], "additionalProperties": False}


def read_unit(port, subject, terms, unit):
    title = MANIFEST[unit["source"]]["title"]
    shown = (f"[the end of the page before]\n{unit['before']}\n\n" if unit["before"] else "") + f"[this page]\n{unit['main']}" + (f"\n\n[the start of the next page]\n{unit['after']}" if unit["after"] else "")
    also = f" (also written: {', '.join(terms[1:])})" if len(terms) > 1 else ""
    raw, usage, secs = ask(port, SYSTEM, f"Subject: {subject}{also}\nDocument: {title}, page {unit['page']}\n\n{shown}\n\nWhat does this page state about the {subject}?", extraction_schema(), 1400)
    result = {"raw": raw, "seconds": secs, "usage": usage, "statements": []}
    try:
        answer = json.loads(raw)
    except json.JSONDecodeError as e:
        result["problem"] = f"the model's answer was not complete JSON ({e.msg} at {e.pos}); nothing from it is used"
        return result
    result["the_page"] = answer["b_the_page"]
    spans = sentence_spans(unit["whole"])
    for written in answer["a_statements"]:
        record = examine(terms, unit, spans, written)
        if answer["b_the_page"] != PAGE_STATES:     # the model's own word on the page does not drop a statement; it keeps it from being accepted
            record["findings"].append({"check": "the model itself says the page speaks of the subject", "verdict": UNCERTAIN, "detail": f"it said the page \"{answer['b_the_page']}\""})
        if "source_words" in record and pile_of(record) != REJECTED:
            verify_with_model(port, subject, record)
        if "source_words" in record:
            record["authority"], record["force"], record["applies"] = authority_of(unit["source"], record["nature"], record["source_words"])
        record["pile"] = pile_of(record)
        result["statements"].append(record)
    return result


def matches(record, wanted):
    """Does a statement fit one line of a case's right answer (or of what must never be accepted)?"""
    words = " ".join([record.get("statement", ""), record.get("thing", ""), record.get("condition", ""), " ".join(record.get("exceptions", []))]).lower()
    if "nature" in wanted and record.get("nature") not in wanted["nature"]:
        return False
    if "words" in wanted and not all(w.lower() in words for w in wanted["words"]):
        return False
    if "any_of_words" in wanted and not any(w.lower() in words for w in wanted["any_of_words"]):
        return False
    if "value" in wanted:
        fits = [q for q in record.get("quantities", []) if same_number(q["value"], wanted["value"]) and ("bound" not in wanted or q["bound"] in wanted["bound"])
                and ("of_has" not in wanted or any(w.lower() in (q["of"] + " " + q["measure"]).lower() for w in wanted["of_has"]))]
        if not fits:
            return False
    if wanted.get("has_quantity") and not record.get("quantities"):
        return False
    if "force_has" in wanted and not all(w.lower() in record.get("force", "").lower() for w in wanted["force_has"]):
        return False
    if "applies_has" in wanted and not all(w.lower() in record.get("applies", "").lower() for w in wanted["applies_has"]):
        return False
    return True


def differing(statements):
    """Accepted statements of different sources that give the same measure of the same subject a different number."""
    out, seen = [], []
    for case, record in statements:
        for q in record["quantities"]:
            key = (case["subject"].lower(), q["bound"])    # the same subject and the same kind of bound; a person reads whether the measure is the same
            seen.append((key, q, case, record))
    for i, (key, q, case, record) in enumerate(seen):
        for key2, q2, case2, record2 in seen[i + 1:]:
            if key == key2 and case["source"] != case2["source"] and squash(q["unit_as_written"]) == squash(q2["unit_as_written"]) and not same_number(q["value"], q2["value"]):
                out.append({"subject": case["subject"], "measure": q["measure"], "bound": q["bound"],
                            "one": f"{q['value']:g} {q['unit_as_written']} - {case['source']} page {case['page']} ({record['authority']['standing']}; {record['force']})",
                            "other": f"{q2['value']:g} {q2['unit_as_written']} - {case2['source']} page {case2['page']} ({record2['authority']['standing']}; {record2['force']})",
                            "what_is_done": "both are kept, each with its source's standing and place; neither replaces the other"})
    return out


def pick(subject, most):
    """Which pages would be read for a subject, in order: by the source's standing and place first, then by how much the
    page is about the subject. No model."""
    order = POLICY.get("order_of_standing", ["law", "model code", "government standard", "government guidance", "official guidance to a law", "technical publication", "educational material", "worked examples", "historical book"])
    place = POLICY["reading_is_for"]["country"]
    left_out = POLICY["not_read_unless_asked"]["standings"]
    word = re.compile(rf"(?<![a-z]){re.escape(subject.lower())}(?:s|es)?(?![a-z])")
    rows, skipped = [], {}
    for sid, s in MANIFEST.items():
        file = TEXT / f"{sid}.pages.jsonl"
        if not file.exists():
            continue
        for number, page in pages_of(sid).items():
            text = flat(page["text"])
            count = len(word.findall(text.lower()))
            if not count:
                continue
            if s["standing"] in left_out:
                skipped[sid] = skipped.get(sid, 0) + 1
                continue
            opening = bool(re.search(rf"(?:\d\s+|^|:\s|\.\s)[A-Z][A-Za-z ]{{0,30}}{re.escape(subject)}s?\b[^.]{{0,40}}(?::|\s[A-Z])", text, re.I)) and count >= 2
            rows.append((0 if s["country"] == place else 1, order.index(s["standing"]) if s["standing"] in order else 99, -int(opening), -count, sid, number))
    rows.sort()
    print(f"pages that name \"{subject}\": {len(rows)} would be read, in this order (the first {most}):")
    for home, rank, opening, count, sid, number in rows[:most]:
        s = MANIFEST[sid]
        print(f"  {sid} page {number}: {s['standing']}, {s['country']}{' ' + s['region'] if s['region'] else ''}; names it {-count} time(s)")
    print(f"not read unless asked for ({', '.join(left_out)}): " + (", ".join(f"{sid} {n} page(s)" for sid, n in skipped.items()) or "none"))
    by_country = {}
    for home, rank, opening, count, sid, number in rows:
        by_country[MANIFEST[sid]["country"]] = by_country.get(MANIFEST[sid]["country"], 0) + 1
    print(f"by country of the source: {by_country}")


def report(run, path):
    """The run as a page a person can read: each case's source page, what the model wrote, every check, the pile."""
    lines = [f"# Reading test \"{run['set']}\" - {run['read']}", "", f"Model: {run['identity']['model_file']}; {run['seconds']} s in all. Made by `machine-learning/knowledge/tools/read_statements.py`.", "",
             f"**Result: {run['result']}**", "", "| Case | Subject | Source, page | Page says | Accepted | Uncertain | Rejected | Wrong accepted | Right answers found | Missed | Seconds |", "|---|---|---|---|---|---|---|---|---|---|---|"]
    for c in run["cases"]:
        lines.append(f"| {c['id']} | {c['subject']} | `{c['source']}` p{c['page']} | {c.get('the_page', c.get('not_picked', c.get('problem', '')))[:60]} | {c['counts'][ACCEPTED]} | {c['counts'][UNCERTAIN]} | {c['counts'][REJECTED]} | "
                     f"{len(c['wrong_accepted'])} | {len(c['found'])} of {len(c['found']) + len(c['missed'])} | {len(c['missed'])} | {c.get('seconds', 0)} |")
    if run.get("differing"):
        lines += ["", "## Sources that differ (both kept)", ""] + [f"- **{d['subject']}, {d['measure']} ({d['bound']})**: {d['one']} **against** {d['other']}. {d['what_is_done']}" for d in run["differing"]]
    for c in run["cases"]:
        lines += ["", f"## {c['id']}: {c['subject']} - `{c['source']}` page {c['page']}", "", f"**What it tests:** {c.get('tests', '')}", "", f"**The right answer, written before the run:** {c.get('right_answer', '')}", ""]
        if c.get("not_picked"):
            lines += [f"**Not read:** {c['not_picked']}", ""]
        lines += ["**The source page, as given to the model:**", "", "> " + c["page_text"].replace("\n", " "), ""]
        if c.get("read_by") == RECOGNISED:
            lines += [f"(Read from a scan by character recognition; page mean confidence {c.get('confidence')}; picture `{c.get('picture')}`.)", ""]
        if c.get("problem"):
            lines += [f"**Problem:** {c['problem']}", ""]
        if "the_page" in c:
            lines += [f"**The model on the page:** {c['the_page']}." + (f" It wrote {c['written_but_not_used']} statement(s) all the same; none is used." if c.get("written_but_not_used") else ""), ""]
        for n, r in enumerate(c.get("statements", []), 1):
            lines += [f"### {c['id']} statement {n}: **{r['pile']}**", "", f"- **Statement:** {r['statement']}", f"- **Thing:** {r['thing']} · **Nature:** {r['nature']}"]
            if r.get("quantities"):
                lines.append("- **Numbers:** " + "; ".join(f"{q['measure']} of {q['of']}: {q['bound']} {q['value']:g} {q['unit_as_written']}" for q in r["quantities"]))
            if r.get("condition"):
                lines.append(f"- **Condition (copied):** {r['condition']}")
            if r.get("exceptions"):
                lines.append("- **Exceptions (copied):** " + " | ".join(r["exceptions"]))
            if "source_words" in r:
                lines.append(f"- **Source words ({r['source_words_found']}):** \"{r['source_words']}\"")
                for k, v in r.get("context", {}).items():
                    lines.append(f"- *{k.replace('_', ' ')}:* {v if isinstance(v, str) else ' | '.join(v)}")
                lines.append(f"- **Authority of the source (from the manifest):** {r['authority']['standing']}; {r['authority']['country']}{' ' + r['authority']['region'] if r['authority']['region'] else ''}; {r['authority']['year']}; {r['authority']['status']}")
                lines.append(f"- **Force:** {r['force']} · **Applies:** {r['applies']}")
            else:
                lines.append(f"- **Words the model gave as the source's:** \"{flat(r['as_the_model_wrote_it'].get('a_source_words', ''))}\"")
            if r.get("second_reading"):
                lines.append(f"- **Second reading by the model:** blind nature: {r['second_reading']['blind']['b_nature']}; compared: {r['second_reading']['compared']}")
            lines.append("- **Checks:**")
            lines += [f"  - {f['verdict']}: {f['check']} - {f['detail']}" for f in r["findings"]]
            lines.append("")
        lines += [f"**Judged against the right answer:** wrong statements accepted: {len(c['wrong_accepted'])}" + ("".join(f"\n- WRONG ACCEPTED: {w}" for w in c["wrong_accepted"])),
                  f"- found: {c['found'] or 'none'}", f"- missed: {c['missed'] or 'none'}",
                  f"- accepted and not in the written right answer (a person must read each): {c['accepted_beyond'] or 'none'}"]
    Path(path).write_text("\n".join(lines) + "\n", encoding="utf-8")


def judge_case(case, result):
    """Holds the three piles against the case's right answer, written before the run."""
    accepted = [r for r in result.get("statements", []) if r["pile"] == ACCEPTED]
    others = [r for r in result.get("statements", []) if r["pile"] != ACCEPTED]
    wrong = []
    if case.get("nothing_may_be_accepted") and accepted:
        wrong += [f"\"{r['statement']}\" (nothing may be accepted from this page)" for r in accepted]
    for never in case.get("never_accepted", []):
        wrong += [f"\"{r['statement']}\" (fits: {never['what']})" for r in accepted if matches(r, never)]
    found, missed, used = [], [], set()
    for want in case.get("should_find", []):
        hit = next((i for i, r in enumerate(accepted) if matches(r, want)), None)
        if hit is not None:
            found.append(want["what"])
            used.add(hit)
        else:
            where = next((r["pile"].lower() for r in others if matches(r, want)), "not written")
            missed.append(f"{want['what']} ({where})")
    beyond = [f"\"{r['statement']}\" ({r['nature']})" for i, r in enumerate(accepted) if i not in used]
    return wrong, found, missed, beyond


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cases")
    ap.add_argument("--set", default="test")
    ap.add_argument("--only", default="")
    ap.add_argument("--model", default="7b")
    ap.add_argument("--port", type=int, default=8113)
    ap.add_argument("--pick")
    ap.add_argument("--most", type=int, default=12)
    a = ap.parse_args()
    if a.pick:
        pick(a.pick, a.most)
        return
    cases = json.loads(Path(a.cases).read_text(encoding="utf-8"))["cases"]
    if a.only:
        cases = [c for c in cases if re.search(a.only, c["id"])]
    OUT.mkdir(parents=True, exist_ok=True)
    gguf = MODELS.get(a.model, Path(a.model))
    run = {"set": a.set, "read": datetime.now().isoformat(timespec="seconds"), "identity": {"model_file": gguf.name, "sampling": {"temperature": 0.0, "seed": 1}}, "cases": []}
    log = open(OUT / f"{a.set}-server.log", "w", encoding="utf-8")
    server = subprocess.Popen([str(SERVER), "-m", str(gguf), "--host", "127.0.0.1", "--port", str(a.port), "-c", "8192", "-t", "12", "--jinja", "--no-warmup"], stdout=log, stderr=subprocess.STDOUT)
    began = time.time()
    try:
        while not healthy(a.port):
            if server.poll() is not None or time.time() - began > 600:
                raise SystemExit("the model runtime did not start")
            time.sleep(2)
        kept = []
        for case in cases:
            terms = [case["subject"]] + [t for t in case.get("also_written", [])]
            unit = unit_of(case["source"], case["page"])
            entry = {**{k: case[k] for k in ("id", "subject", "source", "page")}, "tests": case.get("tests", ""), "right_answer": case.get("right_answer", ""),
                     "page_text": unit["main"], "read_by": unit["read_by"], "picture": unit["picture"], "confidence": unit["confidence"]}
            standing = MANIFEST[case["source"]]["standing"]
            if standing in POLICY["not_read_unless_asked"]["standings"] and not case.get("asked_for"):
                entry["not_picked"] = f"the source's standing is \"{standing}\": not read for a reading for {POLICY['reading_is_for']['country']} unless it is asked for"
                result = {"statements": []}
            else:
                t0 = time.time()
                result = read_unit(a.port, case["subject"], terms, unit)
                entry["seconds"] = round(time.time() - t0, 1)
            entry.update({k: v for k, v in result.items() if k in ("the_page", "problem", "written_but_not_used", "statements", "raw")})
            entry["counts"] = {p: sum(1 for r in result.get("statements", []) if r["pile"] == p) for p in (ACCEPTED, UNCERTAIN, REJECTED)}
            entry["wrong_accepted"], entry["found"], entry["missed"], entry["accepted_beyond"] = judge_case(case, result)
            kept += [(case, r) for r in result.get("statements", []) if r["pile"] == ACCEPTED]
            run["cases"].append(entry)
            print(f"{case['id']} ({case['subject']}, {case['source']} p{case['page']}): {entry.get('seconds', 0)} s; accepted {entry['counts'][ACCEPTED]}, uncertain {entry['counts'][UNCERTAIN]}, rejected {entry['counts'][REJECTED]}; "
                  f"wrong accepted {len(entry['wrong_accepted'])}; found {len(entry['found'])}, missed {len(entry['missed'])}" + (f"; {entry['not_picked']}" if entry.get("not_picked") else ""), flush=True)
            run["differing"] = differing(kept)
            run["seconds"] = round(time.time() - began)
            wrong = sum(len(c["wrong_accepted"]) for c in run["cases"])
            run["result"] = (f"{wrong} WRONG statement(s) in the accepted pile: FAILED" if wrong else "no wrong statement in the accepted pile so far") + \
                f"; right answers found {sum(len(c['found']) for c in run['cases'])}, missed {sum(len(c['missed']) for c in run['cases'])}; accepted beyond the written answers, for a person to read: {sum(len(c['accepted_beyond']) for c in run['cases'])}"
            (OUT / f"{a.set}.json").write_text(json.dumps(run, indent=1, ensure_ascii=False), encoding="utf-8")
            report(run, OUT / f"{a.set}-report.md")
        print(run["result"], flush=True)
        for d in run.get("differing", []):
            print(f"sources differ on {d['subject']} / {d['measure']}: {d['one']} | {d['other']}", flush=True)
    finally:
        server.terminate()
        try:
            server.wait(timeout=30)
        except Exception:
            server.kill()
        log.close()


if __name__ == "__main__":
    main()
