# NEXA knowledge from documents, step 5: what NEXA's model read, laid out for the owner to mark right or wrong.
#
#   python review_page.py write   -> machine-learning/knowledge/review/requirements-review-v1.md, one section per part:
#                                   every statement with its check, source, page and the quote it rests on, and two
#                                   boxes. A statement set aside by NEXA's own check is listed apart, not to be marked.
#   python review_page.py read    -> the marks read back into machine-learning/knowledge/review/requirements-marks-v1.json
#                                   ({statement id: "right" | "wrong"}); a statement with neither box ticked is unmarked.
# Writing again keeps the marks already made (they are read first, matched by the statement id).
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import checks  # noqa: E402  (this folder's own module)

ROOT = Path(__file__).resolve().parents[3]
READ = ROOT / "builds" / "knowledge" / "requirements"
REVIEW = ROOT / "machine-learning" / "knowledge" / "review"
PAGE = REVIEW / "requirements-review-v1.md"
MARKS = REVIEW / "requirements-marks-v1.json"
PASSAGES = ROOT / "builds" / "knowledge" / "document-text" / "passages.jsonl"
MANIFEST = ROOT / "machine-learning" / "knowledge" / "sources-manifest.json"
BOX = re.compile(r"^- \[(?P<right>[ xX])\] right\s+\[(?P<wrong>[ xX])\] wrong\s+`(?P<id>[^`]+)`")


def read_marks():
    marks = {}
    if PAGE.exists():
        for line in PAGE.read_text(encoding="utf-8").splitlines():
            m = BOX.match(line.strip())
            if m:
                r, w = m.group("right") != " ", m.group("wrong") != " "
                if r != w:
                    marks[m.group("id")] = "right" if r else "wrong"
    return marks


def write():
    REVIEW.mkdir(parents=True, exist_ok=True)
    marks = read_marks()
    out = ["# What NEXA read: mark each statement right or wrong", "",
           "NEXA's own model (Qwen2.5-7B, on this machine) read the downloaded sources (`machine-learning/knowledge/sources-manifest.json`)",
           "and wrote what they say about each part of the thing. NEXA then checked each statement itself: a statement sizes what NEXA",
           "builds only when ONE sentence of a regulation holds the part, the measure or the other thing, and the number, and the case",
           "the rule is for is one NEXA can test (the height of the thing, its number of storeys). Everything else is shown to the person",
           "as what the documents say, never built from. Each statement below says which it is and why.",
           "",
           "Tick **right** or **wrong** (put an x between the brackets). **wrong** stops NEXA using it; **right** lets a regulation's",
           "rule be used although NEXA's own check did not let it through. Leaving both empty keeps NEXA's own verdict.", ""]
    total = 0
    passages = {}
    for line in PASSAGES.read_text(encoding="utf-8").splitlines():
        q = json.loads(line)
        passages[q["id"]] = q
    manifest = {m["id"]: m for m in json.loads(MANIFEST.read_text(encoding="utf-8"))["sources"]}
    for f in sorted(READ.glob("*.json")):
        r = json.loads(f.read_text(encoding="utf-8"))
        if "part" not in r:
            continue
        out += [f"## {r['part']}", "", f"Words searched: {', '.join(r.get('terms', []))}.", ""]
        set_aside = []
        for step in r.get("steps", []):
            if step.get("problem"):
                out += [f"*{step['step']}: {step['problem']}.*", ""]
            for n, s in enumerate(step.get("statements", []), 1):
                sid = f"{r['part']}/{step['step']}/{n}"
                if s["check"].startswith("SET ASIDE"):
                    set_aside.append((sid, s))
                    continue
                mark = marks.get(sid)
                out.append(f"- [{'x' if mark == 'right' else ' '}] right  [{'x' if mark == 'wrong' else ' '}] wrong  `{sid}`  **{s['kind']}**: {s['statement']}")
                q = passages.get(s["passage"], {})
                v = checks.verdict(s, [r["part"]] + list(r.get("terms", [])), q.get("text", ""), manifest.get(q.get("source"), {}).get("jurisdiction", "none") != "none", mark)
                out.append(f"  - **{'NEXA builds from it' if v['use'] == 'build' else 'left out' if v['use'] == 'left out' else 'shown only'}**: {v['why']}"
                           + (f" (applies when {', '.join(v['conditions'])})" if v["conditions"] else ""))
                out.append(f"  - {s['source']}, page {s['page']} ({s['check']}): \"{' '.join(s['quote'].split())}\"")
                total += 1
        if set_aside:
            out += ["", "Set aside by NEXA's check (the number is not in the passage it cites):", ""]
            for sid, s in set_aside:
                out.append(f"  - `{sid}` {s['kind']}: {s['statement']} ({s['source']}, page {s['page']})")
        out.append("")
    PAGE.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"{total} statements to mark -> {PAGE}")


def read():
    marks = read_marks()
    MARKS.write_text(json.dumps({"schema": "nexa.knowledge.marks/v1", "marks": marks}, indent=1, ensure_ascii=False), encoding="utf-8")
    print(f"{len(marks)} marked ({sum(1 for v in marks.values() if v == 'right')} right, {sum(1 for v in marks.values() if v == 'wrong')} wrong) -> {MARKS}")


if __name__ == "__main__":
    {"write": write, "read": read}[sys.argv[1] if len(sys.argv) > 1 else "write"]()
