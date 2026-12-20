# Copyright Remne Technologies AB.
"""Models the runner: a small, friendly robot on one big wheel.

Three parts, as the game moves each on its own. The wheel turns around its
axle, the body leans around the axle too, and the head turns on the neck.
"""

import math

import bmesh
import bpy
from mathutils import Matrix

import shapes
from shapes import Model, ball, box, lathe, pillow, ring, rod

WHEEL_RADIUS = 0.34
NECK = 0.77  # above the axle


def wheel(scene):
    model = Model("SM_RunnerWheel", scene)
    half = 0.085
    tire = [(0.255, -half), (0.30, -half - 0.006), (0.327, -0.062), (WHEEL_RADIUS, -0.03), (WHEEL_RADIUS, 0.03), (0.327, 0.062), (0.30, half + 0.006), (0.255, half)]
    # Slanted grooves show how fast it turns.
    grooves = []
    for step in range(22):
        for side in (-1, 1):
            groove = box((0.016, 0.075, 0.05), (0, side * 0.052, WHEEL_RADIUS))
            bmesh.ops.rotate(groove, verts=groove.verts, cent=(0, side * 0.052, WHEEL_RADIUS), matrix=Matrix.Rotation(side * 0.5, 3, "Z"))
            bmesh.ops.rotate(groove, verts=groove.verts, matrix=Matrix.Rotation(2 * math.pi * (step + (side + 1) / 4) / 22, 3, "Y"))
            grooves.append(groove)
    cutter = bmesh.new()
    for groove in grooves:
        mesh = bpy.data.meshes.new("groove")
        groove.to_mesh(mesh)
        groove.free()
        cutter.from_mesh(mesh)
        bpy.data.meshes.remove(mesh)
    model.add(lathe(tire, 96, "Y"), "Rubber", cut=[cutter])
    # The rim, with a ring of light on each side.
    rim = [(0.215, -0.07), (0.262, -0.08), (0.262, 0.08), (0.215, 0.07)]
    model.add(lathe(rim, 96, "Y"), "Dark", bevel=0.006)

    def side_parts(side):
        model.add(ring(0.243, 0.011, "Y", (0, side * 0.081, 0), 96), "Glow")
        model.add(rod(0.062, 0.03, "Y", (0, side * 0.062, 0), 48), "Shell", bevel=0.008)
        model.add(rod(0.03, 0.012, "Y", (0, side * 0.079, 0), 32), "Glow", bevel=0.003)

    model.mirrored(side_parts)
    model.add(rod(0.05, 0.12, "Y", segments=48), "Dark", bevel=0.005)
    for step in range(5):
        spoke = box((0.05, 0.075, 0.19), (0, 0, 0.135))
        for vert in spoke.verts:
            if vert.co.z > 0.135:
                vert.co.x *= 0.62
                vert.co.y *= 1.35
        model.add(spoke, "Shell", turn=(0, 72 * step, 0), bevel=0.012)
    return model.finish()


def body(scene):
    model = Model("SM_RunnerBody", scene)

    def fork(side):
        # The two legs that hold the axle, with light along them.
        leg = box((0.085, 0.034, 0.44), (0, 0, 0.2))
        for vert in leg.verts:
            if vert.co.z < 0:
                vert.co.x *= 0.72
        model.add(leg, "Shell", (0, side * 0.128, 0), (side * -3, -7, 0), bevel=0.013)
        model.add(box((0.02, 0.008, 0.25), (0, side * 0.018, 0.2)), "Glow", (0, side * 0.128, 0), (side * -3, -7, 0), bevel=0.003)
        model.add(rod(0.052, 0.045, "Y", (0, side * 0.125, 0), 40), "Dark", bevel=0.008)
        model.add(rod(0.028, 0.05, "Y", (0, side * 0.132, 0), 32), "Shell", bevel=0.006)
        # Shoulders with small arms, held back like a runner's.
        model.add(ball((0.1, 0.085, 0.1), (0, side * 0.222, 0.645), 32), "Dark")
        model.add(pillow((0.085, 0.062, 0.2), softness=0.65, cuts=10), "Shell", (-0.045, side * 0.262, 0.565), (side * 8, 32, 0))
        model.add(pillow((0.062, 0.05, 0.09), softness=0.8, cuts=8), "Dark", (-0.1, side * 0.276, 0.475), (side * 8, 40, 0))
        # The jets for the dash.
        model.add(rod(0.05, 0.12, "X", (-0.205, side * 0.075, 0.555), 40, end=0.04), "Dark", bevel=0.007)
        model.add(rod(0.032, 0.012, "X", (-0.263, side * 0.075, 0.555), 32), "Glow", bevel=0.003)

    # The round body, opened in front for the light and with a gap around the belt.
    size = (0.43, 0.42, 0.44)
    place = (0, 0, 0.575)
    belt = lathe([(0.17, -0.011), (0.3, -0.011), (0.3, 0.011), (0.17, 0.011)], 96)
    bmesh.ops.translate(belt, verts=belt.verts, vec=(0, 0, 0.53))
    model.add(pillow(size, place, 0.88, 28), "Shell", cut=[belt, rod(0.062, 0.2, "X", (0.2, 0, 0.625), 48)], bevel=0.004, segments=2)
    model.add(pillow(tuple(side * 0.94 for side in size), place, 0.88, 20), "Dark")
    # Its heart: a ring of light around a dark lens.
    model.add(ring(0.047, 0.008, "X", (0.206, 0, 0.625), 48), "Glow")
    model.add(ball((0.03, 0.078, 0.078), (0.2, 0, 0.625), 32), "Glass")
    # Backpack.
    model.add(pillow((0.13, 0.24, 0.24), (-0.175, 0, 0.6), 0.35, 14), "Dark")
    model.add(box((0.012, 0.12, 0.014), (-0.241, 0, 0.66)), "Glow", bevel=0.003)
    # A fender over the wheel.
    fender = bmesh.new()
    arc, steps = math.radians(50), 24
    rows = []
    for step in range(steps + 1):
        turn = -arc + 2 * arc * step / steps - 0.12
        rows.append([fender.verts.new((radius * math.sin(turn), y, radius * math.cos(turn))) for radius, y in ((0.362, -0.1), (0.385, -0.075), (0.385, 0.075), (0.362, 0.1), (0.356, 0.1), (0.356, -0.1))])
    for here, there in zip(rows, rows[1:]):
        for index in range(6):
            fender.faces.new((here[index], here[(index + 1) % 6], there[(index + 1) % 6], there[index]))
    fender.faces.new(rows[0])
    fender.faces.new(rows[-1])
    bmesh.ops.recalc_face_normals(fender, faces=fender.faces)
    model.add(fender, "Dark", bevel=0.004, segments=2)
    model.mirrored(fork)
    # The neck, up to where the head turns.
    for step in range(3):
        model.add(rod(0.062 - 0.006 * step, 0.018, "Z", (0, 0, NECK + 0.002 + 0.02 * step), 40), "Dark", bevel=0.005)
    return model.finish()


def head(scene):
    """Around the neck's end."""
    model = Model("SM_RunnerHead", scene)
    size = (0.37, 0.45, 0.31)
    place = (0.015, 0, 0.17)

    def skull(scale, softness=0.6):
        return pillow(tuple(side * scale for side in size), place, softness, 28)

    # The face: a band of dark glass, set into the shell.
    def face_area(grow, depth):
        area = pillow((depth, 0.37 + grow, 0.185 + grow), (0.015 + depth / 2 + 0.03, 0, 0.175), 0.3, 14)
        return area

    model.add(skull(1), "Shell", cut=[face_area(0.012, 0.4)], bevel=0.005, segments=2)
    model.add(skull(0.965), "Glass")

    def side_parts(side):
        # Friendly eyes: upright, round and glowing.
        eye = pillow((0.3, 0.052, 0.09), (0.2, side * 0.078, 0.18), 0.75, 10)
        model.add(skull(0.975), "Glow", keep=eye)
        # Ears, with antennas that point back.
        model.add(rod(0.066, 0.04, "Y", (0.0, side * 0.228, 0.17), 48), "Dark", bevel=0.01)
        model.add(ring(0.042, 0.007, "Y", (0.0, side * 0.249, 0.17), 48), "Glow")
        model.add(rod(0.011, 0.17, "Z", (0, 0, 0.085), 16, end=0.006), "Dark", (-0.01, side * 0.236, 0.21), (side * -8, -34, 0))
        model.add(ball((0.026, 0.026, 0.026), (0, 0, 0.175), 20), "Glow", (-0.01, side * 0.236, 0.21), (side * -8, -34, 0))

    model.mirrored(side_parts)
    # A crest along the top and a collar below.
    model.add(skull(1.03), "Dark", keep=box((0.26, 0.05, 0.2), (-0.06, 0, 0.3)), bevel=0.003, segments=2)
    model.add(rod(0.08, 0.04, "Z", (0, 0, 0.022), 40, end=0.1), "Dark", bevel=0.006)
    return model.finish()


def build():
    """The robot in a scene of its own, put together as in the game."""
    scene = shapes.new_scene("Runner")
    parts = [wheel(scene), body(scene), head(scene)]
    parts[2].location.z = NECK + 0.035
    return scene, parts
