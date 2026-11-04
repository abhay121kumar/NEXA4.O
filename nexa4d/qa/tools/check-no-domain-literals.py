"""Rule 3 of docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md: the design code holds no number and no word
about a kind of building or room. Every value comes from a data file with a source, from what NEXA learned, or from a
stated rule; the owner's words of 2026-10-29: "still you are hardcoding with 30*60 instead making generic code".

For each file listed in qa/tools/no-domain-literals.json:
  * every string literal is split into words; a word that a brief would use (any word of the exam's templates and of the
    brief vocabulary's units, scales, number words, directions and sides - not its grammar words) is a violation;
  * every number literal outside comments and strings is a violation unless it is allowed with its reason.
The files listed as debt are named in the report and not scanned yet; they move out step by step.

A detection control plants a room word and a plot size in a copy of a scanned file; the scan must find both.

    python qa/tools/check-no-domain-literals.py [--report out.json]
Exit 0 when nothing is found, 1 otherwise.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CONFIG = ROOT / "qa/tools/no-domain-literals.json"

STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
RAW = re.compile(r'R"([A-Za-z]*)\((.*?)\)\1"', re.S)
CHAR = re.compile(r"'(?:[^'\\\n]|\\.)'")
LINE_COMMENT = re.compile(r"//[^\n]*")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)
NUMBER = re.compile(r"(?<![A-Za-z_0-9.])(\d+\.\d*(?:[eE][+-]?\d+)?|\d*\.\d+(?:[eE][+-]?\d+)?|\d+(?:[eE][+-]?\d+)?)(?:[uUlLfF]*)(?![A-Za-z_0-9])")
WORD = re.compile(r"[a-z]+")


def words_of(text):
    return set(w for w in WORD.findall(text.lower()) if len(w) >= 2)


def word_sets(cfg):
    """(exam words, the vocabulary's own definitional words, grammar words, the vocabulary's ids, the vocabulary)."""
    exam, defined, grammar, ids, vocab = set(), set(), set(), set(), None
    for rel in cfg["forbidden_words_from"]:
        data = json.load(open(ROOT / rel, encoding="utf-8"))
        if "splits" in data:  # the exam's templates: every word a brief of the exam can say
            for split in data["splits"].values():
                for t in split.get("things", []):
                    exam |= words_of(t)
                for slot, values in split["slots"].items():
                    for x in values if isinstance(values, list) else []:
                        text = x["text"] if isinstance(x, dict) else str(x)
                        exam |= words_of(re.sub(r"\{[a-z_]+\}", " ", text))
        if "units" in data:  # the brief vocabulary: its units, scales, number words, directions and sides; not its grammar
            vocab = data
            for u in data["units"]:
                ids |= words_of(u["id"])
                for w in u["words"]:
                    defined |= words_of(w)
            for s in data["scales"]:
                ids |= words_of(s["id"])
                for w in s["words"]:
                    defined |= words_of(w)
            defined |= set(data["number_words"]["ones"]) | set(data["number_words"]["tens"])
            defined |= words_of(" ".join(data["directions"]["words"]))
            defined |= words_of(" ".join(data["sides"]["words"]))
            g = data["grammar"]
            for key in ("function_words", "of", "and", "extent_joins", "range_joins"):
                for w in g[key]:
                    grammar |= words_of(w)
            grammar |= set(g["bounds"])
            for r in data["roles"]:
                ids |= words_of(r["id"])
            ids |= set(data["measures"])
    return exam, defined, grammar, ids, vocab


def forbidden_words(cfg):
    exam, defined, grammar, _, _ = word_sets(cfg)
    return (exam | defined) - grammar


def question_leaks(cfg):
    """The model's closed question must not carry a word the exam's briefs say, other than NEXA's own role names,
    measures, units, number and compass words: a role defined with an exam word ('a road ...') answers the exam."""
    exam, defined, grammar, ids, vocab = word_sets(cfg)
    leak = exam - defined - grammar - ids
    found = []
    if vocab is None:
        return found
    texts = [("role " + r["id"], r["means"]) for r in vocab["roles"]]
    c = vocab["closed_question"]
    texts += [("instruction", c["instruction"]), ("user", c["user"])]
    for e in c.get("examples", []):
        texts.append(("example", e["request"] + " " + e["word"] + " " + e["answer"].get("kind", "") + " " + " ".join(e["answer"].get("also", []))))
    s = c.get("spell_out", {})
    texts += [("spell-out instruction", s.get("instruction", "")), ("spell-out user", s.get("user", ""))]
    for e in s.get("examples", []):
        texts.append(("spell-out example", e["request"] + " " + e["word"] + " " + e["answer"].get("means", "")))
    for where, text in texts:
        for w in sorted(words_of(re.sub(r"\{[a-z_]+\}", " ", text)) & leak):
            found.append({"kind": "question", "where": where, "word": w})
    return found


def strip_comments(src):
    # strings first, so a // inside a string is not taken for a comment
    keep = []
    def hold(m):
        keep.append(m.group(0))
        return f'"__S{len(keep) - 1}__"'
    src = RAW.sub(hold, src)
    src = STRING.sub(hold, src)
    src = CHAR.sub("' '", src)
    src = BLOCK_COMMENT.sub(" ", src)
    src = LINE_COMMENT.sub(" ", src)
    return src, keep


def scan(path, forbidden, allowed_words, allowed_numbers):
    src = path.read_text(encoding="utf-8")
    code, strings = strip_comments(src)
    found = []
    for i, s in enumerate(strings):
        if f'"__S{i}__"' not in code:
            continue  # a string inside a comment
        for w in sorted(words_of(s) & forbidden):
            if w not in allowed_words:
                found.append({"kind": "word", "literal": s[:80], "word": w})
    bare = re.sub(r'"__S\d+__"', " ", code)
    bare = re.sub(r"#include[^\n]*", " ", bare)
    for m in re.finditer(r"(?<![A-Za-z_0-9])0[xX]([0-9a-fA-F]+)(?![A-Za-z_0-9])", bare):
        if str(int(m.group(1), 16)) not in allowed_numbers:
            found.append({"kind": "number", "literal": m.group(0), "line": bare.count("\n", 0, m.start()) + 1})
    for m in NUMBER.finditer(bare):
        lit = m.group(1)
        key = lit.rstrip(".")
        try:
            val = float(key)
        except ValueError:
            continue
        norm = str(int(val)) if val == int(val) else key
        if norm not in allowed_numbers and key not in allowed_numbers:
            line = bare.count("\n", 0, m.start()) + 1
            found.append({"kind": "number", "literal": lit, "line": line})
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--report")
    a = ap.parse_args()
    cfg = json.load(open(CONFIG, encoding="utf-8"))
    forbidden = forbidden_words(cfg)
    allowed_words = set(cfg["allowed_words"])
    allowed_numbers = set(cfg["allowed_numbers"])
    report = {"files": {}, "debt": cfg["debt"], "forbidden_words": len(forbidden), "controls": {}}
    total = 0
    for rel in cfg["files"]:
        found = scan(ROOT / rel, forbidden, allowed_words, allowed_numbers)
        report["files"][rel] = found
        total += len(found)
        for f in found:
            print(f"VIOLATION {rel}: {f}")
    leaks = question_leaks(cfg)
    report["question_leaks"] = leaks
    total += len(leaks)
    for f in leaks:
        print(f"VIOLATION the model's question: {f}")
    # the detection control: a planted room word and a plot size must both be found
    probe = ROOT / cfg["files"][0]
    planted = probe.read_text(encoding="utf-8") + '\ninline const char* kPlanted = "bedroom"; inline double kPlantedSize = 9.14;\n'
    tmp = (Path(a.report).parent if a.report else ROOT / "qa/tools") / ".no-domain-literals-probe.hpp"
    tmp.parent.mkdir(parents=True, exist_ok=True)
    tmp.write_text(planted, encoding="utf-8")
    try:
        caught = scan(tmp, forbidden, allowed_words, allowed_numbers)
    finally:
        tmp.unlink(missing_ok=True)
    word_caught = any(f["kind"] == "word" and f["word"] == "bedroom" for f in caught)
    number_caught = any(f["kind"] == "number" and f["literal"] == "9.14" for f in caught)
    # and in the question: the first version of the access role ("a road, street or path that reaches the site") must be caught
    exam, defined, grammar, ids, _ = word_sets(cfg)
    leak_caught = "road" in (words_of("a road, street or path that reaches the site") & (exam - defined - grammar - ids))
    word_caught = word_caught and leak_caught
    report["controls"] = {"planted_room_word_found": word_caught, "planted_plot_size_found": number_caught, "planted_question_leak_found": leak_caught}
    print(f"scanned {len(cfg['files'])} file(s) against {len(forbidden)} words a brief can say: {total} violation(s); "
          f"control: planted word {'found' if word_caught else 'MISSED'}, planted number {'found' if number_caught else 'MISSED'}; "
          f"debt not scanned yet: {len(cfg['debt'])} file(s)")
    if a.report:
        Path(a.report).parent.mkdir(parents=True, exist_ok=True)
        json.dump(report, open(a.report, "w", encoding="utf-8"), indent=1)
    return 0 if total == 0 and word_caught and number_caught else 1


if __name__ == "__main__":
    sys.exit(main())
