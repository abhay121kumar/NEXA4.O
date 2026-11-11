# texture_probe.py - E3 probe (17:50: a textured house rendered as a grey placeholder grid on every surface). Three
# cubes side by side on the ground under the Movable evening sun, each 4 m: (A) the catalogue's flat-UV instance
# MI_flat_brick; (B) an unlit material with T_brick_Color wired in directly, no parameter, so the texture asset itself is
# shown whatever the lighting; (C) the flat master M_CatalogueFlat with its defaults. One picture says which path fails.
# Editor Python; writes /Game/Maps/TexProbe.
import math
import os

import unreal

LEVEL = os.environ.get('NEXA_LEVEL', '/Game/Maps/TexProbe')
CAT = '/Game/Catalogue'
CM = 100.0


def log(m):
    unreal.log('FiveViews probe: ' + m)


def spawn(cls, loc=unreal.Vector(0, 0, 0), rot=unreal.Rotator(0, 0, 0)):
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(cls, loc, rot)


def cube_actor(label, x_m, material):
    a = spawn(unreal.StaticMeshActor, unreal.Vector(x_m * CM, 0, 2.0 * CM))
    a.set_actor_scale3d(unreal.Vector(4.0, 4.0, 4.0))
    a.set_actor_label(label)
    c = a.static_mesh_component
    c.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
    c.set_static_mesh(unreal.load_object(None, '/Engine/BasicShapes/Cube.Cube'))
    if material is not None:
        c.set_material(0, material)
    log('{0}: material {1}'.format(label, material.get_name() if material else None))


def unlit_material():
    name = 'M_ProbeUnlit'
    full = CAT + '/' + name
    m = unreal.load_object(None, full + '.' + name)
    lib = unreal.MaterialEditingLibrary
    if m is None:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, CAT, unreal.Material, unreal.MaterialFactoryNew())
    tex = unreal.load_object(None, CAT + '/brick/T_brick_Color.T_brick_Color')
    log('T_brick_Color loaded: {0}'.format(tex is not None))
    s = lib.create_material_expression(m, unreal.MaterialExpressionTextureSample, -400, 0)
    s.set_editor_property('texture', tex)
    s.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    log('unlit emissive connected: {0}'.format(lib.connect_material_property(s, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)))
    lib.recompile_material(m)
    unreal.EditorAssetLibrary.save_asset(full)
    return m


def main():
    for old in (LEVEL, LEVEL + '_BuiltData'):
        if unreal.EditorAssetLibrary.does_asset_exist(old):
            unreal.EditorAssetLibrary.delete_asset(old)
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not les.new_level(LEVEL):
        raise RuntimeError('could not create ' + LEVEL)
    # the ground, flat colour
    g = spawn(unreal.StaticMeshActor, unreal.Vector(0, 0, -0.1 * CM))
    g.set_actor_scale3d(unreal.Vector(60.0, 60.0, 0.1))
    g.static_mesh_component.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
    g.static_mesh_component.set_static_mesh(unreal.load_object(None, '/Engine/BasicShapes/Cube.Cube'))
    g.set_actor_label('ground')
    mi_flat = unreal.load_object(None, CAT + '/MI_flat_brick.MI_flat_brick')
    master_flat = unreal.load_object(None, CAT + '/M_CatalogueFlat.M_CatalogueFlat')
    mi_cat = unreal.load_object(None, CAT + '/MI_cat_brick.MI_cat_brick')
    log('assets: MI_flat_brick {0}, M_CatalogueFlat {1}, MI_cat_brick {2}'.format(mi_flat is not None, master_flat is not None, mi_cat is not None))
    cube_actor('A-MI_flat_brick', -10.0, mi_flat)
    cube_actor('B-unlit-T_brick_Color', -3.3, unlit_material())
    cube_actor('C-M_CatalogueFlat-defaults', 3.3, master_flat)
    cube_actor('D-MI_cat_brick', 10.0, mi_cat)
    # the Movable evening sun as the Studio places it (compass 245, elevation 30, 83.2 lux)
    c, e = math.radians(245.0), math.radians(30.0)
    to_sun = unreal.Vector(math.sin(c) * math.cos(e), math.cos(c) * math.cos(e), math.sin(e))
    sun = spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 600), unreal.MathLibrary.make_rot_from_x(-to_sun))
    comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    comp.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
    comp.set_intensity(83.2)
    comp.set_light_color(unreal.LinearColor(1.0, 0.85, 0.66, 1.0))
    # the Studio's exposure
    v = spawn(unreal.PostProcessVolume)
    v.set_editor_property('unbound', True)
    s = v.settings
    s.set_editor_property('override_auto_exposure_method', True)
    s.set_editor_property('auto_exposure_method', unreal.AutoExposureMethod.AEM_MANUAL)
    s.set_editor_property('override_auto_exposure_bias', True)
    s.set_editor_property('auto_exposure_bias', -4.5)
    v.set_editor_property('settings', s)
    # the viewpoint: from the south, looking north at the row
    pos = unreal.Vector(0, -22.0 * CM, 6.0 * CM)
    aim = unreal.Vector(0, 0, 2.0 * CM)
    ps = spawn(unreal.PlayerStart, pos, unreal.MathLibrary.make_rot_from_x(aim - pos))
    ps.set_actor_label('Viewpoint')
    if not les.save_current_level():
        raise RuntimeError('could not save')
    log('saved {0}: {1}'.format(LEVEL, unreal.EditorAssetLibrary.does_asset_exist(LEVEL)))


main()
