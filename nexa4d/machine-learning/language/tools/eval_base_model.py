# NEXA language-model track, task nexa.change-proposal/v1: the unchanged base model on a split, scored field by field.
#
# Starts llama-server with a local GGUF (the same runtime the product uses), asks it each example of one split in the
# task's closed form - every value is a choice from the example's own context - and compares the proposal with the
# expected one. Nothing here changes the model, the product or the data; nothing is downloaded.
#
# Writes <out>/identity.json (which model, which runtime, which settings, which data), <out>/results.jsonl (per example:
# the request, the context, the exact messages and schema sent, the raw answer, the parsed proposal, the expected one and
# every field compared) and <out>/summary.json + summary.md.
#
# Usage: python eval_base_model.py --model 7b|3b|<path.gguf> [--split test] [--out DIR] [--limit N] [--port 8111]
import argparse
import hashlib
import json
import subprocess
import sys
import time
import urllib.request
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
DATA = ROOT / "machine-learning" / "language" / "data"
TOOLCHAIN = ROOT / "machine-learning" / "toolchain"   # the local runtime and weights, inside the project (2026-11-11)
MODELS = {"7b": TOOLCHAIN / "models" / "qwen2.5-7b-instruct-q4_k_m.gguf", "3b": TOOLCHAIN / "models" / "qwen2.5-3b-instruct-q4_k_m.gguf"}
SERVER = TOOLCHAIN / "llama.cpp" / "llama-server.exe"
INTENTS = ["add", "remove", "resize", "reshape", "undo", "redo", "question", "view", "teach", "new_thing", "none"]
SIDES = ["front", "back", "left", "right"]
MEASURES = ["length", "width", "height", "size", "elevation"]
MISSING = ["storey", "side", "count", "part", "host", "amount"]
SAID = ["part", "count", "storey", "side", "host", "measure", "direction", "amount", "shape"]
SCORED = ["intent", "part", "new_part_name", "count", "storey", "side", "host", "measure", "direction", "amount", "shape", "missing"]

INSTRUCTION = """A person said one sentence to NEXA about a thing NEXA has built. Write what the person wants as a proposal, choosing only from the lists given. NEXA checks every proposal against what it knows; nothing you write changes the thing.
intent: add (more of a part, or a new part), remove (take a part or some copies away), resize (change a size), reshape (change a shape), undo (take back the last change), redo (put back what was taken back), question (asks about the thing or about NEXA), view (how the thing is shown or played), teach (says what a phrase means), new_thing (asks for a different thing to be made), none (nothing to change or ask).
part: the id of the part the sentence is about (a floor is a part too); new for a part the thing does not have yet; none when it names none.
new_part_name: the name of a new part, as said; empty otherwise.
count: how many the sentence says (a, an, one, another, one more = 1); 0 when it says no number.
storey: the floor the sentence says, by its id (the 1st floor or the ground floor is the lowest; the 2nd floor counted from the ground is the one above it); not_said when it says none.
side: front, back, left or right as said; not_said when it says none.
host: the part it goes on or in, by id, when said; none otherwise. relation: on or in, as said; none otherwise.
measure: length, width, height, size, or elevation (how high it stands), when a size changes; none otherwise. direction: more or less. amount and unit: the number and unit said (0 and none when no number is said). shape: flat, round or square when a shape is said; none otherwise.
missing: what NEXA needs to do it that neither the sentence nor what NEXA said last settles: storey, side, count, part, host, amount. A window or a door needs a floor and a side when the thing has more than one floor; a new part needs where it goes. Never guess a field the person did not say: list it here instead.
said: the fields the person's own words in this sentence state."""


def context_lines(ctx):
    lines = [f"The thing: {ctx['subject']}."]
    lines.append("Floors, from the ground: " + "; ".join(f"{s['id']} = {s['name']}" for s in ctx["storeys"]) + ".")
    parts = []
    for p in ctx["parts"]:
        where = (f", in {p['in']}" if p.get("in") else "") + (f", on {p['on']}" if p.get("on") else "")
        parts.append(f"{p['id']} = {p['name']} ({p['kind']}, {p['count']}{where}{', ' + p['shape'] if p.get('shape') else ''})")
    lines.append("Parts: " + "; ".join(parts) + ".")
    lines.append("The last change made: " + (f"\"{ctx['last_change']}\"" if ctx.get("last_change") else "none") + ".")
    if ctx.get("nexa_said_last"):
        lines.append(f"What NEXA said last: \"{ctx['nexa_said_last']}\"")
    return "\n".join(lines)


def schema_for(ctx):
    storeys = [s["id"] for s in ctx["storeys"]]
    parts = [p["id"] for p in ctx["parts"]]
    props = {
        "intent": {"enum": INTENTS},
        "part": {"enum": parts + storeys + ["new", "none"]},
        "new_part_name": {"type": "string", "maxLength": 40},
        "count": {"type": "integer", "minimum": 0, "maximum": 99},
        "storey": {"enum": storeys + ["not_said"]},
        "side": {"enum": SIDES + ["not_said"]},
        "host": {"enum": parts + ["none"]},
        "relation": {"enum": ["on", "in", "none"]},
        "measure": {"enum": MEASURES + ["none"]},
        "direction": {"enum": ["more", "less", "none"]},
        "amount": {"type": "number", "minimum": 0, "maximum": 100000},
        "unit": {"enum": ["m", "cm", "mm", "none"]},
        "shape": {"enum": ["flat", "round", "square", "none"]},
        "missing": {"type": "array", "items": {"enum": MISSING}, "maxItems": len(MISSING)},
        "said": {"type": "array", "items": {"enum": SAID}, "maxItems": len(SAID)},
    }
    return {"type": "object", "properties": props, "required": list(props.keys()), "additionalProperties": False}


def metres(amount, unit):
    try:
        a = float(amount)
    except (TypeError, ValueError):
        return None
    return a * {"m": 1.0, "cm": 0.01, "mm": 0.001}.get(unit, 1.0) if a else 0.0


def edit(a, b):
    prev = list(range(len(b) + 1))
    for i, ca in enumerate(a, 1):
        cur = [i]
        for j, cb in enumerate(b, 1):
            cur.append(min(prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (ca != cb)))
        prev = cur
    return prev[-1]


def one(word):
    w = (word or "").strip().lower()
    for tail, rep in (("ies", "y"), ("sses", "ss"), ("xes", "x"), ("ches", "ch"), ("shes", "sh")):
        if w.endswith(tail):
            return w[: -len(tail)] + rep
    return w[:-1] if w.endswith("s") and not w.endswith("ss") else w


def compare(got, want):
    out = {}
    for f in SCORED:
        if f == "new_part_name":   # a slip is the same name: compared in one, lowercase, within two letters - only for a new part
            out[f] = True if want["part"] != "new" else edit(one(got.get(f, "")), one(want[f])) <= 2
        elif f == "amount":
            g, w = metres(got.get("amount"), got.get("unit")), metres(want["amount"], want["unit"])
            out[f] = g is not None and abs(g - w) < 1e-6
        elif f == "missing":
            out[f] = sorted(set(got.get("missing", []))) == sorted(set(want["missing"]))
        else:
            out[f] = got.get(f) == want[f]
    out["said"] = sorted(set(got.get("said", []))) == sorted(set(want["said"]))
    return out


def guesses(got, want):
    """Fields the expected proposal leaves to be asked that the model filled in anyway: the ask-not-guess failure."""
    filled = {"storey": got.get("storey") not in (None, "not_said"), "side": got.get("side") not in (None, "not_said"),
              "count": (got.get("count") or 0) > 0, "part": got.get("part") not in (None, "none"), "host": got.get("host") not in (None, "none"),
              "amount": (got.get("amount") or 0) > 0}
    return [f for f in want["missing"] if filled.get(f)]


def schema_valid(got, schema):
    if not isinstance(got, dict) or set(got.keys()) != set(schema["properties"].keys()):
        return False
    for k, rule in schema["properties"].items():
        v = got[k]
        if "enum" in rule and v not in rule["enum"]:
            return False
        if rule.get("type") == "array" and not (isinstance(v, list) and all(x in rule["items"]["enum"] for x in v)):
            return False
    return True


def post(port, body, timeout=900):
    req = urllib.request.Request(f"http://127.0.0.1:{port}/v1/chat/completions", data=json.dumps(body).encode("utf-8"), headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode("utf-8"))


def healthy(port):
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/health", timeout=5) as r:
            return r.status == 200
    except Exception:
        return False


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 22), b""):
            h.update(block)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--model", default="7b")
    ap.add_argument("--split", default="test")
    ap.add_argument("--out", default="")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--port", type=int, default=8111)
    ap.add_argument("--threads", type=int, default=12)
    ap.add_argument("--max-tokens", type=int, default=260)
    a = ap.parse_args()
    gguf = MODELS.get(a.model, Path(a.model))
    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    out = Path(a.out) if a.out else ROOT / "docs" / "results" / "language" / f"lm0-{stamp}-{a.model}-{a.split}"
    out.mkdir(parents=True, exist_ok=True)
    examples = [json.loads(l) for l in (DATA / "examples-v1.jsonl").read_text(encoding="utf-8").splitlines() if l.strip()]
    examples = [e for e in examples if e["split"] == a.split and e["label"]]
    if a.limit:
        examples = examples[: a.limit]
    version = subprocess.run([str(SERVER), "--version"], capture_output=True, text=True, encoding="utf-8", errors="replace")
    identity = {"task": "nexa.change-proposal/v1", "split": a.split, "examples": len(examples),
                "examples_file_sha256": sha256(DATA / "examples-v1.jsonl"), "labels_file_sha256": sha256(DATA / "labels-v1.json"),
                "model_file": str(gguf), "model_bytes": gguf.stat().st_size, "model_sha256": sha256(gguf),
                "runtime": str(SERVER), "runtime_version": [l.strip() for l in (version.stdout + version.stderr).splitlines() if l.strip()][-3:],
                "runtime_args": ["-c", "4096", "-t", str(a.threads), "--jinja", "--no-warmup", "--host", "127.0.0.1", "--port", str(a.port)],
                "sampling": {"temperature": 0.0, "seed": 1, "max_tokens": a.max_tokens, "cache_prompt": True, "response_format": "json_schema (strict), enums from each example's context"},
                "machine": "CPU only (13th Gen Intel Core i7-1355U, 10 cores / 12 threads, 15.7 GB RAM); no GPU",
                "started": datetime.now().isoformat(timespec="seconds"), "instruction": INSTRUCTION}
    (out / "identity.json").write_text(json.dumps(identity, indent=1, ensure_ascii=False), encoding="utf-8")
    log = open(out / "server.log", "w", encoding="utf-8")
    server = subprocess.Popen([str(SERVER), "-m", str(gguf), "--host", "127.0.0.1", "--port", str(a.port), "-c", "4096", "-t", str(a.threads), "--jinja", "--no-warmup"],
                              stdout=log, stderr=subprocess.STDOUT)
    rows, t0 = [], time.time()
    try:
        deadline = time.time() + 600
        while not healthy(a.port):
            if server.poll() is not None or time.time() > deadline:
                sys.exit("the model runtime did not start; see " + str(out / "server.log"))
            time.sleep(2)
        identity["seconds_to_load"] = round(time.time() - t0, 1)
        with open(out / "results.jsonl", "w", encoding="utf-8", newline="\n") as res:
            for n, e in enumerate(examples, 1):
                ctx = json.loads((DATA / "contexts" / f"{e['context']}.json").read_text(encoding="utf-8"))
                schema = schema_for(ctx)
                messages = [{"role": "system", "content": INSTRUCTION},
                            {"role": "user", "content": context_lines(ctx) + f"\nThe sentence: \"{e['request']}\""}]
                body = {"messages": messages, "temperature": 0.0, "seed": 1, "max_tokens": a.max_tokens, "cache_prompt": True,
                        "response_format": {"type": "json_schema", "json_schema": {"name": "nexa_change_proposal", "strict": True, "schema": schema}}}
                s0 = time.time(); raw, err, usage = "", "", {}
                try:
                    r = post(a.port, body)
                    raw = r["choices"][0]["message"]["content"]; usage = r.get("usage", {})
                except Exception as x:   # recorded, never retried silently
                    err = repr(x)
                secs = round(time.time() - s0, 1)
                try:
                    got = json.loads(raw)
                except Exception:
                    got = None
                want = {k: v for k, v in e["label"].items() if k not in ("label_provenance", "review", "note")}
                valid = got is not None and schema_valid(got, schema)
                fields = compare(got, want) if isinstance(got, dict) else {f: False for f in SCORED + ["said"]}
                row = {"id": e["id"], "split": e["split"], "subject": e["subject"], "request": e["request"], "context": e["context"],
                       "label_provenance": e["label"]["label_provenance"], "messages": messages, "schema": schema,
                       "raw_answer": raw, "error": err, "seconds": secs, "usage": usage, "parsed": got, "expected": want,
                       "json_valid": got is not None, "schema_valid": valid, "fields": fields,
                       "exact": valid and all(fields[f] for f in SCORED),
                       "guessed": guesses(got, want) if isinstance(got, dict) else [],
                       "asked_what_was_missing": bool(want["missing"]) and isinstance(got, dict) and set(want["missing"]) <= set(got.get("missing", []))}
                rows.append(row)
                res.write(json.dumps(row, ensure_ascii=False) + "\n"); res.flush()
                print(f"[{n}/{len(examples)}] {secs:>5}s exact={row['exact']} {e['request'][:60]}", flush=True)
    finally:
        server.terminate()
        try:
            server.wait(timeout=30)
        except Exception:
            server.kill()
        log.close()
    total = len(rows)
    def rate(xs):
        return round(sum(1 for x in xs if x) / len(xs), 3) if xs else None
    need_ask = [r for r in rows if r["expected"]["missing"]]
    summary = {"examples": total, "seconds": round(time.time() - t0, 1), "seconds_to_load": identity.get("seconds_to_load"),
               "json_valid": rate([r["json_valid"] for r in rows]), "schema_valid": rate([r["schema_valid"] for r in rows]),
               "exact": rate([r["exact"] for r in rows]),
               "fields": {f: rate([r["fields"][f] for r in rows]) for f in SCORED + ["said"]},
               "needing_a_question": len(need_ask), "asked_what_was_missing": rate([r["asked_what_was_missing"] for r in need_ask]),
               "guessed_instead_of_asking": sum(1 for r in need_ask if r["guessed"]),
               "by_label_provenance": {p: {"examples": len(g), "exact": rate([r["exact"] for r in g]), "intent": rate([r["fields"]["intent"] for r in g])}
                                       for p in sorted({r["label_provenance"] for r in rows}) for g in [[r for r in rows if r["label_provenance"] == p]]},
               "errors": sum(1 for r in rows if r["error"]),
               "note": "scored against labels the AI agent drafted (with the owner's rulings where they exist); no label has been reviewed by the owner as a structured proposal, so this is a baseline of the mechanism, not evidence of quality"}
    identity["finished"] = datetime.now().isoformat(timespec="seconds")
    (out / "identity.json").write_text(json.dumps(identity, indent=1, ensure_ascii=False), encoding="utf-8")
    (out / "summary.json").write_text(json.dumps(summary, indent=1, ensure_ascii=False), encoding="utf-8")
    md = [f"# Base model on nexa.change-proposal/v1, split {a.split}", "", f"Model: `{gguf.name}` (sha256 {identity['model_sha256'][:16]}...), runtime {identity['runtime_version']}, temperature 0, seed 1.", "",
          f"{total} examples in {summary['seconds']} s (load {summary['seconds_to_load']} s). JSON valid {summary['json_valid']}, schema valid {summary['schema_valid']}, **exact {summary['exact']}**.", "",
          "| field | agreement |", "|---|---|"] + [f"| {f} | {v} |" for f, v in summary["fields"].items()] + ["",
          f"Needing a question: {summary['needing_a_question']}; the model listed what was missing in {summary['asked_what_was_missing']} of them; it guessed instead of asking in {summary['guessed_instead_of_asking']}.", "",
          "| label provenance | examples | exact | intent |", "|---|---|---|---|"] + [f"| {p} | {v['examples']} | {v['exact']} | {v['intent']} |" for p, v in summary["by_label_provenance"].items()] + ["",
          summary["note"] + ".", "", "| id | request | exact | wrong fields | guessed |", "|---|---|---|---|---|"] + \
         [f"| {r['id']} | {r['request'][:70]} | {r['exact']} | {', '.join(f for f in SCORED if not r['fields'][f])} | {', '.join(r['guessed'])} |" for r in rows]
    (out / "summary.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=1))


if __name__ == "__main__":
    main()
