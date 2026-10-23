# NEXA knowledge from documents: the checks a statement must pass before it may change what NEXA builds
# (plan NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22, M1). One set of checks for every part; no part is named.
#
# The reading of 2026-10-22 showed the passage-level checks were not enough: a 900-character passage that names the
# part somewhere and holds the number somewhere let through "inside wall: at least 150 mm" and "through soil: at least
# 150 mm", both read off a sentence about the foundation's own thickness. A statement now holds only when ONE sentence of
# its passage carries all of it: the part, the number, and the measure or the other part it names.
#
#   sentence_holding(passage, groups, number) -> the sentence, or None
#   check_statement(entry, terms, passage, regulation) -> (usable_to_build, reason)
import re

# words a sentence uses for a measure (how documents write sizes; not a list of parts)
MEASURE_WORDS = {
    "length": ["length", "long"], "width": ["width", "wide", "breadth"], "height": ["height", "high", "tall", "headroom"],
    "depth": ["depth", "deep"], "thickness": ["thickness", "thick"], "diameter": ["diameter"], "area": ["area"],
    "clear width": ["width", "wide", "clear"], "clear height": ["height", "headroom", "clear"], "share of floor area": ["area", "floor"],
    "rise": ["rise"], "going": ["going"], "pitch": ["pitch", "slope", "angle"],
}
STOP = {"a", "an", "the", "of", "or", "and", "to", "for", "in", "on", "at", "by", "with", "any", "other", "its", "their"}


def sentences(text):
    """A passage cut into sentences and numbered clauses: regulations write rules as "c. the minimum ... should be ..."."""
    t = " ".join((text or "").split())
    parts = re.split(r"(?<=[.;:])\s+(?=[A-Z(\d]|[a-z]\.\s)|\s(?=[a-z]\.\s)|\s(?=\(\w\)\s)", t)
    return [p.strip() for p in parts if p and p.strip()]


def word_in(sentence, word):
    w = word.lower().strip()
    if len(w) < 3:
        return False
    return re.search(rf"(?<![a-z]){re.escape(w)}(?:s|es)?(?![a-z])", sentence.lower()) is not None


def number_forms(value):
    v = float(value)
    forms = {f"{v:g}"}
    if v == int(v):
        forms.add(str(int(v)))
        if v >= 1000:
            forms.add(f"{v:,.0f}")
    if 0 < v < 1:
        forms.add(f"{v:g}".lstrip("0"))
        frac = {0.5: "1/2", 0.25: "1/4", 0.2: "1/5", 0.1: "1/10", 0.05: "1/20"}
        if v in frac:
            forms.add(frac[v])
    return forms


def number_in_sentence(sentence, value):
    t = sentence.replace(" ", " ")
    return any(re.search(rf"(?<![\d.]){re.escape(f)}(?![\d])", t) for f in number_forms(value))


def head_words(name):
    """The words of a name that carry it ("external escape stair" -> external, escape, stair)."""
    return [w for w in re.findall(r"[a-z]+", (name or "").lower()) if w not in STOP and len(w) >= 3]


def sentence_holding(passage, groups, number=None):
    """The first sentence holding one word of EVERY group (and the number, when one is given); None when no sentence does."""
    for s in sentences(passage):
        if number not in (None, 0) and not number_in_sentence(s, number):
            continue
        if all(any(word_in(s, w) for w in g) for g in groups if g):
            return s
    return None


def check_statement(entry, terms, passage, regulation):
    """Whether a checked statement may drive what NEXA builds, and why. `terms`: the part's name and the other names the
    reading found for it. Only a regulation's sizes and placements with a number held in one sentence may drive the
    build; everything else is shown to the person as what the documents say, never built from, until the person marks
    it right."""
    kind = entry.get("kind")
    value = entry.get("value")
    part_words = [t for t in terms if t]
    if kind == "size":
        measure = (entry.get("measure") or "").lower()
        of = entry.get("of") or ""
        of_words = head_words(of) if of else []
        groups = [part_words + of_words, MEASURE_WORDS.get(measure, [measure])]
        s = sentence_holding(passage, groups, value)
        if not s:
            return False, "the part, the measure and the number are not in one sentence of the passage"
        if of_words and not any(word_in(s, w) for w in part_words):
            return False, "the size is of '" + of + "', not of the part itself"
        # what the size is OF must be the part (one of its names), not a piece of it or something beside it: the reading
        # of 2026-10-22 gave a stair's riser ("height at most 150 mm"), its tread and its landing, and a window's glass
        # and pane, as sizes of the stair and the window - built from, they would have made the stair 0.15 m tall
        # its own name only: the reading's other words for a part hold its pieces too (a staircase's "tread", a window's
        # "pane"), so they never stand for the part here; "stair" and "staircase" are one word, one the start of the other
        own = set(head_words(part_words[0])) if part_words else set()
        same = lambda a, b: a == b or (min(len(a), len(b)) >= 4 and (a.startswith(b) or b.startswith(a)))
        if of_words and not any(same(o, w) for o in of_words for w in own):
            return False, "the size is of the " + of + ", not of the part itself: shown, not built from"
        if not regulation:
            return False, "a size from a book, not a regulation: shown, not built from"
        return True, "one sentence of a regulation holds the part, the measure and the number: \"" + s[:200] + "\""
    if kind == "placement":
        other = head_words(entry.get("to"))
        groups = [part_words, other]
        s = sentence_holding(passage, groups, value if value else None)
        if not s:
            return False, "the part, the other thing it is placed by" + (" and the number" if value else "") + " are not in one sentence of the passage"
        if not value:
            return False, "a placement without a number: shown, not built from"
        if not regulation:
            return False, "a placement from a book, not a regulation: shown, not built from"
        return True, "one sentence of a regulation holds the part, the other thing and the number: \"" + s[:200] + "\""
    if kind in ("needs", "relation"):
        other = head_words(entry.get("part") if kind == "needs" else entry.get("to"))
        s = sentence_holding(passage, [part_words, other])
        if not s:
            return False, "the part and what it " + ("needs" if kind == "needs" else "is related to") + " are not in one sentence of the passage"
        return False, "held in one sentence; what a part needs is shown, not built from, until the person marks it right: \"" + s[:200] + "\""
    return False, "what a part is and is for is shown, never built from"


# ---- the case a rule is for, in the store's condition language (backend/libs/knowledge/claim_store.hpp,
#      ApplicabilityFilter): "<key> >= N", "<key> <= N", "<key> == N". Only the thing's height and its number of
#      storeys are read; a case NEXA cannot judge (a building's use, an "if" or "where" clause) is returned as such,
#      and a rule with one is shown, never built from - a rule for another case must not size this thing.
NUM_WORDS = {"single": 1, "one": 1, "two": 2, "three": 3, "four": 4, "five": 5, "six": 6, "seven": 7, "eight": 8}
LESS = ("not exceeding", "not more than", "up to", "less than", "at most", "no more than", "below")
STOREYS = r"stor(?:e)?(?:y|ys|ies|eys)"


def _n(word):
    return NUM_WORDS.get(word) if word in NUM_WORDS else int(word)


def conditions(text):
    """(conditions, unjudged): the case a rule's own words set, as conditions NEXA can test, and what it cannot judge."""
    t = " ".join((text or "").lower().replace("-", " ").split())
    conds, unjudged = [], []
    for m in re.finditer(r"(not exceeding|not more than|up to|less than|at most|no more than|below|exceeding|more than|over|greater than|at least)\s+(\d+(?:\.\d+)?)\s*m\b(?:\s+in)?\s+(?:height|high)", t):
        conds.append(f"height_m {'<=' if m.group(1) in LESS else '>='} {m.group(2)}")
    for m in re.finditer(rf"\b(single|one|two|three|four|five|six|seven|eight|\d+)\s+{STOREYS}\b", t):
        before = t[max(0, m.start() - 16):m.start()]
        if re.search(r"(more than|over|exceeding|not more than|up to|no more than|at most)\s*$", before):
            continue   # counted by the two forms below
        conds.append(f"storeys == {_n(m.group(1))}")
    # one alternation, so "not more than three" is read once, as "not more than", never again as "more than"
    for m in re.finditer(rf"\b(not more than|not exceeding|up to|no more than|at most|more than|over|exceeding)\s+(one|two|three|four|five|six|seven|eight|\d+)\s+{STOREYS}\b", t):
        conds.append(f"storeys <= {_n(m.group(2))}" if m.group(1) in LESS else f"storeys >= {_n(m.group(2)) + 1}")
    for m in re.finditer(rf"\b(one|two|three|four|five|six|seven|eight|\d+)\s+or more\s+{STOREYS}\b", t):
        conds.append(f"storeys >= {_n(m.group(1))}")
    for m in re.finditer(r"\b(non residential|residential|dwelling(?:house)?s?|commercial|industrial|institutional|if|where|unless|except|only|number of)\b", t):
        unjudged.append(m.group(1))
    return sorted(set(conds)), sorted(set(unjudged))


def holding_sentence(entry, terms, passage):
    """The one sentence that holds a size or a placement, as check_statement found it; None when none does."""
    kind, value, part_words = entry.get("kind"), entry.get("value"), [t for t in terms if t]
    if kind == "size":
        measure = (entry.get("measure") or "").lower()
        return sentence_holding(passage, [part_words + head_words(entry.get("of") or ""), MEASURE_WORDS.get(measure, [measure])], value)
    if kind == "placement":
        return sentence_holding(passage, [part_words, head_words(entry.get("to"))], value if value else None)
    return None


def bound_in(sentence, said, measure=""):
    """The bound as the holding sentence writes it for THIS measure: "minimum thickness" bounds the thickness from below
    whatever the reading called it ("about" for the table rows of 2026-10-22), "or 140mm whichever is the greatest" too.
    A "not exceeding 3.5m" in the same row bounds the height or the length the row is for, not this measure, so only a
    bound word next to the measure's own words counts. Both kinds, or neither, leave the reading's own bound."""
    s = " ".join((sentence or "").lower().split())
    words = "|".join(re.escape(w) for w in MEASURE_WORDS.get((measure or "").lower(), [measure or "size"]) if w)
    low = re.search(rf"\b(?:minimum|least)\s+(?:\w+\s+){{0,2}}(?:{words})\b|\bwhichever is (?:the )?greate(?:r|st)\b", s) is not None
    high = re.search(rf"\bmaximum\s+(?:\w+\s+){{0,2}}(?:{words})\b|\bwhichever is (?:the )?(?:less|lesser|least|smaller|smallest)\b", s) is not None
    return "at least" if low and not high else "at most" if high and not low else said


def verdict(statement, terms, passage_text, regulation, mark=None):
    """What NEXA does with one read statement, for the review page and the pack alike:
    {"use": "build" | "show" | "left out", "why": plain words, "conditions": [...], "unjudged": [...]}.
    The person's mark decides over NEXA's checks: wrong is left out; right is used as a regulation's rule (a book's
    statement marked right is shown as checked, never as a rule). Unmarked, a statement is built from only when one
    sentence of a regulation holds it and the case it is for is one NEXA can test."""
    if mark == "wrong":
        return {"use": "left out", "why": "marked wrong by you", "conditions": [], "unjudged": []}
    case = statement.get("when") or statement.get("rule") or ""
    conds, unjudged = conditions(case) if statement.get("kind") in ("size", "placement") else ([], [])
    # a case "for" something that is not the part itself ("for toilets designed for wheelchairs") is a use NEXA cannot
    # test: such a rule is shown, never built from (2026-10-22: a door was held to a wheelchair toilet's width)
    if statement.get("kind") in ("size", "placement") and re.match(r"\s*for\b", case.lower()) \
            and not any(word_in(case, w) for t in terms if t for w in head_words(t)[:1]):
        unjudged.append(" ".join(case.split()[:4]))
    ok, why = check_statement(statement, terms, passage_text, regulation)
    bound = bound_in(holding_sentence(statement, terms, passage_text), statement.get("bound", ""), statement.get("measure", ""))
    if mark == "right":
        return {"use": "build" if regulation and statement.get("kind") in ("size", "placement") else "show", "why": "marked right by you",
                "conditions": conds, "unjudged": [], "bound": bound}
    if ok and unjudged:
        return {"use": "show", "why": "it is for a case NEXA cannot judge yet (" + ", ".join(unjudged) + ")", "conditions": conds, "unjudged": unjudged, "bound": bound}
    return {"use": "build" if ok else "show", "why": why, "conditions": conds, "unjudged": unjudged, "bound": bound}
