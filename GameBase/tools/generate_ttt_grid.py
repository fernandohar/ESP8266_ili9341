"""Rebuild the Tic-Tac-Toe grid header. Requires Node with pngjs."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    root = Path(__file__).resolve().parents[1]
    subprocess.run(["node", "tools/generate_ttt.cjs"], cwd=root, check=True)
    subprocess.run([
        sys.executable, "tools/sprite_converter.py",
        *"assets/ttt_grid_preview.png".split(),
        "--bpp", "4", "-o", "src/sprite_ttt_grid.h", "-n", "sprite_ttt_grid",
    ], cwd=root, check=True)
