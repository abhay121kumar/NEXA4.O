"""C1-W3-BE: no building word is written in the code that talks to the person.

The code that writes NEXA's replies and questions (amendments, open questions) must take every part name from the
answer being talked about, and the plain words for what a part is from the construction vocabulary
(backend/libs/planning/include/nexa/planning/vocabulary.hpp). A building word typed into one of its sentences is the
first step back to a system that only knows houses.

This scans the C++ string literals of the given files, comments removed, and reports every literal that holds a
building word: as a word inside a sentence ("add a door in the walls"), or as a literal on its own ({"roof", "roofs"}).
Role and relation ids ("level", "opens_through") are not building words and are not reported.

    python qa/tools/check-plain-words.py [--out report.json] [files...]

With no files, the person-facing sources are scanned. Exit 0 when nothing is found, 1 otherwise.
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PERSON_FACING = [
    ROOT / "backend/libs/application/include/nexa/application/open_questions.hpp",
    ROOT / "backend/libs/application/include/nexa/application/understanding_amendment.hpp",
    ROOT / "backend/libs/revision/include/nexa/revision/outcome_contract.hpp",   # the reply itself (2026-10-28)
    ROOT / "backend/libs/revision/include/nexa/revision/proposal.hpp",           # a proposal's words (2026-10-30)
    ROOT / "backend/libs/revision/include/nexa/revision/bill_of_materials.hpp",  # a finished house's price list (2026-11-08)
]
BUILDING_WORDS = {
    "door", "doors", "window", "windows", "wall", "walls", "roof", "roofs", "floor", "floors", "stair", "stairs",
    "staircase", "staircases", "storey", "storeys", "story", "stories", "home", "homes", "house", "houses", "room",
    "rooms", "kitchen", "kitchens", "bedroom", "bedrooms", "bathroom", "bathrooms", "chimney", "chimneys", "foundation",
    "foundations", "garage", "garages", "ceiling", "ceilings", "attic", "attics", "basement", "basements", "leg", "legs",
    "seat", "seats",
}
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
WORD = re.compile(r"[A-Za-z]+")


def strip_comments(src: str) -> str:
    """Comments removed, string literals kept: a // inside a string is not a comment."""
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if c == '"':
            m = LITERAL.match(src, i)
            if m:
                out.append(m.group(0)); i = m.end(); continue
        if src.startswith("//", i):
            j = src.find("\n", i); i = n if j < 0 else j; continue
        if src.startswith("/*", i):
            j = src.find("*/", i + 2); i = n if j < 0 else j + 2; continue
        if c == "'" and i + 2 < n:
            # a character literal such as '"' must not open a string
            j = i + 1
            if src[j] == "\\": j += 1
            if j + 1 < n and src[j + 1] == "'":
                out.append(src[i:j + 2]); i = j + 2; continue
        out.append(c); i += 1
    return "".join(out)


def scan(path: Path):
    # an #include path is not a sentence ("nexa/foundation/logger.hpp"): those lines are blanked, keeping line numbers
    text = strip_comments(path.read_text(encoding="utf-8"))
    text = "\n".join("" if line.lstrip().startswith("#include") else line for line in text.split("\n"))
    found = []
    for m in LITERAL.finditer(text):
        lit = m.group(1)
        hits = sorted({w.lower() for w in WORD.findall(lit) if w.lower() in BUILDING_WORDS})
        if hits:
            found.append({"file": str(path.relative_to(ROOT)).replace("\\", "/"), "line": text.count("\n", 0, m.start()) + 1, "literal": lit, "words": hits})
    return found


def self_test() -> bool:
    """Detection power: a planted building word in a sentence is seen; one in a comment, an include or an id is not."""
    import tempfile
    sample = ('#include "nexa/foundation/logger.hpp"\n'
              '// add a door in the walls (a comment: not reported)\n'
              'const char* id = "opens_through";\n'
              'a.problem = "Say what to add, for example: add a door in the walls.";\n'
              'const char q = \'"\';\n')
    with tempfile.TemporaryDirectory(dir=str(ROOT / "builds" / "tmp") if (ROOT / "builds" / "tmp").is_dir() else None) as d:
        p = Path(d) / "sample.hpp"
        p.write_text(sample, encoding="utf-8")
        text = strip_comments(p.read_text(encoding="utf-8"))
        text = "\n".join("" if line.lstrip().startswith("#include") else line for line in text.split("\n"))
        hits = [m.group(1) for m in LITERAL.finditer(text) if any(w.lower() in BUILDING_WORDS for w in WORD.findall(m.group(1)))]
    ok = hits == ["Say what to add, for example: add a door in the walls."]
    print(f"self-test {'passed' if ok else 'FAILED'}: planted literal found={len(hits)}")
    return ok


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out")
    ap.add_argument("--self-test", action="store_true", help="first prove the scan sees a planted building word")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    if a.self_test and not self_test():
        return 1
    files = [Path(f).resolve() for f in a.files] if a.files else PERSON_FACING
    found = []
    for f in files:
        found += scan(f)
    for f in found:
        print(f"BUILDING WORD {f['file']}:{f['line']}: {', '.join(f['words'])} in \"{f['literal'][:120]}\"")
    print(f"scanned={len(files)} literals_with_building_words={len(found)}")
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_text(json.dumps({"tool": "check-plain-words", "files": [str(f) for f in files], "found": found, "pass": not found}, indent=1), encoding="utf-8")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
