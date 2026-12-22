#!/usr/bin/env python3
"""Build the shared home-forest background (pet hub, TTT, Connect Four).

Source art is assets/pet_meadow.png at native 240x320. Encodes as SPRITE_RLE_8
(row runs decoded at draw time; see BackgroundCache for optional RAM caching).
"""

import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "assets", "pet_meadow.png")
OUTPUT_HEADER = os.path.join(ROOT, "src", "image_pet_forest.h")
CONVERTER = os.path.join(ROOT, "tools", "sprite_converter.py")


def main():
    if not os.path.exists(SOURCE):
        raise SystemExit(f"Missing background source: {SOURCE}")

    cmd = [
        sys.executable,
        CONVERTER,
        SOURCE,
        "-o",
        OUTPUT_HEADER,
        "-n",
        "pet_forest",
        "--bpp",
        "8",
        "--row-rle",
    ]
    subprocess.check_call(cmd, cwd=ROOT)
    subprocess.check_call([sys.executable, os.path.join(ROOT, "tools", "check_row_rle.py")], cwd=ROOT)


if __name__ == "__main__":
    main()