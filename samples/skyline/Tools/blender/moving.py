# Copyright Remne Technologies AB.
"""Models what moves: laser bars, boost pads, flying traffic and the airship."""

import math

import bmesh

import shapes
from kit import extruded, turned
from shapes import Model, ball, box, lathe, pillow, ring, rod


def laser_post(scene):
    """Holds the laser bars. Their light is 0.55 m over the ground."""
    model = Model("SM_LaserPost", scene)
    model.add(lathe([(0, 0), (0.62, 0), (0.62, 0.1), (0.44, 0.24), (0.34, 0.36), (0, 0.36)], 64), "Dark", bevel=0.015)
    model.add(ring(0.56, 0.025, "Z", (0, 0, 0.12), 64), "Laser")
    model.add(lathe([(0, 0.36), (0.3, 0.36), (0.36, 0.45), (0.36, 0.65), (0.3, 0.74), (0, 0.74)], 64), "Panel", bevel=0.015)
    model.add(ring(0.36, 0.05, "Z", (0, 0, 0.55), 64), "Laser")
    model.add(lathe([(0, 0.74), (0.26, 0.74), (0.22, 0.95), (0.1, 1.15), (0, 1.18)], 64), "Shell", bevel=0.01)
    model.add(rod(0.06, 0.1, "Z", (0, 0, 1.22), 24), "Laser", bevel=0.01)
    return model.finish(texel=2)


def laser_beam(scene):
    """1 m of light along X. The game stretches it."""
    model = Model("SM_LaserBeam", scene)
    model.add(rod(0.07, 1, "X", (0, 0, 0), 16), "Laser")
    return model.finish(texel=1)


def boost_pad(scene):
    """4 m long and 3.4 m wide, nearly flat: arrows of light that point to X."""
    model = Model("SM_BoostPad", scene)
    outline = [(-2, -1.5), (-1.8, -1.7), (1.8, -1.7), (2, -1.5), (2, 1.5), (1.8, 1.7), (-1.8, 1.7), (-2, 1.5)]
    plate = turned(turned(extruded([(y, x) for x, y in outline], 0.04), 90, "Y"), 0)
    model.add(plate, "Dark", (0, 0, 0.02))
    for side in (-1, 1):
        model.add(box((3.5, 0.07, 0.03), (0, side * 1.6, 0.045)), "Glow")
    for step in range(3):
        for side in (-1, 1):
            bar = turned(box((1.5, 0.26, 0.03)), side * -42)
            model.add(bar, "Glow", (-1.05 + step * 1.05, side * 0.5, 0.05))
    return model.finish(texel=2)


def lights(model, front, back, wide, high):
    """White lamps in front, red ones behind."""
    for side in (-1, 1):
        model.add(box((0.12, 0.62, 0.16), (front, side * wide, high)), "Lamp", bevel=0.02)
        model.add(box((0.1, 0.7, 0.12), (back, side * wide, high + 0.06)), "Laser", bevel=0.02)


def car(scene):
    """A flying car, 6 m long."""
    model = Model("SM_Car", scene)
    model.add(pillow((6.0, 2.5, 0.95), (0, 0, 0.15), 0.45), "Shell")
    model.add(pillow((3.3, 2.0, 1.1), (-0.35, 0, 0.68), 0.7), "Glass")
    model.add(pillow((5.2, 2.1, 0.5), (0, 0, -0.3), 0.3), "Dark")
    for x in (-1.9, 1.9):
        for side in (-1, 1):
            model.add(rod(0.5, 0.3, "Z", (x, side * 1.15, -0.34), 32), "Dark", bevel=0.04)
            model.add(rod(0.36, 0.06, "Z", (x, side * 1.15, -0.5), 32), "Glow")
    model.add(box((3.4, 2.56, 0.05), (0, 0, 0.02)), "Glow")
    lights(model, 2.86, -2.88, 0.75, 0.18)
    return model.finish(texel=2)


def truck(scene):
    """A flying truck, 12 m long."""
    model = Model("SM_Truck", scene)
    model.add(box((8.4, 3.0, 3.0), (-1.6, 0, 0.9)), "Panel", bevel=0.12)
    for step in range(5):
        model.add(box((0.16, 3.14, 3.1), (-5.2 + step * 1.8, 0, 0.9)), "Dark", bevel=0.04)
    model.add(pillow((3.6, 2.8, 2.5), (4.3, 0, 0.5), 0.3), "Shell")
    model.add(pillow((1.9, 2.9, 1.0), (5.3, 0, 1.05), 0.3), "Glass")
    model.add(box((11, 2.2, 0.6), (0, 0, -0.85)), "Dark", bevel=0.1)
    for x in (-4.4, -1.4, 3.8):
        for side in (-1, 1):
            model.add(rod(0.7, 0.45, "Z", (x, side * 1.35, -0.95), 32), "Dark", bevel=0.05)
            model.add(rod(0.52, 0.06, "Z", (x, side * 1.35, -1.19), 32), "Glow")
    for side in (-1, 1):
        model.add(box((7.6, 0.06, 0.14), (-1.6, side * 1.53, 2.0)), "Glow")
    lights(model, 5.98, -5.82, 1.0, -0.2)
    return model.finish(texel=2)


SCREEN = (30.0, 11.76)
SCREEN_PLACE = (1.0, 7.6, 0.6)


def airship(scene):
    """60 m long, with a frame for a screen on both sides."""
    model = Model("SM_Airship", scene)
    model.add(ball((60, 15, 15), (0, 0, 0), 96), "Panel")
    for x in (-21, -13, -5, 5, 13, 21):
        radius = 7.5 * math.sqrt(1 - (x / 30) ** 2)
        # Neon, so that the ship shows also against a bright sky.
        model.add(ring(radius + 0.04, 0.16, "X", (x, 0, 0), 96, 8), "Glow")
    for turn in (0, 90, 180, 270):
        fin = extruded([(3.0, -0.2), (9.6, -0.2), (9.6, 0.2), (3.0, 0.2)], 8)
        model.add(fin, "Dark", (-24.5, 0, 0), (turn + 45, 0, 0), bevel=0.1)
        light = extruded([(9.6, -0.1), (9.75, -0.1), (9.75, 0.1), (9.6, 0.1)], 7.4)
        model.add(light, "Glow", (-24.5, 0, 0), (turn + 45, 0, 0))
    # The cabin, with a row of lit windows.
    model.add(pillow((17, 4.2, 3.4), (4, 0, -8.2), 0.35), "Shell")
    model.add(pillow((15.6, 4.3, 0.9), (4.1, 0, -8.1), 0.25), "Lamp")
    for side in (-1, 1):
        model.add(rod(1.2, 4.6, "X", (-9, side * 6.2, -5.4), 48), "Dark", bevel=0.15)
        model.add(rod(0.95, 0.2, "X", (-11.4, side * 6.2, -5.4), 48), "Glow")
        model.add(box((1.4, 2.6, 0.3), (-9, side * 5.0, -4.9)), "Dark", bevel=0.06)
        wide, high = SCREEN
        x, y, z = SCREEN_PLACE
        for up in (-1, 1):
            model.add(box((wide + 0.9, 0.5, 0.45), (x, side * y, z + up * (high / 2 + 0.22))), "Dark", bevel=0.05)
            model.add(box((0.45, 0.5, high), (x + up * (wide / 2 + 0.22), side * y, z)), "Dark", bevel=0.05)
        # Dark behind the screen, which only adds light.
        model.add(box((wide, 0.2, high), (x, side * (y - 0.1), z)), "Dark")
        for across in (-12, 0, 12):
            model.add(box((0.4, 4, 0.4), (x + across, side * (y - 2.1), z)), "Dark", bevel=0.04)
    model.add(ball((0.7, 0.7, 0.7), (30, 0, 0), 24), "Laser")
    model.add(ball((0.7, 0.7, 0.7), (0, 0, 7.6), 24), "Laser")
    return model.finish(texel=4)


def airship_screen(scene):
    """The screens of the airship, one on each side, with one picture on each."""
    model = Model("SM_AirshipScreen", scene)
    wide, high = SCREEN
    x, y, z = SCREEN_PLACE
    for side in (-1, 1):
        shape = bmesh.new()
        corners = [(x + across * wide / 2, side * (y + 0.12), z + up * high / 2) for across, up in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        shape.faces.new([shape.verts.new(place) for place in (corners if side < 0 else reversed(corners))])
        model.add(shape, "Screen")
    thing = model.finish()
    uv = thing.data.uv_layers.active.data
    for face in thing.data.polygons:
        for loop in face.loop_indices:
            place = thing.data.vertices[thing.data.loops[loop].vertex_index].co
            across = (place.x - x) / wide + 0.5
            # To read it from the left side, the picture runs the other way.
            uv[loop].uv = (across if place.y < 0 else 1 - across, (place.z - z) / high + 0.5)
    return thing


def build():
    shapes.LOOKS["Laser"] = dict(color=(0, 0, 0), roughness=0.4, metallic=0.0, glow=(1.0, 0.03, 0.02), strength=12)
    shapes.LOOKS["Lamp"] = dict(color=(0, 0, 0), roughness=0.4, metallic=0.0, glow=(1.0, 0.9, 0.75), strength=9)
    shapes.LOOKS["Screen"] = dict(color=(0, 0, 0), roughness=0.4, metallic=0.0, glow=(0.05, 0.7, 1.0), strength=2)
    scene = shapes.new_scene("Moving")
    return scene, [make(scene) for make in (laser_post, laser_beam, boost_pad, car, truck, airship, airship_screen)]
