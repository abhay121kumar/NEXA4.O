# world-layers.py - what a saved NEXA world holds, by layer: piece counts, primitives, sizes and the wall boxes that the
# brick experiment (E5) would fill. Read-only. Run with the project's own Python:
#   .tools\python-embed\python.exe -I world-layers.py <world.json>
import json
import sys

sys.stdout.reconfigure(encoding='utf-8')


def prop(props, key, default=None):
    p = props.get(key)
    if not isinstance(p, dict) or 'v' not in p:
        return default
    t, v = p.get('t'), p.get('v')
    if t == 'quantity' and isinstance(v, dict):
        return float(v.get('value', 0.0))
    if t in ('double', 'int'):
        return float(v)
    return v


def main(path):
    with open(path, 'r', encoding='utf-8') as f:
        world = json.load(f)
    entities = {e['id']: e for e in world.get('entities', [])}
    by_owner = {}
    for c in world.get('components', []):
        by_owner.setdefault(c.get('owner'), []).append(c)
    layers = {}
    walls = []
    for eid, e in sorted(entities.items()):
        cs = by_owner.get(eid, [])
        geoms = [c for c in cs if c.get('type') == 'geometry']
        if not geoms:
            continue
        g = geoms[0]['props']
        prim = str(prop(g, 'primitive', ''))
        dets = [c for c in cs if c.get('type') == 'detail']
        layer = str(prop(dets[0]['props'], 'layer', '')) if dets else ''
        mats = [c for c in cs if c.get('type') == 'material']
        mat = str(prop(mats[0]['props'], 'name', '')) if mats else ''
        rec = layers.setdefault(layer or '(none)', {'count': 0, 'prims': {}, 'materials': {}, 'box_volume_m3': 0.0})
        rec['count'] += 1
        rec['prims'][prim] = rec['prims'].get(prim, 0) + 1
        rec['materials'][mat] = rec['materials'].get(mat, 0) + 1
        if prim == 'box':
            x, y, z = prop(g, 'x', 0.0), prop(g, 'y', 0.0), prop(g, 'z', 0.0)
            rec['box_volume_m3'] += x * y * z
            if layer == 'wall':
                walls.append((eid, e.get('name'), round(x, 3), round(y, 3), round(z, 3), mat))
    print('pieces with geometry: {0}'.format(sum(r['count'] for r in layers.values())))
    for layer, r in sorted(layers.items()):
        print('layer {0:10s} count {1:4d} box volume {2:8.3f} m3 prims {3} materials {4}'.format(layer, r['count'], r['box_volume_m3'], r['prims'], r['materials']))
    print('wall boxes: {0}'.format(len(walls)))
    face = 0.0
    for w in walls:
        eid, name, x, y, z, mat = w
        thin = min(x, y)
        length = max(x, y)
        face += length * z
        print('  {0:4d} {1:40s} {2:6.3f} x {3:6.3f} x {4:6.3f} m  {5}'.format(eid, str(name)[:40], x, y, z, mat))
    print('wall face area (length x height, one side): {0:.1f} m2'.format(face))


if __name__ == '__main__':
    main(sys.argv[1])
