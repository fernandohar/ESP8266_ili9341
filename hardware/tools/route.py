"""Autoroute the Rev A board with Freerouting, then fill the planes.

    FREEROUTING_JAR=/path/to/freerouting-2.0.1.jar python3 hardware/tools/route.py
"""
import os
import re
import subprocess
import sys

import pcbnew

sys.path.insert(0, os.path.dirname(__file__))
from gen_pcb import PCB, PROJ_DIR, PROJECT  # noqa: E402

JAR = os.environ.get("FREEROUTING_JAR", "/tmp/freerouting.jar")


# Each plane net may also route on its own plane layer, where its tracks merge
# into the pour; every other net stays on the outer layers so the planes
# remain whole.
PLANES = {"GND": "In1.Cu", "3V3": "In2.Cu"}
OUTER = "F.Cu B.Cu"


def restrict_layers(dsn):
    def fix_class(m):
        head, body = m.group(1), m.group(2)
        names = head.split()
        kept = [n for n in names[2:] if n not in PLANES]
        head = " ".join(names[:2] + kept) + " "
        body = body.replace("(circuit", "(circuit\n        (use_layer %s)" % OUTER, 1)
        out = "(class %s%s" % (head[len("(class "):], body)
        if names[1] == "kicad_default":
            via = re.search(r"\(use_via [^)]*\)", body).group(0)
            for n, layer in PLANES.items():
                out += ("\n    (class plane_%s %s (circuit %s (use_layer %s %s))"
                        " (rule (width 200) (clearance 150)))" % (n.lower(), n, via, OUTER, layer))
        return out

    return re.sub(r"(\(class [^()]*)(\(circuit.*?\n    \))", fix_class, dsn, flags=re.S)


def route_once(passes):
    board = pcbnew.LoadBoard(PCB)
    dsn = os.path.join(PROJ_DIR, PROJECT + ".dsn")
    ses = os.path.join(PROJ_DIR, PROJECT + ".ses")
    try:
        if not pcbnew.ExportSpecctraDSN(board, dsn):
            raise SystemExit("DSN export failed")
        with open(dsn) as f:
            text = f.read()
        with open(dsn, "w") as f:
            f.write(restrict_layers(text))
        subprocess.run(["java", "-jar", JAR, "-de", dsn, "-do", ses, "-mp", str(passes),
                        "--gui.enabled=false"], check=True, timeout=3600,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if os.path.getsize(ses) == 0 or not pcbnew.ImportSpecctraSES(board, ses):
            return None, -1
    finally:
        for f in (dsn, ses):
            if os.path.exists(f):
                os.remove(f)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    board.BuildConnectivity()
    return board, board.GetConnectivity().GetUnconnectedCount(True)


def main(passes, attempts=4):
    # Freerouting is not fully deterministic; retry with more passes until
    # every connection is made.
    for i in range(attempts):
        board, left = route_once(passes + 20 * i)
        print(f"attempt {i + 1}: {left} unconnected" if left >= 0 else f"attempt {i + 1}: no result")
        if left == 0:
            board.Save(PCB)
            return
    raise SystemExit("routing incomplete")


if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 40)
