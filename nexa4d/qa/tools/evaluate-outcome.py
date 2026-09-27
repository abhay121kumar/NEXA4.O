"""Evaluate a saved NEXA understanding against the frozen expectations for its prompt.

This is the outcome judge: it reads what the model said (in NEXA's own saved form) and the expected answer for that
prompt (in qa/tests/prompts/PHYSICAL-DECOMPOSITION-FROZEN-v1.json), and says criterion by criterion whether the answer
is right. The expectations are evaluation-only. They are never shown to a model - that would turn the test into the
old trick where the sentence carried the knowledge and the pipeline took the credit.

    python qa/tools/evaluate-outcome.py <understanding.json> --case four-stroke-engine [--out report.json]

Exit 0 when every criterion passes, 1 otherwise. Matching is on words: "connecting rod" matches "Connecting Rod" and
"connecting_rod"; "valve" matches "Intake valve"; "conrod" matches nothing.
"""

import argparse, json, re, sys
from pathlib import Path

# Versioned, and frozen before any run it judges. v2 (2026-09-13, checkpoint N2): the model no longer authors build
# operations; the capability criterion reads NEXA's derived, typed requirements and the recorded selection instead.
# Files in the pre-N2 shape (a model-authored `required_capabilities` list and no `capability_requirements`) are judged
# by the v1 rule unchanged, so old runs keep their scores.
EVALUATOR_VERSION = "v2-2026-09-13"
TYPED_CAPABILITY_ID = re.compile(r"^[a-z]+(\.[a-z][a-z0-9-]*)+/v[0-9]+$")

ROOT = Path(__file__).resolve().parents[2]
PROMPTS = ROOT / "qa" / "tests" / "prompts" / "PHYSICAL-DECOMPOSITION-FROZEN-v1.json"
DIMENSIONS = ["schema_integrity", "reference_integrity", "hierarchy_integrity", "structural_self_consistency", "requested_content_coverage",
              "relationship_consistency", "dimension_bounds", "external_knowledge_coverage", "physical_system_completeness", "capability_coverage"]
# the validator can judge these from the graph and the sentence; the other three it must not award on its own
SEMANTIC_DIMENSIONS = ["schema_integrity", "reference_integrity", "hierarchy_integrity", "structural_self_consistency", "requested_content_coverage",
                       "relationship_consistency", "dimension_bounds"]
INFORMATIONAL_DIMENSIONS = ["external_knowledge_coverage", "physical_system_completeness", "capability_coverage"]
# what the application can build today; a required capability outside this list must be reported as unsupported
DEFAULT_CAPABILITIES = {"box", "cylinder", "sphere", "cone", "torus", "disc", "tube", "plate", "rod"}
OUTLINE_TARGET_S = 30.0


def words(text):
    return re.findall(r"[a-z0-9]+", (text or "").lower().replace("_", " "))


def names_head(subject, head):
    h = head.lower()
    return any(w == h or w == h + "s" or w == h + "es" or w + "s" == h or w + "es" == h for w in words(subject))


IRREGULAR_PLURALS = {"menisci": "meniscus", "vertebrae": "vertebra", "teeth": "tooth", "feet": "foot", "radii": "radius"}
SYMMETRIC_RELATIONS = {"attached_to", "adjacent_to", "intersects", "aligned_with", "connects"}


def part_matches(part, wanted):
    """Every word of the wanted name appears among the part's name or id words (singular/plural tolerant)."""
    have = set(words(part.get("name", ""))) | set(words(part.get("id", "")))
    have |= {IRREGULAR_PLURALS[w] for w in have if w in IRREGULAR_PLURALS}
    have |= {w + "s" for w in have} | {w[:-1] for w in have if w.endswith("s")} | {w[:-2] for w in have if w.endswith("es")}
    alternatives = [alt.strip() for alt in wanted.split("|")]
    return any(all(w in have for w in words(alt)) for alt in alternatives)


def find_part(graph, wanted):
    for p in graph.get("parts", []):
        if part_matches(p, wanted):
            return p
    return None


def parts_matching(graph, wanted):
    return [p for p in graph.get("parts", []) if part_matches(p, wanted)]


def evaluate(graph, expects):
    """Returns a list of {name, pass, detail} criteria. `graph` is NEXA's saved understanding document."""
    out = []

    def crit(name, ok, detail):
        out.append({"name": name, "pass": bool(ok), "detail": detail})

    parts = graph.get("parts", [])
    ids = {p.get("id") for p in parts}

    # ---- the subject is the thing asked for
    head = expects.get("subject_head")
    if head:
        crit("subject_names_the_requested_thing", names_head(graph.get("subject", ""), head),
             f"subject '{graph.get('subject', '')}' vs head '{head}'")

    # ---- essential parts, each present as its own named thing
    missing = [w for w in expects.get("parts", []) if not find_part(graph, w)]
    crit("essential_parts_present", not missing,
         "missing: " + ", ".join(missing) if missing else f"all {len(expects.get('parts', []))} present")

    # ---- distinct parts stay distinct
    for pair in expects.get("distinct", []):
        found = [find_part(graph, w) for w in pair]
        # a part whose name answers to more than one member of the pair ("Intake and exhaust valve") is a merge, not two parts
        merged = [p["id"] for p in parts if sum(1 for w in pair if part_matches(p, w)) > 1]
        distinct = all(found) and len({p["id"] for p in found}) == len(pair) and not merged
        crit("distinct_" + "_and_".join(words(w)[0] for w in pair), distinct,
             ", ".join(f"{w} -> {(f or {}).get('id', 'missing')}" for w, f in zip(pair, found)) + (f"; merged: {merged}" if merged else ""))

    # ---- systems are not listed as parts
    system_parts = [p["name"] for p in parts if re.search(r"\bsystem$", (p.get("name") or "").strip().lower())]
    crit("no_system_is_listed_as_a_part", not system_parts, ", ".join(system_parts) if system_parts else "none")

    # ---- required relationships
    rels = graph.get("relationships", [])
    for want in expects.get("relations", []):
        if "links" in want:
            hub = find_part(graph, want["links"])
            ok = False; detail = f"{want['links']}: not a part"
            if hub:
                touched = set()
                for r in rels:
                    if r.get("from") == hub["id"]: touched.add(r.get("to"))
                    if r.get("to") == hub["id"]: touched.add(r.get("from"))
                needed = [find_part(graph, w) for w in want["with"]]
                ok = all(needed) and all(n["id"] in touched for n in needed)
                detail = f"{hub['id']} touches {sorted(touched)}; needs {[ (n or {}).get('id', w) for n, w in zip(needed, want['with'])]}"
            crit(f"relation_{words(want['links'])[0]}_links_" + "_".join(words(w)[0] for w in want["with"]), ok, detail)
        else:
            a = find_part(graph, want["from"]); b = find_part(graph, want["to"])
            forward = bool(a and b and any(r.get("from") == a["id"] and r.get("to") == b["id"] and r.get("type") == want["type"] for r in rels))
            reverse = bool(a and b and any(r.get("from") == b["id"] and r.get("to") == a["id"] and r.get("type") == want["type"] for r in rels))
            # attachment and adjacency have no direction; containment, sliding, driving and rotation do
            ok = forward or (reverse and want["type"] in SYMMETRIC_RELATIONS)
            crit(f"relation_{words(want['from'])[0]}_{want['type']}_{words(want['to'])[0]}", ok,
                 "present" if ok else ("present but inverted" if reverse else "absent"))

    # ---- a structural load path: from the part named, following "X supports Y" downwards, the named footing is reached
    for want in expects.get("load_path", []):
        start = find_part(graph, want["from"]); end = parts_matching(graph, want["to"])
        end_ids = {p["id"] for p in end}
        reached, seen, frontier = False, set(), [start["id"]] if start else []
        while frontier and not reached:
            cur = frontier.pop()
            if cur in seen: continue
            seen.add(cur)
            for r in rels:
                if r.get("type") == "supports" and r.get("to") == cur:
                    if r.get("from") in end_ids: reached = True; break
                    frontier.append(r.get("from"))
        crit(f"load_path_{words(want['from'])[0]}_reaches_{words(want['to'])[0]}", bool(start) and bool(end) and reached,
             ("no such part" if not start else "no such footing" if not end else f"supports chain from {start['id']} visits {sorted(seen)}; footing {sorted(end_ids)}"))

    # ---- one part connects two others (a staircase connects two floors): a relation of any kind to each, or it is parent to both
    for want in expects.get("connects", []):
        hub = find_part(graph, want["part"]); ends = [find_part(graph, w) for w in want["between"]]
        ok = bool(hub) and all(ends)
        if ok:
            for e in ends:
                touched = any((r.get("from") == hub["id"] and r.get("to") == e["id"]) or (r.get("to") == hub["id"] and r.get("from") == e["id"]) for r in rels)
                if not touched and e.get("parent") != hub["id"] and hub.get("parent") != e["id"]: ok = False
        crit(f"connects_{words(want['part'])[0]}_" + "_".join(words(w)[0] for w in want["between"]), ok,
             f"{(hub or {}).get('id', 'missing')} between {[ (e or {}).get('id', 'missing') for e in ends]}")

    # ---- required motions
    behaviours = graph.get("behaviours", [])
    for want in expects.get("motions", []):
        candidates = parts_matching(graph, want["part"])
        ok = any(b.get("part") == p["id"] and b.get("kind") == want["kind"] for p in candidates for b in behaviours)
        crit(f"motion_{words(want['part'])[0]}_{want['kind']}", ok,
             f"{[p['id'] for p in candidates]} have {[b.get('kind') for b in behaviours if b.get('part') in {p['id'] for p in candidates}]}")

    # ---- the cycle's stages, in order
    if expects.get("cycle"):
        stages = sorted((graph.get("cycle") or {}).get("stages", []), key=lambda s: s.get("at_fraction", 0.0))
        stage_words = [words(s.get("name", "")) for s in stages]
        # each wanted stage must appear, and after the one wanted before it
        ordered, pos = True, -1
        for want in expects["cycle"]:
            alts = [words(a) for a in want.split("|")]
            found = next((k for k, sw in enumerate(stage_words) if k > pos and any(all(w in sw for w in alt) for alt in alts)), None)
            if found is None: ordered = False; break
            pos = found
        crit("cycle_stages_present_in_order", ordered, " > ".join(s.get("name", "") for s in stages) or "no cycle")

    # ---- hierarchy: some part is mounted in or on another
    if expects.get("hierarchy"):
        parented = [p["id"] for p in parts if p.get("parent") in ids]
        crit("some_part_is_mounted_on_another", bool(parented), f"parented: {parented}")

    # ---- whatever NEXA cannot build stays declared as such
    if expects.get("unsupported_stay_unsupported"):
        if "capability_requirements" in graph:
            # v2 (N2): no model-authored operation may stand; every derived requirement is typed and versioned; whatever
            # the recorded selection left unsupported is declared as such on the understanding
            authored = [c for c in graph.get("required_capabilities", []) if c]
            ids = [r.get("id", "") for r in graph.get("capability_requirements", [])]
            untyped = [i for i in ids if not TYPED_CAPABILITY_ID.match(i)]
            selection = graph.get("capability_selection") or {}
            missing = set()
            for side in ("construction", "behaviour"):
                missing |= set((selection.get(side) or {}).get("missing_requirements", []))
            declared = set(graph.get("unsupported_requirements", []))
            ok = not authored and not untyped and missing <= declared
            crit("unsupported_construction_stays_unsupported", ok,
                 f"model-authored operations: {authored}; untyped requirement ids: {untyped}; selection left unsupported: {sorted(missing)}; declared: {sorted(declared)}")
        else:
            required = set(graph.get("required_capabilities", []))
            declared = set(graph.get("unsupported_capabilities", []))
            should = {c for c in required if c not in DEFAULT_CAPABILITIES}
            crit("unsupported_construction_stays_unsupported", should <= declared, f"(v1 file) required beyond NEXA: {sorted(should)}; declared unsupported: {sorted(declared)}")

    # ---- NEXA's own assessment agrees, and nothing was quietly dropped
    # Every pass must have landed: a dimension left NOT_CHECKED means the pass that would check it was lost, and a lost
    # pass is a failure of the answer, not an exemption. Behaviour is expected only where the case expects motion.
    completed = set(graph.get("completed", []))
    if "structure" in completed:                       # files saved before the structure pass was split into three
        completed |= {"hierarchy", "relationships", "dimensions"}
    needed = {"outline", "hierarchy", "relationships"} | ({"behaviour"} if expects.get("motions") or expects.get("cycle") else set())
    crit("every_pass_landed", needed <= completed, f"completed: {sorted(completed)}; needed: {sorted(needed)}")
    # The seven semantic dimensions must all be PASS with nothing dropped. The three informational ones are reported,
    # never required: capability_coverage is a fact about what NEXA can build today (judged by
    # unsupported_construction_stays_unsupported); external_knowledge_coverage needs a source; and
    # physical_system_completeness is exactly what THIS evaluator judges, by essential_parts_present and the relation
    # criteria - the validator must never award it to itself.
    a = graph.get("assessment")
    if not a:
        crit("semantic_dimensions_pass_without_degradation", False, "no assessment saved with this understanding")
    else:
        a = dict(a)
        if "knowledge_completeness" in a and "structural_self_consistency" not in a:   # files saved before the split of 2026-09-12
            a["structural_self_consistency"] = a["requested_content_coverage"] = a["knowledge_completeness"]
        not_pass = [d for d in SEMANTIC_DIMENSIONS if a.get(d) != "PASS"]
        crit("semantic_dimensions_pass_without_degradation", not not_pass and not a.get("degraded", False),
             ("not PASS: " + ", ".join(f"{d}={a.get(d)}" for d in not_pass) if not_pass else f"all {len(SEMANTIC_DIMENSIONS)} PASS")
             + ("; degraded" if a.get("degraded") else "") + "; informational: " + ", ".join(f"{d}={a.get(d, 'absent')}" for d in INFORMATIONAL_DIMENSIONS))

    # ---- latency
    if "seconds_to_outline" in graph:
        crit("outline_within_target", float(graph["seconds_to_outline"]) <= OUTLINE_TARGET_S, f"{graph['seconds_to_outline']:.0f} s against {OUTLINE_TARGET_S:.0f} s")

    return out


def load_case(case_id, prompts=PROMPTS):
    prompts = Path(prompts)
    cases = json.loads(prompts.read_text(encoding="utf-8"))["cases"]
    for c in cases:
        if c["id"] == case_id:
            return c
    raise SystemExit(f"no frozen case '{case_id}' in {prompts}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("understanding")
    ap.add_argument("--case", required=True)
    ap.add_argument("--prompts", default=str(PROMPTS), help="frozen prompt file holding the case (default: the v1 physical-decomposition file)")
    ap.add_argument("--out")
    args = ap.parse_args()
    graph = json.loads(Path(args.understanding).read_text(encoding="utf-8"))
    case = load_case(args.case, args.prompts)
    criteria = evaluate(graph, case["expects"])
    passed = sum(1 for c in criteria if c["pass"])
    report = {"schema": "nexa.outcome-evaluation.v1", "evaluator_version": EVALUATOR_VERSION, "case": case["id"], "prompt": case["prompt"], "understanding": str(args.understanding),
              "subject": graph.get("subject"), "part_names": [p.get("name") for p in graph.get("parts", [])],
              "criteria": criteria, "passed": passed, "total": len(criteria), "all_pass": passed == len(criteria)}
    for c in criteria:
        print(f"  {'PASS' if c['pass'] else 'FAIL'}  {c['name']:<58} {c['detail']}")
    print(f"{passed}/{len(criteria)} criteria pass for '{case['id']}'")
    if args.out:
        Path(args.out).write_text(json.dumps(report, indent=1), encoding="utf-8")
    return 0 if report["all_pass"] else 1


if __name__ == "__main__":
    sys.exit(main())
