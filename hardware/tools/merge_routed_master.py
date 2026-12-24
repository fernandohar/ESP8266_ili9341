"""Start from routed master PCB; apply Rev A dev button/MCU net changes and rip copper in the button strip.

    TOTORO_MASTER_PCB=/tmp/master.kicad_pcb python3 tools/merge_routed_master.py
    FREEROUTING_JAR=... python3 tools/route.py
"""
import os
import shutil
import sys

import pcbnew

sys.path.insert(0, os.path.dirname(__file__))
from gen_pcb import PCB, PLACEMENT, pt, read_netlist, ORIGIN  # noqa: E402
from parts import PARTS  # noqa: E402

MASTER = os.environ.get("TOTORO_MASTER_PCB", "/tmp/master.kicad_pcb")
FP_DIR = "/usr/share/kicad/footprints"
BUTTON_REFS = {"SW3", "SW4", "SW5", "SW6", "R8", "R9", "R10", "R21"}


def ensure_net(board, cache, name):
    if name not in cache:
        item = pcbnew.NETINFO_ITEM(board, name)
        board.Add(item)
        cache[name] = item
    return cache[name]


def load_fp(board, lib, name):
    return pcbnew.FootprintLoad(os.path.join(FP_DIR, lib + ".pretty"), name)


def add_part(board, part):
    ref = part["ref"]
    lib, name = part["footprint"].split(":")
    fp = load_fp(board, lib, name)
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    fp.SetReference(ref)
    fp.SetValue(part["value"])
    fp.Value().SetVisible(False)
    board.Add(fp)
    x, y, rot, side = PLACEMENT[ref]
    fp.SetPosition(pt(x, y))
    fp.SetOrientationDegrees(rot)
    if side == "B":
        fp.Flip(fp.GetPosition(), False)
    return fp


def swap_u1_footprint(board, part):
    old = board.FindFootprintByReference("U1")
    if old is None:
        raise SystemExit("U1 missing")
    pos = pcbnew.VECTOR2I(old.GetPosition())
    rot = old.GetOrientationDegrees()
    lib, name = part["footprint"].split(":")
    new_fp = load_fp(board, lib, name)
    new_fp.SetFPID(pcbnew.LIB_ID(lib, name))
    new_fp.SetReference("U1")
    new_fp.SetValue(part["value"])
    new_fp.Value().SetVisible(False)
    board.Add(new_fp)
    x, y, want_rot, _ = PLACEMENT["U1"]
    new_fp.SetPosition(pt(x, y))
    new_fp.SetOrientationDegrees(want_rot)
    board.Remove(old)
    return new_fp


def merge():
    if not os.path.exists(MASTER):
        raise SystemExit(f"missing {MASTER}")
    shutil.copy(MASTER, PCB)
    board = pcbnew.LoadBoard(PCB)
    parts = {p["ref"]: p for p in PARTS}
    pad_net = read_netlist()
    nets = {n.GetNetname(): n for n in board.GetNetInfo().NetsByName().values()}

    u1 = board.FindFootprintByReference("U1")
    u1.SetValue(parts["U1"]["value"])
    lib, name = parts["U1"]["footprint"].split(":")
    u1.SetFPID(pcbnew.LIB_ID(lib, name))

    for ref in BUTTON_REFS:
        part = parts[ref]
        fp = board.FindFootprintByReference(ref)
        if fp is None:
            fp = add_part(board, part)
        else:
            if ref == "SW4":
                fp.SetValue("MODE")
            x, y, rot, side = PLACEMENT[ref]
            fp.SetPosition(pt(x, y))
            fp.SetOrientationDegrees(rot)

    for fp in board.GetFootprints():
        ref = fp.GetReference()
        for pad in fp.Pads():
            key = (ref, pad.GetNumber())
            if key in pad_net:
                pad.SetNet(ensure_net(board, nets, pad_net[key]))

    # Rip copper only on nets that moved (do not cut BAT_RAW/GND at the bottom).
    rip_nets = {"BTN_LEFT", "BTN_MODE", "BTN_HOME", "BTN_RIGHT", "RTC_INT"}
    for item in list(board.GetTracks()):
        if item.GetNetname() in rip_nets:
            board.Remove(item)

    board.Save(PCB)
    print("merged master ->", PCB)


if __name__ == "__main__":
    merge()