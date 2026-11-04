"""The exam for checkpoint G1 (reading any brief), docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md.

Generates briefs from qa/tests/prompts/BRIEF-EXAM-TEMPLATES-v1.json with random values, each with what it said (the
expected reading), and scores NEXA's reading of them (`nexa brief --file`). Nothing here is used by NEXA itself.

A reading of one expected item is one of:
  right           the value NEXA read is the value said
  not understood  NEXA said plainly it did not understand it (allowed; counted)
  wrong           NEXA read another value, gave it to the wrong thing, or read something that was not said
A value not read must be said: a brief whose reading says fewer things not understood than the values it missed has
missed the rest with nothing said, counted as "not understood with nothing said" (at least that many: a line about
something else hides one), which G1 does not allow either.
G1 is done when nothing on the held-out half is wrong or missed with nothing said. The held-out score is printed as
totals only (--quiet), so the agent never reads its sentences while building.

    python qa/tools/brief-exam.py generate --split dev --count 120 --seed 11 --out qa/tests/prompts/BRIEF-EXAM-dev-v1.jsonl
    python qa/tools/brief-exam.py score --exam <exam.jsonl> --results <results.jsonl> [--report out.json] [--quiet]
"""
import argparse
import json
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TEMPLATES = ROOT / "qa/tests/prompts/BRIEF-EXAM-TEMPLATES-v1.json"
FOOT = 0.3048  # the exam's own arithmetic, for its expected values only

ONES = ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve",
        "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"]
TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"]


def words(n):
    if n < 20:
        return ONES[n]
    t, o = divmod(n, 10)
    return TENS[t] + ("" if o == 0 else " " + ONES[o])


def indian(n):
    s = str(int(n))
    if len(s) <= 3:
        return s
    head, tail = s[:-3], s[-3:]
    parts = []
    while len(head) > 2:
        parts.insert(0, head[-2:])
        head = head[:-2]
    if head:
        parts.insert(0, head)
    return ",".join(parts) + "," + tail


def western(n):
    return f"{int(n):,}"


def render_money(rng, split):
    form = rng.choice(split["slots"]["money_forms"])
    lo, hi = TPL["ranges"]["lakh"]
    n = rng.randint(lo, hi)
    c = rng.randint(*TPL["ranges"]["crore"])
    if form["scale"] == "lakh":
        amount = n * 100000
    elif form["scale"] == "crore":
        amount = c * 10000000
    else:
        amount = n * 100000
    text = form["text"].format(n=n, c=c, n_word=words(n), indian=indian(amount), western=western(amount), plain=str(amount))
    return text, amount


def render(slot, rng, split):
    S = split["slots"]
    R = TPL["ranges"]
    use_words = S.get("number_words", False)
    pick = rng.choice(S[slot])
    if slot == "site":
        a, b = rng.randint(*R["plot_side_ft"]), rng.randint(*R["plot_side_ft"])
        am, bm = rng.randint(*R["plot_side_m"]), rng.randint(*R["plot_side_m"])
        area = rng.randint(R["plot_area_sqft"][0] // 50, R["plot_area_sqft"][1] // 50) * 50
        text = pick["text"].format(a=a, b=b, am=am, bm=bm, area=area,
                                   len_ft=rng.choice(S["len_ft"]), len_m=rng.choice(S["len_m"]),
                                   len_ft_short=rng.choice(S.get("len_ft_short", ["ft"])), area_ft=rng.choice(S["area_ft"]))
        unit = pick["unit"]
        item = {"role": "site" if pick.get("of") != "not said" else "not said", "measure": pick["measure"]}
        if unit == "not said":
            item.update({"unit": "not said", "values_said": sorted([a, b])})
        elif pick["measure"] == "area":
            item.update({"unit": unit, "area_m2": area * FOOT * FOOT})
        elif unit == "m":
            item.update({"unit": unit, "values_m": sorted([am, bm])})
        else:
            item.update({"unit": unit, "values_m": sorted([a * FOOT, b * FOOT])})
        return text, [item]
    if slot == "money":
        m, amount = render_money(rng, split)
        return pick["text"].format(money=m), [{"role": "money", "amount": amount, "currency": "INR"}]
    if slot == "people":
        k = rng.randint(*R["people"])
        return pick["text"].format(k=k, k_word=words(k)), [{"role": "people", "count": k}]
    if slot == "storeys":
        lo = max(pick.get("min", R["storeys"][0]), R["storeys"][0])
        s = pick.get("fixed") or rng.randint(lo, R["storeys"][1])
        return pick["text"].format(s=s, s_word=words(s), g=s - 1), [{"role": "storeys", "count": s}]
    if slot == "rooms":
        lo = max(pick.get("min", R["bedrooms"][0]), R["bedrooms"][0])
        bed, bath = rng.randint(lo, R["bedrooms"][1]), rng.randint(*R["bathrooms"])
        text = pick["text"].format(bed=bed, bed_word=words(bed), bath=bath)
        items = []
        for kind in pick["kinds"]:
            if kind == "bhk":
                items.append({"role": "space", "kind": "bedroom", "count": bed, "via": "bhk"})
            elif kind == "bedroom":
                items.append({"role": "space", "kind": "bedroom", "count": bed})
            else:
                items.append({"role": "space", "kind": kind, "count": bath})
        return text, items
    if slot == "facing":
        d = rng.choice(S["dirs"])
        return pick["text"].format(dir=d), [{"role": "facing", "direction": d}]
    if slot == "access":
        side = rng.choice(S["sides"])
        return pick["text"].format(side=side), [{"role": "access", "side": pick["side"].format(side=side)}]
    raise ValueError(slot)


def generate(args):
    split = TPL["splits"][args.split]
    rng = random.Random(args.seed)
    slots = ["site", "money", "people", "storeys", "rooms", "facing", "access"]
    out = []
    for i in range(args.count):
        chosen = rng.sample(slots, rng.randint(2, 5))
        phrases, expected = [], []
        for slot in chosen:
            text, items = render(slot, rng, split)
            phrases.append(text)
            expected += items
        sentence = f"{rng.choice(split['verbs'])} a {rng.choice(split['things'])} " + phrases[0]
        for p in phrases[1:]:
            sentence += rng.choice(split["joins"]) + p
        if split["case"].startswith("lower"):
            sentence = sentence.lower()
            if rng.random() < 0.5:
                sentence += "."
        else:
            sentence = sentence[0].upper() + sentence[1:] + "."
        out.append({"id": f"{args.split}-{i:03d}", "sentence": sentence, "expected": expected})
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        for r in out:
            f.write(json.dumps(r, ensure_ascii=False) + "\n")
    print(f"{len(out)} briefs -> {args.out}")


def close(a, b, rel=0.01):
    return abs(a - b) <= rel * max(abs(a), abs(b), 1e-9)


def judge(exp, read_items, used):
    """Return (verdict, read item index or None)."""
    role = exp["role"]
    cands = []
    for i, r in enumerate(read_items):
        if i in used:
            continue
        if role == "not said":
            if r.get("measure") == exp["measure"] and not r.get("about_said", True):
                cands.append(i)
            continue
        if r.get("role") != role:
            continue
        if role == "space" and r.get("kind", "").rstrip("s") != exp["kind"].rstrip("s"):
            continue
        cands.append(i)
    if not cands:
        return "not understood", None
    i = cands[0]
    r = read_items[i]
    ok = False
    if role in ("site", "not said"):
        if exp.get("unit") == "not said":
            ok = r.get("unit_missing") is True and sorted(r.get("values_said", [])) == exp["values_said"]
        elif "area_m2" in exp:
            ok = r.get("measure") == "area" and r.get("values_si") and close(r["values_si"][0], exp["area_m2"])
        else:
            got = sorted(r.get("values_si", []))
            ok = r.get("measure") == "extent" and len(got) == 2 and all(close(x, y) for x, y in zip(got, exp["values_m"]))
    elif role == "money":
        ok = r.get("currency") == exp["currency"] and close(r.get("amount", -1), exp["amount"], 0.005)
    elif role in ("people", "storeys", "space"):
        ok = r.get("count") == exp["count"]
    elif role == "facing":
        ok = r.get("direction") == exp["direction"]
    elif role == "access":
        ok = (r.get("side") or "not said") == exp["side"]
    return ("right" if ok else "wrong"), i


def score(args):
    exam = [json.loads(l) for l in open(args.exam, encoding="utf-8") if l.strip()]
    results = {}
    for l in open(args.results, encoding="utf-8"):
        if l.strip():
            r = json.loads(l)
            results[r["id"]] = r
    tally = {}
    wrong_lines, extra_lines = [], []
    briefs_all_right = 0
    unsaid, unsaid_lines = 0, []
    for b in exam:
        r = results.get(b["id"], {"items": [], "not_understood": ["(no result)"]})
        items = r.get("items", [])
        used = set()
        all_right = True
        missed = 0
        for exp in b["expected"]:
            v, i = judge(exp, items, used)
            if i is not None:
                used.add(i)
            key = exp["role"] if exp["role"] != "space" else "space:" + exp["kind"]
            tally.setdefault(key, {"right": 0, "not understood": 0, "wrong": 0})[v] += 1
            if v != "right":
                all_right = False
            if v == "not understood":
                missed += 1
            if v == "wrong":
                wrong_lines.append((b["id"], b["sentence"], exp, items[i]))
        # one plain line says at most one value: the values missed beyond the lines were missed with nothing said
        if missed > len(r.get("not_understood", [])):
            unsaid += missed - len(r.get("not_understood", []))
            unsaid_lines.append((b["id"], b["sentence"], [e for e in b["expected"]], r.get("not_understood", []), items))
        # anything read that was not said is wrong (an "also" of a word that bundles spaces is allowed)
        for i, it in enumerate(items):
            if i in used or it.get("from_also") or it.get("role") in ("thing", "none"):
                continue
            tally.setdefault("read but not said", {"right": 0, "not understood": 0, "wrong": 0})["wrong"] += 1
            all_right = False
            extra_lines.append((b["id"], b["sentence"], it))
        briefs_all_right += all_right
    total = {k: sum(v[k] for v in tally.values()) for k in ("right", "not understood", "wrong")}
    report = {"exam": str(args.exam), "briefs": len(exam), "briefs_all_right": briefs_all_right, "total": total,
              "not_understood_with_nothing_said_at_least": unsaid, "by_role": tally}
    print(f"{len(exam)} briefs; every value right in {briefs_all_right}")
    print(f"values: right {total['right']}, not understood {total['not understood']}, wrong {total['wrong']}")
    print(f"not understood with nothing said: at least {unsaid}")
    for k in sorted(tally):
        v = tally[k]
        print(f"  {k:22s} right {v['right']:4d}  not understood {v['not understood']:4d}  wrong {v['wrong']:4d}")
    if not args.quiet:
        for bid, s, exp, it in wrong_lines:
            print(f"WRONG {bid}: {s}\n   expected {json.dumps(exp, ensure_ascii=False)}\n   read     {json.dumps(it, ensure_ascii=False)}")
        for bid, s, it in extra_lines:
            print(f"EXTRA {bid}: {s}\n   read     {json.dumps(it, ensure_ascii=False)}")
        for bid, s, exp, said, it in unsaid_lines:
            print(f"UNSAID {bid}: {s}\n   expected {json.dumps(exp, ensure_ascii=False)}\n   said     {json.dumps(said, ensure_ascii=False)}\n   read     {json.dumps(it, ensure_ascii=False)}")
    if args.report:
        Path(args.report).parent.mkdir(parents=True, exist_ok=True)
        json.dump(report, open(args.report, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    return 0 if total["wrong"] == 0 and unsaid == 0 else 1


if __name__ == "__main__":
    TPL = json.load(open(TEMPLATES, encoding="utf-8"))
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("generate")
    g.add_argument("--split", required=True, choices=["dev", "heldout"])
    g.add_argument("--count", type=int, required=True)
    g.add_argument("--seed", type=int, required=True)
    g.add_argument("--out", required=True)
    s = sub.add_parser("score")
    s.add_argument("--exam", required=True)
    s.add_argument("--results", required=True)
    s.add_argument("--report")
    s.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    sys.exit(generate(a) or 0 if a.cmd == "generate" else score(a))
