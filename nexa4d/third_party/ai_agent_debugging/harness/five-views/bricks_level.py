# bricks_level.py - experiment E5: the masonry walls of a level made by level_from_world.py get real bricks as instances
# (ISM or HISM), a mortar body, and a lintel over every opening; the editor measures what the design needs to know.
# Runs under the editor's own Python in the throwaway project:
#
#   UnrealEditor-Cmd.exe <FiveViews.uproject> -run=pythonscript -script=bricks_level.py -unattended
#
#   NEXA_WORLD       the world JSON (which pieces are masonry: layer "wall", box, material plaster - the run's own
#                    segments, heads and sills; frames, panes and the door are not masonry)
#   NEXA_SOURCE      the level made by level_from_world.py, e.g. /Game/Maps/House495_r128_evening
#   NEXA_LEVEL       the level to save, e.g. /Game/Maps/House495_bricks_ism
#   NEXA_INSTANCING  ism | hism
#   NEXA_SHADOWS     1: the instances cast shadows; 0: they do not
#   NEXA_REPORT      the JSON report
#
# Brick: a modular common burnt clay brick, 190 x 90 x 90 mm, laid with 10 mm joints so that one brick with its joint
# is 200 x 100 x 100 mm (IS 1077:1992, Common Burnt Clay Building Bricks, the modular size; the edition in use is
# recorded in the results record, and the non-modular 230 x 110 x 70 mm size is the catalogue's other choice).
# Stretcher bond, courses offset by half a brick; a half brick (90 mm) closes a course where it fits. The wall's own box
# stays as the mortar body, recessed 10 mm behind the brick faces; the mortar volume is the box's volume less the
# bricks' volume, computed here from the same numbers, never read from the picture. A lintel is its own piece: a
# concrete beam 150 mm deep over each opening, bearing 150 mm into the masonry on each side (the convention of the
# design document; sized by nobody's calculation and said so), replacing the lowest 150 mm of the head's brickwork.
import json
import math
import os

import unreal

WORLD = os.environ.get('NEXA_WORLD', '')
SOURCE = os.environ.get('NEXA_SOURCE', '')
LEVEL = os.environ.get('NEXA_LEVEL', '')
INSTANCING = os.environ.get('NEXA_INSTANCING', 'ism').lower()
SHADOWS = os.environ.get('NEXA_SHADOWS', '1') == '1'
REPORT = os.environ.get('NEXA_REPORT', '')

CM = 100.0
BRICK = (0.19, 0.09, 0.09)       # length, width, height, m
MODULE = (0.20, 0.10, 0.10)      # with the 10 mm joint
JOINT = 0.01
HALF = 0.09
MORTAR_RECESS = 0.01
LINTEL_DEPTH = 0.15
LINTEL_BEARING = 0.15
BRICK_COLOUR = (0.63, 0.32, 0.18)
MORTAR_COLOUR = (0.72, 0.70, 0.66)
LINTEL_COLOUR = (0.62, 0.62, 0.60)


def log(m):
    unreal.log('FiveViews bricks: ' + m)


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


def masonry_ids(world):
    """The entity ids of the masonry boxes: layer wall, box, material plaster; heads apart (they get a lintel)."""
    entities = {e['id']: e for e in world.get('entities', [])}
    by_owner = {}
    for c in world.get('components', []):
        by_owner.setdefault(c.get('owner'), []).append(c)
    masonry, heads = {}, set()
    for eid, e in entities.items():
        cs = by_owner.get(eid, [])
        geoms = [c for c in cs if c.get('type') == 'geometry']
        dets = [c for c in cs if c.get('type') == 'detail']
        mats = [c for c in cs if c.get('type') == 'material']
        if not geoms or not dets or not mats:
            continue
        if str(prop(geoms[0]['props'], 'primitive', '')) != 'box':
            continue
        if str(prop(dets[0]['props'], 'layer', '')) != 'wall':
            continue
        if str(prop(mats[0]['props'], 'name', '')).lower() != 'plaster':
            continue
        masonry[eid] = e.get('name', '')
        if str(e.get('name', '')).startswith('head '):
            heads.add(eid)
    return masonry, heads


def load_level(path):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.load_level(path):
        raise RuntimeError('could not load ' + path)


def copy_then_load(source, path):
    """The copy first, saved, then loaded and edited; the source is never written (the textured level's lesson, 17:08)."""
    if not path or path == source:
        raise RuntimeError('NEXA_LEVEL must name a new level')
    for old in (path, path + '_BuiltData'):
        if unreal.EditorAssetLibrary.does_asset_exist(old):
            unreal.EditorAssetLibrary.delete_asset(old)
    if not unreal.EditorAssetLibrary.duplicate_asset(source, path):
        raise RuntimeError('could not duplicate ' + source + ' to ' + path)
    unreal.EditorAssetLibrary.save_asset(path)
    load_level(path)


def save_level_as(path):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.save_current_level():
        raise RuntimeError('could not save the level')
    log('saved {0}; on disk: {1}'.format(path, unreal.EditorAssetLibrary.does_asset_exist(path)))


def instance_for(colour, label):
    base_name = 'M_FiveViewsSurface'
    base = unreal.load_object(None, '/Game/Materials/{0}.{0}'.format(base_name))
    if base is None:
        raise RuntimeError('the surface material of level_from_world.py is missing')
    name = 'MI_{0}'.format(label)
    full = '/Game/Materials/' + name
    mi = unreal.load_object(None, full + '.' + name)
    if mi is None:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        mi = tools.create_asset(name, '/Game/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        lib = unreal.MaterialEditingLibrary
        lib.set_material_instance_parent(mi, base)
        lib.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
        lib.update_material_instance(mi)
        unreal.EditorAssetLibrary.save_asset(full)
    return mi


def cube():
    return unreal.load_object(None, '/Engine/BasicShapes/Cube.Cube')


def brick_transforms(size):
    """The bricks that fill a box of size (L, T, H) in its own frame (centre at the origin): stretcher bond, courses
    offset by half a brick, half bricks closing the ends, as many rows across the thickness as fit the module."""
    L, T, H = size
    nz = int(math.floor((H + JOINT) / MODULE[2] + 1e-9))
    ny = int(math.floor((T + JOINT) / MODULE[1] + 1e-9))
    if nz <= 0 or ny <= 0 or L < HALF:
        return [], 0.0
    out = []
    volume = 0.0
    y0 = -(ny * MODULE[1] - JOINT) / 2.0 + BRICK[1] / 2.0
    z0 = -(nz * MODULE[2] - JOINT) / 2.0 + BRICK[2] / 2.0
    for k in range(nz):
        z = z0 + k * MODULE[2]
        offset = 0.0 if k % 2 == 0 else MODULE[0] / 2.0
        x = -L / 2.0 + offset
        if offset > 0.0:
            # a half brick closes the start of an offset course
            out.append(((-L / 2.0 + HALF / 2.0, 0.0, z), (HALF, BRICK[1], BRICK[2])))
            volume += HALF * BRICK[1] * BRICK[2]
            x = -L / 2.0 + HALF + JOINT
        while x + BRICK[0] <= L / 2.0 + 1e-9:
            out.append(((x + BRICK[0] / 2.0, 0.0, z), BRICK))
            volume += BRICK[0] * BRICK[1] * BRICK[2]
            x += MODULE[0]
        rest = L / 2.0 - x
        if rest >= HALF:
            out.append(((x + HALF / 2.0, 0.0, z), (HALF, BRICK[1], BRICK[2])))
            volume += HALF * BRICK[1] * BRICK[2]
    rows = []
    for j in range(ny):
        y = y0 + j * MODULE[1]
        for (pos, dims) in out:
            rows.append(((pos[0], y, pos[2]), dims))
    return rows, volume * ny


def add_bricks(actor, size, mi, cls):
    comp = actor.add_component_by_class(cls, False, unreal.Transform(), False)
    comp.set_static_mesh(cube())
    comp.set_material(0, mi)
    comp.set_editor_property('mobility', unreal.ComponentMobility.STATIC)
    comp.set_editor_property('cast_shadow', SHADOWS)
    comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)   # the wall's own box keeps the collision
    bricks, volume = brick_transforms(size)
    transforms = []
    for (pos, dims) in bricks:
        t = unreal.Transform(unreal.Vector(pos[0] * CM, pos[1] * CM, pos[2] * CM), unreal.Rotator(0, 0, 0), unreal.Vector(dims[0], dims[1], dims[2]))
        transforms.append(t)
    comp.add_instances(transforms, False, False)
    return len(transforms), volume


def main():
    world = json.load(open(WORLD, 'r', encoding='utf-8-sig'))
    masonry, heads = masonry_ids(world)
    log('masonry boxes in the world: {0} (heads {1})'.format(len(masonry), len(heads)))
    copy_then_load(SOURCE, LEVEL)
    cls = unreal.HierarchicalInstancedStaticMeshComponent if INSTANCING == 'hism' else unreal.InstancedStaticMeshComponent
    brick_mi = instance_for(BRICK_COLOUR, 'brick')
    mortar_mi = instance_for(MORTAR_COLOUR, 'mortar')
    lintel_mi = instance_for(LINTEL_COLOUR, 'lintel')
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    by_id = {}
    for a in actors:
        tags = [str(t) for t in a.tags]
        if len(tags) >= 2 and tags[1] == 'piece':
            by_id[int(tags[0])] = a
    report = {'instancing': INSTANCING, 'shadows': SHADOWS, 'walls': [], 'bricks': 0, 'brick_volume_m3': 0.0, 'mortar_volume_m3': 0.0, 'lintels': 0}
    t_start = unreal.MathLibrary.now()
    for eid, name in sorted(masonry.items()):
        a = by_id.get(eid)
        if a is None:
            report['walls'].append({'id': eid, 'name': name, 'missing': True})
            continue
        s = a.get_actor_scale3d()
        size = (float(s.x), float(s.y), float(s.z))
        # the wall's box as laid out: its length is its x, its thickness its y (the planner's wall frame)
        L, T, H = size
        lintel_h = 0.0
        if eid in heads:
            lintel_h = min(LINTEL_DEPTH, H)
        # the mortar body: the box recessed 10 mm on both faces, and shortened by the lintel below a head
        a.set_actor_scale3d(unreal.Vector(L, max(T - 2 * MORTAR_RECESS, 0.01), H - lintel_h))
        if lintel_h > 0.0:
            loc = a.get_actor_location()
            a.set_actor_location(unreal.Vector(loc.x, loc.y, loc.z + lintel_h * CM / 2.0), False, False)
        a.static_mesh_component.set_material(0, mortar_mi)
        count, bvol = add_bricks(a, (L, T, H - lintel_h), brick_mi, cls)
        box_vol = L * T * (H - lintel_h)
        mortar = box_vol - bvol
        report['bricks'] += count
        report['brick_volume_m3'] += bvol
        report['mortar_volume_m3'] += mortar
        rec = {'id': eid, 'name': name, 'size_m': [round(L, 3), round(T, 3), round(H, 3)], 'bricks': count, 'brick_volume_m3': round(bvol, 4), 'mortar_volume_m3': round(mortar, 4)}
        if lintel_h > 0.0:
            # the lintel: a separate Static piece under the head, bearing 150 mm into the masonry each side
            loc = a.get_actor_location()
            rot = a.get_actor_rotation()
            fwd = unreal.MathLibrary.get_forward_vector(rot)   # the wall's x: along its length
            centre = unreal.Vector(loc.x, loc.y, loc.z - (H - lintel_h) * CM / 2.0 - lintel_h * CM / 2.0)
            lintel = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.StaticMeshActor, centre, rot)
            lintel.set_actor_scale3d(unreal.Vector(L + 2 * LINTEL_BEARING, T, lintel_h))
            lintel.set_actor_label('{0}-lintel'.format(eid))
            lintel.tags = [unreal.Name(str(eid)), unreal.Name('lintel')]
            c = lintel.static_mesh_component
            c.set_editor_property('mobility', unreal.ComponentMobility.STATIC)
            c.set_static_mesh(cube())
            c.set_material(0, lintel_mi)
            report['lintels'] += 1
            rec['lintel_m'] = [round(L + 2 * LINTEL_BEARING, 3), round(T, 3), round(lintel_h, 3)]
        report['walls'].append(rec)
    report['seconds_to_lay'] = unreal.MathLibrary.get_total_seconds(unreal.MathLibrary.subtract_date_time_date_time(unreal.MathLibrary.now(), t_start))
    # ---- the design's checks, in the editor's world: a trace at the wall still finds the wall actor (selection by
    #      actor), a trace through a window opening finds the pane or nothing, never the wall
    checks = {}
    world_ctx = unreal.EditorLevelLibrary.get_editor_world()
    first = None
    for eid, name in sorted(masonry.items()):
        if str(name).startswith('segment ') and eid in by_id:
            first = by_id[eid]
            break
    if first is not None:
        loc = first.get_actor_location()
        rot = first.get_actor_rotation()
        right = unreal.MathLibrary.get_right_vector(rot)   # the wall's y: through its thickness
        start = loc - right * 300.0
        end = loc + right * 300.0
        hit = unreal.SystemLibrary.line_trace_single(world_ctx, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True, unreal.LinearColor.RED, unreal.LinearColor.GREEN, 0.0)
        hit_actor = hit.to_tuple()[9] if hit else None
        checks['trace_at_wall_hits'] = hit_actor.get_actor_label() if hit_actor else None
        checks['trace_at_wall_is_the_wall'] = bool(hit_actor is not None and hit_actor == first)
    # a window pane: tagged piece whose label holds 'window'
    pane = None
    for a in actors:
        if 'window' in a.get_actor_label().lower() and 'frame' not in a.get_actor_label().lower():
            pane = a
            break
    if pane is not None:
        loc = pane.get_actor_location()
        rot = pane.get_actor_rotation()
        right = unreal.MathLibrary.get_right_vector(rot)
        hit = unreal.SystemLibrary.line_trace_single(world_ctx, loc - right * 300.0, loc + right * 300.0, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [pane], unreal.DrawDebugTrace.NONE, True, unreal.LinearColor.RED, unreal.LinearColor.GREEN, 0.0)
        hit_actor = hit.to_tuple()[9] if hit else None
        checks['trace_through_opening_ignoring_pane_hits'] = hit_actor.get_actor_label() if hit_actor else None
    report['checks'] = checks
    # ---- one wall laid again alone, timed (the design regenerates one wall's record and instances only)
    if first is not None:
        t0 = unreal.MathLibrary.now()
        for c in first.get_components_by_class(cls):
            c.clear_instances()
            s = first.get_actor_scale3d()
            n, _ = (0, 0.0)
            bricks, _ = brick_transforms((float(s.x), float(s.y) + 2 * MORTAR_RECESS, float(s.z)))
            c.add_instances([unreal.Transform(unreal.Vector(p[0] * CM, p[1] * CM, p[2] * CM), unreal.Rotator(0, 0, 0), unreal.Vector(d[0], d[1], d[2])) for (p, d) in bricks], False, False)
            n = len(bricks)
        report['one_wall_relaid'] = {'actor': first.get_actor_label(), 'bricks': n, 'seconds': unreal.MathLibrary.get_total_seconds(unreal.MathLibrary.subtract_date_time_date_time(unreal.MathLibrary.now(), t0))}
    save_level_as(LEVEL)
    log('bricks {0}, brick volume {1:.3f} m3, mortar {2:.3f} m3, lintels {3}, laid in {4:.1f} s'.format(report['bricks'], report['brick_volume_m3'], report['mortar_volume_m3'], report['lintels'], report['seconds_to_lay']))
    if REPORT:
        with open(REPORT, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=1)


main()
