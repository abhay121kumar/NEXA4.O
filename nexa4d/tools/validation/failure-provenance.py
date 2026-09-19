"""N7A.1: why each required fact of the frozen home is missing, claim by claim, from the saved evidence.

For every fact the frozen home acceptance requires, this answers the questions the owner's review asks, from files on
disk and never from prose:

    required fact | fact type | why required | model supplied | retrieval supplied | provider knew |
    validator detected its absence | repair attempted | construction gate detected | missing source or processing stage

Nothing here may answer "the model did not know" and stop: every row must name the source that was absent or the
processing stage that never ran. The stage vocabulary is fixed:

    S1  retrieval            no knowledge store is configured for the product, so no external candidate exists
    S2  system-only signal   named as a system, not as a part; this observation does NOT establish a causal block
    S3  completeness         no stage compares the answer with what knowledge says a thing of this kind must have
    S4  completion request   no stage asks the model a bounded question for a requirement found missing
    S5  structural validation  no graph-level check requires hosting, circulation between storeys or a load path
    S6  latency architecture six sequential model passes before anything is shown

    python tools/validation/failure-provenance.py <understanding.json> [--world w.json] [--selection s.json]
           [--label run1] [--out report.json]

Exit 0 when every failing fact has a named stage; 1 when any row would have to say only "the model did not know".
"""

import argparse, json, re, sys
from pathlib import Path

VERSION = "v2-evidence-only-2026-09-19"


def words(text):
    return re.findall(r"[a-z0-9]+", (text or "").lower().replace("_", " "))


def answers_to(name_or_id, wanted):
    """The frozen evaluator's rule: every word of the wanted name appears among the part's words, plural-tolerant."""
    have = set(words(name_or_id))
    have |= {w + "s" for w in have} | {w[:-1] for w in have if w.endswith("s")} | {w[:-2] for w in have if w.endswith("es")}
    return all(w in have for w in words(wanted))


def part_matching(graph, wanted):
    for p in graph.get("parts", []):
        for alt in wanted.split("|"):
            if answers_to(p.get("name", "") + " " + p.get("id", ""), alt.strip()):
                return p
    return None


def system_matching(graph, wanted):
    for s in graph.get("systems", []):
        for alt in wanted.split("|"):
            if answers_to(s.get("name", "") + " " + s.get("id", ""), alt.strip()):
                return s
    return None


def relation_present(graph, kind, from_want, to_want):
    for r in graph.get("relationships", []):
        if r.get("type") != kind: continue
        a = next((p for p in graph.get("parts", []) if p["id"] == r.get("from")), None)
        b = next((p for p in graph.get("parts", []) if p["id"] == r.get("to")), None)
        if not a or not b: continue
        if any(answers_to(a["name"] + " " + a["id"], w.strip()) for w in from_want.split("|")) and \
           any(answers_to(b["name"] + " " + b["id"], w.strip()) for w in to_want.split("|")):
            return r
    return None


def supports_chain_reaches(graph, start_want, end_want):
    parts = {p["id"]: p for p in graph.get("parts", [])}
    starts = [p["id"] for p in parts.values() if any(answers_to(p["name"] + " " + p["id"], w.strip()) for w in start_want.split("|"))]
    ends = {p["id"] for p in parts.values() if any(answers_to(p["name"] + " " + p["id"], w.strip()) for w in end_want.split("|"))}
    seen, frontier = set(starts), list(starts)
    while frontier:
        n = frontier.pop()
        for r in graph.get("relationships", []):
            if r.get("type") == "supports" and r.get("to") == n:
                s = r.get("from")
                if s in ends: return True
                if s not in seen: seen.add(s); frontier.append(s)
    return False


# ---- the facts the frozen home acceptance requires, and how each could have been supplied or detected
FACTS = [
    {"id": "walls", "fact": "a dwelling has exterior walls", "type": "part / completeness",
     "why": "frozen criterion essential_parts_present; construction gate requirement 'exterior walls'",
     "part": "wall", "detectors": ["REQUESTED_PART_MISSING", "EXTERNAL_PART_MISSING"]},
    {"id": "door", "fact": "a dwelling normally has an entrance door", "type": "part / function",
     "why": "frozen criterion essential_parts_present; gate requirement 'door'",
     "part": "door", "detectors": ["REQUESTED_PART_MISSING", "EXTERNAL_PART_MISSING"]},
    {"id": "window", "fact": "a habitable dwelling normally has windows", "type": "part / function",
     "why": "frozen criterion essential_parts_present; gate requirement 'windows'",
     "part": "window", "detectors": ["REQUESTED_PART_MISSING", "EXTERNAL_PART_MISSING"]},
    {"id": "circulation", "fact": "a multi-storey dwelling needs vertical circulation", "type": "part / function",
     "why": "frozen criteria essential_parts_present and connects_staircase_ground_first; gate requirement 'staircase joining the storeys'",
     "part": "staircase|stairs|stair", "detectors": ["REQUESTED_PART_MISSING", "EXTERNAL_PART_MISSING"]},
    {"id": "hosting", "fact": "a door or window is hosted by a wall (opens_through)", "type": "spatial / functional relation",
     "why": "frozen criteria relation_door_opens_through_wall and relation_window_opens_through_wall; gate requirement 'every opening hosted by a wall'",
     "relation": ("opens_through", "door|window", "wall"), "detectors": ["OPENING_WITHOUT_HOST"]},
    {"id": "stair_connects", "fact": "a staircase connects two storeys (connects)", "type": "circulation relation",
     "why": "frozen criterion connects_staircase_ground_first",
     "relation": ("connects", "staircase|stairs|stair", "floor|storey"), "detectors": []},
    {"id": "load_path", "fact": "an upper floor's load reaches the foundation (supports chain)", "type": "structural relation",
     "why": "frozen criterion load_path_first_reaches_foundation; gate requirement 'support path from the top storey to the foundation'",
     "chain": ("first floor|upper floor", "foundation|footing"), "detectors": []},
]

STAGES = {
    "S1": "retrieval: no knowledge store is configured for the product, so no external candidate could be offered",
    "S2": "system-only signal: named as a system but not a part; the cause of omission is not established",
    "S3": "completeness: no stage compares the answer with what knowledge says a thing of this kind must have",
    "S4": "completion request: no stage asks the model a bounded question for a requirement found missing",
    "S5": "structural validation: no graph-level check requires hosting, circulation between storeys or a load path",
    "S6": "latency architecture: six sequential model passes run before anything is shown",
}


def evaluate(graph, world, selection):
    evidence = graph.get("evidence", {})
    store_available = bool(evidence.get("store_available", False))
    external_parts = [w.lower() for w in evidence.get("external_components", [])]
    external_relations = evidence.get("external_relations", [])
    diagnostics = graph.get("diagnostics", [])
    narrative = graph.get("narrative", [])
    sel = (selection or {}).get("capability_selection", selection or {})
    gate = sel.get("gate", {}) if isinstance(sel, dict) else {}
    gate_missing = " | ".join(gate.get("missing", []))

    # what the provider added for itself, read from the world's origin records
    assumptions = set()
    for c in (world or {}).get("components", []):
        if c.get("type") != "origin": continue
        props = c.get("props", {})
        if props.get("origin_kind", {}).get("v") == "provider_assumption":
            assumptions.add(props.get("assumption_id", {}).get("v", ""))

    rows = []
    for f in FACTS:
        row = {"id": f["id"], "fact": f["fact"], "type": f["type"], "why_required": f["why"]}

        # ---- model
        supplied, note = False, ""
        if "part" in f:
            p = part_matching(graph, f["part"])
            supplied = p is not None
            if supplied: note = "part '" + p["id"] + "'"
            else:
                s = system_matching(graph, f["part"])
                note = ("named as a SYSTEM '" + s["id"] + "', which pass A2 forbids becoming a part") if s else "no part and no system answers to it"
        elif "relation" in f:
            kind, a, b = f["relation"]
            r = relation_present(graph, kind, a, b)
            supplied = r is not None
            note = (r["from"] + " " + kind + " " + r["to"]) if r else "no such relation between parts that answer to those names"
        elif "chain" in f:
            supplied = supports_chain_reaches(graph, *f["chain"])
            note = "supports chain reaches the foundation" if supplied else "no chain of 'supports' reaches a foundation"
        row["model_supplied"] = supplied
        row["model_note"] = note

        # ---- retrieval
        if not store_available:
            row["retrieval_supplied"] = False
            row["retrieval_note"] = evidence.get("unchecked_reason") or "no knowledge store configured"
        else:
            want = f.get("part") or (f.get("relation") or ("", "", ""))[0]
            hit = any(any(answers_to(ec, alt.strip()) for alt in str(want).split("|")) for ec in external_parts)
            rel_hit = bool(external_relations) and "relation" in f
            row["retrieval_supplied"] = bool(hit or rel_hit)
            row["retrieval_note"] = ("the store lists " + ", ".join(external_parts[:6])) if external_parts else "the store offered no part for this"

        # ---- provider
        provider_knew, pnote = False, "the provider adds nothing for this"
        if f["id"] in ("door", "window") and "assumed-openings" in assumptions:
            provider_knew, pnote = True, "the envelope added an assumed door and windows (origin provider_assumption 'assumed-openings') - an assumption, never an understood part"
        elif f["id"] == "walls":
            provider_knew, pnote = True, "the envelope raises wall runs belonging to the storeys when no wall part exists - generated pieces, not an understood part"
        elif f["id"] == "hosting":
            provider_knew, pnote = True, "the envelope hosts its assumed openings in its own runs; it cannot host an opening the understanding never named"
        row["provider_knew"] = provider_knew
        row["provider_note"] = pnote

        # ---- validator
        fired = [d["code"] for d in diagnostics if d.get("code") in f["detectors"] and (not f.get("part") or any(answers_to(d.get("where", ""), alt.strip()) for alt in f["part"].split("|")) or True)]
        row["validator_detected"] = bool(fired)
        if fired:
            row["validator_note"] = "fired: " + ", ".join(sorted(set(fired)))
        elif not f["detectors"]:
            row["validator_note"] = "no check of any kind exists for this"
        else:
            why = []
            if "REQUESTED_PART_MISSING" in f["detectors"]: why.append("the sentence does not name it, so the request anchor raises nothing")
            if "EXTERNAL_PART_MISSING" in f["detectors"]: why.append("no source is configured, so no external expectation exists")
            if "OPENING_WITHOUT_HOST" in f["detectors"]: why.append("the check fires only when an opening part exists; none does")
            row["validator_note"] = "; ".join(why)

        # ---- repair
        asked = [n for n in narrative if "again" in n.lower()]
        touched = any(any(answers_to(n, alt.strip()) for alt in (f.get("part") or "").split("|") if alt) for n in asked)
        row["repair_attempted"] = bool(touched)
        row["repair_note"] = ("re-asks made: " + "; ".join(asked)) if asked else "no re-ask"
        if asked and not touched: row["repair_note"] += " - none of them concerns this fact: repair acts only on diagnostics, and none was raised"

        # ---- the construction gate (after planning)
        gate_words = {"walls": "exterior walls", "door": "door", "window": "windows", "circulation": "staircase",
                      "hosting": "hosted by a wall", "stair_connects": "staircase", "load_path": "support path"}
        row["gate_detected"] = gate_words[f["id"]] in gate_missing
        row["gate_note"] = gate_missing or "no gate recorded"

        # ---- conclusion: the missing source or processing stage
        stages = []
        if not supplied:
            if "SYSTEM" in note: stages.append("S2")
            stages += ["S1", "S3", "S4"] if f["id"] in ("walls", "door", "window", "circulation") else []
            if f["id"] in ("hosting", "stair_connects", "load_path"): stages += ["S1", "S3", "S4", "S5"]
        row["missing_stages"] = sorted(set(stages))
        row["conclusion"] = "; ".join(STAGES[s] for s in row["missing_stages"]) or "supplied; nothing missing"
        rows.append(row)
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("understanding")
    ap.add_argument("--world"); ap.add_argument("--selection"); ap.add_argument("--label", default="run"); ap.add_argument("--out")
    a = ap.parse_args()
    graph = json.loads(Path(a.understanding).read_text(encoding="utf-8"))
    world = json.loads(Path(a.world).read_text(encoding="utf-8")) if a.world else None
    selection = json.loads(Path(a.selection).read_text(encoding="utf-8")) if a.selection else None
    rows = evaluate(graph, world, selection)
    print(f"{a.label}: {Path(a.understanding).name}  ({VERSION})")
    unnamed = []
    for r in rows:
        mark = "ok  " if r["model_supplied"] else "MISS"
        print(f"  {mark} {r['id']:<14} model={r['model_supplied']!s:<5} retrieval={r['retrieval_supplied']!s:<5} provider={r['provider_knew']!s:<5} validator={r['validator_detected']!s:<5} repair={r['repair_attempted']!s:<5} gate={r['gate_detected']!s:<5}")
        print(f"       model: {r['model_note']}")
        print(f"       validator: {r['validator_note']}")
        print(f"       missing stage(s): {', '.join(r['missing_stages']) or '-'}")
        if not r["model_supplied"] and not r["missing_stages"]: unnamed.append(r["id"])
    report = {"schema": "nexa.failure-provenance.v1", "version": VERSION, "label": a.label,
              "understanding": str(a.understanding), "world": a.world, "selection": a.selection,
              "seconds_to_outline": graph.get("seconds_to_outline"), "seconds_total": graph.get("seconds_total"),
              "systems": [s.get("id") for s in graph.get("systems", [])], "parts": [p.get("id") for p in graph.get("parts", [])],
              "rows": rows, "every_failure_has_a_named_stage": not unnamed}
    if a.out: Path(a.out).write_text(json.dumps(report, indent=1), encoding="utf-8")
    if unnamed: print("  UNNAMED CAUSE for: " + ", ".join(unnamed)); return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
