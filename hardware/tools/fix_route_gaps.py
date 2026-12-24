"""Close the two Freerouting gaps from U1 button pads to the button-row cluster."""
import pcbnew

from gen_pcb import ORIGIN, PCB, mm, pt

board = pcbnew.LoadBoard(PCB)
nets = {n.GetNetname(): n for n in board.GetNetInfo().NetsByName().values()}


def add_seg(x0, y0, x1, y1, net_name):
    tr = pcbnew.PCB_TRACK(board)
    tr.SetStart(pt(x0, y0))
    tr.SetEnd(pt(x1, y1))
    tr.SetWidth(mm(0.2))
    tr.SetLayer(pcbnew.F_Cu)
    tr.SetNet(nets[net_name])
    board.Add(tr)


# Board mm coords from DRC (origin 100, 50).
# BTN_LEFT: U1 pad 5 -> existing cluster near SW3/R8.
add_seg(13.25, 17.27, 13.25, 53.40, "BTN_LEFT")
add_seg(13.25, 53.40, 9.54, 53.40, "BTN_LEFT")
# BTN_MODE: U1 pad 6 -> cluster near SW4/R9.
add_seg(13.25, 18.54, 13.25, 54.85, "BTN_MODE")
add_seg(13.25, 54.85, 19.66, 54.85, "BTN_MODE")

pcbnew.ZONE_FILLER(board).Fill(board.Zones())
board.BuildConnectivity()
left = board.GetConnectivity().GetUnconnectedCount(True)
board.Save(PCB)
print("unconnected after fix", left)