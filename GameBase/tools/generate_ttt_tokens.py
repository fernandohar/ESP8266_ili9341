"""Rebuild the Tic-Tac-Toe tokens header. Requires Node with pngjs."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    root = Path(__file__).resolve().parents[1]
    subprocess.run(["node", "tools/generate_ttt.cjs"], cwd=root, check=True)
    subprocess.run([
        sys.executable, "tools/sprite_converter.py",
        *"assets/ttt_mei_head.png assets/ttt_catbus_head.png --regions MEI,CATBUS".split(),
        "--bpp", "4", "-o", "src/sprite_ttt_tokens.h", "-n", "sprite_ttt_tokens",
    ], cwd=root, check=True)
