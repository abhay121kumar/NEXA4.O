"""N7R.3 - a mechanical scan: does anything the MODEL is told carry a frozen home expectation or an equivalent answer?

The evaluator's frozen expectations for the home are read from the frozen prompt file, never typed here. Every model
instruction is extracted from the product's source (the pass instructions, the repair instructions, the bounded
relation-completion instructions, and every JSON-schema `description` the model may be shown). Each is scanned for:

  * an expectation word: a frozen expected part (foundation, footing, wall, roof, door, window, staircase, stairs,
    stair, ground floor, first floor, ...);
  * an answer phrase: two expected parts within a few words of each other with a relation word between them
    ("a door through a wall", "a staircase connects two floors");
  * a prescribed relation: the instruction telling the model WHICH stored relation to give ("use opens_through").
    Defining what a relation means is allowed; prescribing it as the answer is the equivalent of the answer phrase.

Exit 0 when nothing blocking is found, 1 otherwise, and a JSON report either way. A word inside a role definition still
counts: the model is told what a predicate MEANS, not which parts of a house satisfy it. Examples from a separate
category (an engine's piston and cylinder) are permitted and are not expectation words.

    python machine-learning/tools/scan-prompt-leakage.py [--report out.json] [--allow-file allowlist.json]
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

SOURCES = [
    ROOT / "backend/libs/knowledge/include/nexa/knowledge/contracts.hpp",
    ROOT / "backend/libs/knowledge/include/nexa/knowledge/repair.hpp",
    ROOT / "backend/libs/application/include/nexa/application/relation_completion.hpp",
    ROOT / "backend/libs/application/include/nexa/application/nexa_application.hpp",
]
FROZEN = ROOT / "qa/tests/prompts/CATEGORY-LADDER-FROZEN-v2.json"

LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
RAW_BLOCK = re.compile(r'R"([A-Za-z]*)\((.*?)\)\1"', re.S)
PRESCRIBED = re.compile(r"\b(use|answer|give|say)\s+(opens_through|supports|supported_by|connects|above|below|hosted_by|hosts)\b")
RELATION_WORDS = {"through", "connects", "above", "below", "supports", "supported", "hosts", "hosted", "rests", "carries"}


def cpp_string_runs(src: str):
    """Every run of adjacent C++ string literals, joined the way the compiler joins them, with the line it starts on."""
    runs, buf, start = [], [], None
    i, n, line = 0, len(src), 1
    while i < n:
        m = LITERAL.match(src, i)
        if m:
            if start is None:
                start = line
            buf.append(bytes(m.group(1), "utf-8").decode("unicode_escape", errors="replace"))
            i = m.end()
            j = i
            while j < n and src[j] in " \t\r\n":
                if src[j] == "\n":
                    line += 1
                j += 1
            if j < n and src[j] == '"':
                i = j
                continue
            runs.append((start, "".join(buf)))
            buf, start = [], None
            continue
        if src[i] == "\n":
            line += 1
        i += 1
    return runs


def raw_string_runs(src: str):
    """R"JSON( ... )JSON" blocks: the schema texts, whose `description` fields the model may be shown."""
    return [(src.count("\n", 0, m.start()) + 1, m.group(2)) for m in RAW_BLOCK.finditer(src)]


def expectation_words(frozen: dict):
    words = set()
    for case in frozen.get("cases", []):
        if case.get("id") != "home":
            continue
        ex = case.get("expects", {})
        for p in ex.get("parts", []):
            words.update(a.strip().lower() for a in p.split("|"))
        for r in ex.get("relations", []):
            for k in ("from", "to"):
                words.update(a.strip().lower() for a in r.get(k, "").split("|"))
        for lp in ex.get("load_path", []):
            for k in ("from", "to"):
                words.update(a.strip().lower() for a in lp.get(k, "").split("|"))
        for c in ex.get("connects", []):
            words.update(a.strip().lower() for a in c.get("part", "").split("|"))
            for b in c.get("between", []):
                words.update(a.strip().lower() for a in b.split("|"))
        rel_types = {r["type"] for r in ex.get("relations", [])} | {"supports", "connects"}
        return sorted(w for w in words if w), sorted(rel_types)
    return [], []


def find_hits(text: str, words, rel_types):
    low = text.lower()
    hits = []
    for w in words:
        for m in re.finditer(r"\b" + re.escape(w) + r"s?\b", low):
            hits.append({"kind": "expectation_word", "word": w, "at": m.start(), "context": text[max(0, m.start() - 40): m.end() + 40]})
    tokens = re.findall(r"[a-z_]+", low)
    flat = {w.replace(" ", "_") for w in words} | set(words)

    def is_expectation(tok: str) -> bool:
        return tok in flat or tok.rstrip("s") in flat

    for i, t in enumerate(tokens):
        if not is_expectation(t):
            continue
        window = tokens[i + 1: i + 8]
        for j, u in enumerate(window):
            if is_expectation(u) and any(x in rel_types or x in RELATION_WORDS for x in window[:j]):
                hits.append({"kind": "answer_phrase", "phrase": " ".join(tokens[i: i + j + 2])})
                break
    for m in PRESCRIBED.finditer(low):
        hits.append({"kind": "prescribed_relation", "phrase": m.group(0), "context": text[max(0, m.start() - 60): m.end() + 20]})
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--report", default=str(ROOT / "docs/results/PROMPT-LEAKAGE-SCAN.json"))
    ap.add_argument("--allow-file", default="")
    args = ap.parse_args()

    frozen = json.load(open(FROZEN, encoding="utf-8"))
    words, rel_types = expectation_words(frozen)
    allow = set()
    if args.allow_file:
        allow = set(json.load(open(args.allow_file, encoding="utf-8")).get("allowed_contexts", []))

    findings, scanned = [], []
    for src_path in SOURCES:
        src = open(src_path, encoding="utf-8").read()
        rel = str(src_path.relative_to(ROOT)).replace("\\", "/")
        scanned.append({"file": rel, "sha256": hashlib.sha256(src.encode("utf-8")).hexdigest()})
        for line, text in cpp_string_runs(src) + raw_string_runs(src):
            if len(text) < 24 or " " not in text:
                continue
            for h in find_hits(text, words, rel_types):
                h.update({"file": rel, "line": line})
                if h.get("context", h.get("phrase", "")) in allow:
                    h["allowed"] = True
                findings.append(h)

    blocking = [f for f in findings if not f.get("allowed")]
    report = {
        "frozen_prompt_file": str(FROZEN.relative_to(ROOT)).replace("\\", "/"),
        "frozen_sha256": hashlib.sha256(open(FROZEN, "rb").read()).hexdigest(),
        "expectation_words": words, "relation_types": rel_types, "scanned": scanned,
        "findings": findings, "blocking": len(blocking),
    }
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    json.dump(report, open(args.report, "w", encoding="utf-8"), indent=1)
    print(f"scanned {len(scanned)} files for {len(words)} expectation words; {len(findings)} findings, {len(blocking)} blocking -> {args.report}")
    for f in blocking[:40]:
        print(f"  {f['file']}:{f['line']}  {f['kind']}: {f.get('phrase') or f.get('context', '').strip()}")
    return 1 if blocking else 0


if __name__ == "__main__":
    sys.exit(main())
