# level_from_world.py - the exact NEXA world (a saved world JSON, as `nexa build` writes it) -> one saved Unreal level of
# Static pieces, for the five-views experiments (E1 CPU Lightmass, E4 SSAO and shadows, E6 offline stills, E7 lighting
# scenarios). Runs under the editor's own Python (PythonScriptPlugin) in the throwaway project:
#
#   UnrealEditor-Cmd.exe <FiveViews.uproject> -run=pythonscript -script=level_from_world.py -unattended
#
# with these environment variables (the script path must hold no space, so it is copied into the project's
# Content/Python folder and named bare; the arguments come through the environment):
#   NEXA_WORLD      the world JSON (the exact 495-entity house of the pictured run of 2026-11-05 03:05)
#   NEXA_FINISHES   backend/assets/knowledge/vocabulary/finishes-v1.json (the layer finishes the Studio paints with)
#   NEXA_LOOK       backend/assets/knowledge/vocabulary/look-v1.json (the sun of each time of day; the ground's colour)
#   NEXA_LEVEL      the level's package path, e.g. /Game/Maps/House495_r128
#   NEXA_LM_BASE    the lightmap resolution of a 2 m face (64, 128, 256); every piece scales from it by its longest side
#   NEXA_SUN        morning | afternoon | evening | night (the look file's preset for the Stationary baking sun)
#   NEXA_PILOT      1: one 4 m cube on the ground only (proves the pipeline before the house is used)
#   NEXA_REPORT     where to write the JSON report of what was placed
#
# Transforms are composed exactly as the kernel composes them (backend/libs/foundation/include/nexa/foundation/math.hpp,
# Transform::compose and Quat::fromEulerDeg: rotate about x, then y, then z, q = qz * qy * qx; World::worldTransform walks
# the parent chain root first), and the geometry offset is composed in as the render model does
# (frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaRenderModel.cpp, BaseItem). Metres become
# centimetres; the quaternion is handed over as it is (ToUnrealQuat). The engine's basic shapes are 1 m unit meshes, as
# the entity actor uses them. Colours are the world's own material colours with the Studio's layer finish applied as
# templates.hpp layerFinishOf applies it (the file's layer_finishes: unless, over). What is NOT reproduced is said in
# the report: the five fill lights (Movable in the Studio; they bake nothing), the Studio's per-material roughness and
# metal, torus pieces (a procedural mesh in the Studio), the trees and the road.
import json
import math
import os

import unreal

WORLD = os.environ.get('NEXA_WORLD', '')
FINISHES = os.environ.get('NEXA_FINISHES', '')
LOOK = os.environ.get('NEXA_LOOK', '')
LEVEL = os.environ.get('NEXA_LEVEL', '/Game/Maps/Pilot')
BASE = int(os.environ.get('NEXA_LM_BASE', '128'))
SUN = os.environ.get('NEXA_SUN', 'evening')
PILOT = os.environ.get('NEXA_PILOT', '0') == '1'
REPORT = os.environ.get('NEXA_REPORT', '')
AO = float(os.environ.get('NEXA_AO', '0'))   # E4: the ambient occlusion intensity of the exposure volume (the Studio's is 0)
# E7: the baking sun hidden at runtime (it still bakes its indirect light, the docs say; hidden, it adds no direct light),
# and a Movable sun beside it for the direct light, as the Studio's: a preset id, or "mid:<a>:<b>" for the direction
# half-way between two presets (the moment of a scenario switch), or "none"
BAKE_SUN_VISIBLE = os.environ.get('NEXA_BAKE_SUN_VISIBLE', '1') == '1'
MOVABLE_SUN = os.environ.get('NEXA_MOVABLE_SUN', 'none')
# E3: the catalogue's materials on the pieces at placement ("cat" the world-aligned master, "flat" the flat-UV control,
# "none" the world's own colours), by the world's layer and material name; made here, in one fresh level, after the
# duplicated levels of 17:12 to 17:28 came out dark for a reason not yet found
TEXTURES = os.environ.get('NEXA_TEXTURES', 'none').lower()
CATALOGUE_PKG = '/Game/Catalogue'


def catalogue_entry(layer, material, name):
    """Which catalogue entry a piece gets (the same assignment as textured_level.py): what the Shell and Finished views
    would show for these layers; None keeps the flat colour."""
    material = (material or '').lower()
    name = (name or '').lower()
    if layer == 'ground':
        return 'grass'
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


_catalogue_cache = {}


def catalogue_instance(entry):
    if entry in _catalogue_cache:
        return _catalogue_cache[entry]
    prefix = 'MI_flat_' if TEXTURES == 'flat' else 'MI_cat_'
    mi = unreal.load_object(None, '{0}/{1}{2}.{1}{2}'.format(CATALOGUE_PKG, prefix, entry))
    if mi is None:
        log('catalogue instance missing: ' + prefix + entry)
    _catalogue_cache[entry] = mi
    return mi

CM = 100.0
LUX_PER_STRENGTH_DEFAULT = 26.0


def log(m):
    unreal.log('FiveViews: ' + m)


# ---------------------------------------------------------------- the kernel's quaternion and transform, as written
def q_axis(axis, rad):
    n = math.sqrt(sum(a * a for a in axis))
    if n == 0.0:
        return (1.0, 0.0, 0.0, 0.0)
    axis = tuple(a / n for a in axis)
    s = math.sin(rad / 2.0)
    return (math.cos(rad / 2.0), axis[0] * s, axis[1] * s, axis[2] * s)


def q_mul(a, b):
    w1, x1, y1, z1 = a
    w2, x2, y2, z2 = b
    return (w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2,
            w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2,
            w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
            w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2)


def q_conj(q):
    return (q[0], -q[1], -q[2], -q[3])


def q_from_euler_deg(v):
    qx = q_axis((1, 0, 0), math.radians(v[0]))
    qy = q_axis((0, 1, 0), math.radians(v[1]))
    qz = q_axis((0, 0, 1), math.radians(v[2]))
    return q_mul(q_mul(qz, qy), qx)


def q_rotate(q, v):
    p = (0.0, v[0], v[1], v[2])
    r = q_mul(q_mul(q, p), q_conj(q))
    return (r[1], r[2], r[3])


def q_norm(q):
    n = math.sqrt(sum(c * c for c in q))
    if n == 0.0:
        return (1.0, 0.0, 0.0, 0.0)
    return tuple(c / n for c in q)


class T:
    def __init__(self, position=(0.0, 0.0, 0.0), rotation_deg=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0), quat=None):
        self.position = tuple(position)
        self.scale = tuple(scale)
        self.quat = quat if quat is not None else q_from_euler_deg(rotation_deg)

    def apply(self, p):
        h = (p[0] * self.scale[0], p[1] * self.scale[1], p[2] * self.scale[2])
        r = q_rotate(self.quat, h)
        return (self.position[0] + r[0], self.position[1] + r[1], self.position[2] + r[2])

    def compose(self, child):
        return T(self.apply(child.position), quat=q_mul(self.quat, child.quat),
                 scale=(self.scale[0] * child.scale[0], self.scale[1] * child.scale[1], self.scale[2] * child.scale[2]))


def vec3(d, default=(0.0, 0.0, 0.0)):
    if not isinstance(d, dict):
        return default
    return (float(d.get('x', default[0])), float(d.get('y', default[1])), float(d.get('z', default[2])))


def local_of(e):
    l = e.get('local', {})
    return T(vec3(l.get('position')), vec3(l.get('rotation_deg')), vec3(l.get('scale'), (1.0, 1.0, 1.0)))


# ---------------------------------------------------------------- the world file
def prop(props, key, default=None):
    """A property's value as the kernel stores it: {"t": type, "v": value}; a quantity's value is its number."""
    p = props.get(key)
    if not isinstance(p, dict) or 'v' not in p:
        return default
    t, v = p.get('t'), p.get('v')
    if t == 'quantity' and isinstance(v, dict):
        return float(v.get('value', default if default is not None else 0.0))
    if t in ('double', 'int'):
        return float(v)
    return v


def dim(props, key, default):
    v = prop(props, key, None)
    try:
        return float(v) if v is not None else default
    except (TypeError, ValueError):
        return default


def hex_colour(s, default=(0.5, 0.5, 0.5)):
    try:
        s = s.lstrip('#')
        return (int(s[0:2], 16) / 255.0, int(s[2:4], 16) / 255.0, int(s[4:6], 16) / 255.0)
    except Exception:
        return default


def load_json(path):
    with open(path, 'r', encoding='utf-8-sig') as f:   # -sig: a file PowerShell wrote carries a byte-order mark
        return json.load(f)


def layer_finishes():
    """templates.hpp layerFinishOf, from the file's layer_finishes: {layer: (colour, unless[], over[])}."""
    out = {}
    if not FINISHES or not os.path.exists(FINISHES):
        return out
    doc = load_json(FINISHES)
    for layer, f in (doc.get('layer_finishes') or {}).items():
        if isinstance(f, dict) and isinstance(f.get('colour'), list) and len(f['colour']) == 3:
            out[layer] = (tuple(float(c) for c in f['colour']), list(f.get('unless') or []), list(f.get('over') or []))
    return out


def finish_for(finishes, layer, material):
    f = finishes.get(layer)
    if not f:
        return None
    colour, unless, over = f
    if material in unless:
        return None
    if over and material not in over:
        return None
    return colour


# ---------------------------------------------------------------- the editor
def actor_subsystem():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def spawn(cls, location=unreal.Vector(0, 0, 0), rotation=unreal.Rotator(0, 0, 0)):
    return actor_subsystem().spawn_actor_from_class(cls, location, rotation)


def new_level(path):
    """A fresh level at `path`; one already there (and its built lighting data) is deleted first, because the editor
    refuses to create over an existing asset (the second pilot run, 15:45: "An asset already exists at this location")."""
    for old in (path, path + '_BuiltData'):
        if unreal.EditorAssetLibrary.does_asset_exist(old):
            if unreal.EditorAssetLibrary.delete_asset(old):
                log('deleted the earlier ' + old)
            else:
                raise RuntimeError('could not delete the earlier ' + old)
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.new_level(path):
        raise RuntimeError('could not create the level ' + path)
    log('new level ' + path)


def save_level():
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.save_current_level():
        raise RuntimeError('could not save the level')


def basic_shape(name):
    m = unreal.load_object(None, '/Engine/BasicShapes/{0}.{0}'.format(name))
    if m is None:
        raise RuntimeError('engine basic shape missing: ' + name)
    return m


def ensure_usage(m, full):
    """The pilot's picture of 15:41 showed the engine's checker material: a material used by a piece with baked lighting
    needs the StaticLighting usage flag ("missing usage flag StaticLighting! Default Material will be used in game"),
    and the brick instances of E5 need the instanced-static-mesh flag. The Studio's own surface material has neither:
    a note for the implementation."""
    before = {}
    for flag in ('used_with_static_lighting', 'used_with_instanced_static_meshes'):
        try:
            before[flag] = bool(m.get_editor_property(flag))
            m.set_editor_property(flag, True)
        except Exception as e:
            log('usage flag {0}: {1}'.format(flag, e))
    # set and saved every time (the fourth pilot, 16:01: the game still said "missing usage flag StaticLighting" after a
    # run that read the flags as already true and saved nothing), so the asset on disk is known to carry them
    unreal.MaterialEditingLibrary.recompile_material(m)
    saved = unreal.EditorAssetLibrary.save_asset(full)
    log('usage flags on {0}: before {1}, now set, saved {2}'.format(full, before, saved))


def base_material():
    """The Studio's surface material, authored again here: Color, Roughness, Metallic, Specular (make_surface_material.py)."""
    pkg, name = '/Game/Materials', 'M_FiveViewsSurface'
    full = pkg + '/' + name
    m = unreal.load_object(None, full + '.' + name)
    if m is not None:
        ensure_usage(m, full)
        return m
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    lib = unreal.MaterialEditingLibrary
    m = tools.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())
    if m is None:
        raise RuntimeError('could not create ' + full)

    def param(cls, pname, x, y):
        node = lib.create_material_expression(m, cls, x, y)
        node.set_editor_property('parameter_name', pname)
        return node
    colour = param(unreal.MaterialExpressionVectorParameter, 'Color', -400, 0)
    colour.set_editor_property('default_value', unreal.LinearColor(0.75, 0.75, 0.75, 1.0))
    rough = param(unreal.MaterialExpressionScalarParameter, 'Roughness', -400, 200)
    rough.set_editor_property('default_value', 0.85)
    metal = param(unreal.MaterialExpressionScalarParameter, 'Metallic', -400, 320)
    metal.set_editor_property('default_value', 0.0)
    spec = param(unreal.MaterialExpressionScalarParameter, 'Specular', -400, 440)
    spec.set_editor_property('default_value', 0.05)
    lib.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(metal, '', unreal.MaterialProperty.MP_METALLIC)
    lib.connect_material_property(spec, '', unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property('two_sided', False)
    m.set_editor_property('used_with_static_lighting', True)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    lib.recompile_material(m)
    unreal.EditorAssetLibrary.save_asset(full)
    log('created ' + full)
    return m


_instances = {}
_textured_counts = {}


def instance_for(colour, label):
    """One material instance per distinct colour (the bake reads the instance's colour; a runtime parameter it cannot)."""
    key = tuple(round(c, 3) for c in colour)
    if key in _instances:
        return _instances[key]
    pkg = '/Game/Materials'
    name = 'MI_{0}_{1:03d}_{2:03d}_{3:03d}'.format(''.join(ch for ch in label if ch.isalnum())[:12] or 'c', int(key[0] * 255), int(key[1] * 255), int(key[2] * 255))
    full = pkg + '/' + name
    mi = unreal.load_object(None, full + '.' + name)
    if mi is None:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        mi = tools.create_asset(name, pkg, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if mi is None:
            raise RuntimeError('could not create ' + full)
        lib = unreal.MaterialEditingLibrary
        lib.set_material_instance_parent(mi, base_material())
        lib.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(key[0], key[1], key[2], 1.0))
        lib.update_material_instance(mi)
        unreal.EditorAssetLibrary.save_asset(full)
    _instances[key] = mi
    return mi


def pow2_clamped(x, lo=8, hi=1024):
    r = lo
    while r < x and r < hi:
        r *= 2
    return min(max(r, lo), hi)


def place_piece(entity_id, label, mesh_name, world_t, item_scale, colour, tag, layer='', material=''):
    """A Static piece: transform as the entity actor would draw it; lightmap resolution from its longest side."""
    q = q_norm(world_t.quat)
    rot = unreal.Quat(q[1], q[2], q[3], q[0]).rotator()
    loc = unreal.Vector(world_t.position[0] * CM, world_t.position[1] * CM, world_t.position[2] * CM)
    a = spawn(unreal.StaticMeshActor, loc, rot)
    if a is None:
        raise RuntimeError('could not spawn ' + label)
    scale = (world_t.scale[0] * item_scale[0], world_t.scale[1] * item_scale[1], world_t.scale[2] * item_scale[2])
    a.set_actor_scale3d(unreal.Vector(scale[0], scale[1], scale[2]))
    a.set_actor_label('{0}-{1}'.format(entity_id, label))
    a.tags = [unreal.Name(str(entity_id)), unreal.Name(tag)]
    c = a.static_mesh_component
    c.set_editor_property('mobility', unreal.ComponentMobility.STATIC)
    c.set_static_mesh(basic_shape(mesh_name))
    mi = None
    if TEXTURES in ('cat', 'flat'):
        entry = catalogue_entry('ground' if tag == 'ground' else layer, material, label)
        if entry:
            mi = catalogue_instance(entry)
            if mi is not None:
                _textured_counts[entry] = _textured_counts.get(entry, 0) + 1
    c.set_material(0, mi if mi is not None else instance_for(colour, label))
    # the lightmap: BASE texels across a 2 m face, scaled by this piece's longest side, a power of two, 8 to 1024
    longest = max(abs(scale[0]), abs(scale[1]), abs(scale[2]))   # the unit mesh is 1 m, so the scale is the size in m
    res = pow2_clamped(int(math.ceil(BASE * longest / 2.0)))
    c.set_editor_property('override_light_map_res', True)
    c.set_editor_property('overridden_light_map_res', res)
    return res, longest


def place_sun(look):
    """The Stationary baking sun of the chosen time of day, placed as ApplyLight places the Movable sun."""
    # the look file's list is "times_of_day" (read 2026-11-05 16:30, after the first E7 run failed with "unknown preset
    # evening": the earlier runs had read a key that does not exist and used the fallback below, which is the evening)
    times = {t['id']: t for t in look.get('times_of_day', [])} if look else {}
    if SUN not in times:
        raise RuntimeError('time of day {0} is not in the look file ({1})'.format(SUN, sorted(times)))
    t = times[SUN]
    lux_per = float((look or {}).get('light', {}).get('lux_per_strength', LUX_PER_STRENGTH_DEFAULT)) if look else LUX_PER_STRENGTH_DEFAULT
    c, e = math.radians(float(t['sun_compass_deg'])), math.radians(float(t['sun_elevation_deg']))
    to_sun = unreal.Vector(math.sin(c) * math.cos(e), math.cos(c) * math.cos(e), math.sin(e))
    rot = unreal.MathLibrary.make_rot_from_x(-to_sun)
    sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 500), rot)
    comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    comp.set_editor_property('mobility', unreal.ComponentMobility.STATIONARY)
    lux = float(t['sun_strength']) * lux_per
    comp.set_intensity(lux)
    col = hex_colour(t.get('sun_colour', '#ffffff'))
    comp.set_light_color(unreal.LinearColor(col[0], col[1], col[2], 1.0))
    comp.set_editor_property('cast_shadows', True)
    if not BAKE_SUN_VISIBLE:
        comp.set_visibility(False)
    sun.set_actor_label('BakingSun-' + SUN)
    log('baking sun {0}: compass {1} elevation {2} lux {3:.1f} colour {4}, visible at runtime {5}'.format(SUN, t['sun_compass_deg'], t['sun_elevation_deg'], lux, t.get('sun_colour'), BAKE_SUN_VISIBLE))
    out = {'preset': SUN, 'lux': lux, 'compass_deg': t['sun_compass_deg'], 'elevation_deg': t['sun_elevation_deg'], 'colour': t.get('sun_colour'), 'lux_per_strength': lux_per, 'visible_at_runtime': BAKE_SUN_VISIBLE}
    if MOVABLE_SUN and MOVABLE_SUN != 'none':
        out['movable'] = place_movable_sun(times, lux_per)
    return out


def place_movable_sun(times, lux_per):
    """The Studio's runtime sun: Movable, direct light only. A preset's direction, strength and colour, or the direction
    and strength half-way between two presets ("mid:morning:afternoon": where a scenario switch would happen)."""
    spec = MOVABLE_SUN
    if spec.startswith('mid:'):
        a, b = spec.split(':')[1], spec.split(':')[2]
        ta, tb = times.get(a), times.get(b)
        if not ta or not tb:
            raise RuntimeError('unknown presets in ' + spec)
        compass = (float(ta['sun_compass_deg']) + float(tb['sun_compass_deg'])) / 2.0
        elev = (float(ta['sun_elevation_deg']) + float(tb['sun_elevation_deg'])) / 2.0
        strength = (float(ta['sun_strength']) + float(tb['sun_strength'])) / 2.0
        ca, cb = hex_colour(ta.get('sun_colour', '#ffffff')), hex_colour(tb.get('sun_colour', '#ffffff'))
        col = tuple((ca[i] + cb[i]) / 2.0 for i in range(3))
        label = 'MovableSun-mid-{0}-{1}'.format(a, b)
    else:
        t = times.get(spec)
        if not t:
            raise RuntimeError('unknown preset ' + spec)
        compass, elev, strength = float(t['sun_compass_deg']), float(t['sun_elevation_deg']), float(t['sun_strength'])
        col = hex_colour(t.get('sun_colour', '#ffffff'))
        label = 'MovableSun-' + spec
    c, e = math.radians(compass), math.radians(elev)
    to_sun = unreal.Vector(math.sin(c) * math.cos(e), math.cos(c) * math.cos(e), math.sin(e))
    rot = unreal.MathLibrary.make_rot_from_x(-to_sun)
    sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 600), rot)
    comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    comp.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
    lux = strength * lux_per
    comp.set_intensity(lux)
    comp.set_light_color(unreal.LinearColor(col[0], col[1], col[2], 1.0))
    comp.set_editor_property('cast_shadows', True)
    sun.set_actor_label(label)
    log('movable sun {0}: compass {1:.1f} elevation {2:.1f} lux {3:.1f}'.format(label, compass, elev, lux))
    return {'spec': spec, 'compass_deg': compass, 'elevation_deg': elev, 'lux': lux}


def place_exposure():
    """The Studio's manual exposure (NexaStudioGameMode.cpp NexaExposure): -4.5 EV, no auto exposure, no engine reflection
    or dynamic GI, ambient occlusion intensity 0 (E4 raises it on its own copies of the level)."""
    v = spawn(unreal.PostProcessVolume)
    v.set_editor_property('unbound', True)
    s = v.settings
    s.set_editor_property('override_auto_exposure_method', True)
    s.set_editor_property('auto_exposure_method', unreal.AutoExposureMethod.AEM_MANUAL)
    s.set_editor_property('override_auto_exposure_bias', True)
    s.set_editor_property('auto_exposure_bias', -4.5)
    s.set_editor_property('override_auto_exposure_apply_physical_camera_exposure', True)
    s.set_editor_property('auto_exposure_apply_physical_camera_exposure', False)
    s.set_editor_property('override_ambient_occlusion_intensity', True)
    s.set_editor_property('ambient_occlusion_intensity', AO)
    v.set_editor_property('settings', s)
    v.set_actor_label('StudioExposure')
    log('exposure volume: -4.5 EV manual, ambient occlusion intensity {0}'.format(AO))


def place_ground(look):
    colour = hex_colour(((look or {}).get('ground') or {}).get('colour', '#93a468'))
    below = float(((look or {}).get('ground') or {}).get('below_m', 0.2))
    t = T(position=(0.0, 0.0, -below - 0.05), scale=(1.0, 1.0, 1.0))
    # 80 m of ground (the Studio's reaches 600 m, but the bake needs only what bounces light onto the house); its
    # lightmap held to 256 so the ground does not take the texel budget (the pilot gave a 200 m ground 1024)
    res, _ = place_piece(0, 'ground', 'Cube', t, (80.0, 80.0, 0.1), colour, 'ground')
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        if a.get_actor_label() == '0-ground':
            a.static_mesh_component.set_editor_property('overridden_light_map_res', 256)
            res = 256
    return {'colour': colour, 'top_m': -below, 'size_m': 80.0, 'lightmap': res}


def place_importance_volume(centre, extent, margin_m=3.0):
    """A Lightmass importance volume around the house (the pilot's warning: without one the synthesized volume covers
    the whole ground and the build is slow and poor). A volume is a brush; scaled from its 2 m default cube."""
    size = [2.0 * (extent[i] + margin_m) for i in range(3)]
    loc = unreal.Vector(centre[0] * CM, centre[1] * CM, centre[2] * CM)
    v = spawn(unreal.LightmassImportanceVolume, loc)
    v.set_actor_scale3d(unreal.Vector(size[0] / 2.0, size[1] / 2.0, size[2] / 2.0))
    v.set_actor_label('ImportanceVolume')
    log('importance volume {0:.1f} x {1:.1f} x {2:.1f} m'.format(size[0], size[1], size[2]))
    return {'size_m': size, 'centre_m': list(centre)}


def place_viewpoint(centre, extent):
    """Where the pictures are taken from: the front corner, as the Studio's resting view opens (the front is -Y)."""
    pos = unreal.Vector((centre[0] - 1.6 * extent[0]) * CM, (centre[1] - 2.0 * extent[1]) * CM, (centre[2] + 0.9 * extent[2] + 1.5) * CM)
    aim = unreal.Vector(centre[0] * CM, centre[1] * CM, (centre[2] + 0.2 * extent[2]) * CM)
    rot = unreal.MathLibrary.make_rot_from_x(aim - pos)
    ps = spawn(unreal.PlayerStart, pos, rot)
    ps.set_actor_label('Viewpoint')
    return {'position_m': [pos.x / CM, pos.y / CM, pos.z / CM], 'yaw': rot.yaw, 'pitch': rot.pitch}


def main():
    look = load_json(LOOK) if LOOK and os.path.exists(LOOK) else None
    new_level(LEVEL)
    report = {'level': LEVEL, 'base': BASE, 'pilot': PILOT, 'pieces': [], 'skipped': [], 'finish_overrides': 0}
    report['sun'] = place_sun(look)
    place_exposure()
    report['ground'] = place_ground(look)
    lo = [1e9, 1e9, 1e9]
    hi = [-1e9, -1e9, -1e9]

    def grow(p, s):
        for i in range(3):
            lo[i] = min(lo[i], p[i] - abs(s[i]) / 2.0)
            hi[i] = max(hi[i], p[i] + abs(s[i]) / 2.0)

    if PILOT:
        t = T(position=(0.0, 0.0, 2.0))
        res, _ = place_piece(1, 'pilot cube', 'Cube', t, (4.0, 4.0, 4.0), (0.62, 0.62, 0.60), 'piece')
        report['pieces'].append({'id': 1, 'name': 'pilot cube', 'mesh': 'Cube', 'lightmap': res})
        grow((0.0, 0.0, 2.0), (4.0, 4.0, 4.0))
    else:
        world = load_json(WORLD)
        finishes = layer_finishes()
        entities = {e['id']: e for e in world.get('entities', [])}
        comps = {c['id']: c for c in world.get('components', [])}
        by_owner = {}
        for c in comps.values():
            by_owner.setdefault(c.get('owner'), []).append(c)

        def world_t(eid):
            chain = []
            seen = set()
            cur = eid
            while cur in entities and cur not in seen:
                seen.add(cur)
                chain.append(cur)
                cur = entities[cur].get('parent', 0)
            t = T()
            for e in reversed(chain):
                t = t.compose(local_of(entities[e]))
            return t

        texels = 0
        for eid in sorted(entities):
            e = entities[eid]
            cs = by_owner.get(eid, [])
            geoms = [c for c in cs if c.get('type') == 'geometry']
            if not geoms:
                continue
            g = geoms[0].get('props', {})
            prim = str(prop(g, 'primitive', '') or '').lower()
            off = T(vec3(prop(g, 'offset')), vec3(prop(g, 'offset_rotation_deg')), vec3(prop(g, 'offset_scale'), (1.0, 1.0, 1.0)))
            wt = world_t(eid).compose(off)
            if prim == 'box':
                mesh, scale = 'Cube', (dim(g, 'x', 0.1), dim(g, 'y', 0.1), dim(g, 'z', 0.1))
            elif prim in ('cylinder', 'capsule'):
                r, h = dim(g, 'radius', 0.05), dim(g, 'height', 0.1)
                mesh, scale = 'Cylinder', (2 * r, 2 * r, h)
            elif prim == 'sphere':
                r = dim(g, 'radius', 0.05)
                mesh, scale = 'Sphere', (2 * r, 2 * r, 2 * r)
            elif prim == 'plane':
                mesh, scale = 'Plane', (dim(g, 'x', 1.0), dim(g, 'y', 1.0), 1.0)
            else:
                report['skipped'].append({'id': eid, 'name': e.get('name'), 'primitive': prim})
                continue
            colour, mat_name = (0.72, 0.72, 0.72), ''
            mats = [c for c in cs if c.get('type') == 'material']
            if mats:
                mp = mats[0].get('props', {})
                col = prop(mp, 'color')
                if isinstance(col, dict):
                    colour = vec3(col, colour)
                mat_name = str(prop(mp, 'name', '') or '')
                painted = prop(mp, 'colour_name') is not None
            else:
                painted = False
            dets = [c for c in cs if c.get('type') == 'detail']
            layer = str(prop(dets[0].get('props', {}), 'layer', '') or '') if dets else ''
            if not painted and layer:
                fc = finish_for(finishes, layer, mat_name.lower())
                if fc is not None:
                    colour = fc
                    report['finish_overrides'] += 1
            res, longest = place_piece(eid, e.get('name', 'piece'), mesh, wt, scale, colour, 'piece', layer, mat_name)
            texels += res * res
            final_scale = (wt.scale[0] * scale[0], wt.scale[1] * scale[1], wt.scale[2] * scale[2])
            grow(wt.position, final_scale)
            report['pieces'].append({'id': eid, 'name': e.get('name'), 'mesh': mesh, 'layer': layer, 'material': mat_name, 'size_m': [round(s, 4) for s in final_scale], 'lightmap': res, 'longest_m': round(longest, 3)})
        report['lightmap_texels_total'] = texels
    centre = [(lo[i] + hi[i]) / 2.0 for i in range(3)]
    extent = [(hi[i] - lo[i]) / 2.0 for i in range(3)]
    report['bounds_m'] = {'min': lo, 'max': hi}
    report['viewpoint'] = place_viewpoint(centre, extent)
    report['importance_volume'] = place_importance_volume(centre, extent)
    save_level()
    report['placed'] = len(report['pieces'])
    report['textures'] = TEXTURES
    report['textured_pieces'] = dict(_textured_counts)
    if TEXTURES in ('cat', 'flat'):
        log('textures {0}: {1}'.format(TEXTURES, _textured_counts))
    log('placed {0} pieces, skipped {1}, finish overrides {2}, lightmap texels {3}'.format(len(report['pieces']), len(report['skipped']), report['finish_overrides'], report.get('lightmap_texels_total', 0)))
    if REPORT:
        with open(REPORT, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=1)
        log('report ' + REPORT)


main()
