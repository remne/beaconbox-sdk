# Copyright Remne Technologies AB.
"""Models the building pieces of the courses.

Platforms are put together from pieces of 4 x 4 m: middles, edges with light
and corners. Their top is at height 0, so a runner stands exactly on it.
"""

import math

import bmesh
from mathutils import Matrix

import shapes
from shapes import Model, box, lathe, ring, rod

TILE = 4.0
THICK = 1.2
GROOVE = 0.03


def turned(shape, turn, axis="Z", cent=(0, 0, 0)):
    bmesh.ops.rotate(shape, verts=shape.verts, cent=cent, matrix=Matrix.Rotation(math.radians(turn), 3, axis))
    return shape


def extruded(outline, length, axis="X"):
    """Pulls an outline of (across, up) points along X, centered."""
    shape = bmesh.new()
    ends = [[shape.verts.new((x, across, up)) for across, up in outline] for x in (-length / 2, length / 2)]
    count = len(outline)
    for index in range(count):
        after = (index + 1) % count
        shape.faces.new((ends[0][index], ends[0][after], ends[1][after], ends[1][index]))
    shape.faces.new(ends[0])
    shape.faces.new(ends[1])
    bmesh.ops.recalc_face_normals(shape, faces=shape.faces)
    return turned(shape, 90) if axis == "Y" else shape


def deck(model, size, grooves):
    """The plates to run on: flat on top, with fine gaps between them."""
    cuts = [box((length, wide, 2 * GROOVE), (x, y, 0)) for length, wide, x, y in grooves]
    model.add(box((size[0], size[1], 0.18), (0, 0, -0.09)), "Panel", cut=cuts, bevel=0.008, segments=2)


def tile(scene):
    """The middle of a platform."""
    model = Model("SM_Tile", scene)
    half = TILE / 2
    deck(model, (TILE, TILE), [(TILE + 1, GROOVE, 0, -0.66), (TILE + 1, GROOVE, 0, 1.2), (GROOVE, 1.86, 0.6, 0.27), (GROOVE, 1.34, -0.8, -1.33)])
    model.add(box((TILE, TILE, THICK - 0.5), (0, 0, -0.18 - (THICK - 0.5) / 2)), "Dark")
    # Beams and pipes below.
    for y in (-1.3, 1.3):
        model.add(box((TILE, 0.34, 0.3), (0, y, -1.03)), "Panel", bevel=0.03)
    model.add(box((0.4, TILE, 0.22), (0, 0, -0.98)), "Dark", bevel=0.03)
    model.add(rod(0.09, TILE, "X", (0, -0.35, -0.98), 24), "Shell")
    model.add(rod(0.06, TILE, "X", (0, -0.1, -0.95), 20), "Dark")
    # Screws and a small hatch on the deck, level with it.
    model.add(ring(0.17, 0.012, "Z", (1.35, -1.35, -0.006), 40, 8, 0.6), "Dark")
    for x, y in ((-half + 0.16, 1.36), (half - 0.16, 1.36), (-half + 0.16, -0.82), (half - 0.16, -0.82)):
        model.add(rod(0.028, 0.008, "Z", (x, y, -0.002), 12), "Dark")
    return model.finish(texel=2)


EDGE = [(-0.55, -0.02), (0.0, -0.02), (0.26, -0.16), (0.26, -0.5), (0.02, -0.92), (-0.3, -THICK), (-0.55, -THICK)]


def edge(scene):
    """Along a side of a platform: a slanted rim with a line of light. It reaches out to +Y from 0."""
    model = Model("SM_Edge", scene)
    slots = [box((0.62, 0.3, 0.14), (x, 0.3, -0.7)) for x in (-1.3, -0.45, 0.45, 1.3)]
    model.add(extruded(EDGE, TILE), "Panel", cut=[box((TILE + 1, 0.12, 0.1), (0, 0.27, -0.33))] + [turned(slot, -30, "X", (0, 0.14, -0.71)) for slot in slots], bevel=0.018, segments=2)
    model.add(box((TILE, 0.05, 0.075), (0, 0.222, -0.33)), "Glow")
    # A bright lip, so that the end of the platform is easy to see.
    model.add(box((TILE, 0.05, 0.02), (0, -0.06, -0.011)), "Glow")
    for x in (-1.9, 1.9):
        model.add(box((0.09, 0.1, 0.42), (x, 0.24, -0.33)), "Dark", bevel=0.015)
    return model.finish(texel=2)


def corner(scene):
    """Closes the rim where two edges meet, around (0, 0)."""
    model = Model("SM_Corner", scene)
    profile = [(0, EDGE[0][1]), *[(across + 0.02, up) for across, up in EDGE[1:5]], (0, EDGE[4][1])]
    whole = lathe(profile, 48)
    model.add(whole, "Panel", keep=box((1, 1, 4), (0.5, 0.5, 0)), bevel=0.012, segments=2)
    model.add(rod(0.2875, 0.075, "Z", (0, 0, -0.33), 48), "Glow", keep=box((1, 1, 1), (0.5, 0.5, -0.33)))
    return model.finish(texel=2)


def engine(scene):
    """Keeps a platform in the air: a ring of metal with light below."""
    model = Model("SM_Engine", scene)
    model.add(lathe([(0, 0), (1.15, 0), (1.35, -0.25), (1.2, -0.8), (0.95, -1.0), (0.8, -1.0), (0.75, -0.6), (0, -0.6)], 72), "Dark", bevel=0.02)
    model.add(ring(0.86, 0.05, "Z", (0, 0, -1.0), 72), "Glow")
    model.add(lathe([(0, -0.6), (0.7, -0.6), (0.45, -0.75), (0, -0.82)], 72), "Glow")
    model.add(ring(1.36, 0.05, "Z", (0, 0, -0.27), 72), "Shell")
    for step in range(8):
        model.add(box((0.5, 0.09, 0.62), (1.22, 0, -0.5)), "Panel", turn=(0, 0, 45 * step), bevel=0.02)
    return model.finish(texel=2)


def wall(scene):
    """4 m of a wall to run on, 8 m high, seen from both sides. Its foot is at height 0."""
    model = Model("SM_Wall", scene)
    high, thick = 8.0, 0.6
    cuts = []
    for side in (-1, 1):
        face = side * thick / 2
        cuts += [box((5, 2 * GROOVE, GROOVE), (0, face, z)) for z in (1.4, 4.4, 6.6)]
        cuts += [box((GROOVE, 2 * GROOVE, 1.4), (0.7, face, 0.7)), box((GROOVE, 2 * GROOVE, 2.2), (-0.6, face, 5.5))]
        # A lane of light at the height of a runner.
        cuts.append(box((5, 0.1, 0.14), (0, face, 2.6)))
    model.add(box((TILE, thick, high), (0, 0, high / 2)), "Panel", cut=cuts, bevel=0.012, segments=2)
    for side in (-1, 1):
        model.add(box((TILE, 0.03, 0.12), (0, side * (thick / 2 - 0.035), 2.6)), "Glow")
        # Arrows in the lane's direction.
        for step in range(3):
            for up in (-1, 1):
                bar = turned(box((0.34, 0.012, 0.06), (0, 0, 0)), up * 45, "Y")
                model.add(bar, "Glow", (-0.9 + step * 0.5, side * (thick / 2 + 0.001), 3.55 + up * 0.11))
    model.add(box((TILE, thick + 0.18, 0.28), (0, 0, high + 0.06)), "Dark", bevel=0.04)
    model.add(box((TILE, 0.12, 0.05), (0, 0, high + 0.215)), "Glow")
    model.add(box((TILE, thick + 0.18, 0.34), (0, 0, -0.1)), "Dark", bevel=0.04)
    return model.finish(texel=2)


def pylon(scene):
    """The end of a wall."""
    model = Model("SM_WallEnd", scene)
    outline = [(-0.5, -0.5), (0.5, -0.5), (0.62, 0.2), (0.62, 7.6), (0.36, 8.6), (-0.36, 8.6), (-0.62, 7.6), (-0.62, 0.2)]
    model.add(extruded(outline, 0.7), "Dark", bevel=0.05)
    model.add(box((0.5, 1.28, 0.1), (0, 0, 7.3)), "Glow", bevel=0.01)
    for side in (-1, 1):
        model.add(box((0.1, 0.05, 5.6), (0, side * 0.62, 3.8)), "Glow", bevel=0.01)
    return model.finish(texel=2)


def gate(scene):
    """A checkpoint: two claws that hold a frame of light, 15 m wide and 6.5 m high."""
    model = Model("SM_Gate", scene)
    wide, high = 7.6, 6.6

    def side_parts(side):
        foot = [(0.0, 0.0), (1.15, 0.0), (1.0, 0.6), (0.72, 1.5), (0.72, 4.9), (0.3, 6.1), (-0.9, 7.2), (-2.4, 7.5), (-2.4, 7.1), (-1.15, 6.75), (-0.1, 5.75), (0.15, 4.7), (0.15, 1.4)]
        claw = extruded([(side * (wide + across), up) for across, up in foot], 0.9)
        model.add(claw, "Panel", bevel=0.06)
        model.add(box((1.3, 0.5, 2.2), (0, side * (wide + 0.5), 3.1)), "Dark", bevel=0.06)
        model.add(box((1.34, 0.1, 1.7), (0, side * (wide + 0.5), 3.1)), "Glow", bevel=0.02)
        model.add(box((1.6, 1.5, 0.3), (0, side * (wide + 0.55), 0.1)), "Dark", bevel=0.06)
        # The light along the inside.
        line = [(0.02, 0.3), (0.12, 0.3), (0.12, 4.75), (-0.14, 5.72), (-1.17, 6.71), (-2.4, 7.06), (-2.4, 6.96), (-1.22, 6.62), (-0.23, 5.68), (0.02, 4.74)]
        model.add(extruded([(side * (wide + across), up) for across, up in line], 0.34), "Glow", bevel=0.01)

    model.mirrored(side_parts)
    top = wide - 2.4
    model.add(box((0.5, 2 * top + 0.1, 0.16), (0, 0, 7.32)), "Dark", bevel=0.03)
    model.add(box((0.2, 2 * top, 0.1), (0, 0, 7.05)), "Glow", bevel=0.01)
    return model.finish(texel=2)


def tower(scene, name, shape):
    """The top 60 m of a tower. Its windows are made by the material."""
    model = Model(name, scene)
    shape(model)
    return model.finish(texel=6)


def tower_fins(model):
    """Steps back twice and ends in fins."""
    for width, low, high in ((20, -60, -18), (16, -18, -4), (11, -4, 2)):
        model.add(box((width, width, high - low), (0, 0, (high + low) / 2)), "Window")
        for x in (-1, 1):
            for y in (-1, 1):
                model.add(box((1.4, 1.4, high - low + 1.6), (x * (width / 2 - 0.3), y * (width / 2 - 0.3), (high + low) / 2 + 0.6)), "City")
        model.add(box((width + 0.7, width + 0.7, 0.7), (0, 0, high)), "City")
        model.add(box((width + 0.9, width + 0.9, 0.16), (0, 0, high - 0.8)), "Glow")
    for step in range(4):
        fin = extruded([(1.2, 0), (5.2, 0), (1.9, 13), (1.2, 13)], 0.5)
        model.add(fin, "City", (0, 0, 2), (0, 0, 90 * step))
        model.add(box((0.2, 0.14, 11), (0, 1.15, 7.5)), "Glow", (0, 0, 0), (0, 0, 90 * step))
    model.add(rod(0.35, 22, "Z", (0, 0, 13), 16, end=0.08), "City")


def tower_round(model):
    """Round, with a ring that floats around its head."""
    model.add(lathe([(0, -60), (9, -60), (9, -14), (7.4, -10), (7.4, 0), (0, 0)], 72), "Window")
    for step in range(12):
        model.add(box((1.1, 0.7, 47), (9.1, 0, -36.5)), "City", turn=(0, 0, 30 * step))
    for z in (-47, -30, -13.5):
        model.add(lathe([(8.8, z - 0.5), (9.9, z - 0.5), (9.9, z + 0.5), (8.8, z + 0.5)], 72), "City")
        model.add(ring(9.95, 0.12, "Z", (0, 0, z), 96, 8), "Glow")
    model.add(lathe([(0, 0), (8.2, 0), (8.2, 0.8), (6.0, 1.4), (4.6, 4.5), (0, 5.4)], 72), "City")
    model.add(lathe([(11.4, -5.6), (13.4, -5.3), (13.4, -4.7), (11.4, -4.4)], 96), "City")
    model.add(ring(13.45, 0.16, "Z", (0, 0, -5), 96, 8), "Glow")
    for step in range(3):
        model.add(box((5, 0.6, 0.5), (9.6, 0, -5)), "City", turn=(0, 0, 120 * step))
    model.add(rod(0.28, 15, "Z", (0, 0, 12), 16, end=0.06), "City")


def tower_split(model):
    """Two slabs with a band of light between them."""
    for side, top in ((-1, 0), (1, -11)):
        outline = [(0.9, -60), (9, -60), (9, top - 5), (4.5, top), (0.9, top)]
        model.add(extruded([(side * across, up) for across, up in outline], 17), "Window")
        for x in (-8.6, 8.6):
            rim = [(0.7, -60), (9.5, -60), (9.5, top - 4.8), (4.8, top + 0.5), (0.7, top + 0.5), (0.7, top - 0.5), (4.4, top - 0.5), (8.6, top - 5.2), (8.6, -59), (0.7, -59)]
            model.add(extruded([(side * across, up) for across, up in rim], 0.7), "City", (x, 0, 0))
            model.add(box((0.12, 0.16, 46), (x + math.copysign(0.4, x), side * 9.2, -37 + min(top, 0) / 2)), "Glow")
    model.add(box((13, 1.5, 58), (0, 0, -31.5)), "City")
    model.add(box((13.3, 0.35, 50), (0, 0, -29)), "Glow")
    for z in range(-54, -10, 11):
        model.add(box((18, 2.0, 0.8), (0, 0, z)), "City")


def tower_shaft(model):
    """120 m of a tower, to stack below the others. Its top is at height 0."""
    wide, high = 22, 120
    model.add(box((wide, wide, high), (0, 0, -high / 2)), "Window")
    for x in (-1, 1):
        for y in (-1, 1):
            model.add(box((2.2, 2.2, high), (x * (wide / 2 - 0.5), y * (wide / 2 - 0.5), -high / 2)), "City")
    for step in range(4):
        model.add(box((1.0, 0.8, high), (0, wide / 2, -high / 2)), "City", turn=(0, 0, 90 * step))
    for z in (0, -40, -80):
        model.add(box((wide + 1.6, wide + 1.6, 1.6), (0, 0, z - 0.8)), "City")
    model.add(box((wide + 1.75, wide + 1.75, 0.18), (0, 0, -0.8)), "Glow")


def vent(scene):
    """A machine for roofs and the undersides."""
    model = Model("SM_Vent", scene)
    model.add(box((2.4, 1.6, 0.9), (0, 0, 0.45)), "Panel", cut=[box((0.11, 1.2, 0.3), (-0.95 + 0.21 * step, 0, 0.85)) for step in range(10)], bevel=0.03)
    model.add(rod(0.14, 1.1, "Z", (1.45, 0.4, 0.55), 24), "Shell", bevel=0.02)
    model.add(box((0.6, 0.03, 0.1), (0.6, 0.81, 0.6)), "Glow")
    return model.finish(texel=2)


def beacon(scene):
    """A lamp post for the edges."""
    model = Model("SM_Beacon", scene)
    model.add(lathe([(0, 0), (0.2, 0), (0.2, 0.06), (0.09, 0.16), (0.07, 1.5), (0, 1.5)], 24), "Dark", bevel=0.01)
    model.add(rod(0.085, 0.34, "Z", (0, 0, 1.68), 24), "Glow", bevel=0.02)
    model.add(rod(0.12, 0.06, "Z", (0, 0, 1.88), 24), "Dark", bevel=0.015)
    return model.finish(texel=2)


def sign(scene):
    """A frame for a hologram, 8 x 3 m. The hologram itself is a plane in the game."""
    model = Model("SM_Sign", scene)
    for side in (-1, 1):
        model.add(extruded([(side * a, u) for a, u in ((4.0, -1.7), (4.3, -1.4), (4.3, 1.4), (4.0, 1.7), (3.6, 1.7), (3.95, 1.3), (3.95, -1.3), (3.6, -1.7))], 0.25), "Dark", bevel=0.03)
        model.add(box((0.28, 0.05, 2.2), (0, side * 4.12, 0)), "Glow", bevel=0.01)
    return model.finish(texel=2)


def build():
    # Towers are far away: plain edges, as fine ones would glitter.
    shapes.LOOKS["City"] = dict(color=(0.02, 0.023, 0.03), roughness=0.7, metallic=0.2)
    shapes.LOOKS["Window"] = dict(color=(0.03, 0.04, 0.06), roughness=0.15, metallic=0.6)
    scene = shapes.new_scene("Kit")
    parts = [make(scene) for make in (tile, edge, corner, engine, wall, pylon, gate, vent, beacon, sign)]
    parts.append(tower(scene, "SM_TowerFins", tower_fins))
    parts.append(tower(scene, "SM_TowerRound", tower_round))
    parts.append(tower(scene, "SM_TowerSplit", tower_split))
    parts.append(tower(scene, "SM_TowerShaft", tower_shaft))
    return scene, parts
