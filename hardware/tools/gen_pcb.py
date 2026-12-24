"""Build the Rev A board from the schematic netlist: footprints, placement,
net classes, planes and outline. Routing is done afterwards by route.py.

    python3 hardware/tools/gen_pcb.py

Board coordinates are in mm from the top-left corner, seen from the front
(the side that faces the screen). Parts marked side="B" sit on the back.
"""
import os
import re
import subprocess
import sys

import pcbnew

sys.path.insert(0, os.path.dirname(__file__))
import kisym  # noqa: E402
from gen_schematic import uid  # noqa: E402
from parts import PARTS, PROJECT  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ_DIR = os.path.join(HERE, "..", PROJECT)
SCH = os.path.join(PROJ_DIR, PROJECT + ".kicad_sch")
PCB = os.path.join(PROJ_DIR, PROJECT + ".kicad_pcb")
FP_DIR = "/usr/share/kicad/footprints"

BOARD_W, BOARD_H = 44.0, 68.0
ORIGIN = (100.0, 50.0)  # keep the board away from the page corner
CORNER_R = 3.0

# Where the screen sits on the front (35 x 49 mm with its touch panel). Parts
# under it must stay below the 3.5 mm gap between board and screen.
SCREEN = (4.5, 1.0, 39.5, 50.0)

# (x, y, rotation, side) per reference. Rotation in degrees, counter-clockwise.
PLACEMENT = {
    # Top edge: USB-C (mouth facing up), ESD next to it.
    "J1": (22.0, 3.4, 180, "F"),
    "U3": (31.5, 4.2, 90, "F"),
    "R4": (14.8, 3.0, 90, "F"),
    "R5": (29.0, 8.3, 0, "F"),
    "C6": (13.4, 3.0, 90, "F"),
    # Power: left column.
    "D1": (40.4, 52.6, 0, "F"),
    "D2": (8.6, 4.0, 0, "F"),
    "U2": (6.0, 20.5, 0, "F"),
    "L1": (2.2, 20.5, 90, "F"),
    "R1": (5.0, 23.8, 0, "F"),
    "C1": (7.6, 23.8, 0, "F"),
    "C2": (8.6, 7.2, 0, "F"),
    "C3": (9.8, 17.0, 90, "F"),
    "C4": (9.8, 21.0, 90, "F"),
    "R2": (2.2, 30.0, 90, "F"),
    "R3": (2.2, 33.0, 90, "F"),
    "C5": (4.0, 31.5, 90, "F"),
    "TP1": (4.6, 9.0, 0, "F"),
    "TP2": (10.0, 13.0, 0, "F"),
    "TP3": (2.0, 37.0, 0, "F"),
    "TP4": (6.8, 13.0, 0, "F"),
    # ESP32-S3-WROOM-1: PCB antenna toward the case top (y=0); batteries stay on the back below.
    "U1": (22.0, 20.6, 0, "F"),
    "C7": (13.2, 33.4, 0, "F"),
    "C8": (16.2, 33.4, 0, "F"),
    "R6": (19.0, 33.4, 0, "F"),
    "C9": (21.6, 33.4, 0, "F"),
    "R7": (24.2, 33.4, 0, "F"),
    "SW1": (8.0, 36.5, 0, "F"),
    "SW2": (36.0, 36.5, 0, "F"),
    "TP5": (27.0, 33.6, 0, "F"),
    "TP6": (29.4, 33.6, 0, "F"),
    "TP7": (31.8, 33.6, 0, "F"),
    # Clock and step counter: right column.
    "U5": (37.6, 16.0, 90, "F"),
    "C13": (41.4, 11.4, 90, "F"),
    "R17": (41.4, 20.6, 90, "F"),
    "U6": (38.4, 24.4, 0, "F"),
    "C14": (41.6, 24.4, 90, "F"),
    "C15": (38.4, 27.6, 0, "F"),
    "R18": (37.6, 30.6, 0, "F"),
    "R19": (40.6, 30.6, 0, "F"),
    # Display: load switch, backlight and the two flex connectors.
    "U4": (16.0, 39.4, 0, "F"),
    "R11": (12.6, 39.4, 90, "F"),
    "C10": (19.0, 39.0, 90, "F"),
    "C11": (21.6, 39.0, 90, "F"),
    "C12": (24.0, 39.0, 90, "F"),
    "Q1": (28.0, 39.4, 0, "F"),
    "R15": (31.4, 39.0, 90, "F"),
    "R16": (24.6, 42.6, 0, "F"),
    "J2": (20.0, 46.2, 0, "F"),
    "J3": (34.4, 46.2, 0, "F"),
    "R12": (31.0, 42.4, 0, "F"),
    "R13": (33.6, 42.4, 0, "F"),
    "R14": (36.2, 42.4, 0, "F"),
    # Audio: lower left, speaker lead connector at the board edge.
    "U7": (6.6, 43.0, 0, "F"),
    "C16": (3.0, 40.6, 0, "F"),
    "C17": (10.0, 40.6, 0, "F"),
    "R20": (10.2, 45.6, 90, "F"),
    "J4": (3.8, 49.4, 270, "F"),
    # Buttons below the screen: LEFT | MODE | HOME | RIGHT on a gentle arc.
    "SW3": (6.0, 58.0, 0, "F"),
    "SW4": (16.2, 58.0, 0, "F"),
    "SW6": (28.5, 58.0, 0, "F"),
    "SW5": (39.5, 58.0, 0, "F"),
    "R8": (11.0, 54.0, 0, "F"),
    "R9": (20.0, 54.0, 0, "F"),
    "R21": (34.0, 54.0, 0, "F"),
    "R10": (41.0, 54.0, 0, "F"),
    "H1": (3.0, 65.0, 0, "F"),
    "H2": (41.0, 65.0, 0, "F"),
    # Back: the 3xAAA holder (placed by its outline, see place_battery).
    "BT1": None,
}

# GND and 3V3 reach their inner planes through vias, so they stay in the
# default class; 0.3 mm still leaves the 0.5 mm-pitch pads of U2 and U6.
POWER_NETS = {"VSYS", "VBUS", "BAT_RAW", "SW1", "SW2", "DISP_3V3",
              "BL_A", "BL_K", "SPK_P", "SPK_N"}


def mm(v):
    return pcbnew.FromMM(v)


def pt(x, y):
    return pcbnew.VECTOR2I(mm(ORIGIN[0] + x), mm(ORIGIN[1] + y))


def read_netlist():
    net_path = os.path.join(PROJ_DIR, PROJECT + ".net")
    subprocess.run(["kicad-cli", "sch", "export", "netlist", "-o", net_path, SCH],
                   check=True, stdout=subprocess.DEVNULL)
    root = kisym.parse(open(net_path).read())[0]
    os.remove(net_path)
    nets = [x for x in root if isinstance(x, list) and x[0] == "nets"][0][1:]
    pad_net = {}
    for n in nets:
        name = kisym.unquote([a for a in n if isinstance(a, list) and a[0] == "name"][0][1]).lstrip("/")
        for a in n:
            if isinstance(a, list) and a[0] == "node":
                ref = kisym.unquote(a[1][1])
                pin = kisym.unquote(a[2][1])
                pad_net[(ref, pin)] = name
    return pad_net


def outline(board):
    w, h, r = BOARD_W, BOARD_H, CORNER_R
    segs = [((r, 0), (w - r, 0)), ((w, r), (w, h - r)), ((w - r, h), (r, h)), ((0, h - r), (0, r))]
    for a, b in segs:
        s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(pt(*a)); s.SetEnd(pt(*b))
        s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1))
        board.Add(s)
    k = r * (1 - 0.70710678)
    for a, m, b in [((0, r), (k, k), (r, 0)), ((w - r, 0), (w - k, k), (w, r)),
                    ((w, h - r), (w - k, h - k), (w - r, h)), ((r, h), (k, h - k), (0, h - r))]:
        s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_ARC)
        s.SetArcGeometry(pt(*a), pt(*m), pt(*b))
        s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(0.1))
        board.Add(s)


def courtyard_bbox(fp, layer):
    fp.BuildCourtyardCaches()
    poly = fp.GetCourtyard(layer)
    if poly.OutlineCount() == 0:
        return fp.GetBoundingBox(False, False)
    return poly.BBox()


def place_battery(fp):
    """3xAAA holder on the back, long side vertical, centred, top edge 1 mm down."""
    fp.SetOrientationDegrees(270)
    fp.Flip(fp.GetPosition(), False)
    bb = courtyard_bbox(fp, pcbnew.B_CrtYd)
    want_x = mm(ORIGIN[0] + (BOARD_W - pcbnew.ToMM(bb.GetWidth())) / 2)
    want_y = mm(ORIGIN[1] + 1.0)
    fp.Move(pcbnew.VECTOR2I(want_x - bb.GetX(), want_y - bb.GetY()))


def zone(board, net, layer, inset=0.3):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    z.SetNet(net)
    z.SetLocalClearance(mm(0.25))
    z.SetMinThickness(mm(0.2))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(mm(0.3))
    z.SetThermalReliefSpokeWidth(mm(0.4))
    o = z.Outline()
    o.NewOutline()
    for x, y in [(inset, inset), (BOARD_W - inset, inset), (BOARD_W - inset, BOARD_H - inset), (inset, BOARD_H - inset)]:
        o.Append(pt(x, y))
    board.Add(z)
    return z


def design_rules(board):
    ds = board.GetDesignSettings()
    ds.SetCopperLayerCount(4)
    board.SetCopperLayerCount(4)
    ds.m_TrackMinWidth = mm(0.15)
    ds.m_MinClearance = mm(0.15)
    ds.m_ViasMinSize = mm(0.45)
    ds.m_MinThroughDrill = mm(0.2)
    ds.m_CopperEdgeClearance = mm(0.3)
    ns = ds.m_NetSettings
    default = ns.m_DefaultNetClass
    default.SetTrackWidth(mm(0.2))
    default.SetClearance(mm(0.15))
    default.SetViaDiameter(mm(0.6))
    default.SetViaDrill(mm(0.3))
    power = None
    return power


def build():
    pad_net = read_netlist()
    board = pcbnew.NewBoard(PCB) if hasattr(pcbnew, "NewBoard") else pcbnew.BOARD()
    design_rules(board)
    nets = {}

    def net(name):
        if name not in nets:
            n = pcbnew.NETINFO_ITEM(board, name)
            board.Add(n)
            nets[name] = n
        return nets[name]

    outline(board)
    for part in PARTS:
        if part.get("no_board"):
            continue
        ref = part["ref"]
        lib, name = part["footprint"].split(":")
        fp = pcbnew.FootprintLoad(os.path.join(FP_DIR, lib + ".pretty"), name)
        fp.SetFPID(pcbnew.LIB_ID(lib, name))
        fp.SetReference(ref)
        fp.SetValue(part["value"])
        fp.Value().SetVisible(False)
        # Small parts are too dense for readable labels; F.Fab keeps them.
        if re.match(r"(R|C|TP|D|L|Q|H)\d", ref):
            fp.Reference().SetVisible(False)
        fp.SetPath(pcbnew.KIID_PATH("/" + uid(ref)))
        for key in ("MPN", "LCSC"):
            if part.get(key.lower()):
                fp.SetField(key, part[key.lower()])
                fp.GetFieldByName(key).SetVisible(False)
        board.Add(fp)
        place = PLACEMENT.get(ref, "missing")
        if place == "missing":
            raise SystemExit(f"{ref}: no placement")
        if ref == "BT1":
            place_battery(fp)
        else:
            x, y, rot, side = place
            fp.SetPosition(pt(x, y))
            fp.SetOrientationDegrees(rot)
            if side == "B":
                fp.Flip(fp.GetPosition(), False)
        for pad in fp.Pads():
            name = pad_net.get((ref, pad.GetNumber()))
            if name:
                pad.SetNet(net(name))
    zone(board, net("GND"), pcbnew.In1_Cu)
    zone(board, net("3V3"), pcbnew.In2_Cu)
    board.Save(PCB)
    return board


def write_netclasses():
    import json
    pro = os.path.join(PROJ_DIR, PROJECT + ".kicad_pro")
    with open(pro) as f:
        d = json.load(f)
    ns = d.setdefault("net_settings", {})
    classes = [c for c in ns.get("classes", []) if c.get("name") != "Power"]
    base = dict(next(c for c in classes if c["name"] == "Default"))
    base.update(name="Power", track_width=0.3, clearance=0.15, via_diameter=0.7, via_drill=0.35)
    ns["classes"] = classes + [base]
    ns["netclass_patterns"] = [{"netclass": "Power", "pattern": n} for n in sorted(POWER_NETS)]
    with open(pro, "w") as f:
        json.dump(d, f, indent=2)


if __name__ == "__main__":
    build()
    write_netclasses()
    print("wrote", PCB)
