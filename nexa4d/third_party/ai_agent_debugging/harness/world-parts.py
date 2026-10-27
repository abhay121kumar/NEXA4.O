# Agent harness (2026-10-23): print the built geometry of the entities whose name matches a word, from a world JSON
# written by `nexa build` or `nexa amend`: name, box size, local position, rotation and scale, with the parent chain.
#   python -I world-parts.py WORLD.json WORD [WORD ...]
import json
import sys

world = json.load(open(sys.argv[1], encoding="utf-8"))
words = [w.lower() for w in sys.argv[2:]]
ents = {e["id"]: e for e in world["entities"]}
comps = {c["id"]: c for c in world["components"]}


def prop(c, k):
    v = c.get("props", {}).get(k)
    return v.get("v") if isinstance(v, dict) else v


for e in world["entities"]:
    name = e.get("name", "")
    if not any(w in name.lower() for w in words):
        continue
    box = None
    for cid in e.get("components", []):
        c = comps.get(cid)
        if c and c.get("type") == "geometry":
            box = (prop(c, "primitive"), prop(c, "x"), prop(c, "y"), prop(c, "z"))
    loc = e.get("local", {})
    p, r, s = loc.get("position", {}), loc.get("rotation_deg", {}), loc.get("scale", {})
    chain, at = [], e.get("parent")
    while at in ents:
        chain.append(ents[at].get("name", "?"))
        at = ents[at].get("parent")
    print(f"{name:<22} box={box} pos=({p.get('x', 0):.2f},{p.get('y', 0):.2f},{p.get('z', 0):.2f}) "
          f"rot=({r.get('x', 0):.0f},{r.get('y', 0):.0f},{r.get('z', 0):.0f}) scale=({s.get('x', 1):.2f},{s.get('y', 1):.2f},{s.get('z', 1):.2f}) "
          f"in {' < '.join(chain[:4])}")
