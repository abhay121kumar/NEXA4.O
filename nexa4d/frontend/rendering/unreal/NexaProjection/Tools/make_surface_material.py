# Author the plugin's own materials into the plugin's Content folder: the surface, and (since 2026-10-27) the glass.
#
# The engine's BasicShapeMaterial has a fixed, glossy specular and exposes nothing but a colour, so a stool painted
# black photographed mid-grey: a white sheen sat over every face turned towards the key light. The surface material
# exposes what a physical surface needs — colour, how rough it is, and whether it is metal — so a material can look
# like itself, and turns the sheen off where a surface is matte.
#
# Run from the editor's Python (the script path must hold no space, or the commandlet cuts it there; copy it to one):
#   UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script=D:\nexa-scratch\make_surface_material.py -unattended -nullrhi
# The results, Content/M_NexaSurface.uasset and Content/M_NexaGlass.uasset, are committed with the plugin; the
# renderer falls back to the engine material when the surface is missing and says so when the glass is.
#
# Idempotent: an asset that exists is LOADED and completed, never deleted and made again - an unattended editor cannot
# confirm a delete, and the create then fails ("already exists", 2026-10-27).
import unreal

PACKAGE_PATH = '/NexaProjection'
NAME = 'M_NexaSurface'
FULL = PACKAGE_PATH + '/' + NAME

tools = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.MaterialEditingLibrary


def parameter_on(material, cls, name, x, y):
    node = library.create_material_expression(material, cls, x, y)
    node.set_editor_property('parameter_name', name)
    return node


# ---- the surface. Loaded by path, not asked of the asset registry: in an unattended commandlet the registry had not
#      scanned the plugin's content and said the asset did not exist while the package on disk did (2026-10-27).
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([PACKAGE_PATH], True)
material = unreal.load_object(None, FULL + '.' + NAME)
if material is not None:
    unreal.log('NexaProjection: {} exists; completing it'.format(FULL))
else:
    material = tools.create_asset(NAME, PACKAGE_PATH, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError('could not create ' + FULL)
    colour = parameter_on(material, unreal.MaterialExpressionVectorParameter, 'Color', -400, 0)
    colour.set_editor_property('default_value', unreal.LinearColor(0.75, 0.75, 0.75, 1.0))
    rough = parameter_on(material, unreal.MaterialExpressionScalarParameter, 'Roughness', -400, 200)
    rough.set_editor_property('default_value', 0.85)      # matte by default: paint, wood, stone
    metal = parameter_on(material, unreal.MaterialExpressionScalarParameter, 'Metallic', -400, 320)
    metal.set_editor_property('default_value', 0.0)
    spec = parameter_on(material, unreal.MaterialExpressionScalarParameter, 'Specular', -400, 440)
    spec.set_editor_property('default_value', 0.05)       # almost no sheen; a metal raises it through its own value
    library.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    library.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    library.connect_material_property(metal, '', unreal.MaterialProperty.MP_METALLIC)
    library.connect_material_property(spec, '', unreal.MaterialProperty.MP_SPECULAR)
    material.set_editor_property('two_sided', False)
    unreal.log('NexaProjection: created {} with Color, Roughness, Metallic, Specular'.format(FULL))

# Inside the home (2026-10-27): a glow a service piece shows where the flow is. Black by default, so nothing changes
# for every surface that does not ask for it. Added only when the emissive input is not yet driven.
if library.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR) is None:
    glow = parameter_on(material, unreal.MaterialExpressionVectorParameter, 'Emissive', -400, 560)
    glow.set_editor_property('default_value', unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
    library.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    unreal.log('NexaProjection: added the Emissive parameter to {}'.format(FULL))
else:
    unreal.log('NexaProjection: {} already has its emissive input'.format(FULL))
library.recompile_material(material)
unreal.EditorAssetLibrary.save_asset(FULL)
unreal.log('NexaProjection: saved {}'.format(FULL))

# ---- the glass (inside the home, 2026-10-27): the same colour, translucent, so the shell of a thing can be seen
# through while everything inside stays solid. Translucent surfaces write no depth, which is the known limit the
# record states: two glass walls behind one another may sort oddly. Lit translucency keeps the walls readable as walls.
GLASS = 'M_NexaGlass'
GLASS_FULL = PACKAGE_PATH + '/' + GLASS
if unreal.load_object(None, GLASS_FULL + '.' + GLASS) is not None:
    unreal.log('NexaProjection: {} already exists; left as it is'.format(GLASS_FULL))
else:
    glass = tools.create_asset(GLASS, PACKAGE_PATH, unreal.Material, unreal.MaterialFactoryNew())
    if glass is None:
        raise RuntimeError('could not create ' + GLASS_FULL)
    g_colour = parameter_on(glass, unreal.MaterialExpressionVectorParameter, 'Color', -400, 0)
    g_colour.set_editor_property('default_value', unreal.LinearColor(0.75, 0.75, 0.75, 1.0))
    g_opacity = parameter_on(glass, unreal.MaterialExpressionScalarParameter, 'Opacity', -400, 200)
    g_opacity.set_editor_property('default_value', 0.22)
    g_rough = parameter_on(glass, unreal.MaterialExpressionScalarParameter, 'Roughness', -400, 320)
    g_rough.set_editor_property('default_value', 0.6)
    library.connect_material_property(g_colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    library.connect_material_property(g_opacity, '', unreal.MaterialProperty.MP_OPACITY)
    library.connect_material_property(g_rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    glass.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    glass.set_editor_property('two_sided', True)
    try:
        glass.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE)
    except Exception as e:   # the property name differs between engine versions; unlit glass is still glass
        unreal.log('NexaProjection: translucency lighting mode left at its default ({})'.format(e))
    library.recompile_material(glass)
    unreal.EditorAssetLibrary.save_asset(GLASS_FULL)
    unreal.log('NexaProjection: wrote {} with parameters Color, Opacity, Roughness (translucent)'.format(GLASS_FULL))

# A pane seen through in every view glows with the room behind it at night (2026-11-05, the owner's reference 3: the lit
# rooms show through the glass): the glass takes the same Emissive input as the surface. Added only when missing.
# And it reflects what the screen shows (2026-11-06, the owner's review: glass that reflects, within what the engine
# gives without ray tracing): the material's own screen-space reflections, set each run.
glass = unreal.load_object(None, GLASS_FULL + '.' + GLASS)
if glass is not None:
    try:
        glass.set_editor_property('screen_space_reflections', True)
        library.recompile_material(glass)
        unreal.EditorAssetLibrary.save_asset(GLASS_FULL)
        unreal.log('NexaProjection: {} reflects the screen (screen space reflections on)'.format(GLASS_FULL))
    except Exception as e:
        unreal.log('NexaProjection: screen space reflections left as they were ({})'.format(e))
if glass is not None and library.get_material_property_input_node(glass, unreal.MaterialProperty.MP_EMISSIVE_COLOR) is None:
    g_glow = parameter_on(glass, unreal.MaterialExpressionVectorParameter, 'Emissive', -400, 440)
    g_glow.set_editor_property('default_value', unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
    library.connect_material_property(g_glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    library.recompile_material(glass)
    unreal.EditorAssetLibrary.save_asset(GLASS_FULL)
    unreal.log('NexaProjection: added the Emissive parameter to {}'.format(GLASS_FULL))

# ---- the textured surface (2026-11-05, the owner's reference 3: a stone pier and wood cladding that look like what
# they are made of): the colour, normal and roughness of a real picture of the material (a CC0 set read from disk at
# run time), repeated over the face by a tiling the renderer sets from the piece's size, turned a quarter when the
# grain must run up (SwapUV), and tinted (Color). Lit like the surface: no fixed sheen.
TEX = 'M_NexaTextured'
TEX_FULL = PACKAGE_PATH + '/' + TEX
if unreal.load_object(None, TEX_FULL + '.' + TEX) is not None:
    unreal.log('NexaProjection: {} already exists; left as it is'.format(TEX_FULL))
else:
    tex = tools.create_asset(TEX, PACKAGE_PATH, unreal.Material, unreal.MaterialFactoryNew())
    if tex is None:
        raise RuntimeError('could not create ' + TEX_FULL)
    uv = library.create_material_expression(tex, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    tiling = parameter_on(tex, unreal.MaterialExpressionVectorParameter, 'Tiling', -1400, 200)
    tiling.set_editor_property('default_value', unreal.LinearColor(1.0, 1.0, 0.0, 0.0))
    tile_xy = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, -1200, 200)
    tile_xy.set_editor_property('r', True); tile_xy.set_editor_property('g', True); tile_xy.set_editor_property('b', False); tile_xy.set_editor_property('a', False)
    scaled0 = library.create_material_expression(tex, unreal.MaterialExpressionMultiply, -1100, 100)
    library.connect_material_expressions(uv, '', scaled0, 'A')
    library.connect_material_expressions(tiling, '', tile_xy, '')
    library.connect_material_expressions(tile_xy, '', scaled0, 'B')
    # an offset in repeats, so pieces standing side by side (the boards of a clad wall) continue one picture across them
    # instead of each starting it again (2026-11-06)
    offset = parameter_on(tex, unreal.MaterialExpressionVectorParameter, 'Offset', -1400, 400)
    offset.set_editor_property('default_value', unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
    offset_xy = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, -1200, 400)
    offset_xy.set_editor_property('r', True); offset_xy.set_editor_property('g', True); offset_xy.set_editor_property('b', False); offset_xy.set_editor_property('a', False)
    library.connect_material_expressions(offset, '', offset_xy, '')
    scaled = library.create_material_expression(tex, unreal.MaterialExpressionAdd, -950, 100)
    library.connect_material_expressions(scaled0, '', scaled, 'A')
    library.connect_material_expressions(offset_xy, '', scaled, 'B')
    # the quarter turn: (u, v) -> (v, u), chosen by SwapUV (0 as it is, 1 turned)
    u_only = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, -800, 0)
    u_only.set_editor_property('r', True); u_only.set_editor_property('g', False); u_only.set_editor_property('b', False); u_only.set_editor_property('a', False)
    v_only = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, -800, 100)
    v_only.set_editor_property('r', False); v_only.set_editor_property('g', True); v_only.set_editor_property('b', False); v_only.set_editor_property('a', False)
    library.connect_material_expressions(scaled, '', u_only, '')
    library.connect_material_expressions(scaled, '', v_only, '')
    swapped = library.create_material_expression(tex, unreal.MaterialExpressionAppendVector, -600, 50)
    library.connect_material_expressions(v_only, '', swapped, 'A')
    library.connect_material_expressions(u_only, '', swapped, 'B')
    swap = parameter_on(tex, unreal.MaterialExpressionScalarParameter, 'SwapUV', -600, 200)
    swap.set_editor_property('default_value', 0.0)
    uv_final = library.create_material_expression(tex, unreal.MaterialExpressionLinearInterpolate, -400, 100)
    library.connect_material_expressions(scaled, '', uv_final, 'A')
    library.connect_material_expressions(swapped, '', uv_final, 'B')
    library.connect_material_expressions(swap, '', uv_final, 'Alpha')
    # every sample is of the Color kind: the engine checks a sample node's kind against its DEFAULT texture when the
    # material compiles, and the default is the engine's colour texture, so a Normal or Linear kind fails the whole
    # material ("Default Material will be used in game", 2026-11-06 00:11). The pictures read at run time are set to
    # plain numbers (no sRGB) for the normal and the roughness, and the normal is unpacked here (x 2 - 1) as the Normal
    # kind would have done.
    def sample(pname, y):
        s = library.create_material_expression(tex, unreal.MaterialExpressionTextureSampleParameter2D, -200, y)
        s.set_editor_property('parameter_name', pname)
        s.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        library.connect_material_expressions(uv_final, '', s, 'UVs')
        return s
    s_col = sample('ColorMap', -100)
    s_nrm = sample('NormalMap', 150)
    s_rgh = sample('RoughnessMap', 400)
    tint = parameter_on(tex, unreal.MaterialExpressionVectorParameter, 'Color', -200, -300)
    tint.set_editor_property('default_value', unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    # the picture's colour can be greyed towards its own brightness (Desaturate 0 leaves it, 1 makes it grey): a tan
    # stone set stands in for the grey stone of a reference until a grey set is on this machine (2026-11-06)
    grey = library.create_material_expression(tex, unreal.MaterialExpressionDesaturation, -50, -150)
    desat = parameter_on(tex, unreal.MaterialExpressionScalarParameter, 'Desaturate', -200, -220)
    desat.set_editor_property('default_value', 0.0)
    library.connect_material_expressions(s_col, 'RGB', grey, '')
    library.connect_material_expressions(desat, '', grey, 'Fraction')
    tinted = library.create_material_expression(tex, unreal.MaterialExpressionMultiply, 100, -150)
    library.connect_material_expressions(grey, '', tinted, 'A')
    library.connect_material_expressions(tint, '', tinted, 'B')
    two = library.create_material_expression(tex, unreal.MaterialExpressionConstant, 0, 120)
    two.set_editor_property('r', 2.0)
    one = library.create_material_expression(tex, unreal.MaterialExpressionConstant, 0, 220)
    one.set_editor_property('r', 1.0)
    doubled = library.create_material_expression(tex, unreal.MaterialExpressionMultiply, 100, 150)
    library.connect_material_expressions(s_nrm, 'RGB', doubled, 'A')
    library.connect_material_expressions(two, '', doubled, 'B')
    unpacked0 = library.create_material_expression(tex, unreal.MaterialExpressionSubtract, 250, 150)
    library.connect_material_expressions(doubled, '', unpacked0, 'A')
    library.connect_material_expressions(one, '', unpacked0, 'B')
    # the quarter turn swaps the picture's u and v, so the normal's x and y swap with it; without this the turned boards
    # faced away from the light and drew five times too dark (2026-11-06, measured 34,14,6 against the plaster's 200)
    n_x = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, 400, 100)
    n_x.set_editor_property('r', True); n_x.set_editor_property('g', False); n_x.set_editor_property('b', False); n_x.set_editor_property('a', False)
    n_y = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, 400, 180)
    n_y.set_editor_property('r', False); n_y.set_editor_property('g', True); n_y.set_editor_property('b', False); n_y.set_editor_property('a', False)
    n_z = library.create_material_expression(tex, unreal.MaterialExpressionComponentMask, 400, 260)
    n_z.set_editor_property('r', False); n_z.set_editor_property('g', False); n_z.set_editor_property('b', True); n_z.set_editor_property('a', False)
    for m in (n_x, n_y, n_z): library.connect_material_expressions(unpacked0, '', m, '')
    n_yx = library.create_material_expression(tex, unreal.MaterialExpressionAppendVector, 550, 140)
    library.connect_material_expressions(n_y, '', n_yx, 'A')
    library.connect_material_expressions(n_x, '', n_yx, 'B')
    n_swapped = library.create_material_expression(tex, unreal.MaterialExpressionAppendVector, 700, 180)
    library.connect_material_expressions(n_yx, '', n_swapped, 'A')
    library.connect_material_expressions(n_z, '', n_swapped, 'B')
    unpacked = library.create_material_expression(tex, unreal.MaterialExpressionLinearInterpolate, 850, 150)
    library.connect_material_expressions(unpacked0, '', unpacked, 'A')
    library.connect_material_expressions(n_swapped, '', unpacked, 'B')
    library.connect_material_expressions(swap, '', unpacked, 'Alpha')
    rough_scale = parameter_on(tex, unreal.MaterialExpressionScalarParameter, 'Roughness', 100, 500)
    rough_scale.set_editor_property('default_value', 1.0)
    roughed = library.create_material_expression(tex, unreal.MaterialExpressionMultiply, 300, 420)
    library.connect_material_expressions(s_rgh, 'R', roughed, 'A')
    library.connect_material_expressions(rough_scale, '', roughed, 'B')
    t_spec = parameter_on(tex, unreal.MaterialExpressionScalarParameter, 'Specular', 100, 650)
    t_spec.set_editor_property('default_value', 0.1)
    t_glow = parameter_on(tex, unreal.MaterialExpressionVectorParameter, 'Emissive', 100, 800)
    t_glow.set_editor_property('default_value', unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
    unreal.log('NexaProjection: textured BaseColor {}'.format(library.connect_material_property(tinted, '', unreal.MaterialProperty.MP_BASE_COLOR)))
    unreal.log('NexaProjection: textured Normal {}'.format(library.connect_material_property(unpacked, '', unreal.MaterialProperty.MP_NORMAL)))
    unreal.log('NexaProjection: textured Roughness {}'.format(library.connect_material_property(roughed, '', unreal.MaterialProperty.MP_ROUGHNESS)))
    library.connect_material_property(t_spec, '', unreal.MaterialProperty.MP_SPECULAR)
    library.connect_material_property(t_glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    tex.set_editor_property('two_sided', False)
    library.recompile_material(tex)
    unreal.EditorAssetLibrary.save_asset(TEX_FULL)
    unreal.log('NexaProjection: wrote {} with ColorMap, NormalMap, RoughnessMap, Tiling, SwapUV, Color, Roughness, Specular, Emissive'.format(TEX_FULL))
