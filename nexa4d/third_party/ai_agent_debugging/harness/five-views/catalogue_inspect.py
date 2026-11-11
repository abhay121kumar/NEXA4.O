# catalogue_inspect.py - read-only: what the catalogue master material and its instances hold, for the record and for
# finding why a textured picture looks wrong (17:20: every surface dark, one pattern at about 10 m). Editor Python.
import unreal

PKG = '/Game/Catalogue'


def log(m):
    unreal.log('FiveViews inspect: ' + m)


def main():
    lib = unreal.MaterialEditingLibrary
    m = unreal.load_object(None, PKG + '/M_Catalogue.M_Catalogue')
    if m is None:
        log('no master material')
        return
    for prop in (unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_NORMAL, unreal.MaterialProperty.MP_ROUGHNESS, unreal.MaterialProperty.MP_AMBIENT_OCCLUSION):
        node = lib.get_material_property_input_node(m, prop)
        log('{0} <- {1}'.format(prop, node.get_class().get_name() if node else None))
    try:
        n = lib.get_num_material_expressions(m)
        log('expressions: {0}'.format(n))
    except Exception as e:
        log('count: {0}'.format(e))
    # the material's expression list is protected from Python (17:21); the inputs are read by property instead
    for pname in ('Color', 'Normal', 'Roughness', 'AO'):
        try:
            log('master default for {0}: {1}'.format(pname, lib.get_material_default_texture_parameter_value(m, pname)))
        except Exception as ex:
            log('master default for {0}: {1}'.format(pname, ex))
    try:
        log('master default TileCm: {0}'.format(lib.get_material_default_scalar_parameter_value(m, 'TileCm')))
    except Exception as ex:
        log('master TileCm: {0}'.format(ex))
    for name in ('brick', 'grass', 'roof_tile', 'cement_plaster'):
        full = '{0}/MI_cat_{1}.MI_cat_{1}'.format(PKG, name)
        mi = unreal.load_object(None, full)
        if mi is None:
            log('no instance ' + name)
            continue
        parent = mi.get_editor_property('parent')
        vals = {}
        for p in ('Color', 'Normal', 'Roughness', 'AO'):
            try:
                t = lib.get_material_instance_texture_parameter_value(mi, p)
                vals[p] = t.get_name() if t else None
            except Exception as ex:
                vals[p] = 'err ' + str(ex)
        try:
            tile = lib.get_material_instance_scalar_parameter_value(mi, 'TileCm')
        except Exception as ex:
            tile = 'err ' + str(ex)
        log('MI_cat_{0}: parent {1}; textures {2}; TileCm {3}'.format(name, parent.get_name() if parent else None, vals, tile))
    t = unreal.load_object(None, PKG + '/brick/T_brick_Color.T_brick_Color')
    if t:
        log('T_brick_Color: {0}x{1}, srgb {2}, compression {3}'.format(t.blueprint_get_size_x(), t.blueprint_get_size_y(), t.get_editor_property('srgb'), t.get_editor_property('compression_settings')))


main()
