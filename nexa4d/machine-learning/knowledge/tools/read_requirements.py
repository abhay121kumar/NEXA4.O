# NEXA knowledge from documents, step 4: NEXA's own local model reads what the documents say about a part, and NEXA
# checks every statement against the passage it cites (owner's instruction of 2026-10-22: the documents are the neural
# network's input, not rules written by the AI agent).
#
# For one part name (any part: "chimney", "window", ...), with nothing about that part in the code:
#   1. the model names the words documents use for it (a closed form: up to six terms);
#   2. the passages about those words are found in the index (build_passages.py), in two groups: what it is, what it is
#      for, what it needs and what it connects to; and its sizes and where it goes;
#   3. the model fills one closed form per group, every statement citing a passage it was given (an enum of their ids);
#   4. NEXA checks: a number must appear in the passage it cites, or the statement is set aside with the reason; the
#      quote around it is kept with the source, page and passage id.
# Writes builds/knowledge/requirements/<part>.json: the model's raw answers, every statement with its check, the model
# and runtime identity. Nothing in the product reads it yet (that is the next approved step).
# Usage: python read_requirements.py --part chimney [--part window] [--model 7b] [--port 8112]
import argparse
import hashlib
import json
import pickle
import re
import subprocess
import time
import urllib.request
from datetime import datetime
from pathlib import Path

from sklearn.metrics.pairwise import linear_kernel

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "builds" / "knowledge" / "document-text"   # the passages and their index, made from resources/documents/ (2026-11-13)
OUT = ROOT / "builds" / "knowledge" / "requirements"
TOOLCHAIN = ROOT / "machine-learning" / "toolchain"   # the local runtime and weights, inside the project (2026-11-11)
MODELS = {"7b": TOOLCHAIN / "models" / "qwen2.5-7b-instruct-q4_k_m.gguf", "3b": TOOLCHAIN / "models" / "qwen2.5-3b-instruct-q4_k_m.gguf"}
SERVER = TOOLCHAIN / "llama.cpp" / "llama-server.exe"
UNITS = ["mm", "m", "mm2", "m2", "percent", "ratio", "kW", "degrees", "none"]
# the same small vocabularies for every part: what the planner can place and check, never a kind of part
KINDS = ["structure", "opening", "room", "equipment", "surface", "way between floors", "service run", "other"]
RELATIONS = ["above", "below", "inside", "on", "through", "next to", "away from", "facing", "serves", "connects", "supports", "rests on"]
MEASURES = ["length", "width", "height", "depth", "thickness", "diameter", "area", "clear width", "clear height", "share of floor area", "rise", "going", "pitch", "other"]
BOUNDS = ["at least", "at most", "exactly", "about"]
GROUPS = {
    "role": {"aspects": ["{t} purpose function used for", "{t} required provided needs", "{t} connected to serves passes through"],
             "ask": "From the passages only: what the {p} is, what it is for, which other parts it needs, and which parts or spaces it connects to or passes through."},
    "fit": {"aspects": ["{t} minimum size dimension mm", "{t} height above below level", "{t} distance from position located"],
            "ask": "From the passages only: the sizes of the {p} (with their numbers and units, and when each applies) and the rules for where it goes (each with its number when the passage gives one)."},
}


def post(port, body, timeout=1800):
    req = urllib.request.Request(f"http://127.0.0.1:{port}/v1/chat/completions", data=json.dumps(body).encode("utf-8"), headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode("utf-8"))


def healthy(port):
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/health", timeout=5) as r:
            return r.status == 200
    except Exception:
        return False


def ask(port, system, user, schema, max_tokens):
    body = {"messages": [{"role": "system", "content": system}, {"role": "user", "content": user}], "temperature": 0.0, "seed": 1,
            "max_tokens": max_tokens, "cache_prompt": True,
            "response_format": {"type": "json_schema", "json_schema": {"name": "nexa_reading", "strict": True, "schema": schema}}}
    t0 = time.time()
    r = post(port, body)
    return r["choices"][0]["message"]["content"], r.get("usage", {}), round(time.time() - t0, 1)


def text(maxlen):
    return {"type": "string", "maxLength": maxlen}


SIZED = re.compile(r"\d\s?(mm|m|m2|m²|kw|°|degrees|%)\b", re.I)
NOTHING = re.compile(r"\b(do|does|did)\s+not\s+(provide|state|mention|say|give|specify|describe|define)|\bno (specific )?(information|mention|definition)\b|\bnot (stated|mentioned|specified|provided)\b", re.I)


def mentions(passage, terms):
    """The passage names the part, or a word given for it, as a whole word (a plural too)."""
    t = passage.lower()
    for term in terms:
        w = term.lower().strip()
        if len(w) >= 3 and re.search(rf"(?<![a-z]){re.escape(w)}(?:s|es)?(?![a-z])", t):
            return True
    return False


def number_in(value, passage):
    """The number as a person would write it appears in the passage (600, 0.6, 1/20 ...)."""
    if value in (None, 0):
        return True
    v = float(value)
    forms = {f"{v:g}", str(int(v)) if v == int(v) else f"{v:g}", f"{v:,.0f}" if v >= 1000 and v == int(v) else f"{v:g}"}
    if 0 < v < 1:
        forms.add(f"{v:g}".lstrip("0"))
        if v in (0.5, 0.25, 0.2, 0.1, 0.05):
            forms.add({0.5: "1/2", 0.25: "1/4", 0.2: "1/5", 0.1: "1/10", 0.05: "1/20"}[v])
    t = passage.replace("\u2009", " ")
    return any(re.search(rf"(?<![\d.]){re.escape(f)}(?![\d])", t) for f in forms)


def quote(passage, value):
    if value not in (None, 0):
        m = re.search(rf"(?<![\d.]){re.escape(f'{float(value):g}')}(?![\d])", passage)
        if m:
            return passage[max(0, m.start() - 110): m.end() + 90].strip()
    return passage[:200].strip()


def save(part, result):
    (OUT / f"{re.sub(r'[^a-z0-9]+', '-', part.lower()).strip('-')}.json").write_text(json.dumps(result, indent=1, ensure_ascii=False), encoding="utf-8")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--part", action="append", default=[])
    ap.add_argument("--understanding", default="", help="read every part of this understanding (its parts' names)")
    ap.add_argument("--model", default="7b")
    ap.add_argument("--port", type=int, default=8112)
    ap.add_argument("--passages", type=int, default=8)
    a = ap.parse_args()
    subject = ""
    if a.understanding:   # every part the thing has, whatever it is: nothing here names a part
        u = json.loads(Path(a.understanding).read_text(encoding="utf-8"))
        subject = (u.get("subject") or "").strip()
        for p in u.get("parts", []):
            name = (p.get("name") or "").strip()
            if name and name.lower() not in [x.lower() for x in a.part]:
                a.part.append(name)
    if not a.part:
        raise SystemExit("name a part with --part, or give --understanding")
    OUT.mkdir(parents=True, exist_ok=True)
    idx = pickle.load(open(SRC / "passages.index.pkl", "rb"))
    P = {}
    for line in (SRC / "passages.jsonl").read_text(encoding="utf-8").splitlines():
        p = json.loads(line)
        P[p["id"]] = p
    manifest = {s["id"]: s for s in json.loads((ROOT / "machine-learning" / "knowledge" / "sources-manifest.json").read_text(encoding="utf-8"))["sources"]}
    gguf = MODELS.get(a.model, Path(a.model))
    version = subprocess.run([str(SERVER), "--version"], capture_output=True, text=True, encoding="utf-8", errors="replace")
    identity = {"model_file": gguf.name, "model_bytes": gguf.stat().st_size,
                "runtime_version": [l.strip() for l in (version.stdout + version.stderr).splitlines() if l.strip()][-2:],
                "sampling": {"temperature": 0.0, "seed": 1}, "understanding": a.understanding, "subject": subject, "passages_index_sha256": hashlib.sha256((SRC / "passages.jsonl").read_bytes()).hexdigest()}
    log = open(OUT / "server.log", "w", encoding="utf-8")
    server = subprocess.Popen([str(SERVER), "-m", str(gguf), "--host", "127.0.0.1", "--port", str(a.port), "-c", "8192", "-t", "12", "--jinja", "--no-warmup"],
                              stdout=log, stderr=subprocess.STDOUT)
    try:
        t0 = time.time()
        while not healthy(a.port):
            if server.poll() is not None or time.time() - t0 > 600:
                raise SystemExit("the model runtime did not start")
            time.sleep(2)
        for part in a.part:
            result = {"part": part, "read": datetime.now().isoformat(timespec="seconds"), "identity": identity, "steps": []}
            whole = part + (f" of a {subject}" if subject else "")
            # 1. the words documents use for it
            raw, usage, secs = ask(a.port, "You name the words that building documents use for a part of a building. Answer only with the terms.",
                                   f"Part: {whole}. Give up to five other words or short terms that building regulations and architecture books use for this same part: its other names, and the names of its own components. Never other parts of the building.",
                                   {"type": "object", "properties": {"terms": {"type": "array", "items": text(30), "maxItems": 6}}, "required": ["terms"], "additionalProperties": False}, 140)
            try:
                said = json.loads(raw).get("terms", [])
            except json.JSONDecodeError:
                said = []   # recorded below; the part's own name is still searched
            terms = [part.lower()] + [t.lower() for t in said if t.strip() and t.lower() != part.lower()]
            result["steps"].append({"step": "terms", "raw": raw, "seconds": secs, "usage": usage})
            result["terms"] = terms
            # a passage is about the part only when it names it, or a word the model gave for it (2026-10-22: without this,
            # toilet sizes were read as a foundation's because the numbers were in the passage)
            eligible = {pid for pid, p in P.items() if mentions(p["text"], terms)}
            result["passages_naming_it"] = len(eligible)
            for gname, g in GROUPS.items():
                # 2. the passages about it, for this group
                scores = {}
                for t in terms[:4]:
                    for asp in g["aspects"]:
                        s = linear_kernel(idx["vectorizer"].transform([asp.format(t=t)]), idx["matrix"]).ravel()
                        for i in s.argsort()[::-1][:40]:
                            pid = idx["ids"][i]
                            if s[i] > 0 and pid in eligible:
                                # a question about sizes is answered by passages that give sizes
                                boost = 1.5 if gname == "fit" and SIZED.search(P[pid]["text"]) else 1.0
                                scores[pid] = max(scores.get(pid, 0.0), float(s[i]) * boost)
                # no one source fills the reading: at most three passages from each (2026-10-22: one old book took all
                # eight places and the regulation that gives the sizes was never read)
                chosen, per_source = [], {}
                for pid, _ in sorted(scores.items(), key=lambda kv: -kv[1]):
                    src = P[pid]["source"]
                    if per_source.get(src, 0) >= 3:
                        continue
                    chosen.append(pid); per_source[src] = per_source.get(src, 0) + 1
                    if len(chosen) >= a.passages:
                        break
                if len(chosen) < 2:   # the sources on this machine do not cover it: said so, the model is not asked
                    result["steps"].append({"step": gname, "passages_given": chosen, "covered": "no", "statements": [],
                                            "problem": f"the sources on this machine name the {part} in {len(chosen)} passage(s) for this question; nothing to read"})
                    save(part, result)
                    print(f"{part} / {gname}: not covered by the sources ({len(chosen)} passage(s))", flush=True)
                    continue
                given = "\n\n".join(f"[{pid}] ({manifest[P[pid]['source']]['title']}, page {P[pid]['page']}) {P[pid]['text']}" for pid in chosen)
                cite = {"enum": chosen}
                covered = {"enum": ["yes", "partly", "no"]}
                if gname == "role":
                    # structured so the planner can use it without a rule per part: what kind of part each needed part is,
                    # and how this part relates to each other part or space
                    schema = {"type": "object", "properties": {
                        "covered": covered, "what_it_is": text(160), "what_it_is_for": text(220), "cited_for_these": cite,
                        "needs": {"type": "array", "maxItems": 5, "items": {"type": "object", "properties": {
                            "part": text(40), "kind": {"enum": KINDS}, "why": text(140), "passage": cite},
                            "required": ["part", "kind", "why", "passage"], "additionalProperties": False}},
                        "relations": {"type": "array", "maxItems": 5, "items": {"type": "object", "properties": {
                            "relation": {"enum": RELATIONS}, "to": text(40), "why": text(120), "passage": cite},
                            "required": ["relation", "to", "why", "passage"], "additionalProperties": False}}},
                        "required": ["covered", "what_it_is", "what_it_is_for", "cited_for_these", "needs", "relations"], "additionalProperties": False}
                    budget = 760
                else:
                    schema = {"type": "object", "properties": {
                        "covered": covered,
                        "sizes": {"type": "array", "maxItems": 6, "items": {"type": "object", "properties": {
                            "measure": {"enum": MEASURES}, "of": text(40), "bound": {"enum": BOUNDS}, "value": {"type": "number"}, "unit": {"enum": UNITS},
                            "when": text(80), "passage": cite}, "required": ["measure", "of", "bound", "value", "unit", "when", "passage"], "additionalProperties": False}},
                        "placement": {"type": "array", "maxItems": 6, "items": {"type": "object", "properties": {
                            "relation": {"enum": RELATIONS}, "to": text(40), "bound": {"enum": BOUNDS}, "value": {"type": "number"}, "unit": {"enum": UNITS},
                            "rule": text(110), "passage": cite}, "required": ["relation", "to", "bound", "value", "unit", "rule", "passage"], "additionalProperties": False}}},
                        "required": ["covered", "sizes", "placement"], "additionalProperties": False}
                    budget = 1200
                system = ("You read passages from building regulations and architecture books and say what they state about one part of a building. "
                          "Use only what the passages say about that part; cite the passage id for every statement; never add a number a passage does not give, "
                          "and never give a number the passage gives for a different thing. First say whether the passages cover the part (covered: yes, partly or no). "
                          "If they do not cover something, leave it out: empty lists are right, and an empty text field is right.")
                user = f"{g['ask'].format(p=whole)}\n\nPassages:\n{given}"
                raw, usage, secs = ask(a.port, system, user, schema, budget)
                try:
                    answer = json.loads(raw)
                except json.JSONDecodeError as e:
                    result["steps"].append({"step": gname, "passages_given": chosen, "raw": raw, "seconds": secs, "usage": usage, "statements": [],
                                            "problem": f"the answer was not complete JSON ({e.msg} at {e.pos}); nothing from it is used"})
                    print(f"{part} / {gname}: {secs} s, answer not complete JSON - recorded, nothing used", flush=True)
                    save(part, result)
                    continue
                # 4. NEXA checks each statement against its passage: the passage names the part, a number is in it, and a
                #    sentence that only says "the passages do not say" is nothing, not a statement
                checked = []
                def judge(statement, pid, value=None):
                    if NOTHING.search(statement or "") or not (statement or "").strip():
                        return None
                    if not mentions(P[pid]["text"], terms):
                        return "SET ASIDE: the passage it cites does not name the part"
                    if value not in (None, 0) and not number_in(value, P[pid]["text"]):
                        return "SET ASIDE: the number is not in the passage it cites"
                    return "the number is in the passage, which names the part" if value not in (None, 0) else "the passage names the part"
                def keep(entry, value=None):
                    verdict = judge(entry["statement"], entry["passage"], value)
                    if verdict is not None:
                        entry["check"] = verdict
                        checked.append(entry)
                if answer.get("covered") == "no":
                    result["steps"].append({"step": gname, "passages_given": chosen, "raw": raw, "seconds": secs, "usage": usage, "covered": "no", "statements": [],
                                            "problem": "the model read the passages and found nothing about the part"})
                    save(part, result)
                    print(f"{part} / {gname}: {secs} s, the passages do not cover it", flush=True)
                    continue
                if gname == "role":
                    keep({"kind": "what it is", "statement": answer["what_it_is"], "passage": answer["cited_for_these"]})
                    keep({"kind": "what it is for", "statement": answer["what_it_is_for"], "passage": answer["cited_for_these"]})
                    for n in answer["needs"]:
                        keep({"kind": "needs", "statement": f"needs a {n['part']} ({n['kind']}): {n['why']}", "part": n["part"], "part_kind": n["kind"], "passage": n["passage"]})
                    for r in answer["relations"]:
                        keep({"kind": "relation", "statement": f"{r['relation']} {r['to']}: {r['why']}", "relation": r["relation"], "to": r["to"], "passage": r["passage"]})
                else:
                    for s in answer["sizes"]:
                        keep({"kind": "size", "statement": f"{s['measure']} of {s['of'] or part}: {s['bound']} {s['value']:g} {s['unit']}" + (f" ({s['when']})" if s["when"] else ""),
                              "measure": s["measure"], "of": s["of"], "value": s["value"], "unit": s["unit"], "bound": s["bound"], "when": s["when"], "passage": s["passage"]}, s["value"])
                    for r in answer["placement"]:
                        keep({"kind": "placement", "statement": f"{r['relation']} {r['to']}" + (f": {r['bound']} {r['value']:g} {r['unit']}" if r["value"] else "") + (f" ({r['rule']})" if r["rule"] else ""),
                              "relation": r["relation"], "to": r["to"], "bound": r["bound"], "value": r["value"], "unit": r["unit"], "rule": r["rule"], "passage": r["passage"]}, r["value"])
                for c in checked:
                    pid = c["passage"]
                    c["source"] = manifest[P[pid]["source"]]["title"]
                    c["page"] = P[pid]["page"]
                    c["quote"] = quote(P[pid]["text"], c.get("value"))
                result["steps"].append({"step": gname, "passages_given": chosen, "raw": raw, "seconds": secs, "usage": usage, "covered": answer.get("covered"), "statements": checked})
                save(part, result)
                print(f"{part} / {gname}: {secs} s, {usage.get('completion_tokens')} tokens, {len(checked)} statements, "
                      f"{sum(1 for c in checked if c['check'].startswith('SET ASIDE'))} set aside", flush=True)
            save(part, result)
    finally:
        server.terminate()
        try:
            server.wait(timeout=30)
        except Exception:
            server.kill()
        log.close()


if __name__ == "__main__":
    main()
