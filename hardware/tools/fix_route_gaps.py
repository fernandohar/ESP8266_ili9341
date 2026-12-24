"""Bridge the last two Freerouting gaps using the back side to avoid the MCU pin field."""
import pcbnew

from gen_pcb import PCB, mm, pt

board = pcbnew.LoadBoard(PCB)
nets = {n.GetNetname(): n for n in board.GetNetInfo().NetsByName().values()}


def via_at(x, y, net_name):
    v = pcbnew.PCB_VIA(board)
    v.SetPosition(pt(x, y))
    v.SetWidth(mm(0.6))
    v.SetDrill(mm(0.3))
    v.SetNet(nets[net_name])
    board.Add(v)
    return v


def track(x0, y0, x1, y1, net_name, layer):
    tr = pcbnew.PCB_TRACK(board)
    tr.SetStart(pt(x0, y0))
    tr.SetEnd(pt(x1, y1))
    tr.SetWidth(mm(0.2))
    tr.SetLayer(layer)
    tr.SetNet(nets[net_name])
    board.Add(tr)


bc = pcbnew.B_Cu

# BTN_LEFT: U1-5 -> back-side channel x=39 -> existing cluster at (9.54, 53.40).
via_at(13.25, 17.27, "BTN_LEFT")
via_at(9.54, 53.40, "BTN_LEFT")
track(13.25, 17.27, 39.0, 17.27, "BTN_LEFT", bc)
track(39.0, 17.27, 39.0, 53.40, "BTN_LEFT", bc)
track(39.0, 53.40, 9.54, 53.40, "BTN_LEFT", bc)

# BTN_MODE: U1-6 -> cluster at (19.66, 54.85).
via_at(13.25, 18.54, "BTN_MODE")
via_at(19.66, 54.85, "BTN_MODE")
track(13.25, 18.54, 40.0, 18.54, "BTN_MODE", bc)
track(40.0, 18.54, 40.0, 54.85, "BTN_MODE", bc)
track(40.0, 54.85, 19.66, 54.85, "BTN_MODE", bc)

pcbnew.ZONE_FILLER(board).Fill(board.Zones())
board.BuildConnectivity()
board.Save(PCB)
print("unconnected after fix", board.GetConnectivity().GetUnconnectedCount(True))