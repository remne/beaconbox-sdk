# Copyright Remne Technologies AB.
"""Makes the material of ghosts, /Game/Materials/M_Ghost: a robot of light, brightest at its edges."""

import unreal

PATH = "/Game/Materials/M_Ghost"
editing = unreal.MaterialEditingLibrary
output = unreal.MaterialProperty

# Edge is 1 where the surface turns away from the camera. Lines run up through the robot.
CODE = """
float lines = 0.75 + 0.25 * sin(Place.z * 0.9 - Time * 6);
float near = saturate((Depth - 150) / 250);
return (0.06 + Edge * 1.4) * lines * near;
"""

if unreal.EditorAssetLibrary.does_asset_exist(PATH):
    # The editor can crash when a material that is in use is emptied.
    raise RuntimeError("Close the editor, delete Content/Materials/M_Ghost.uasset and run this again")

folder, name = PATH.rsplit("/", 1)
material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)


def node(kind, x, y, **properties):
    made = editing.create_material_expression(material, kind, x, y)
    for key, value in properties.items():
        made.set_editor_property(key, value)
    return made


def connect(*pins):
    if not editing.connect_material_expressions(*pins):
        raise RuntimeError("No such pin: %s" % (pins,))


sources = {
    "Edge": node(unreal.MaterialExpressionFresnel, -900, 0, exponent=2.5, base_reflect_fraction=0.0),
    "Place": node(unreal.MaterialExpressionWorldPosition, -900, 200),
    "Time": node(unreal.MaterialExpressionTime, -900, 350),
    "Depth": node(unreal.MaterialExpressionPixelDepth, -900, 450),
}
inputs = []
for key in sources:
    entry = unreal.CustomInput()
    entry.set_editor_property("input_name", key)
    inputs.append(entry)
shape = node(unreal.MaterialExpressionCustom, -600, 100, code=CODE, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, inputs=inputs)
for key, source in sources.items():
    connect(source, "", shape, key)
color = node(unreal.MaterialExpressionVectorParameter, -600, 400, parameter_name="Glow", default_value=unreal.LinearColor(0.35, 0.65, 1.0, 1.0))
power = node(unreal.MaterialExpressionScalarParameter, -600, 600, parameter_name="Strength", default_value=4.0)
bright = node(unreal.MaterialExpressionMultiply, -300, 400)
connect(color, "", bright, "A")
connect(power, "", bright, "B")
light = node(unreal.MaterialExpressionMultiply, -100, 200)
connect(shape, "", light, "A")
connect(bright, "", light, "B")
if not editing.connect_material_property(light, "", output.MP_EMISSIVE_COLOR):
    raise RuntimeError("The light is not connected")
editing.recompile_material(material)
unreal.EditorAssetLibrary.save_loaded_asset(material)
