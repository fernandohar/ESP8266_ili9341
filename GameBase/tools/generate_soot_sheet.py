#!/usr/bin/env python3
"""Pack soot sprites from the source sheet into uniform cells.

Each cell holds one whole soot sprite - its body and whiskers plus the eyes it
encloses, with the white paper around it made transparent - bottom-aligned so it
sits on the ground line the pet room places it on. Sprites whose whiskers touch
a neighbour in the source are skipped rather than packed as a cluster.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from png_to_spritesheet import image_to_sheet, write_header

from PIL import Image

SOURCE = "assets/soot_source.png"
OUTPUT_HEADER = "src/sprite_soot.h"
PREVIEW = "assets/sprite_soot_preview.png"
CELL = 16
GLYPH = CELL - 2
COLS = 8
MAX_GLYPHS = 16
INK = 150            # darker than this (any channel max) is soot
MIN_PIXELS = 400
MAX_ASPECT = 1.35    # wider/taller than this is two soot stuck together
MIN_SOLIDITY = 0.42  # share of the bounding box covered; below it, soot + stray bits
MAX_SIZE = 112       # the largest single soot in the source; bigger is a cluster


def is_ink(pixel):
    return max(pixel[:3]) < INK


def components(image):
    pixels = image.load()
    w, h = image.size
    seen = [[False] * w for _ in range(h)]
    found = []
    for y in range(h):
        for x in range(w):
            if seen[y][x] or not is_ink(pixels[x, y]):
                continue
            stack = [(x, y)]
            seen[y][x] = True
            members = []
            while stack:
                cx, cy = stack.pop()
                members.append((cx, cy))
                for nx, ny in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
                    if 0 <= nx < w and 0 <= ny < h and not seen[ny][nx] and is_ink(pixels[nx, ny]):
                        seen[ny][nx] = True
                        stack.append((nx, ny))
            found.append(members)
    return found


def cut_out(image, members):
    """RGBA crop of one component, keeping enclosed holes (the eyes) opaque."""
    xs = [p[0] for p in members]
    ys = [p[1] for p in members]
    x0, y0, x1, y1 = min(xs), min(ys), max(xs) + 1, max(ys) + 1
    w, h = x1 - x0, y1 - y0
    body = set((x - x0, y - y0) for x, y in members)

    outside = set()
    stack = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    while stack:
        x, y = stack.pop()
        if (x, y) in outside or (x, y) in body or not (0 <= x < w and 0 <= y < h):
            continue
        outside.add((x, y))
        stack.extend([(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)])

    src = image.load()
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    dst = out.load()
    for y in range(h):
        for x in range(w):
            if (x, y) in outside:
                continue
            r, g, b = src[x0 + x, y0 + y][:3]
            dst[x, y] = (r, g, b, 255) if (x, y) not in body else (12, 10, 14, 255)
    return out, (x0, y0)


def main():
    source = Image.open(SOURCE).convert("RGB")
    glyphs = []
    for members in components(source):
        if len(members) < MIN_PIXELS:
            continue
        glyph, origin = cut_out(source, members)
        w, h = glyph.size
        if max(w, h) / min(w, h) > MAX_ASPECT or max(w, h) > MAX_SIZE:
            continue
        covered = sum(1 for y in range(h) for x in range(w) if glyph.getpixel((x, y))[3])
        if covered / (w * h) < MIN_SOLIDITY:
            continue
        glyphs.append((len(members), origin, glyph))
    glyphs.sort(key=lambda g: g[0], reverse=True)
    glyphs = glyphs[:MAX_GLYPHS]
    if not glyphs:
        raise SystemExit("No soot sprites found in source image")
    # Reading order of the source keeps the sheet stable between runs.
    glyphs.sort(key=lambda g: (g[1][1] // 40, g[1][0]))

    rows = (len(glyphs) + COLS - 1) // COLS
    packed = Image.new("RGBA", (COLS * CELL, rows * CELL), (0, 0, 0, 0))
    regions = []
    for i, (_count, _origin, glyph) in enumerate(glyphs):
        scale = GLYPH / max(glyph.size)
        size = (max(1, round(glyph.width * scale)), max(1, round(glyph.height * scale)))
        fitted = glyph.resize(size, Image.Resampling.LANCZOS)
        alpha = fitted.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        fitted.putalpha(alpha)
        cell_x = (i % COLS) * CELL
        cell_y = (i // COLS) * CELL
        dest_x = cell_x + (CELL - fitted.width) // 2
        dest_y = cell_y + CELL - fitted.height
        packed.paste(fitted, (dest_x, dest_y), fitted)
        regions.append((f"SOOT{i}", cell_x, cell_y, CELL, CELL))

    os.makedirs(os.path.dirname(PREVIEW), exist_ok=True)
    packed.save(PREVIEW)

    width, height, bitmap, mask_rows = image_to_sheet(packed, regions=regions)
    write_header(OUTPUT_HEADER, "sprite_soot", width, height, bitmap, mask_rows, regions)
    print(f"Packed {len(glyphs)} soot sprites into {OUTPUT_HEADER}")


if __name__ == "__main__":
    main()
