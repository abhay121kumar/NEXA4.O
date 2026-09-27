# Author the plugin's own surface material, once, into the plugin's Content folder.
#
# The engine's BasicShapeMaterial has a fixed, glossy specular and exposes nothing but a colour, so a stool painted
# black photographed mid-grey: a white sheen sat over every face turned towards the key light. This material exposes
# what a physical surface needs — colour, how rough it is, and whether it is metal — so a material can look like
# itself, and turns the sheen off where a surface is matte.
#
# Run once, from the repository root, with the editor's Python:
#   UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript
#       -script="adapters/rendering/unreal/NexaProjection/Tools/make_surface_material.py"
# The result, Content/M_NexaSurface.uasset, is committed with the plugin; the renderer falls back to the engine
# material when it is missing.
import unreal

PACKAGE_PATH = '/NexaProjection'
NAME = 'M_NexaSurface'
FULL = PACKAGE_PATH + '/' + NAME

tools = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.MaterialEditingLibrary

if unreal.EditorAssetLibrary.does_asset_exist(FULL):
    unreal.log('NexaProjection: {} already exists; deleting and writing it again'.format(FULL))
    unreal.EditorAssetLibrary.delete_asset(FULL)

material = tools.create_asset(NAME, PACKAGE_PATH, unreal.Material, unreal.MaterialFactoryNew())
if material is None:
    raise RuntimeError('could not create ' + FULL)

def parameter(cls, name, x, y):
    node = library.create_material_expression(material, cls, x, y)
    node.set_editor_property('parameter_name', name)
    return node

colour = parameter(unreal.MaterialExpressionVectorParameter, 'Color', -400, 0)
colour.set_editor_property('default_value', unreal.LinearColor(0.75, 0.75, 0.75, 1.0))

rough = parameter(unreal.MaterialExpressionScalarParameter, 'Roughness', -400, 200)
rough.set_editor_property('default_value', 0.85)      # matte by default: paint, wood, stone

metal = parameter(unreal.MaterialExpressionScalarParameter, 'Metallic', -400, 320)
metal.set_editor_property('default_value', 0.0)

spec = parameter(unreal.MaterialExpressionScalarParameter, 'Specular', -400, 440)
spec.set_editor_property('default_value', 0.05)       # almost no sheen; a metal raises it through its own value

library.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
library.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
library.connect_material_property(metal, '', unreal.MaterialProperty.MP_METALLIC)
library.connect_material_property(spec, '', unreal.MaterialProperty.MP_SPECULAR)

material.set_editor_property('two_sided', False)
library.recompile_material(material)
unreal.EditorAssetLibrary.save_asset(FULL)
unreal.log('NexaProjection: wrote {} with parameters Color, Roughness, Metallic, Specular'.format(FULL))
