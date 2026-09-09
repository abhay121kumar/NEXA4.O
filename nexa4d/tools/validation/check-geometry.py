# Does a made thing hold together as a physical object? Reads a world file and checks, in numbers, what a picture
# only suggests: the legs reach the floor, they meet the underside of the seat, the foot ring passes through them.
# Usage: python tools/validation/check-geometry.py <world.json>

import json, math, sys

w = json.load(open(sys.argv[1]))
ents = {e['id']: e for e in w['entities']}
comps = {c['id']: c for c in w.get('components', [])}

def q(props, key):
    v = props.get(key)
    if v is None: return None
    if isinstance(v, dict):
        if v.get('t') == 'quantity': return v['v']['value']
        if v.get('t') in ('number', 'double', 'int'): return v['v']
        return v['v']
    return v

def geom(e):
    for cid in e.get('components', []):
        c = comps.get(cid)
        if c and c['type'] == 'geometry': return c['props']
    return {}

def place(e):
    t = e.get('local', e.get('transform', {}))
    p = t.get('position', {})
    r = t.get('rotation_deg', {})
    return (p.get('x', 0.0), p.get('y', 0.0), p.get('z', 0.0)), (r.get('x', 0.0), r.get('y', 0.0), r.get('z', 0.0))

by_name = {e['name']: e for e in w['entities']}
seat = by_name['seat']
sg = geom(seat)
(sx, sy, sz), _ = place(seat)
seat_thick = q(sg, 'height') or q(sg, 'z')
seat_r = q(sg, 'radius') or (q(sg, 'x') / 2 if q(sg, 'x') else None)
print(f'seat: centre z={sz:.4f} thickness={seat_thick:.4f} top={sz + seat_thick/2:.4f} radius={seat_r:.4f}')

ring = by_name.get('foot ring')
if ring:
    rg = geom(ring)
    (rx, ry, rz), _ = place(ring)
    print(f'foot ring: z={rz:.4f} major_radius={q(rg,"major_radius"):.4f} minor={q(rg,"minor_radius"):.4f}')

worst_floor = worst_seat = worst_ring = 0.0
for name, e in sorted(by_name.items()):
    if not name.startswith('leg'): continue
    g = geom(e)
    (x, y, z), (rxd, ryd, rzd) = place(e)
    L = q(g, 'height')
    # the leg's own axis is z; the world rotation is qz*qy*qx, applied to a half-length along z
    ax, ay, az = math.radians(rxd), math.radians(ryd), math.radians(rzd)
    def rot(v):
        vx, vy, vz = v
        vy, vz = vy*math.cos(ax) - vz*math.sin(ax), vy*math.sin(ax) + vz*math.cos(ax)
        vx, vz = vx*math.cos(ay) + vz*math.sin(ay), -vx*math.sin(ay) + vz*math.cos(ay)
        vx, vy = vx*math.cos(az) - vy*math.sin(az), vx*math.sin(az) + vy*math.cos(az)
        return vx, vy, vz
    hx, hy, hz = rot((0, 0, L/2))
    top = (x + hx, y + hy, z + hz)
    bot = (x - hx, y - hy, z - hz)
    if top[2] < bot[2]: top, bot = bot, top
    floor_gap = bot[2]
    seat_gap = (sz - seat_thick/2) - top[2]
    print(f'{name}: length={L:.4f} foot=({bot[0]:+.4f},{bot[1]:+.4f},{bot[2]:+.4f}) top=({top[0]:+.4f},{top[1]:+.4f},{top[2]:+.4f})'
          f' foot_above_floor={floor_gap:+.4f} gap_to_seat_underside={seat_gap:+.4f}')
    worst_floor = max(worst_floor, abs(floor_gap)); worst_seat = max(worst_seat, abs(seat_gap))
    if ring:
        # where is the leg's axis at the ring's height, and how far is that from the ring's circle?
        t = (rz - bot[2]) / (top[2] - bot[2])
        lx = bot[0] + t * (top[0] - bot[0]); ly = bot[1] + t * (top[1] - bot[1])
        d = math.hypot(lx, ly)
        print(f'      at ring height the leg centre is {d:.4f} from the middle; the ring is at {q(rg,"major_radius"):.4f}'
              f' -> off by {d - q(rg,"major_radius"):+.4f} m')
        worst_ring = max(worst_ring, abs(d - q(rg, 'major_radius')))
print(f'\nworst foot above/below the floor: {worst_floor:.4f} m')
print(f'worst gap between a leg top and the seat underside: {worst_seat:.4f} m')
if ring: print(f'worst distance between the ring and a leg centre: {worst_ring:.4f} m')
