# Copyright Remne Technologies AB.
"""Imports the models from Models/ into /Game/Models and gives them the game's materials.

The models are made by the scripts in Tools/blender. A model that is already
in the project and newer than its file is left as it is.
"""

import glob
import os

import unreal

FOLDER = "/Game/Models"
MATERIALS = "/Game/Materials/"
# The material of each slot, by the name it has in Blender.
SLOTS = {
    "Shell": "MI_Shell",
    "Dark": "MI_Dark",
    "Panel": "MI_Panel",
    "Rubber": "MI_Rubber",
    "Glass": "MI_Glass",
    "Glow": "MI_LightCyan",
    "Window": "M_Windows",
    "City": "MI_City",
    "Leaf": "M_Leaf",
    "Bark": "MI_Bark",
    "Soil": "MI_Soil",
    "Laser": "MI_LightRed",
    "Lamp": "MI_LightWhite",
    "Screen": "MI_SignBeacon",
}

library = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)


def look(name, color, roughness, metallic):
    path = MATERIALS + name
    if library.does_asset_exist(path):
        return
    instance = assets.create_asset(name, MATERIALS[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(instance, library.load_asset(MATERIALS + "M_Surface"))
    editing.set_material_instance_vector_parameter_value(instance, "Color", unreal.LinearColor(*color, 1))
    editing.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
    editing.set_material_instance_scalar_parameter_value(instance, "Metallic", metallic)
    library.save_loaded_asset(instance)


# Rows of windows on the texture coordinates, which are 6 m to the unit. Some are lit, and far away they blend.
WINDOWS = """
float2 place = UV * length(Size) * float2(6.0 / 2.4, 6.0 / 3.6);
float2 cell = floor(place);
float2 inside = abs(frac(place) - 0.5);
// Whole numbers only: with fractions, the smallest change of a position would switch windows on and off.
uint3 chance = Rand3DPCG16(int3(int2(cell), int(round(Tower))));
float pick = chance.x / 65536.0;
float level = Rand3DPCG16(int3(int(cell.y), int(round(Tower)), 7)).y / 65536.0;
float2 soft = max(fwidth(place), 0.02);
float2 edge = 1 - smoothstep(float2(0.36, 0.30) - soft, float2(0.36, 0.30) + soft, inside);
float pane = edge.x * edge.y * step(abs(Normal.z), 0.5);
float lit = step(level > 0.9 ? 0.2 : 0.72, pick);
// Brighter at the ceiling, with a blind drawn down in some rooms.
float2 room = frac(place);
float inner = lerp(0.35, 1.0, room.y) * (frac(pick * 71) > 0.6 ? step(room.y, 0.35 + frac(pick * 97) * 0.5) * 0.8 + 0.2 : 1.0);
float power = 0.12 + pow(frac(pick * 31), 2.5);
float far = saturate(max(soft.x, soft.y) * 1.2 - 0.3);
float3 warm = lerp(float3(1.0, 0.42, 0.12), float3(1.0, 0.7, 0.4), frac(pick * 17));
float3 cold = float3(0.12, 0.6, 1.0);
float3 color = frac(pick * 53) > 0.8 ? cold : warm;
float glow = lerp(pane * lit * inner * power, 0.045 * step(abs(Normal.z), 0.5), far);
return float4(color * glow, pane);
"""


def windows():
    """The fronts of the towers. Delete M_Windows with the editor closed to make it again."""
    if library.does_asset_exist(MATERIALS + "M_Windows"):
        return
    material = assets.create_asset("M_Windows", MATERIALS[:-1], unreal.Material, unreal.MaterialFactoryNew())

    def node(kind, x, y, **properties):
        made = editing.create_material_expression(material, kind, x, y)
        for name, value in properties.items():
            made.set_editor_property(name, value)
        return made

    inputs = {
        "UV": node(unreal.MaterialExpressionTextureCoordinate, -900, 0),
        "Normal": node(unreal.MaterialExpressionVertexNormalWS, -900, 150),
        # A number of each tower's own, set by the script that builds the course.
        "Tower": node(unreal.MaterialExpressionScalarParameter, -900, 300, parameter_name="Tower", use_custom_primitive_data=True, primitive_data_index=0),
        "Size": node(unreal.MaterialExpressionTransform, -900, 450, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD),
    }
    # A step of 1 in the model is as long in the world as the model is scaled.
    editing.connect_material_expressions(node(unreal.MaterialExpressionConstant3Vector, -1100, 450, constant=unreal.LinearColor(1, 0, 0, 1)), "", inputs["Size"], "")
    slots = []
    for name in inputs:
        slot = unreal.CustomInput()
        slot.set_editor_property("input_name", name)
        slots.append(slot)
    front = node(unreal.MaterialExpressionCustom, -600, 0, code=WINDOWS, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT4, inputs=slots)
    for name, source in inputs.items():
        editing.connect_material_expressions(source, "", front, name)
    color = node(unreal.MaterialExpressionComponentMask, -350, 0, r=True, g=True, b=True, a=False)
    pane = node(unreal.MaterialExpressionComponentMask, -350, 200, r=False, g=False, b=False, a=True)
    for mask in (color, pane):
        editing.connect_material_expressions(front, "", mask, "")
    strength = node(unreal.MaterialExpressionScalarParameter, -350, 100, parameter_name="Strength", default_value=2.2)
    light = node(unreal.MaterialExpressionMultiply, -150, 0)
    editing.connect_material_expressions(color, "", light, "A")
    editing.connect_material_expressions(strength, "", light, "B")
    rough = node(unreal.MaterialExpressionLinearInterpolate, -150, 250, const_a=0.5, const_b=0.08)
    editing.connect_material_expressions(pane, "", rough, "Alpha")
    base = node(unreal.MaterialExpressionConstant3Vector, -150, -200, constant=unreal.LinearColor(0.025, 0.03, 0.045, 1))
    metal = node(unreal.MaterialExpressionConstant, -150, 400, r=0.6)
    output = unreal.MaterialProperty
    for source, target in ((base, output.MP_BASE_COLOR), (light, output.MP_EMISSIVE_COLOR), (rough, output.MP_ROUGHNESS), (metal, output.MP_METALLIC)):
        editing.connect_material_property(source, "", target)
    editing.recompile_material(material)
    library.save_loaded_asset(material)


# Light and dark leaves side by side, from where they are on the texture.
LEAVES = """
float pick = sin(UV.x * 23.0 + sin(UV.y * 17.0) * 2.0) * 0.5 + 0.5;
return lerp(float3(0.018, 0.075, 0.02), float3(0.11, 0.20, 0.03), pick * pick);
"""


def leaves():
    """Leaves that let some light through."""
    path = MATERIALS + "M_Leaf"
    if library.does_asset_exist(path):
        return
    material = assets.create_asset("M_Leaf", MATERIALS[:-1], unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    material.set_editor_property("two_sided", True)
    slot = unreal.CustomInput()
    slot.set_editor_property("input_name", "UV")
    color = editing.create_material_expression(material, unreal.MaterialExpressionCustom, -500, 0)
    for name, value in (("code", LEAVES), ("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3), ("inputs", [slot])):
        color.set_editor_property(name, value)
    place = editing.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -800, 0)
    rough = editing.create_material_expression(material, unreal.MaterialExpressionConstant, -500, 300)
    rough.set_editor_property("r", 0.55)
    output = unreal.MaterialProperty
    if not editing.connect_material_expressions(place, "", color, "UV"):
        raise RuntimeError("No pin UV")
    for source, target in ((color, output.MP_BASE_COLOR), (color, output.MP_SUBSURFACE_COLOR), (rough, output.MP_ROUGHNESS)):
        editing.connect_material_property(source, "", target)
    editing.recompile_material(material)
    library.save_loaded_asset(material)


def is_current(file, name):
    asset = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + "Models/%s.uasset" % name
    return os.path.exists(asset) and os.path.getmtime(asset) >= os.path.getmtime(file)


def read(file):
    """Imports one file as one mesh, without materials of its own."""
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.material_pipeline.set_editor_property("import_materials", False)
    pipeline.material_pipeline.texture_pipeline.set_editor_property("import_textures", False)
    pipeline.mesh_pipeline.set_editor_property("build_nanite", True)
    pipeline.mesh_pipeline.set_editor_property("collision", False)
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(pipeline)
    task = unreal.AssetImportTask()
    task.filename = file
    task.destination_path = FOLDER
    task.automated = task.replace_existing = task.save = True
    task.options = options
    assets.import_asset_tasks([task])


look("MI_Shell", (0.62, 0.66, 0.72), 0.25, 0.0)
look("MI_Dark", (0.02, 0.023, 0.03), 0.35, 0.85)
look("MI_Rubber", (0.012, 0.012, 0.014), 0.75, 0.0)
look("MI_City", (0.02, 0.023, 0.03), 0.7, 0.2)
look("MI_Glass", (0.003, 0.004, 0.006), 0.05, 0.0)
look("MI_Bark", (0.09, 0.06, 0.045), 0.85, 0.0)
look("MI_Soil", (0.03, 0.02, 0.014), 0.95, 0.0)

windows()
leaves()

done = []
for file in sorted(glob.glob(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Models/*.fbx")):
    name = os.path.splitext(os.path.basename(file))[0]
    if is_current(file, name):
        continue
    read(file)
    mesh = library.load_asset(FOLDER + "/" + name)
    # The models bring their own normals, which keep flat plates flat.
    settings = meshes.get_lod_build_settings(mesh, 0)
    settings.recompute_normals = False
    meshes.set_lod_build_settings(mesh, 0, settings)
    for index, slot in enumerate(mesh.static_materials):
        mesh.set_material(index, library.load_asset(MATERIALS + SLOTS[str(slot.material_slot_name)]))
    library.save_loaded_asset(mesh)
    box = mesh.get_bounding_box()
    size = box.max - box.min
    done.append("%s %.0f x %.0f x %.0f cm, %d slots" % (name, size.x, size.y, size.z, len(mesh.static_materials)))
# New models change the materials and the levels that use them.
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("Models: " + "; ".join(done))
