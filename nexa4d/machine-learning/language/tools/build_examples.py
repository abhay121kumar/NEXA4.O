# NEXA language-model track, task nexa.change-proposal/v1: the examples, built from what the owner typed.
#
# Reads every packaged-Studio run log (logs/app/run-nexa-app-*.log): each sentence the person typed, what NEXA answered
# then, and whether the understanding changed, was taken back or put back. Rebuilds the context each sentence was said
# in - the thing as NEXA understood it at that moment - by replaying the session's earlier changes through NEXA's own CLI
# (nexa amend), from the frozen home the session started from. NEXA's rules are never re-implemented here.
#
# Writes (machine-learning/language/data/):
#   sessions-v1.json            every session and turn as the logs hold them (raw)
#   contexts/<id>.json          the compact contexts, one per distinct state
#   examples-v1.jsonl           one line per sentence: request, context, source, subject, split, label (when written)
#   split-v1.json               which session is in which split, the duplicates removed, counts and hashes
#
# Labels come from labels-v1.json (hand-written, each with its provenance and review status); a sentence without one is
# written with "label": null. Stdlib only. Usage: python build_examples.py
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
LANG = ROOT / "machine-learning" / "language"
DATA = LANG / "data"
NEXA = ROOT / "builds" / "windows-x64" / "release" / "bin" / "nexa.exe"
WORK = ROOT / "third_party" / "ai_agent_debugging" / "scratch" / "lm-build"
STARTS = {   # the frozen home each kind of session starts from (built once, so completion's door, windows and stair are in it)
    "home": ROOT / "qa" / "tests" / "fixtures" / "owner-20261021-chimney-windows" / "understanding.json",
    "two-floors house": ROOT / "qa" / "tests" / "fixtures" / "owner-20261020-two-floors" / "understanding.json",
}
# The split, by session (source) and subject - never by row. Frozen 2026-10-21: the newest sessions and every session of
# the second subject are the test; the three sessions before them validate; the rest train.
SPLIT = {
    "test": ["20261019-185019", "20261019-214636", "20261020-071521", "20261021-222851", "20261015-070830"],
    "validation": ["20261019-072943", "20261019-124945", "20261019-153506"],
    "train": ["20261002-101544", "20261002-110833", "20261002-130341", "20261002-171613", "20261002-180235", "20261002-214441",
              "20261014-181743", "20261017-073052", "20261018-225637"],
}
ORDER = ["train", "validation", "test"]


def env():
    e = dict(os.environ)
    e["NEXA_LEARNING_RECORD"] = "off"
    e["NEXA_LOG_DIR"] = str(ROOT / "third_party" / "ai_agent_debugging" / "logs" / "lm-build")
    return e


def run(args):
    return subprocess.run([str(NEXA)] + [str(a) for a in args], cwd=str(ROOT), env=env(), capture_output=True, text=True, encoding="utf-8", errors="replace")


def normal(s):
    return " ".join(re.sub(r"[^a-z0-9.]+", " ", s.lower()).split())


def is_creation(s):
    t = normal(s)
    return t.startswith("create ") or t.startswith("make two floor house") or t.startswith("create two floors house") or t.startswith("make two floors house")


def subject_of(first):
    t = normal(first)
    return "home" if "family home" in t else "two-floors house"


def parse(log):
    turns, cur = [], None
    you = re.compile(r"NexaConversationLine: you: (.*)$")
    nexa = re.compile(r"NexaConversationLine: NEXA: (.*)$")
    for line in log.read_text(encoding="utf-8", errors="replace").splitlines():
        m = you.search(line)
        if m:
            cur = {"k": len(turns) + 1, "said": m.group(1).strip(), "replies": [], "applied": False, "read_as": None, "took_back": None, "put_back": None}
            turns.append(cur)
            continue
        if cur is None:
            continue
        m = nexa.search(line)
        if m:
            cur["replies"].append(m.group(1).strip())
        elif "| Amendment applied :" in line:
            cur["applied"] = True
        elif "NexaAskAnswered:" in line or "NexaRead:" in line:
            m = re.search(r'read as "([^"]*)"', line)
            if m:
                cur["read_as"] = m.group(1)
        elif "NexaAck:" in line and "(taken as" in line:   # "yes" took the sentence NEXA had offered
            m = re.search(r'\(taken as "([^"]*)"\)', line)
            if m:
                cur["read_as"] = m.group(1)
        elif "NexaTakeBack:" in line:
            m = re.search(r'NexaTakeBack: "([^"]*)" taken back', line)
            cur["took_back"] = m.group(1) if m else "?"
        elif "NexaPutBack:" in line:
            m = re.search(r'NexaPutBack: "([^"]*)" put back', line)
            cur["put_back"] = m.group(1) if m else "?"
    return turns


def compact(understanding_path, last_change, nexa_said_last):
    u = json.loads(Path(understanding_path).read_text(encoding="utf-8"))
    parts = u["parts"]
    kind = {"level": "floor", "structural_element": "structure", "opening": "opening", "space": "room", "circulation": "way between floors",
            "surface": "surface", "equipment": "equipment"}
    storeys = [{"id": p["id"], "name": p["name"]} for p in parts if p.get("role") == "level"]
    storey_ids = {s["id"] for s in storeys}
    hosts, carriers = {}, {}
    for r in u.get("relationships", []):
        if r.get("type") in ("opens_through", "attached_to"):
            hosts.setdefault(r["from"], r["to"])
        elif r.get("type") == "supports" and r["from"] not in storey_ids and r["to"] not in storey_ids:
            carriers.setdefault(r["to"], r["from"])   # what it stands on, as the understanding states it
    order = {"ground": 0, "first": 1, "second": 2, "third": 3}
    storeys.sort(key=lambda s: min([order[w] for w in normal(s["name"]).split() if w in order] or [9]))
    out = {"subject": u.get("subject", ""), "storeys": storeys, "parts": [], "last_change": last_change, "nexa_said_last": nexa_said_last}
    for p in parts:
        if p.get("role") == "level":
            continue
        e = {"id": p["id"], "name": p["name"], "kind": kind.get(p.get("role", ""), "unknown"), "count": p.get("count", 1)}
        host = hosts.get(p["id"]) or (p.get("parent") if p.get("parent") and p.get("parent") not in storey_ids else None)
        if host:
            e["in"] = host
        if p["id"] in carriers:
            e["on"] = carriers[p["id"]]
        if p.get("shape") and p.get("shape") != "unknown":
            e["shape"] = p["shape"]
        out["parts"].append(e)
    return out


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    (DATA / "contexts").mkdir(parents=True, exist_ok=True)
    starts = {}
    for subject, fixture in STARTS.items():   # completion writes the door, the windows and the stair into the understanding it builds
        world = WORK / f"start-{subject.replace(' ', '-')}.world.json"
        r = run(["build", fixture, world])
        if r.returncode != 0:
            sys.exit(f"nexa build failed for {fixture}: {r.stdout[-400:]}")
        starts[subject] = Path(str(world) + ".understanding.json")
    labels = json.loads((DATA / "labels-v1.json").read_text(encoding="utf-8")) if (DATA / "labels-v1.json").exists() else {"labels": {}}
    sessions, examples, contexts = [], [], {}
    for log in sorted((ROOT / "logs" / "app").glob("run-nexa-app-*.log")):
        stamp = log.stem.replace("run-nexa-app-", "")
        turns = parse(log)
        if not turns:
            continue
        split = next((s for s in ORDER if stamp in SPLIT[s]), None)
        subject = subject_of(turns[0]["said"])
        sessions.append({"session": stamp, "log": str(log.relative_to(ROOT)).replace("\\", "/"), "subject": subject, "split": split, "turns": turns})
        if split is None:
            continue
        current, history, undone, last = starts[subject], [], [], ""
        for i, t in enumerate(turns):
            built = t["k"] > 1   # the first sentence makes the thing; nothing stands before it
            if built:
                before = turns[i - 1]["replies"]   # what NEXA said just before: a question the person may be answering
                ctx = compact(current, last, before[-1][:300] if before else "")
                cid = hashlib.sha256(json.dumps(ctx, sort_keys=True).encode("utf-8")).hexdigest()[:16]
                if cid not in contexts:
                    contexts[cid] = ctx
                    (DATA / "contexts" / f"{cid}.json").write_text(json.dumps(ctx, indent=1, ensure_ascii=False), encoding="utf-8")
                eid = f"s{stamp}-t{t['k']:02d}"
                examples.append({"id": eid, "session": stamp, "turn": t["k"], "subject": subject, "split": split, "request": t["said"],
                                 "context": cid, "nexa_replied_then": t["replies"][:2],
                                 "source": {"kind": "typed in the packaged NEXA Studio", "log": str(log.relative_to(ROOT)).replace("\\", "/")},
                                 "label": labels["labels"].get(eid)})
            # advance the context the way the session did: what changed the understanding is replayed by NEXA's own reader
            if built and is_creation(t["said"]):   # a new thing was asked for and made: the session starts again from it
                current, history, undone, last = starts[subject], [], [], ""
                continue
            if t["took_back"] and history:
                undone.append((current, last)); current, last = history.pop(); continue
            if t["put_back"] and undone:
                history.append((current, last)); current, last = undone.pop(); continue
            if built and t["applied"]:
                said = t["read_as"] or t["said"]
                nxt = WORK / f"{stamp}-t{t['k']:02d}.understanding.json"
                r = run(["amend", current, said, nxt])
                if r.returncode == 0 and nxt.exists():
                    history.append((current, last)); undone.clear(); current, last = nxt, said
                else:
                    t["replay_note"] = f"today's reader did not apply it (exit {r.returncode}); the context stays as it was"
    # duplicates: a request said in an earlier split is not used again in a later one (normalised words)
    seen, removed = {}, []
    for split in ORDER:
        for e in [x for x in examples if x["split"] == split]:
            key = normal(e["request"])
            if key in seen and seen[key] != split:
                e["split"] = None; e["duplicate_of_split"] = seen[key]; removed.append({"id": e["id"], "request": e["request"], "seen_in": seen[key]})
            else:
                seen.setdefault(key, split)
    kept = [e for e in examples if e["split"]]
    with open(DATA / "examples-v1.jsonl", "w", encoding="utf-8", newline="\n") as f:
        for e in kept:
            f.write(json.dumps(e, ensure_ascii=False) + "\n")
    (DATA / "sessions-v1.json").write_text(json.dumps({"schema": "nexa.language.sessions/v1", "sessions": sessions}, indent=1, ensure_ascii=False), encoding="utf-8")
    digest = hashlib.sha256((DATA / "examples-v1.jsonl").read_bytes()).hexdigest()
    counts = {s: sum(1 for e in kept if e["split"] == s) for s in ORDER}
    labelled = {s: sum(1 for e in kept if e["split"] == s and e["label"]) for s in ORDER}
    manifest = {"schema": "nexa.language.split/v1", "task": "nexa.change-proposal/v1",
                "rule": "by session (the source) and by subject, never by row; the second subject (two-floors house) is test only; a request said in an earlier split is removed from later ones",
                "sessions": SPLIT, "counts": counts, "labelled": labelled, "removed_duplicates": removed,
                "examples_sha256": digest, "contexts": len(contexts)}
    (DATA / "split-v1.json").write_text(json.dumps(manifest, indent=1, ensure_ascii=False), encoding="utf-8")
    print(json.dumps({"counts": counts, "labelled": labelled, "contexts": len(contexts), "removed": len(removed), "sha256": digest[:16]}))


if __name__ == "__main__":
    main()
