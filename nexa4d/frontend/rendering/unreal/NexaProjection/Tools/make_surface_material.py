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
