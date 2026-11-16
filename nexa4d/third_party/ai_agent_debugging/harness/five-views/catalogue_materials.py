# catalogue_materials.py - experiment E3: the downloaded CC0 texture sets become texture assets, one world-aligned PBR
# material with parameters, and one material instance per catalogue entry; the catalogue itself is written as JSON
# with every entry's maps, physical size, source, licence and hash. Runs under the editor's own Python:
#
#   UnrealEditor-Cmd.exe <FiveViews.uproject> -run=pythonscript -script=catalogue_materials.py -unattended
#
#   NEXA_MATERIALS_LIST   harness/five-views/materials-list.txt ("<name> <assetId> <family>/<kind>" per line)
#   NEXA_MATERIALS_DIR    resources/pictures/materials (since 2026-11-13: each zip unpacked under <family>/<kind>/maps/,
#                         the set's own place by docs/architecture/RESOURCES-FOLDER-RULES.md; downloads.json beside them)
#   NEXA_MATERIALS_SIZES  harness/five-views/materials-sizes.json
#   NEXA_CATALOGUE_OUT    where the catalogue JSON is written
#
# The material projects each texture by world position (the engine's WorldAlignedTexture and WorldAlignedNormal
# functions), so a scaled unit cube - which is how every NEXA piece is drawn - shows the texture at its physical size
# on every face instead of one stretched repeat per face. Normal maps are taken in the DirectX convention, which is
# the engine's. Roughness and ambient occlusion are taken as linear masks. Displacement maps are imported and listed
# but not used: they need tessellation or parallax the design has not asked for.
import json
import os

import unreal

LIST = os.environ.get('NEXA_MATERIALS_LIST', '')
DIR = os.environ.get('NEXA_MATERIALS_DIR', '')
SIZES = os.environ.get('NEXA_MATERIALS_SIZES', '')
OUT = os.environ.get('NEXA_CATALOGUE_OUT', '')
PKG = '/Game/Catalogue'
MAPS = {'Color': 'Color', 'Normal': 'NormalDX', 'Roughness': 'Roughness', 'AO': 'AmbientOcclusion', 'Displacement': 'Displacement'}


def log(m):
    unreal.log('FiveViews catalogue: ' + m)


def read_list(path):
    out = []
    for line in open(path, 'r', encoding='utf-8-sig'):
        s = line.strip()
        if not s or s.startswith('#'):
            continue
        parts = s.split()
        out.append((parts[0], parts[1], parts[2]))   # the third word is the set's folder; a line without it stops the run
    return out


def find_map(asset_dir, asset, suffix):
    maps = os.path.join(asset_dir, 'maps')
    if not os.path.isdir(maps):
        return None
    want = '{0}_2K-JPG_{1}.jpg'.format(asset, suffix)
    for f in os.listdir(maps):
        if f.lower() == want.lower():
            return os.path.join(maps, f)
    return None


def import_texture(path, name, dest, kind):
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', path)
    task.set_editor_property('destination_path', dest)
    task.set_editor_property('destination_name', name)
    task.set_editor_property('automated', True)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('save', False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_object(None, '{0}/{1}.{1}'.format(dest, name))
    if tex is None:
        raise RuntimeError('import failed: ' + path)
    if kind == 'Color':
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT)
    elif kind == 'Normal':
        tex.set_editor_property('srgb', False)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property('flip_green_channel', False)
    else:
        tex.set_editor_property('srgb', False)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
    unreal.EditorAssetLibrary.save_asset('{0}/{1}'.format(dest, name))
    return tex


def function(path):
    f = unreal.load_object(None, path)
    if f is None:
        raise RuntimeError('engine material function missing: ' + path)
    return f


def master_material():
    """M_Catalogue: Color, Normal, Roughness, AO as texture parameters projected by world position at TileCm; Tint."""
    name = 'M_Catalogue'
    full = PKG + '/' + name
    m = unreal.load_object(None, full + '.' + name)
    if m is not None:
        return m
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    lib = unreal.MaterialEditingLibrary
    m = tools.create_asset(name, PKG, unreal.Material, unreal.MaterialFactoryNew())
    if m is None:
        raise RuntimeError('could not create ' + full)
    wat = function('/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture.WorldAlignedTexture')
    wan = function('/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal.WorldAlignedNormal')

    def tex_param(pname, y, sampler):
        n = lib.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -900, y)
        n.set_editor_property('parameter_name', pname)
        try:
            n.set_editor_property('sampler_type', sampler)
        except Exception as e:
            log('sampler type for {0}: {1}'.format(pname, e))
        return n

    def call(fn, y):
        c = lib.create_material_expression(m, unreal.MaterialExpressionMaterialFunctionCall, -500, y)
        c.set_editor_property('material_function', fn)
        return c

    def connect(a, a_out, b, b_in):
        ok = lib.connect_material_expressions(a, a_out, b, b_in)
        if not ok:
            log('could not connect {0} -> {1}.{2}'.format(a_out, b.get_name(), b_in))
        return ok

    tile = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, -300)
    tile.set_editor_property('parameter_name', 'TileCm')
    tile.set_editor_property('default_value', 100.0)
    tint = lib.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, -300)
    tint.set_editor_property('parameter_name', 'Tint')
    tint.set_editor_property('default_value', unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

    colour = tex_param('Color', 0, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    normal = tex_param('Normal', 300, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    rough = tex_param('Roughness', 600, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    ao = tex_param('AO', 900, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)

    c_col = call(wat, 0)
    c_nrm = call(wan, 300)
    c_rgh = call(wat, 600)
    c_ao = call(wat, 900)
    for c in (c_col, c_nrm, c_rgh, c_ao):
        try:
            ins = [str(i.get_editor_property('input').get_editor_property('input_name')) for i in c.get_editor_property('function_inputs')]
            outs = [str(o.get_editor_property('output').get_editor_property('output_name')) for o in c.get_editor_property('function_outputs')]
            log('function {0}: inputs {1} outputs {2}'.format(c.get_editor_property('material_function').get_name(), ins, outs))
        except Exception as e:
            log('function introspection: {0}'.format(e))
    connect(colour, '', c_col, 'TextureObject'); connect(tile, '', c_col, 'TextureSize')
    connect(normal, '', c_nrm, 'TextureObject'); connect(tile, '', c_nrm, 'TextureSize')
    connect(rough, '', c_rgh, 'TextureObject'); connect(tile, '', c_rgh, 'TextureSize')
    connect(ao, '', c_ao, 'TextureObject'); connect(tile, '', c_ao, 'TextureSize')
    mul = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, -200, 0)
    connect(c_col, 'XYZ Texture', mul, 'A'); connect(tint, '', mul, 'B')
    log('BaseColor connected: {0}'.format(lib.connect_material_property(mul, '', unreal.MaterialProperty.MP_BASE_COLOR)))
    # the function's output pins, read from the engine asset's own strings (17:25): WorldAlignedNormal gives
    # "World Space Normals XYZ" (so the material takes its normal in world space), WorldAlignedTexture "XYZ Texture"
    log('Normal connected: {0}'.format(lib.connect_material_property(c_nrm, 'World Space Normals XYZ', unreal.MaterialProperty.MP_NORMAL)))
    m.set_editor_property('tangent_space_normal', False)
    log('Roughness connected: {0}'.format(lib.connect_material_property(c_rgh, 'XYZ Texture', unreal.MaterialProperty.MP_ROUGHNESS)))
    log('AO connected: {0}'.format(lib.connect_material_property(c_ao, 'XYZ Texture', unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)))
    m.set_editor_property('used_with_static_lighting', True)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    lib.recompile_material(m)
    unreal.EditorAssetLibrary.save_asset(full)
    log('created ' + full)
    return m


def flat_master_material():
    """M_CatalogueFlat: the same four textures sampled on the mesh's own UVs scaled by UVScale - a control for E3 (17:20:
    the world-aligned picture was dark with one pattern at 10 m; this one isolates the projection from the textures)."""
    name = 'M_CatalogueFlat'
    full = PKG + '/' + name
    m = unreal.load_object(None, full + '.' + name)
    if m is not None:
        return m
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    lib = unreal.MaterialEditingLibrary
    m = tools.create_asset(name, PKG, unreal.Material, unreal.MaterialFactoryNew())
    coord = lib.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, -200)
    scale = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, -50)
    scale.set_editor_property('parameter_name', 'UVScale')
    scale.set_editor_property('default_value', 1.0)
    uv = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, -700, -100)
    log('flat uv: {0} {1}'.format(lib.connect_material_expressions(coord, '', uv, 'A'), lib.connect_material_expressions(scale, '', uv, 'B')))

    def sample(pname, y, sampler, prop):
        s = lib.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -400, y)
        s.set_editor_property('parameter_name', pname)
        s.set_editor_property('sampler_type', sampler)
        ok_uv = lib.connect_material_expressions(uv, '', s, 'UVs')
        ok_prop = lib.connect_material_property(s, '', prop)
        log('flat {0}: uv {1}, property {2}'.format(pname, ok_uv, ok_prop))
        return s
    sample('Color', 0, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, unreal.MaterialProperty.MP_BASE_COLOR)
    sample('Normal', 300, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, unreal.MaterialProperty.MP_NORMAL)
    sample('Roughness', 600, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, unreal.MaterialProperty.MP_ROUGHNESS)
    sample('AO', 900, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    m.set_editor_property('used_with_static_lighting', True)
    m.set_editor_property('used_with_instanced_static_meshes', True)
    lib.recompile_material(m)
    unreal.EditorAssetLibrary.save_asset(full)
    log('created ' + full)
    return m


def instance(name, master, textures, tile_cm, prefix='MI_cat_', scalar=('TileCm', None)):
    iname = prefix + name.replace('-', '_')
    full = PKG + '/' + iname
    mi = unreal.load_object(None, full + '.' + iname)
    lib = unreal.MaterialEditingLibrary
    if mi is None:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(iname, PKG, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(mi, master)
    for pname in ('Color', 'Normal', 'Roughness', 'AO'):
        if pname in textures:
            lib.set_material_instance_texture_parameter_value(mi, pname, textures[pname])
    value = tile_cm if scalar[1] is None else scalar[1]
    lib.set_material_instance_scalar_parameter_value(mi, scalar[0], value)
    lib.update_material_instance(mi)
    unreal.EditorAssetLibrary.save_asset(full)
    return full


def main():
    entries = read_list(LIST)
    sizes = json.load(open(SIZES, 'r', encoding='utf-8-sig')).get('sizes', {}) if SIZES else {}
    downloads = {}
    dl = os.path.join(DIR, 'downloads.json')
    if os.path.exists(dl):
        for d in json.load(open(dl, 'r', encoding='utf-8-sig')):
            downloads[d['asset']] = d
    if os.environ.get('NEXA_REBUILD', '0') == '1':
        for old in ('M_Catalogue', 'M_CatalogueFlat'):
            if unreal.EditorAssetLibrary.does_asset_exist(PKG + '/' + old):
                log('deleting {0}: {1}'.format(old, unreal.EditorAssetLibrary.delete_asset(PKG + '/' + old)))
    master = master_material()
    flat = flat_master_material()
    catalogue = {'schema': 'nexa.material-catalogue.experiment', 'written': '2026-11-05', 'entries': []}
    for name, asset, place in entries:
        asset_dir = os.path.join(DIR, *place.split('/'))
        dest = '{0}/{1}'.format(PKG, name.replace('-', '_'))
        textures = {}
        maps = {}
        for param, suffix in MAPS.items():
            path = find_map(asset_dir, asset, suffix)
            if not path:
                log('{0}: no {1} map'.format(asset, suffix))
                continue
            tname = 'T_{0}_{1}'.format(name.replace('-', '_'), param)
            tex = import_texture(path, tname, dest, param)
            maps[param] = {'asset': '{0}/{1}'.format(dest, tname), 'file': os.path.basename(path), 'width': tex.blueprint_get_size_x(), 'height': tex.blueprint_get_size_y()}
            if param != 'Displacement':
                textures[param] = tex
        size = sizes.get(name, {'metres': [1.0, 1.0], 'basis': 'not given; 1 m'})
        tile_cm = float(size['metres'][0]) * 100.0
        mi = instance(name, master, textures, tile_cm)
        # the flat control: one repeat per face of the unit mesh, so a 4 m wall shows two repeats of a 2 m texture
        instance(name, flat, textures, tile_cm, prefix='MI_flat_', scalar=('UVScale', 1.0))
        d = downloads.get(asset, {})
        catalogue['entries'].append({'name': name, 'asset': asset, 'instance': mi, 'maps': maps, 'metres_per_tile': size['metres'], 'size_basis': size['basis'], 'source_page': d.get('asset_page', 'https://ambientcg.com/view?id=' + asset), 'licence': d.get('licence', 'CC0 1.0'), 'licence_page': d.get('licence_page', 'https://ambientcg.com/license'), 'zip_sha256': d.get('sha256'), 'zip_bytes': d.get('bytes'), 'fetched': d.get('fetched'), 'displacement_used': False})
        log('{0} <- {1}: {2} maps, tile {3} cm'.format(name, asset, len(maps), tile_cm))
    catalogue['entries'].append({'name': 'glass', 'asset': None, 'instance': None, 'maps': {}, 'metres_per_tile': [1.0, 1.0], 'size_basis': sizes.get('glass', {}).get('basis', 'a property entry'), 'properties': {'roughness': 0.05, 'opacity': 0.22, 'tint': [1.0, 1.0, 1.0]}, 'licence': 'none needed', 'displacement_used': False})
    if OUT:
        with open(OUT, 'w', encoding='utf-8') as f:
            json.dump(catalogue, f, indent=1)
        log('catalogue ' + OUT)


main()
