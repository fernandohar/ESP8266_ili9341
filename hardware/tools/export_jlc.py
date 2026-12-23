"""Write the JLCPCB order files for the routed Rev A board.

    python3 hardware/tools/export_jlc.py

Output in hardware/totoro-rev-a/jlcpcb/: gerbers.zip (copper, mask, paste,
silk, outline, drill), bom.csv and cpl.csv in JLC's column format. Parts
marked hand_solder stay out of the assembly files.
"""
import csv
import os
import shutil
import subprocess
import sys
import tempfile
from collections import OrderedDict

sys.path.insert(0, os.path.dirname(__file__))
from gen_pcb import PCB, PROJ_DIR  # noqa: E402
from parts import PARTS  # noqa: E402

OUT = os.path.join(PROJ_DIR, "jlcpcb")
LAYERS = ["F.Cu", "In1.Cu", "In2.Cu", "B.Cu", "F.Paste", "B.Paste", "F.Silkscreen",
          "B.Silkscreen", "F.Mask", "B.Mask", "Edge.Cuts"]


def run(*args):
    subprocess.run(["kicad-cli", *args], check=True, stdout=subprocess.DEVNULL)


def gerbers():
    with tempfile.TemporaryDirectory() as tmp:
        run("pcb", "export", "gerbers", "--layers", ",".join(LAYERS), "--subtract-soldermask",
            "--no-x2", "-o", tmp + "/", PCB)
        run("pcb", "export", "drill", "--format", "excellon", "--drill-origin", "absolute",
            "--excellon-units", "mm", "--excellon-separate-th", "-o", tmp + "/", PCB)
        shutil.make_archive(os.path.join(OUT, "gerbers"), "zip", tmp)


def assembled(p):
    return not (p.get("no_bom") or p.get("no_board") or p.get("hand_solder"))


def bom():
    groups = OrderedDict()
    for p in PARTS:
        if not assembled(p):
            continue
        key = (p["value"], p["footprint"], p["lcsc"])
        groups.setdefault(key, []).append(p["ref"])
    with open(os.path.join(OUT, "bom.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
        for (value, fp, lcsc), refs in groups.items():
            w.writerow([value, ",".join(refs), fp.split(":")[1], lcsc])


def cpl():
    refs = {p["ref"] for p in PARTS if assembled(p)}
    with tempfile.TemporaryDirectory() as tmp:
        pos = os.path.join(tmp, "pos.csv")
        run("pcb", "export", "pos", "--format", "csv", "--units", "mm", "--side", "both",
            "-o", pos, PCB)
        with open(pos) as f:
            rows = list(csv.DictReader(f))
    with open(os.path.join(OUT, "cpl.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for r in rows:
            if r["Ref"] in refs:
                w.writerow([r["Ref"], r["PosX"] + "mm", r["PosY"] + "mm",
                            "Top" if r["Side"] == "top" else "Bottom", r["Rot"]])


def main():
    os.makedirs(OUT, exist_ok=True)
    gerbers()
    bom()
    cpl()
    print("wrote", OUT)


if __name__ == "__main__":
    main()
