# Copyright Remne Technologies AB.
"""Draws the pictures of the hologram signs: white is light. Runs with Python and Pillow, outside Unreal."""

import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "Textures")
FONTS = os.path.join(HERE, "..", "Fonts")
SIZE = (1024, 400)


def font(kind, size):
    return ImageFont.truetype(os.path.join(FONTS, kind), size)


def sign(name, title, below=""):
    picture = Image.new("L", SIZE, 0)
    draw = ImageDraw.Draw(picture)
    draw.rectangle((14, 14, SIZE[0] - 15, SIZE[1] - 15), outline=150, width=5)
    size = 230
    while draw.textlength(title, font(DISPLAY, size)) > SIZE[0] - 110:
        size -= 4
    draw.text((SIZE[0] / 2, 170 if below else 200), title, 255, font(DISPLAY, size), anchor="mm")
    if below:
        draw.text((SIZE[0] / 2, 325), below, 170, font(LABEL, 58), anchor="mm")
    picture.save(os.path.join(OUT, "T_Sign%s.png" % name))


def arrows(name, way):
    """Repeats from side to side, so that it can run."""
    picture = Image.new("L", SIZE, 0)
    draw = ImageDraw.Draw(picture)
    for step in range(-1, 5):
        left = step * 256 + 40
        points = [(left, 60), (left + 70, 60), (left + 170, 200), (left + 70, 340), (left, 340), (left + 100, 200)]
        draw.polygon([(x if way > 0 else SIZE[0] - x, y) for x, y in points], fill=255)
    picture.save(os.path.join(OUT, "T_Sign%s.png" % name))


DISPLAY, LABEL = sorted(name for name in os.listdir(FONTS) if name.endswith(".ttf"))[:2]
os.makedirs(OUT, exist_ok=True)
sign("Skyline", "SKYLINE", "RACE ABOVE THE CLOUDS")
sign("Beacon", "BEACONBOX", "PLAY TOGETHER")
sign("Noodles", "NOODLES", "LEVEL 412  -  ALWAYS OPEN")
sign("Wheels", "ONE WHEEL", "IS ALL YOU NEED")
arrows("Right", 1)
arrows("Left", -1)
