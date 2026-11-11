# textured_level.py - experiment E3: the house level of level_from_world.py with the catalogue's materials on its
# pieces, by the world's own material names and layers, saved as a new level. Runs under the editor's Python:
#
#   NEXA_WORLD    the world JSON (which material and layer each piece has)
#   NEXA_SOURCE   the source level, e.g. /Game/Maps/House495_r128_evening
#   NEXA_LEVEL    the level to write, e.g. /Game/Maps/House495_textured
#   NEXA_REPORT   JSON report: which catalogue entry went on how many pieces
#
# The assignment is the experiment's, written here so it can be read: it is what the Shell and Finished views would
# show for these layers (outer wall segments as brick, heads and sills plastered, partitions painted, the roof tiled,
# slabs concrete, room floors tile or wood, fittings metal or wood, the ground grass). Pieces whose material has no
# catalogue entry (white, plastic, cloth, linen, skin, lamp, water, waste, cable, plain, walnut, teak) keep their
# flat colour.
import json
import os

import unreal

WORLD = os.environ.get('NEXA_WORLD', '')
SOURCE = os.environ.get('NEXA_SOURCE', '')
LEVEL = os.environ.get('NEXA_LEVEL', '')
REPORT = os.environ.get('NEXA_REPORT', '')
PKG = '/Game/Catalogue'
PREFIX = 'MI_flat_' if os.environ.get('NEXA_FLAT', '0') == '1' else 'MI_cat_'   # the flat control of E3, or the world-aligned catalogue


def log(m):
    unreal.log('FiveViews textured: ' + m)


def prop(props, key, default=None):
    p = props.get(key)
    if not isinstance(p, dict) or 'v' not in p:
        return default
    return p.get('v')


def entry_for(layer, material, name):
    material = (material or '').lower()
    name = (name or '').lower()
    if layer == 'wall' and material == 'plaster':
        return 'brick' if name.startswith('segment') else 'cement_plaster'
    if layer == 'partition' and material == 'plaster':
        return 'interior_paint'
    if layer == 'roof':
        return 'roof_tile'
    if material == 'concrete':
        return 'concrete'
    if material == 'ceramic':
        return 'floor_tile'
    if material in ('oak', 'wood'):
        return 'wood'
    if material == 'stone':
        return 'stone'
    if material in ('steel', 'metal'):
        return 'metal'
    if material == 'tile':
        return 'roof_tile'
    return None


def main():
    world = json.load(open(WORLD, 'r', encoding='utf-8-sig'))
    entities = {e['id']: e for e in world.get('entities', [])}
    by_owner = {}
    for c in world.get('components', []):
        by_owner.setdefault(c.get('owner'), []).append(c)
    info = {}
    for eid, e in entities.items():
        cs = by_owner.get(eid, [])
        mats = [c for c in cs if c.get('type') == 'material']
        dets = [c for c in cs if c.get('type') == 'detail']
        info[eid] = (str(prop(dets[0]['props'], 'layer', '')) if dets else '', str(prop(mats[0]['props'], 'name', '')) if mats else '', e.get('name', ''))
    # the copy first, then the copy is edited and saved; the source is never written (17:08: the first version saved the
    # source with the textures on it and left the copy unsaved, so the copy "did not exist on disk" in game mode)
    if not LEVEL or LEVEL == SOURCE:
        raise RuntimeError('NEXA_LEVEL must name a new level')
    for old in (LEVEL, LEVEL + '_BuiltData'):
        if unreal.EditorAssetLibrary.does_asset_exist(old):
            unreal.EditorAssetLibrary.delete_asset(old)
    if not unreal.EditorAssetLibrary.duplicate_asset(SOURCE, LEVEL):
        raise RuntimeError('could not duplicate ' + SOURCE + ' to ' + LEVEL)
    unreal.EditorAssetLibrary.save_asset(LEVEL)
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.load_level(LEVEL):
        raise RuntimeError('could not load the copy ' + LEVEL)
    counts = {}
    missing = set()
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        tags = [str(t) for t in a.tags]
        if len(tags) < 2:
            continue
        entry = None
        if tags[1] == 'ground':
            entry = 'grass'
        elif tags[1] == 'piece' and int(tags[0]) in info:
            layer, material, name = info[int(tags[0])]
            entry = entry_for(layer, material, name)
        if not entry:
            continue
        iname = PREFIX + entry
        mi = unreal.load_object(None, '{0}/{1}.{1}'.format(PKG, iname))
        if mi is None:
            missing.add(iname)
            continue
        comp = a.static_mesh_component
        comp.set_material(0, mi)
        counts[entry] = counts.get(entry, 0) + 1
    if not les.save_current_level():
        raise RuntimeError('could not save the copy')
    log('saved {0}; on disk: {1}'.format(LEVEL, unreal.EditorAssetLibrary.does_asset_exist(LEVEL)))
    log('assigned: {0}; missing instances: {1}'.format(counts, sorted(missing)))
    if REPORT:
        with open(REPORT, 'w', encoding='utf-8') as f:
            json.dump({'source': SOURCE, 'level': LEVEL, 'assigned': counts, 'missing': sorted(missing)}, f, indent=1)


main()
