# Copyright Remne Technologies AB.
"""Models a hanging garden: a floating tray with bushes, vines, a tree and flowers that glow."""

import math
import random

import bmesh
from mathutils import Matrix, Vector

import shapes
from kit import extruded
from shapes import Model, box, lathe, ring, rod

LENGTH, WIDTH = 9.0, 3.6


def leaf(shape, place, out, size, chance):
    """One leaf, folded along its middle and hanging a little from where it grows."""
    out = (Vector(out) + Vector([chance.uniform(-0.7, 0.7) for _ in range(3)])).normalized()
    side = out.cross(Vector((chance.uniform(-1, 1), chance.uniform(-1, 1), 1.2)))
    if side.length < 0.01:
        side = Vector((1, 0, 0))
    side.normalize()
    up = side.cross(out)
    place = Vector(place)
    size *= chance.uniform(0.7, 1.3)
    points = [place, place + out * size * 0.45 + side * size * 0.26 + up * size * 0.1, place + out * size - Vector((0, 0, size * 0.18)), place + out * size * 0.45 - side * size * 0.26 + up * size * 0.1]
    verts = [shape.verts.new(point) for point in points]
    shape.faces.new((verts[0], verts[1], verts[2]))
    shape.faces.new((verts[0], verts[2], verts[3]))


def crown(shape, middle, size, leaves, leaf_size, chance):
    """Leaves around an ellipsoid of the full size, more of them above than below."""
    for _ in range(leaves):
        way = Vector([chance.gauss(0, 1) for _ in range(3)]).normalized()
        if way.z < -0.35:
            way.z *= -1
        depth = chance.uniform(0.72, 1.0)
        place = [cent + part * half / 2 * depth for cent, part, half in zip(middle, way, size)]
        leaf(shape, place, way, leaf_size, chance)


def garden(scene, name, seed):
    chance = random.Random(seed)
    model = Model(name, scene)
    half = WIDTH / 2
    hull = [(-half, 0), (-half, -0.25), (-half + 0.7, -0.95), (half - 0.7, -0.95), (half, -0.25), (half, 0)]
    model.add(extruded(hull, LENGTH), "Panel", bevel=0.05)
    for side in (-1, 1):
        model.add(box((LENGTH + 0.2, 0.22, 0.42), (0, side * half, 0.08)), "Dark", bevel=0.04)
        model.add(box((0.22, WIDTH + 0.2, 0.42), (side * LENGTH / 2, 0, 0.08)), "Dark", bevel=0.04)
        model.add(box((LENGTH - 0.6, 0.05, 0.07), (0, side * (half + 0.12), -0.05)), "Glow")
        model.add(lathe([(0, 0), (0.5, 0), (0.6, -0.12), (0.45, -0.4), (0, -0.4)], 40), "Dark", (side * 2.8, 0, -0.95), bevel=0.02)
        model.add(ring(0.36, 0.04, "Z", (side * 2.8, 0, -1.36), 48), "Glow")
    model.add(box((LENGTH - 0.2, WIDTH - 0.2, 0.2), (0, 0, 0.08)), "Soil")

    green = bmesh.new()
    flowers = bmesh.new()
    # Bushes along both edges, so that the robot's side is never bare.
    for side in (-1, 1):
        along = -LENGTH / 2 + 0.6
        while along < LENGTH / 2 - 0.4:
            wide = chance.uniform(0.9, 1.5)
            high = chance.uniform(0.7, 1.25)
            middle = (along, side * (half - 0.55), 0.25 + high * 0.3)
            crown(green, middle, (wide, 1.1, high), int(330 * wide * high), 0.17, chance)
            for _ in range(chance.randint(1, 5)):
                way = Vector((chance.uniform(-1, 1), chance.uniform(-1, 1), 1)).normalized()
                place = [cent + part * size / 2 * 1.08 for cent, part, size in zip(middle, way, (wide, 1.1, high))]
                bmesh.ops.create_icosphere(flowers, subdivisions=1, radius=chance.uniform(0.025, 0.05), matrix=Matrix.Translation(place))
            along += wide * 0.75
    # Vines over the edges.
    for _ in range(46):
        side = chance.choice((-1, 1))
        place = Vector((chance.uniform(-LENGTH / 2 + 0.2, LENGTH / 2 - 0.2), side * (half + 0.14), 0.25))
        sway = chance.uniform(0, 6.28)
        for step in range(int(chance.uniform(0.8, 3.6) / 0.075)):
            place += Vector((math.sin(sway + step * 0.22) * 0.012, side * 0.035 * math.exp(-step * 0.2), -0.075))
            for _ in range(2):
                leaf(green, place, (chance.uniform(-1, 1), side * 0.8, -0.5), 0.13, chance)
    # A tree that leans to one side.
    foot = Vector((chance.uniform(-1.6, 1.6), 0, 0.15))
    lean = Vector((chance.uniform(-0.35, 0.35), chance.uniform(-0.12, 0.12), 1)).normalized()
    top = foot + lean * 2.5

    def branch(start, end, thick):
        way = end - start
        turn = way.to_track_quat("Z", "Y").to_matrix().to_4x4()
        shape = rod(thick, way.length, "Z", (0, 0, way.length / 2), 12, end=thick * 0.55)
        bmesh.ops.transform(shape, matrix=Matrix.Translation(start) @ turn, verts=shape.verts)
        model.add(shape, "Bark")

    branch(foot, top, 0.15)
    for step in range(6):
        angle = step * 1.05 + chance.uniform(-0.3, 0.3)
        start = foot + lean * chance.uniform(1.5, 2.4)
        end = start + Vector((math.cos(angle) * 1.15, math.sin(angle) * 0.85, chance.uniform(0.5, 1.1)))
        branch(start, end, 0.07)
        crown(green, end + Vector((0, 0, 0.15)), (1.7, 1.45, 0.95), 620, 0.2, chance)
    crown(green, top + Vector((0, 0, 0.7)), (1.9, 1.7, 1.1), 800, 0.2, chance)
    model.add(green, "Leaf")
    model.add(flowers, "Glow")
    return model.finish(texel=2)


def build():
    shapes.LOOKS["Leaf"] = dict(color=(0.06, 0.16, 0.035), roughness=0.55, metallic=0.0)
    shapes.LOOKS["Bark"] = dict(color=(0.09, 0.06, 0.045), roughness=0.85, metallic=0.0)
    shapes.LOOKS["Soil"] = dict(color=(0.03, 0.02, 0.014), roughness=0.95, metallic=0.0)
    scene = shapes.new_scene("Garden")
    return scene, [garden(scene, "SM_GardenA", 3), garden(scene, "SM_GardenB", 11)]
