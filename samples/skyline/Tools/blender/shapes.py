# Copyright Remne Technologies AB.
"""Helpers to model with code in Blender. Sizes are in meters, X is forward and Z is up."""

import math
import os

import bmesh
import bpy
from mathutils import Matrix, Vector

# Colors to judge a model by in Blender. In Unreal the slots get the game's own materials.
LOOKS = {
    "Shell": dict(color=(0.75, 0.78, 0.82), roughness=0.28, metallic=0.0, coat=0.6),
    "Dark": dict(color=(0.035, 0.04, 0.05), roughness=0.38, metallic=0.85),
    "Panel": dict(color=(0.09, 0.1, 0.125), roughness=0.34, metallic=0.7),
    "Rubber": dict(color=(0.015, 0.016, 0.018), roughness=0.75, metallic=0.0),
    "Glass": dict(color=(0.004, 0.005, 0.008), roughness=0.06, metallic=0.0, coat=1.0),
    "Glow": dict(color=(0, 0, 0), roughness=0.4, metallic=0.0, glow=(0.05, 0.7, 1.0), strength=9),
}


def material(name):
    found = bpy.data.materials.get(name)
    if found:
        return found
    look = LOOKS[name]
    made = bpy.data.materials.new(name)
    made.use_nodes = True
    surface = next(node for node in made.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    surface.inputs["Base Color"].default_value = (*look["color"], 1)
    surface.inputs["Roughness"].default_value = look["roughness"]
    surface.inputs["Metallic"].default_value = look["metallic"]
    surface.inputs["Coat Weight"].default_value = look.get("coat", 0)
    if "glow" in look:
        surface.inputs["Emission Color"].default_value = (*look["glow"], 1)
        surface.inputs["Emission Strength"].default_value = look["strength"]
    made.diffuse_color = (*look.get("glow", look["color"]), 1)
    return made


def new_scene(name):
    """An own scene, so that nothing else in the open file is touched."""
    old = bpy.data.scenes.get(name)
    scene = bpy.data.scenes.new(name)
    for window in bpy.context.window_manager.windows:
        window.scene = scene
    if old:
        for thing in list(old.objects):
            bpy.data.objects.remove(thing, do_unlink=True)
        bpy.data.scenes.remove(old)
        scene.name = name
    return scene


class Model:
    """Collects shapes, each with a material, and joins them to one object."""

    def __init__(self, name, scene):
        self.name = name
        self.scene = scene
        self.mesh = bmesh.new()
        self.slots = []

    def add(self, shape, look, place=(0, 0, 0), turn=(0, 0, 0), bevel=0.0, segments=3, smooth=0, cut=(), keep=None):
        """Adds a bmesh. `cut` is taken away from it, of `keep` only the common part stays."""
        mesh = bpy.data.meshes.new("part")
        shape.to_mesh(mesh)
        shape.free()
        part = bpy.data.objects.new("part", mesh)
        self.scene.collection.objects.link(part)
        helpers = []

        def combine(other, operation):
            other_mesh = bpy.data.meshes.new("helper")
            other.to_mesh(other_mesh)
            other.free()
            helper = bpy.data.objects.new("helper", other_mesh)
            self.scene.collection.objects.link(helper)
            helpers.append(helper)
            change = part.modifiers.new("combine", "BOOLEAN")
            change.operation = operation
            change.solver = "EXACT"
            change.object = helper

        if smooth:
            change = part.modifiers.new("round", "SUBSURF")
            change.levels = change.render_levels = smooth
        for other in cut:
            combine(other, "DIFFERENCE")
        if keep is not None:
            combine(keep, "INTERSECT")
        if bevel:
            change = part.modifiers.new("bevel", "BEVEL")
            change.width = bevel
            change.segments = segments
            change.limit_method = "ANGLE"
            change.angle_limit = math.radians(35)

        with bpy.context.temp_override(scene=self.scene, view_layer=self.scene.view_layers[0]):
            graph = self.scene.view_layers[0].depsgraph
            graph.update()
            done = bpy.data.meshes.new_from_object(part.evaluated_get(graph), depsgraph=graph)
        if not done.polygons:
            raise RuntimeError("%s: a %s part came out empty" % (self.name, look))
        done.transform(Matrix.Translation(Vector(place)) @ Matrix.Rotation(math.radians(turn[2]), 4, "Z") @ Matrix.Rotation(math.radians(turn[1]), 4, "Y") @ Matrix.Rotation(math.radians(turn[0]), 4, "X"))
        if look not in self.slots:
            self.slots.append(look)
        before = len(self.mesh.faces)
        self.mesh.from_mesh(done)
        self.mesh.faces.ensure_lookup_table()
        for face in self.mesh.faces[before:]:
            face.material_index = self.slots.index(look)
        for thing in [part, *helpers]:
            data = thing.data
            bpy.data.objects.remove(thing, do_unlink=True)
            bpy.data.meshes.remove(data)
        bpy.data.meshes.remove(done)
        return self

    def mirrored(self, build):
        """Calls build(side) for the right side (-1) and the left (1)."""
        for side in (-1, 1):
            build(side)
        return self

    def finish(self, sharp=38, texel=1.0):
        """Makes the object: smooth with sharp edges, box-mapped with `texel` meters to the texture."""
        mesh = self.mesh
        bmesh.ops.remove_doubles(mesh, verts=mesh.verts, dist=0.00001)
        bmesh.ops.triangulate(mesh, faces=[face for face in mesh.faces if len(face.verts) > 4])
        for face in mesh.faces:
            face.smooth = True
        for edge in mesh.edges:
            edge.smooth = len(edge.link_faces) == 2 and edge.calc_face_angle(0) < math.radians(sharp)
        uv = mesh.loops.layers.uv.verify()
        for face in mesh.faces:
            axis = max(range(3), key=lambda index: abs(face.normal[index]))
            across, up = ((1, 2), (0, 2), (0, 1))[axis]
            for loop in face.loops:
                loop[uv].uv = (loop.vert.co[across] / texel, loop.vert.co[up] / texel)
        old = bpy.data.meshes.get(self.name)
        if old and not old.users:
            bpy.data.meshes.remove(old)
        data = bpy.data.meshes.new(self.name)
        mesh.to_mesh(data)
        mesh.free()
        for slot in self.slots:
            data.materials.append(material(slot))
        thing = bpy.data.objects.new(self.name, data)
        self.scene.collection.objects.link(thing)
        change = thing.modifiers.new("normals", "WEIGHTED_NORMAL")
        change.keep_sharp = True
        return thing


def box(size, place=(0, 0, 0)):
    shape = bmesh.new()
    bmesh.ops.create_cube(shape, size=1)
    bmesh.ops.transform(shape, matrix=Matrix.Translation(Vector(place)) @ Matrix.Diagonal((*size, 1)), verts=shape.verts)
    return shape


def ball(size, place=(0, 0, 0), segments=48):
    """An ellipsoid of the full size."""
    shape = bmesh.new()
    bmesh.ops.create_uvsphere(shape, u_segments=segments, v_segments=segments // 2, radius=0.5)
    bmesh.ops.transform(shape, matrix=Matrix.Translation(Vector(place)) @ Matrix.Diagonal((*size, 1)), verts=shape.verts)
    return shape


def pillow(size, place=(0, 0, 0), softness=0.5, cuts=24):
    """Between a box (0) and an ellipsoid (1): a soft, round box."""
    shape = bmesh.new()
    bmesh.ops.create_cube(shape, size=2)
    bmesh.ops.subdivide_edges(shape, edges=shape.edges, cuts=cuts, use_grid_fill=True)
    power = 2 + (1 - softness) * 6
    for vert in shape.verts:
        length = sum(abs(value) ** power for value in vert.co) ** (1 / power)
        vert.co = Vector(value / length * half / 2 + offset for value, half, offset in zip(vert.co, size, place))
    return shape


def lathe(profile, segments=64, axis="Z"):
    """Turns (radius, height) points around an axis. A first and last radius of 0 closes it, else it is a ring."""
    shape = bmesh.new()
    rings = []
    for step in range(segments):
        angle = 2 * math.pi * step / segments
        rings.append([(radius * math.cos(angle), radius * math.sin(angle), height) for radius, height in profile])
    closed = profile[0][0] == 0 and profile[-1][0] == 0
    points = [[shape.verts.new(point) for point in ring] for ring in rings]
    count = len(profile)
    for step in range(segments):
        here, there = points[step], points[(step + 1) % segments]
        for index in range(count - 1 if closed else count):
            after = (index + 1) % count
            shape.faces.new((here[index], there[index], there[after], here[after]))
    bmesh.ops.remove_doubles(shape, verts=shape.verts, dist=0.000001)
    bmesh.ops.dissolve_degenerate(shape, edges=shape.edges, dist=0.000001)
    if axis == "Y":
        bmesh.ops.rotate(shape, verts=shape.verts, matrix=Matrix.Rotation(math.pi / 2, 3, "X"))
    elif axis == "X":
        bmesh.ops.rotate(shape, verts=shape.verts, matrix=Matrix.Rotation(math.pi / 2, 3, "Y"))
    bmesh.ops.recalc_face_normals(shape, faces=shape.faces)
    return shape


def rod(radius, length, axis="Z", place=(0, 0, 0), segments=32, end=None):
    """A cylinder, or a cone with another radius at its end."""
    far = radius if end is None else end
    shape = lathe([(0, -length / 2), (radius, -length / 2), (far, length / 2), (0, length / 2)], segments, axis)
    bmesh.ops.translate(shape, verts=shape.verts, vec=Vector(place))
    return shape


def ring(radius, thick, axis="Z", place=(0, 0, 0), segments=64, sides=12, flat=1.0):
    """A torus. `flat` squeezes it along its axis."""
    profile = [(radius + thick * math.cos(turn), thick * flat * math.sin(turn)) for turn in (2 * math.pi * side / sides for side in range(sides))]
    shape = lathe(profile, segments, axis)
    bmesh.ops.translate(shape, verts=shape.verts, vec=Vector(place))
    return shape


def export(things, folder):
    """One FBX file for each object, for Unreal."""
    os.makedirs(folder, exist_ok=True)
    layer = bpy.context.view_layer
    for thing in things:
        place = thing.location.copy()
        thing.location = (0, 0, 0)
        for other in layer.objects:
            other.select_set(other == thing)
        layer.objects.active = thing
        bpy.ops.export_scene.fbx(
            filepath=os.path.join(folder, thing.name + ".fbx"),
            use_selection=True,
            object_types={"MESH"},
            use_mesh_modifiers=True,
            mesh_smooth_type="FACE",
            use_tspace=True,
            add_leaf_bones=False,
            bake_anim=False,
        )
        thing.location = place


def studio(scene, target, distance, picture, angle=(62, 0, 125), size=(1100, 900), lens=70):
    """Lights a model and renders it to a file."""
    for thing in [thing for thing in scene.objects if thing.name.startswith("Studio")]:
        bpy.data.objects.remove(thing, do_unlink=True)
    target = Vector(target)

    def light(name, offset, power, color, width):
        data = bpy.data.lights.new("Studio" + name, "AREA")
        data.energy, data.color, data.size = power * distance * distance, color, width * distance
        thing = bpy.data.objects.new("Studio" + name, data)
        thing.location = target + Vector(offset) * distance
        thing.rotation_euler = (target - thing.location).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(thing)

    light("Key", (0.8, -0.9, 0.9), 22, (1, 0.8, 0.62), 0.5)
    light("Rim", (-0.9, 0.7, 0.6), 30, (0.5, 0.7, 1), 0.4)
    light("Fill", (0.6, 1.0, 0.2), 7, (1, 0.5, 0.8), 0.8)
    if scene.world is None:
        scene.world = bpy.data.worlds.get("Studio") or bpy.data.worlds.new("Studio")
        scene.world.use_nodes = True
        for node in scene.world.node_tree.nodes:
            if node.type == "BACKGROUND":
                node.inputs["Color"].default_value = (0.05, 0.06, 0.09, 1)
    data = bpy.data.cameras.new("StudioCamera")
    data.lens = lens
    camera = bpy.data.objects.new("StudioCamera", data)
    camera.rotation_euler = [math.radians(value) for value in angle]
    camera.location = target + camera.rotation_euler.to_matrix() @ Vector((0, 0, distance * lens / 36))
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.resolution_percentage = 100
    scene.render.filepath = picture
    scene.render.image_settings.file_format = "PNG"
    bpy.ops.render.render(write_still=True, scene=scene.name)
