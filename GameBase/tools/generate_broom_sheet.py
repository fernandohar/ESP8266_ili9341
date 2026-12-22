#!/usr/bin/env python3
"""Draw the room's broom (three sweep frames) and the ground sparkles.

The broom is drawn upright, then tilted about the top of its handle - where the
hand holds it - for the left, centre and right frames of a sweep.
Bristle tips sit on the bottom row of each 36x32 cell. Sparkles are 12x12.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from png_to_spritesheet import image_to_sheet, write_header

from PIL import Image, ImageDraw

OUTPUT_HEADER = "src/sprite_broom.h"
PREVIEW = "assets/sprite_broom_preview.png"
BROOM_W, BROOM_H = 36, 32
SPARK = 12

INK = (67, 49, 36, 255)
WOOD = (169, 107, 66, 255)
WOOD_LIGHT = (205, 145, 92, 255)
STRAW = (255, 219, 55, 255)
STRAW_DARK = (245, 170, 34, 255)
STRAW_LIGHT = (255, 245, 147, 255)
BAND = (65, 149, 173, 255)
GLINT = (255, 255, 255, 255)
GLOW = (255, 240, 150, 255)


def upright_broom():
    im = Image.new("RGBA", (BROOM_W, BROOM_H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cx = BROOM_W // 2
    d.rectangle((cx - 2, 0, cx + 1, 17), fill=INK)
    d.rectangle((cx - 1, 1, cx, 16), fill=WOOD)
    d.line([(cx - 1, 2), (cx - 1, 15)], fill=WOOD_LIGHT)
    d.polygon([(cx - 4, 17), (cx + 3, 17), (cx + 3, 20), (cx - 4, 20)], fill=BAND, outline=INK)
    d.polygon([(cx - 4, 21), (cx + 3, 21), (cx + 9, 31), (cx - 10, 31)], fill=STRAW, outline=INK)
    for x0, x1 in [(cx - 2, cx - 6), (cx + 1, cx + 4), (cx - 1, cx - 1)]:
        d.line([(x0, 22), (x1, 30)], fill=STRAW_DARK)
    d.line([(cx - 3, 22), (cx - 7, 28)], fill=STRAW_LIGHT)
    return im


def swung(broom, degrees):
    # Rotate about the top of the handle; the canvas is padded so nothing clips,
    # then the broom is centred with its bristle tips on the cell's bottom row.
    pad = Image.new("RGBA", (BROOM_W * 3, BROOM_H * 2), (0, 0, 0, 0))
    pad.paste(broom, (BROOM_W, BROOM_H))
    turned = pad.rotate(degrees, resample=Image.Resampling.NEAREST, center=(BROOM_W * 1.5, BROOM_H))
    box = turned.getbbox()
    piece = turned.crop(box)
    assert piece.width <= BROOM_W and piece.height <= BROOM_H, piece.size
    cell = Image.new("RGBA", (BROOM_W, BROOM_H), (0, 0, 0, 0))
    cell.paste(piece, ((BROOM_W - piece.width) // 2, BROOM_H - piece.height), piece)
    return cell


def sparkle(big):
    im = Image.new("RGBA", (SPARK, SPARK), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = SPARK // 2
    arm = 5 if big else 3
    d.line([(c - arm, c), (c + arm, c)], fill=GLOW)
    d.line([(c, c - arm), (c, c + arm)], fill=GLOW)
    if big:
        d.point([(c - 1, c - 1), (c + 1, c - 1), (c - 1, c + 1), (c + 1, c + 1)], fill=GLOW)
    d.point((c, c), fill=GLINT)
    return im


def main():
    broom = upright_broom()
    frames = [swung(broom, -15), swung(broom, 0), swung(broom, 15)]
    sheet = Image.new("RGBA", (BROOM_W * 3 + SPARK * 2, BROOM_H), (0, 0, 0, 0))
    regions = []
    for i, f in enumerate(frames):
        sheet.paste(f, (i * BROOM_W, 0), f)
        regions.append((f"BROOM{i}", i * BROOM_W, 0, BROOM_W, BROOM_H))
    for i, big in enumerate([True, False]):
        x = BROOM_W * 3 + i * SPARK
        sheet.paste(sparkle(big), (x, BROOM_H - SPARK))
        regions.append((f"SPARKLE{i}", x, BROOM_H - SPARK, SPARK, SPARK))

    os.makedirs(os.path.dirname(PREVIEW), exist_ok=True)
    sheet.save(PREVIEW)
    width, height, bitmap, mask_rows = image_to_sheet(sheet, regions=regions)
    write_header(OUTPUT_HEADER, "sprite_broom", width, height, bitmap, mask_rows, regions)
    print(f"Wrote {OUTPUT_HEADER} ({width}x{height})")


if __name__ == "__main__":
    main()
