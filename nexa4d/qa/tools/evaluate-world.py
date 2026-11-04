"""WP6: judge a BUILT world against the understanding it was built from.

The outcome evaluator judges what the model said. This judges what NEXA made of it - the saved world file - so a
coarse envelope cannot pass on names alone. Criteria, each PASS/FAIL with a reason:

  every_part_has_an_entity          each graph part is an entity of category understood.part (name match)
  every_entity_traces_to_a_part     every understood.part entity names a graph part; pieces hang under a part, or (v2.1)
                                    are NEXA's assumptions or their pieces whose origin names a graph part
  storeys_stand_at_different_heights levels (parts with role level) are entities whose world heights differ, and any
                                    'above' relation between two levels holds in the world (from higher than to)
  openings_are_hosted_by_walls      each opening part's entity descends from the entity of the part it opens through
                                    (or of a part something opens through), never floats under the root
  structure_reaches_the_ground      the lowest storey's slab is not the lowest thing: a foundation entity lies under it
                                    when the understanding names one; otherwise NOT_APPLICABLE
  nothing_is_flat                   the world's height span is at least two metres and the plan span at least two metres
  constructed_not_placeholder       pieces exist (understood.piece), i.e. the envelope path built it - reported, not required
  every_entity_has_an_origin        v3 worlds (N3): every entity carries an origin component; NOT_APPLICABLE on a v2 world
  every_piece_and_assumption_names_a_semantic_part   v3: a generated piece, assumption or default names a semantic entity that exists
  assumptions_are_distinguishable_by_origin_not_by_name   v3: what is assumed carries origin provider_assumption with an assumption id
  a_second_sentence_can_change_it   optional: pass --modified <world.json> to check exactly one geometry component differs

Versioned: v2-2026-09-13 (checkpoint N3) added the three origin criteria; earlier criteria are unchanged. v2.1-2026-10-31
(finding A2): an assumed piece hung on the thing itself traces to the part its origin names.

    python qa/tools/evaluate-world.py <understanding.json> <world.json> [--modified <world2.json>] [--out result.json]
"""

import argparse, json, sys
from pathlib import Path

EVALUATOR_VERSION = "v2.1-2026-10-31"
SEMANTIC_ORIGIN_KINDS = {"user_stated", "retrieved_claim", "model_hypothesis", "validated_derivation"}
REALISING_ORIGIN_KINDS = {"generated_piece", "provider_assumption", "provider_default"}


def typed(v):
    """World property values are typed: {"t": "double", "v": 1.5} or {"t": "quantity", "v": {"value": 1.5, "unit": "m"}}."""
    if isinstance(v, dict) and "t" in v and "v" in v:
        inner = v["v"]
        if isinstance(inner, dict) and "value" in inner: return inner["value"]
        return inner
    return v


def words(text):
    import re
    return re.findall(r"[a-z0-9]+", (text or "").lower().replace("_", " "))


def same_name(a, b):
    wa, wb = words(a), words(b)
    if not wa or not wb: return False
    norm = lambda w: w[:-1] if w.endswith("s") and len(w) > 3 else w
    return [norm(w) for w in wa] == [norm(w) for w in wb]


class WorldView:
    def __init__(self, w):
        ents = w.get("entities", [])
        self.entities = {e["id"]: e for e in ents} if isinstance(ents, list) else {int(k): v for k, v in ents.items()}
        self.components = w.get("components", [])
        self.by_owner = {}
        for c in self.components: self.by_owner.setdefault(c.get("owner"), []).append(c)

    def world_z(self, eid):
        z, guard = 0.0, 0
        while eid in self.entities and guard < 64:
            e = self.entities[eid]; z += float(e.get("local", {}).get("position", {}).get("z", 0.0)); eid = e.get("parent"); guard += 1
        return z

    def world_xy(self, eid):
        x = y = 0.0; guard = 0
        while eid in self.entities and guard < 64:
            e = self.entities[eid]; p = e.get("local", {}).get("position", {}); x += float(p.get("x", 0.0)); y += float(p.get("y", 0.0)); eid = e.get("parent"); guard += 1
        return x, y

    def descends_from(self, eid, ancestor):
        guard = 0
        while eid in self.entities and guard < 64:
            if self.entities[eid].get("parent") == ancestor: return True
            eid = self.entities[eid].get("parent"); guard += 1
        return False

    def parts(self): return [e for e in self.entities.values() if e.get("category") == "understood.part"]
    def pieces(self): return [e for e in self.entities.values() if e.get("category") == "understood.piece"]
    def geometry_of(self, eid): return [c for c in self.by_owner.get(eid, []) if c.get("type") == "geometry"]
    def extent_z(self, eid):
        for g in self.geometry_of(eid):
            p = g.get("props", {})
            if typed(p.get("primitive")) == "box": return float(typed(p.get("z", 0.0)) or 0.0)
            if typed(p.get("primitive")) == "cylinder": return float(typed(p.get("height", 0.0)) or 0.0)
        return 0.0


def evaluate(understanding, world, modified=None):
    g, W = understanding, WorldView(world)
    out = []
    def crit(name, ok, detail): out.append({"name": name, "pass": None if ok is None else bool(ok), "detail": detail})
    parts = g.get("parts", [])
    entity_of = {}
    for p in parts:
        for e in W.parts():
            if same_name(e.get("name"), p.get("name")) or same_name(e.get("name"), p.get("id")): entity_of[p["id"]] = e["id"]; break
    missing = [p["id"] for p in parts if p["id"] not in entity_of]
    crit("every_part_has_an_entity", not missing, "missing: " + ", ".join(missing) if missing else f"all {len(parts)} parts have an entity")
    stray = [e["name"] for e in W.parts() if not any(same_name(e.get("name"), p.get("name")) or same_name(e.get("name"), p.get("id")) or same_name(" ".join(words(e.get("name"))[:-1]), p.get("name")) for p in parts)]
    # v2.1 (2026-10-31, finding A2 of the owner's checkpoint A): what NEXA assumed inside a home - the water, the drains and
    # the wiring - hangs on the thing itself, not under a part (the services planner, 2026-10-27), and every one of those
    # pieces names in its origin the part it was made for. Such a piece traces to that part through its origin; a piece with
    # no part above it and no origin naming a part still fails. Until this, every world of cli-conversation failed here.
    part_ids = {p.get("id") for p in parts}
    traced_by_origin = set()
    if world.get("format") == "nexa-world-v3":
        for c in W.components:
            if c.get("type") != "origin": continue
            o = {k: typed(v) for k, v in c.get("props", {}).items()}
            if o.get("origin_kind") in REALISING_ORIGIN_KINDS and o.get("semantic_entity_id") in part_ids: traced_by_origin.add(c.get("owner"))
    orphan_pieces = [e["name"] for e in W.pieces() if not any(W.descends_from(e["id"], pid) for pid in entity_of.values()) and e["id"] not in traced_by_origin]
    crit("every_entity_traces_to_a_part", not stray and not orphan_pieces, ("stray parts: " + ", ".join(stray) if stray else "") + ("; pieces under no part: " + ", ".join(orphan_pieces) if orphan_pieces else "") or "every entity traces to a graph part")

    levels = [p for p in parts if p.get("role") == "level"]
    if len(levels) >= 2:
        zs = {p["id"]: W.world_z(entity_of[p["id"]]) for p in levels if p["id"] in entity_of}
        distinct = len({round(z, 2) for z in zs.values()}) == len(zs) and len(zs) == len(levels)
        ordered = True
        for r in g.get("relationships", []):
            if r.get("type") == "above" and r.get("from") in zs and r.get("to") in zs and not zs[r["from"]] > zs[r["to"]] + 1.0: ordered = False
        crit("storeys_stand_at_different_heights", distinct and ordered, "heights: " + ", ".join(f"{k}={v:.2f} m" for k, v in zs.items()) + ("" if ordered else "; an 'above' relation is not honoured"))
    else:
        crit("storeys_stand_at_different_heights", None, f"{len(levels)} level(s) in the understanding; needs two")

    openings = [p for p in parts if p.get("role") == "opening"]
    hosts = {r.get("to") for r in g.get("relationships", []) if r.get("type") == "opens_through"}
    if openings:
        bad = []
        for o in openings:
            eid = entity_of.get(o["id"])
            wanted = [r.get("to") for r in g.get("relationships", []) if r.get("type") == "opens_through" and r.get("from") == o["id"]] or list(hosts)
            hosted = eid is not None and any(W.descends_from(eid, entity_of[h]) for h in wanted if h in entity_of)
            if not hosted: bad.append(o["id"])
        crit("openings_are_hosted_by_walls", not bad, "not under their wall: " + ", ".join(bad) if bad else f"all {len(openings)} opening parts hang under a wall part")
    else:
        crit("openings_are_hosted_by_walls", None, "no opening parts in the understanding")

    if levels:
        lowest = min((W.world_z(entity_of[p["id"]]) for p in levels if p["id"] in entity_of), default=None)
        foundations = [p for p in parts if p.get("role") == "structural_element" and any(r.get("type") == "supports" and r.get("from") == p["id"] and r.get("to") in {l["id"] for l in levels} for r in g.get("relationships", []))
                       and not any(r.get("type") == "supports" and r.get("to") == p["id"] for r in g.get("relationships", []))]
        if foundations and lowest is not None:
            under = [p["id"] for p in foundations if p["id"] in entity_of and W.world_z(entity_of[p["id"]]) < lowest]
            crit("structure_reaches_the_ground", bool(under), (", ".join(under) + " lies under the lowest storey") if under else "the foundation part is not below the lowest storey")
        else:
            crit("structure_reaches_the_ground", None, "the understanding names no foundation at the bottom of a supports chain")
    else:
        crit("structure_reaches_the_ground", None, "no levels")

    # spans from geometry extents around each entity's world position (a single 8 m slab at the origin spans 8 m, not 0)
    def extent_xy(eid):
        for g_ in W.geometry_of(eid):
            p = g_.get("props", {}); prim = typed(p.get("primitive"))
            if prim == "box": return float(typed(p.get("x", 0.0)) or 0.0), float(typed(p.get("y", 0.0)) or 0.0)
            if prim in ("cylinder", "sphere", "disc", "tube", "cone"): r = float(typed(p.get("radius", 0.0)) or 0.0); return 2 * r, 2 * r
        return 0.0, 0.0
    with_geometry = [e for e in W.entities if W.geometry_of(e)]
    zs_all = [W.world_z(e) + W.extent_z(e) / 2 for e in with_geometry] + [W.world_z(e) - W.extent_z(e) / 2 for e in with_geometry]
    xs = [W.world_xy(e)[0] + s * extent_xy(e)[0] / 2 for e in with_geometry for s in (-1, 1)]
    ys = [W.world_xy(e)[1] + s * extent_xy(e)[1] / 2 for e in with_geometry for s in (-1, 1)]
    span_z = (max(zs_all) - min(zs_all)) if zs_all else 0.0; span_xy = max((max(xs) - min(xs)) if xs else 0.0, (max(ys) - min(ys)) if ys else 0.0)
    crit("nothing_is_flat", span_z >= 2.0 and span_xy >= 2.0, f"height span {span_z:.1f} m, plan span {span_xy:.1f} m")
    crit("constructed_not_placeholder", None, f"{len(W.pieces())} construction pieces, {len(W.parts())} part entities (reported, not required)")

    # ---- origins (N3): only a v3 world records them
    if world.get("format") == "nexa-world-v3":
        origins = {c.get("owner"): {k: typed(v) for k, v in c.get("props", {}).items()} for c in W.components if c.get("type") == "origin"}
        without = [e for e in W.entities if e not in origins]
        crit("every_entity_has_an_origin", not without, ("entities without an origin: " + ", ".join(str(e) for e in without)) if without else f"all {len(W.entities)} entities carry an origin")
        semantic_ids = {o.get("semantic_entity_id") for o in origins.values() if o.get("origin_kind") in SEMANTIC_ORIGIN_KINDS}
        dangling = [eid for eid, o in origins.items() if o.get("origin_kind") in REALISING_ORIGIN_KINDS and o.get("semantic_entity_id") not in semantic_ids]
        crit("every_piece_and_assumption_names_a_semantic_part", not dangling, ("dangling: " + ", ".join(W.entities[e]["name"] for e in dangling if e in W.entities)) if dangling else "every generated piece and assumption points at a semantic part that exists")
        assumed_by_name = [e for e in W.entities.values() if "(assumed)" in e.get("name", "")]
        unmarked = [e["name"] for e in assumed_by_name if origins.get(e["id"], {}).get("origin_kind") != "provider_assumption" or not origins.get(e["id"], {}).get("assumption_id")]
        no_id = [eid for eid, o in origins.items() if o.get("origin_kind") == "provider_assumption" and not o.get("assumption_id")]
        n_assumed = sum(1 for o in origins.values() if o.get("origin_kind") == "provider_assumption")
        crit("assumptions_are_distinguishable_by_origin_not_by_name", not unmarked and not no_id, f"{n_assumed} assumed entities carry provider_assumption with an assumption id" if not unmarked and not no_id else f"named assumed but not marked: {unmarked}; assumptions without an id: {no_id}")
    else:
        for name in ("every_entity_has_an_origin", "every_piece_and_assumption_names_a_semantic_part", "assumptions_are_distinguishable_by_origin_not_by_name"):
            crit(name, None, f"world format {world.get('format')}: origins are recorded from nexa-world-v3 on")

    if modified is not None:
        M = WorldView(modified)
        def geom_map(V): return {c["owner"]: json.dumps({k: typed(v) for k, v in c.get("props", {}).items()}, sort_keys=True) for c in V.components if c.get("type") == "geometry"}
        a, b = geom_map(W), geom_map(M)
        changed = [k for k in a if k in b and a[k] != b[k]]; added = [k for k in b if k not in a]; removed = [k for k in a if k not in b]
        crit("a_second_sentence_changed_exactly_one_part", len(changed) == 1 and not added and not removed, f"changed {changed}, added {added}, removed {removed}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("understanding"); ap.add_argument("world"); ap.add_argument("--modified"); ap.add_argument("--out")
    a = ap.parse_args()
    g = json.loads(Path(a.understanding).read_text(encoding="utf-8")); w = json.loads(Path(a.world).read_text(encoding="utf-8"))
    m = json.loads(Path(a.modified).read_text(encoding="utf-8")) if a.modified else None
    crits = evaluate(g, w, m)
    for c in crits: print(f"{'PASS' if c['pass'] else 'N/A ' if c['pass'] is None else 'FAIL'} {c['name']}: {c['detail']}")
    applicable = [c for c in crits if c["pass"] is not None]
    print(f"{sum(1 for c in applicable if c['pass'])}/{len(applicable)} applicable criteria pass")
    if a.out: Path(a.out).write_text(json.dumps({"evaluator_version": EVALUATOR_VERSION, "understanding": a.understanding, "world": a.world, "criteria": crits}, indent=1), encoding="utf-8")
    return 0 if all(c["pass"] for c in applicable) else 1


if __name__ == "__main__":
    sys.exit(main())
