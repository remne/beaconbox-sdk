# Copyright Remne Technologies AB.
"""Builds the course Cloudbreak from the models in /Game/Models.

Run it in the editor: Tools > Execute Python Script. It replaces the level
/Game/Courses/Cloudbreak.
"""

import math
import random

import unreal

LEVEL = "/Game/Courses/Cloudbreak"
MATERIALS = "/Game/Materials"
MODELS = "/Game/Models/"
CLOUD_DEPTH = 300000.0  # the ground lies this far below the course

assets = unreal.AssetToolsHelpers.get_asset_tools()
library = unreal.EditorAssetLibrary
editing = unreal.MaterialEditingLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)



def surface_material():
    """One material for everything: color, roughness, metal and glow."""
    path = MATERIALS + "/M_Surface"
    if library.does_asset_exist(path):
        return library.load_asset(path)
    material = assets.create_asset("M_Surface", MATERIALS, unreal.Material, unreal.MaterialFactoryNew())

    def parameter(kind, name, value, y, output):
        node = editing.create_material_expression(material, kind, -600, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", value)
        if output is not None:
            editing.connect_material_property(node, "", output)
        return node

    vector = unreal.MaterialExpressionVectorParameter
    scalar = unreal.MaterialExpressionScalarParameter
    parameter(vector, "Color", unreal.LinearColor(0.5, 0.5, 0.5, 1), 0, unreal.MaterialProperty.MP_BASE_COLOR)
    parameter(scalar, "Roughness", 0.5, 200, unreal.MaterialProperty.MP_ROUGHNESS)
    parameter(scalar, "Metallic", 0.0, 300, unreal.MaterialProperty.MP_METALLIC)
    glow = parameter(vector, "Glow", unreal.LinearColor(0, 0, 0, 1), 400, None)
    strength = parameter(scalar, "Strength", 0.0, 600, None)
    product = editing.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 450)
    editing.connect_material_expressions(glow, "", product, "A")
    editing.connect_material_expressions(strength, "", product, "B")
    editing.connect_material_property(product, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    editing.recompile_material(material)
    library.save_loaded_asset(material)
    return material


def look(name, color, roughness, metallic=0.0, glow=None, strength=0.0):
    path = MATERIALS + "/" + name
    if library.does_asset_exist(path):
        instance = library.load_asset(path)
    else:
        instance = assets.create_asset(name, MATERIALS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(instance, surface_material())
    editing.set_material_instance_vector_parameter_value(instance, "Color", unreal.LinearColor(*color, 1))
    editing.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
    editing.set_material_instance_scalar_parameter_value(instance, "Metallic", metallic)
    if glow:
        editing.set_material_instance_vector_parameter_value(instance, "Glow", unreal.LinearColor(*glow, 1))
        editing.set_material_instance_scalar_parameter_value(instance, "Strength", strength)
    library.save_loaded_asset(instance)
    return instance


def model(name, label, place, folder, yaw=0.0, scale=1.0, light=None):
    """Puts a model somewhere. It is for the eye only: nobody can touch it."""
    actor = actors.spawn_actor_from_object(library.load_asset(MODELS + name), unreal.Vector(*place), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    part = actor.static_mesh_component
    part.set_collision_profile_name("NoCollision")
    if light:
        part.set_material(part.get_material_index("Glow"), light)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


def piece(kind, label, place, folder, yaw, light, **sizes):
    """A platform or a wall, which builds itself from its size."""
    actor = actors.spawn_actor_from_class(kind, unreal.Vector(*place), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    actor.set_editor_property("light", light)
    for name, size in sizes.items():
        actor.set_editor_property(name, size)
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    return actor


class Spot:
    """A platform, to put things around it. `at` counts from its middle line and its beginning."""

    def __init__(self, course, length, width, turn):
        self.x, self.y, self.z, self.yaw = course.x, course.y, course.z, course.yaw
        self.length, self.width, self.turn = length, width, turn

    def at(self, ahead, side=0.0, up=0.0):
        return Course.at(self, ahead, side, up)


class Course:
    """Walks along the course and leaves platforms behind."""

    def __init__(self):
        self.x = self.y = self.z = 0.0
        self.yaw = 0.0
        self.count = 0
        self.gates = 0
        self.places = []  # where no tower may stand
        self.platforms = []  # for what stands on and around them

    def at(self, ahead, side=0.0, up=0.0):
        along = math.radians(self.yaw)
        return (
            self.x + math.cos(along) * ahead - math.sin(along) * side,
            self.y + math.sin(along) * ahead + math.cos(along) * side,
            self.z + up,
        )

    def move(self, ahead, side=0.0, up=0.0):
        self.x, self.y, self.z = self.at(ahead, side, up)

    def platform(self, length, width, gap=0.0, up=0.0, side=0.0, turn=0.0):
        """Jumps the gap, then puts a platform whose top is the new height."""
        self.move(gap, side, up)
        self.yaw += turn
        self.count += 1
        self.places.append(self.at(length / 2))
        self.platforms.append(Spot(self, length, width, turn))
        piece(unreal.Platform, "Platform%02d" % self.count, self.at(0), "Course/Platforms", self.yaw, CYAN, length=length, width=width)
        self.move(length)

    def gate(self, back=500.0):
        """A checkpoint on the platform just built."""
        self.gates += 1
        place = self.at(-back)
        gate = actors.spawn_actor_from_class(unreal.Checkpoint, unreal.Vector(*place), unreal.Rotator(roll=0, pitch=0, yaw=self.yaw))
        gate.set_editor_property("number", self.gates)
        gate.set_actor_label("Gate%d" % self.gates)
        gate.set_folder_path("Course/Gates")
        frame = gate.get_component_by_class(unreal.StaticMeshComponent)
        frame.set_material(frame.get_material_index("Glow"), MAGENTA)

    def wall(self, ahead, length, side, up=0.0):
        """A wall beside the way, to run on."""
        self.count += 1
        self.places.append(self.at(ahead + length / 2, side, up))
        piece(unreal.RunWall, "Wall%02d" % self.count, self.at(ahead, side, up - 200), "Course/Walls", self.yaw, ORANGE, length=length)


def build_course():
    course = Course()
    # The start: room for eight, then easy jumps.
    course.platform(2600, 1800)
    start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(500, 0, 100))
    start.set_folder_path("Course")
    course.platform(1200, 800, gap=700)
    course.platform(1000, 700, gap=800, up=120, side=250)
    course.platform(1000, 700, gap=800, up=120, side=-450)
    course.platform(1800, 1700, gap=850, up=-100, side=200)
    course.gate()

    # Walls: one to the left, then one to the right.
    course.wall(400, 2600, -380)
    course.wall(3300, 2600, 380, up=100)
    course.platform(1800, 1700, gap=6300, up=100)
    course.gate()

    # A falling curve.
    for _ in range(5):
        course.platform(900, 650, gap=650, up=-140, turn=20)
    # This one is too wide without a dash.
    course.platform(2000, 1700, gap=1750, up=-150)
    course.gate()

    # Up between two walls, from side to side.
    course.wall(500, 1900, -420, up=100)
    course.wall(1700, 1900, 420, up=350)
    course.wall(3000, 1900, -420, up=600)
    course.platform(1800, 1700, gap=5200, up=650)
    course.gate()

    # Steps in a zigzag.
    for index in range(6):
        course.platform(900, 560, gap=720, up=60, side=320 if index % 2 else -320)
    course.platform(1800, 1700, gap=750)
    course.gate()

    # A half circle upwards.
    for _ in range(10):
        course.platform(1000, 650, gap=680, up=100, turn=-18)
    course.platform(1800, 1700, gap=750, up=60)
    course.gate()

    # Three long walls.
    course.wall(400, 2600, 380)
    course.wall(3300, 2600, -380, up=100)
    course.wall(6200, 2600, 380, up=200)
    course.platform(1800, 1700, gap=9200, up=200)
    course.gate()

    # Two dashes, with just enough time between them.
    course.platform(2200, 900, gap=1750, up=-100)
    course.platform(2200, 900, gap=1750, up=-100)

    # Down from side to side, then the long jump to the finish.
    for index in range(8):
        course.platform(1000, 560, gap=850, up=-160, side=380 if index % 2 else -380)
    course.platform(2400, 900, gap=850, up=-100)
    course.platform(3600, 2000, gap=2300, up=-900)
    course.gate(1400)
    return course


def build_city(course):
    """Towers that rise out of the clouds around the course, with room between them."""
    chance = random.Random(7)
    middle = [sum(place[axis] for place in course.places) / len(course.places) for axis in (0, 1)]
    kinds = ("SM_TowerFins", "SM_TowerRound", "SM_TowerSplit")
    towers = []
    for index in range(600):
        angle = chance.uniform(0, 2 * math.pi)
        distance = 4000 + 106000 * chance.random() ** 0.8
        scale = chance.uniform(1.2, 3.2)
        top = chance.uniform(-9000, 9000)
        x, y = middle[0] + math.cos(angle) * distance, middle[1] + math.sin(angle) * distance
        if min(math.dist((x, y), place[:2]) for place in course.places) < 1600 * scale + 2500:
            continue
        if any(math.dist((x, y), other[:2]) < 1500 * (scale + other[2]) for other in towers):
            continue
        towers.append((x, y, scale))
        yaw = chance.choice((0, 15, 30, 45))
        light = chance.choice((CITY_CYAN, CITY_MAGENTA, CITY_ORANGE))
        parts = [model(chance.choice(kinds), "Tower%03d" % index, (x, y, top), "City", yaw, scale, light)]
        # Shafts below it, down into the clouds.
        below = top - 5800 * scale
        for part in range(5):
            if below > -60000:
                parts.append(model("SM_TowerShaft", "Shaft%03d" % index, (x, y, below), "City", yaw, scale, light))
                below -= 12000 * scale
        for number, part in enumerate(parts):
            # So that every part has other windows lit.
            part.static_mesh_component.set_default_custom_primitive_data_float(0, index * 8 + number)


def hologram(name, picture, color, speed=0.0):
    """Light in the air, from a picture in Textures/. With a speed it runs to the side."""
    path = MATERIALS + "/MI_Sign" + name
    texture = MATERIALS + "/T_Sign" + picture
    if not library.does_asset_exist(texture):
        task = unreal.AssetImportTask()
        task.filename = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Textures/T_Sign%s.png" % picture
        task.destination_path = MATERIALS
        task.automated = task.save = True
        assets.import_asset_tasks([task])
    if library.does_asset_exist(path):
        return library.load_asset(path)
    instance = assets.create_asset("MI_Sign" + name, MATERIALS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(instance, hologram_material())
    editing.set_material_instance_texture_parameter_value(instance, "Picture", library.load_asset(texture))
    editing.set_material_instance_vector_parameter_value(instance, "Color", unreal.LinearColor(*color, 1))
    editing.set_material_instance_scalar_parameter_value(instance, "Speed", speed)
    library.save_loaded_asset(instance)
    return instance


def hologram_material():
    path = MATERIALS + "/M_Hologram"
    if library.does_asset_exist(path):
        return library.load_asset(path)
    material = assets.create_asset("M_Hologram", MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    for name, value in (("blend_mode", unreal.BlendMode.BLEND_ADDITIVE), ("shading_model", unreal.MaterialShadingModel.MSM_UNLIT), ("two_sided", True)):
        material.set_editor_property(name, value)

    def node(kind, x, y, **values):
        made = editing.create_material_expression(material, kind, x, y)
        for name, value in values.items():
            made.set_editor_property(name, value)
        return made

    def custom(x, y, code, size, **sources):
        slots = []
        for name in sources:
            slot = unreal.CustomInput()
            slot.set_editor_property("input_name", name)
            slots.append(slot)
        made = node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=size, inputs=slots)
        for name, (source, pin) in sources.items():
            if not editing.connect_material_expressions(source, pin, made, name):
                raise RuntimeError("No such pin: %s %s" % (name, pin))
        return made

    place = node(unreal.MaterialExpressionTextureCoordinate, -1200, 0)
    time = node(unreal.MaterialExpressionTime, -1200, 100)
    speed = node(unreal.MaterialExpressionScalarParameter, -1200, 200, parameter_name="Speed", default_value=0.0)
    moved = custom(-900, 0, "return float2(UV.x - Time * Speed, UV.y);", unreal.CustomMaterialOutputType.CMOT_FLOAT2, UV=(place, ""), Time=(time, ""), Speed=(speed, ""))
    picture = node(unreal.MaterialExpressionTextureSampleParameter2D, -650, 0, parameter_name="Picture")
    if not editing.connect_material_expressions(moved, "", picture, "UVs"):
        raise RuntimeError("No pin UVs")
    color = node(unreal.MaterialExpressionVectorParameter, -650, 300, parameter_name="Color", default_value=unreal.LinearColor(0.05, 0.7, 1, 1))
    # Lines as on a screen. Far away, where they would glitter, they blend.
    light = custom(-300, 0, """
float lines = UV.y * 60;
float line_light = lerp(1, 0.55 + 0.45 * smoothstep(0.1, 0.4, abs(frac(lines) - 0.5) * 2), saturate(1 - fwidth(lines) * 2));
return Color * (Light * 14 + 0.12) * line_light;
""", unreal.CustomMaterialOutputType.CMOT_FLOAT3, UV=(place, ""), Light=(picture, "R"), Color=(color, ""))
    editing.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    editing.recompile_material(material)
    library.save_loaded_asset(material)
    return material


def put_sign(label, spot, ahead, side, up, turn, scale, picture):
    """A hologram in its frame, to be read by those who arrive."""
    place = spot.at(ahead, side, up)
    yaw = spot.yaw + turn
    model("SM_Sign", label, place, "Decor/Signs", yaw, scale, picture[1])
    right = unreal.Vector(-math.sin(math.radians(yaw)), math.cos(math.radians(yaw)), 0)
    facing = unreal.MathLibrary.make_rot_from_xy(right, unreal.Vector(0, 0, -1))
    plane = actors.spawn_actor_from_object(library.load_asset("/Engine/BasicShapes/Plane"), unreal.Vector(*place), facing)
    plane.set_actor_scale3d(unreal.Vector(7.4 * scale, 2.9 * scale, 1))
    part = plane.static_mesh_component
    part.set_collision_profile_name("NoCollision")
    part.set_editor_property("cast_shadow", False)
    part.set_material(0, picture[0])
    plane.set_actor_label(label + "Light")
    plane.set_folder_path("Decor/Signs")


def decorate(course):
    """Lamps, machines, gardens and signs around the course. Nothing stands where somebody runs."""
    cyan, magenta, orange = (0.05, 0.7, 1.0), (1.0, 0.08, 0.55), (1.0, 0.16, 0.015)
    left = (hologram("Left", "Left", orange, -0.12), CITY_ORANGE)
    right = (hologram("Right", "Right", orange, 0.12), CITY_ORANGE)
    boards = [(hologram(name, name, color), light) for name, color, light in (
        ("Skyline", magenta, CITY_MAGENTA), ("Beacon", cyan, CITY_CYAN), ("Noodles", orange, CITY_ORANGE), ("Wheels", magenta, CITY_MAGENTA))]
    steam = library.load_asset("/Game/Effects/NS_Steam")
    wide = [spot for spot in course.platforms if spot.width >= 1700]
    for number, spot in enumerate(wide):
        edge = spot.width / 2 - 55
        for step in range(int((spot.length - 200) // 800) + 1):
            for side in (-1, 1):
                model("SM_Beacon", "Beacon%d" % number, spot.at(100 + 800 * step, side * edge), "Decor/Beacons", spot.yaw, 1.0, CYAN)
        for side in (-1, 1):
            place = spot.at(420, side * (edge - 110))
            machine = model("SM_Vent", "Vent%d" % number, place, "Decor/Vents", spot.yaw + 90 * side, 1.0, ORANGE)
            machine.static_mesh_component.set_collision_profile_name("BlockAll")
            cloud = actors.spawn_actor_from_object(steam, unreal.Vector(place[0], place[1], place[2] + 90))
            cloud.set_actor_label("Steam%d" % number)
            cloud.set_folder_path("Decor/Vents")
        # Not at the start, where the sides stay open for the view.
        if number > 0:
            for side in (-1, 1):
                kind = "SM_GardenA" if (number + (side > 0)) % 2 else "SM_GardenB"
                light = MAGENTA if number % 2 else CYAN
                model(kind, "Garden%d" % number, spot.at(spot.length * 0.55, side * (spot.width / 2 + 330), -60), "Decor/Gardens", spot.yaw + (0 if side > 0 else 180), 1.15, light)
            board = boards[number % len(boards)]
            side = 1 if number % 2 else -1
            put_sign("Board%d" % number, spot, spot.length + 900, side * 2300, 1000, side * 28, 2.4, board)
    # Arrows along the outside of the curves.
    for number, spot in enumerate(course.platforms):
        if spot.turn and number % 2 == 0:
            outside = -1 if spot.turn > 0 else 1
            put_sign("Arrows%d" % number, spot, spot.length * 0.9, outside * (spot.width / 2 + 420), 260, outside * 24, 0.9, right if spot.turn > 0 else left)


def cloud_sea():
    """The engine's clouds, closed to a sea."""
    path = MATERIALS + "/MI_CloudSea"
    if library.does_asset_exist(path):
        instance = library.load_asset(path)
    else:
        instance = assets.create_asset("MI_CloudSea", MATERIALS, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    editing.set_material_instance_parent(instance, library.load_asset("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst"))
    for name, value in (("Cloud_GlobalCoverage", 0.25), ("Cloud_GlobalDensity", 0.03), ("Layout_CloudGlobalScale", 60.0)):
        editing.set_material_instance_scalar_parameter_value(instance, name, value)
    library.save_loaded_asset(instance)
    return instance


def build_sky():
    """A low sun over a sea of clouds."""
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), unreal.Rotator(roll=0, pitch=-3.2, yaw=200))
    light = sun.light_component
    light.set_mobility(unreal.ComponentMobility.MOVABLE)
    light.set_editor_property("intensity", 12.0)
    light.set_editor_property("atmosphere_sun_light", True)
    light.set_editor_property("volumetric_scattering_intensity", 2.0)
    light.set_editor_property("cast_cloud_shadows", True)
    # The light shafts come from the fog. The sun's own ones flicker behind moving edges.
    light.set_editor_property("enable_light_shaft_bloom", False)

    down = unreal.Vector(0, 0, -CLOUD_DEPTH)
    atmosphere = actors.spawn_actor_from_class(unreal.SkyAtmosphere, down)
    air = atmosphere.get_component_by_class(unreal.SkyAtmosphereComponent)
    air.set_editor_property("transform_mode", unreal.SkyAtmosphereTransformMode.PLANET_TOP_AT_COMPONENT_TRANSFORM)

    clouds = actors.spawn_actor_from_class(unreal.VolumetricCloud, down)
    layer = clouds.get_component_by_class(unreal.VolumetricCloudComponent)
    layer.set_editor_property("layer_bottom_altitude", 1.35)
    layer.set_editor_property("layer_height", 1.55)
    layer.set_editor_property("material", cloud_sea())

    sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1000))
    sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property("real_time_capture", True)

    fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, -20000))
    haze = fog.component
    haze.set_editor_property("fog_density", 0.004)
    haze.set_editor_property("fog_height_falloff", 0.03)
    haze.set_editor_property("enable_volumetric_fog", True)

    grade = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    grade.set_editor_property("unbound", True)
    settings = grade.get_editor_property("settings")
    for name, value in (
        ("bloom_intensity", 0.8),
        ("vignette_intensity", 0.35),
        ("auto_exposure_min_brightness", 0.0),
        ("auto_exposure_max_brightness", 8.0),
        ("lumen_final_gather_quality", 2.0),
        ("lumen_reflection_quality", 2.0),
    ):
        settings.set_editor_property("override_" + name, True)
        settings.set_editor_property(name, value)
    settings.set_editor_property("override_color_saturation", True)
    settings.set_editor_property("color_saturation", unreal.Vector4(1.18, 1.18, 1.18, 1))
    grade.set_editor_property("settings", settings)
    for actor in (sun, atmosphere, clouds, sky, fog, grade):
        actor.set_folder_path("Sky")


look("MI_Panel", (0.055, 0.065, 0.085), 0.28, 0.6)
CYAN = look("MI_LightCyan", (0, 0, 0), 0.4, glow=(0.05, 0.7, 1.0), strength=25)
MAGENTA = look("MI_LightMagenta", (0, 0, 0), 0.4, glow=(1.0, 0.08, 0.55), strength=25)
ORANGE = look("MI_LightOrange", (0, 0, 0), 0.4, glow=(1.0, 0.16, 0.015), strength=25)
CITY_CYAN = look("MI_CityCyan", (0, 0, 0), 0.4, glow=(0.05, 0.7, 1.0), strength=12)
CITY_MAGENTA = look("MI_CityMagenta", (0, 0, 0), 0.4, glow=(1.0, 0.08, 0.55), strength=12)
CITY_ORANGE = look("MI_CityOrange", (0, 0, 0), 0.4, glow=(1.0, 0.16, 0.015), strength=12)

if library.does_asset_exist(LEVEL):
    levels.load_level(LEVEL)
    actors.destroy_actors([actor for actor in actors.get_all_level_actors() if not isinstance(actor, (unreal.WorldSettings, unreal.Brush))])
else:
    levels.new_level(LEVEL)
build_sky()
finished = build_course()
build_city(finished)
decorate(finished)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("Cloudbreak: %d gates, %d platforms and walls" % (finished.gates, finished.count))
