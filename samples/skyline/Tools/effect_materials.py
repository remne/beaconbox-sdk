# Copyright Remne Technologies AB.
"""Makes the materials of the particle effects in /Game/Effects."""

import unreal

FOLDER = "/Game/Effects"
library = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
output = unreal.MaterialProperty

# A soft dot. Stretched along its way it becomes a spark.
DOT = "float d = saturate(1 - length(UV * 2 - 1)); return d * d;"
# Bright in the middle of the ribbon, and narrower and weaker to its end.
TRAIL = "float d = saturate(1 - abs(UV.y * 2 - 1) - Age) / max(1 - Age, 0.01); return d * d * (1 - Age);"
# A puff with a ragged edge.
WISP = """
float2 p = UV * 2 - 1;
float n = 0, size = 0.5;
float3 q = float3(UV * 3 + Random * 37, Random * 11 + Time * 0.04);
for (int i = 0; i < 4; i++) { n += size * (GradientNoise3D_ALU(q, false, 1) * 0.5 + 0.5); q *= 2.03; size *= 0.5; }
return saturate((1 - length(p)) * 1.6 * n * n * 2.5);
"""


def connect(*pins):
    """A wrong pin name is an error and not a missing line."""
    if not editing.connect_material_expressions(*pins):
        raise RuntimeError("No such pin: %s" % (pins,))


def make(name, code, blend, strength, usage, near_from, near_length, soft=False):
    path = FOLDER + "/" + name
    if library.does_asset_exist(path):
        # The editor can crash when a material that is in use is emptied.
        raise RuntimeError("Close the editor, delete Content/Effects and make all effects again")
    material = assets.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("blend_mode", blend)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property(usage, True)

    def node(kind, y, **properties):
        made = editing.create_material_expression(material, kind, -700, y)
        for key, value in properties.items():
            made.set_editor_property(key, value)
        return made

    def times(a, a_pin, b, b_pin, y):
        made = editing.create_material_expression(material, unreal.MaterialExpressionMultiply, -200, y)
        connect(a, a_pin, made, "A")
        connect(b, b_pin, made, "B")
        return made

    sources = {"UV": node(unreal.MaterialExpressionTextureCoordinate, 0)}
    if "Random" in code:
        sources["Random"] = node(unreal.MaterialExpressionParticleRandom, 100)
        sources["Time"] = node(unreal.MaterialExpressionTime, 200)
    if "Age" in code:
        sources["Age"] = node(unreal.MaterialExpressionParticleRelativeTime, 100)
    inputs = []
    for key in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", key)
        inputs.append(entry)
    shape = node(unreal.MaterialExpressionCustom, 300, code=code, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, inputs=inputs)
    for key, source in sources.items():
        connect(source, "", shape, key)
    color = node(unreal.MaterialExpressionParticleColor, 500)
    power = node(unreal.MaterialExpressionScalarParameter, 650, parameter_name="Strength", default_value=strength)
    light = times(color, "", power, "", 0)
    alpha = times(shape, "", color, "A", 200)
    if soft:
        # Without a hard line where it meets a wall.
        fade = node(unreal.MaterialExpressionDepthFade, 800, fade_distance_default=600.0)
        connect(alpha, "", fade, "Opacity")
        alpha = fade
    # Nothing right before the camera.
    entry = unreal.CustomInput()
    entry.set_editor_property("input_name", "Depth")
    near = node(unreal.MaterialExpressionCustom, 950, code="return saturate((Depth - %.1f) / %.1f);" % (near_from, near_length), output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1, inputs=[entry])
    connect(node(unreal.MaterialExpressionPixelDepth, 1050), "", near, "Depth")
    alpha = times(alpha, "", near, "", 400)
    editing.connect_material_property(light, "", output.MP_EMISSIVE_COLOR)
    editing.connect_material_property(alpha, "", output.MP_OPACITY)
    editing.recompile_material(material)
    library.save_loaded_asset(material)


make("M_Spark", DOT, unreal.BlendMode.BLEND_ADDITIVE, 14.0, "used_with_niagara_sprites", 120, 250)
make("M_SpeedLine", DOT, unreal.BlendMode.BLEND_ADDITIVE, 3.0, "used_with_niagara_sprites", 60, 200)
make("M_Trail", TRAIL, unreal.BlendMode.BLEND_ADDITIVE, 6.0, "used_with_niagara_ribbons", 120, 250)
make("M_Wisp", WISP, unreal.BlendMode.BLEND_TRANSLUCENT, 1.0, "used_with_niagara_sprites", 300, 1200, soft=True)
