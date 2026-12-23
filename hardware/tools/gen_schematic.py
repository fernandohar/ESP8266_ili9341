"""Generate the Rev A schematic (KiCad 8) from the part table in parts.py.

Every symbol pin gets a short wire and a net label (or a no-connect flag), so
the schematic is the netlist made visible. The script refuses to write a
schematic with any pin left unassigned.

    python3 hardware/tools/gen_schematic.py
    kicad-cli sch erc hardware/totoro-rev-a/totoro-rev-a.kicad_sch
"""
import os
import sys
import uuid

sys.path.insert(0, os.path.dirname(__file__))
import kisym  # noqa: E402
from parts import PARTS, PROJECT, NC  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, "..", PROJECT)
GRID = 2.54
STUB = 2.54
CHAR_W = 1.0  # approx. label text width per character, mm
LOCAL_LIB = "totoro"
local_syms = {}
SHEET_W, SHEET_H = 841.0, 594.0  # A1 landscape
MARGIN = 20.0


GROUP_TITLES = {
    "power": "Power: 3xAAA / USB -> VSYS -> TPS63001 buck-boost -> 3V3",
    "usb": "USB-C (native USB on the ESP32-S3)",
    "mcu": "ESP32-S3-WROOM-1-N16R8",
    "buttons": "Buttons (active low, wake from deep sleep)",
    "display": "Display: ER-TFT020-3 LCD + ER-TPC020-3 touch, switched rail, backlight",
    "sensors": "DS3231MZ clock + LSM6DSL step counter (I2C bus 1)",
    "audio": "MAX98357A I2S amplifier + speaker",
    "mech": "Mounting holes",
}


def uid(seed):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, "totoro-rev-a/" + seed))


def snap(v):
    return round(v / GRID) * GRID


def fmt(v):
    return ("%.4f" % v).rstrip("0").rstrip(".")


def outward(angle):
    """Unit vector (schematic coords, y down) pointing away from the body."""
    a = int(round(angle)) % 360
    return {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[a]


def label_angle(dx, dy):
    return {(-1, 0): 180, (1, 0): 0, (0, 1): 270, (0, -1): 90}[(dx, dy)]


def resolve_pins(part):
    sym = kisym.flatten_symbol(part["lib"], part["symbol"])
    pins = kisym.pins(sym)
    nets = part["nets"]
    by_num = {}
    for p in pins:
        if p["num"] in nets:
            net = nets[p["num"]]
        elif p["name"] in nets:
            net = nets[p["name"]]
        else:
            raise SystemExit(f'{part["ref"]}: pin {p["num"]} ({p["name"]}) has no net')
        by_num.setdefault(p["num"], (p, net))
    known = {p["num"] for p in pins} | {p["name"] for p in pins}
    for key in nets:
        if key not in known:
            raise SystemExit(f'{part["ref"]}: net table names unknown pin {key!r}')
    return sym, list(by_num.values())


def retype_pins(node, types):
    """Copy of a symbol with some electrical pin types overridden."""
    if not isinstance(node, list):
        return node
    if node and node[0] == "pin":
        num = next(a for a in node if isinstance(a, list) and a[0] == "number")
        if kisym.unquote(num[1]) in types:
            return [node[0], types[kisym.unquote(num[1])]] + node[2:]
        return node
    return [retype_pins(x, types) for x in node]


def extents(pins_nets):
    xs0, xs1, ys0, ys1 = [0.0], [0.0], [0.0], [0.0]
    for p, net in pins_nets:
        dx, dy = outward(p["angle"])
        x, y = p["x"], -p["y"]
        text = 0 if net == NC else STUB + CHAR_W * len(net) + 2
        ex, ey = x + dx * text, y + dy * text
        if dy:
            ex0, ex1 = x - 1.5, x + 1.5
        else:
            ex0, ex1 = min(x, ex), max(x, ex)
        xs0.append(min(ex0, x)); xs1.append(max(ex1, x))
        ys0.append(min(y, ey) - 1.5); ys1.append(max(y, ey) + 1.5)
    return min(xs0) - 4, max(xs1) + 4, min(ys0) - 6, max(ys1) + 6


def build():
    root = uid("root")
    lib_syms = {}
    items = []
    local_syms.clear()
    x_cursor, y_cursor, row_h = MARGIN, MARGIN, 0.0
    group = None
    for part in PARTS:
        lib_id = f'{part["lib"]}:{part["symbol"]}'
        sym, pins_nets = resolve_pins(part)
        if part.get("pin_types"):
            lib_id = f'{LOCAL_LIB}:{part["symbol"]}'
            sym = retype_pins(sym, part["pin_types"])
            local_syms[part["symbol"]] = sym
        if lib_id not in lib_syms:
            node = list(sym)
            node[1] = kisym.quote(lib_id)
            lib_syms[lib_id] = node
        x0, x1, y0, y1 = extents(pins_nets)
        w, h = x1 - x0, y1 - y0
        if part.get("group") != group:
            if group is not None:
                x_cursor, y_cursor, row_h = MARGIN, y_cursor + row_h + 8, 0.0
            title = GROUP_TITLES.get(part.get("group"))
            if title:
                items.append(f'(text {kisym.quote(title)} (exclude_from_sim no) (at {fmt(snap(MARGIN))} '
                             f'{fmt(snap(y_cursor))} 0) (effects (font (size 3 3) bold) (justify left bottom)) '
                             f'(uuid "{uid("title/" + title)}"))')
                y_cursor += 4
        group = part.get("group")
        if x_cursor + w > SHEET_W - MARGIN:
            x_cursor, y_cursor, row_h = MARGIN, y_cursor + row_h + 4, 0.0
        sx, sy = snap(x_cursor - x0), snap(y_cursor - y0)
        x_cursor += w + 4
        row_h = max(row_h, h)
        if y_cursor + h > SHEET_H - MARGIN:
            raise SystemExit("schematic does not fit on the sheet")
        items.append(symbol_instance(part, lib_id, sym, sx, sy, root))
        seen = {}
        for p, net in pins_nets:
            px, py = sx + p["x"], sy - p["y"]
            key = (round(px, 3), round(py, 3))
            if key in seen:
                if seen[key] != net:
                    raise SystemExit(f'{part["ref"]}: stacked pins at {key} on {seen[key]} and {net}')
                continue
            seen[key] = net
            if net == NC:
                if p["type"] == "no_connect":
                    continue
                items.append(f'(no_connect (at {fmt(px)} {fmt(py)}) (uuid "{uid(part["ref"] + "/nc/" + p["num"])}"))')
                continue
            dx, dy = outward(p["angle"])
            ex, ey = px + dx * STUB, py + dy * STUB
            items.append(f'(wire (pts (xy {fmt(px)} {fmt(py)}) (xy {fmt(ex)} {fmt(ey)})) '
                         f'(stroke (width 0) (type default)) (uuid "{uid(part["ref"] + "/w/" + p["num"])}"))')
            ang = label_angle(dx, dy)
            just = "right" if ang in (180, 270) else "left"
            # Global labels keep net names free of the sheet's "/" prefix,
            # so they match the names gen_pcb.py and route.py use.
            items.append(f'(global_label {kisym.quote(net)} (shape passive) (at {fmt(ex)} {fmt(ey)} {ang}) '
                         f'(effects (font (size 1.27 1.27)) (justify {just})) '
                         f'(uuid "{uid(part["ref"] + "/l/" + p["num"])}"))')
    out = [
        '(kicad_sch (version 20231120) (generator "eeschema") (generator_version "8.0")',
        f'  (uuid "{root}")',
        '  (paper "A1")',
        '  (title_block (title "Digital Pet Totoro handheld") (rev "A") (company "Digital Pet Totoro") '
        '(comment 1 "Generated by hardware/tools/gen_schematic.py from parts.py - edit the table, not this file"))',
        "  (lib_symbols",
    ]
    for node in lib_syms.values():
        out.append("    " + kisym.dump(node, 2))
    out.append("  )")
    for it in items:
        out.append("  " + it)
    out.append('  (sheet_instances (path "/" (page "1")))')
    out.append(")")
    return "\n".join(out) + "\n"


def symbol_instance(part, lib_id, sym, x, y, root):
    ref = part["ref"]
    fp = part.get("footprint") or kisym.prop(sym, "Footprint") or ""
    fields = [
        ("Reference", ref, 0, -3),
        ("Value", part["value"], 0, 3),
        ("Footprint", fp, 0, 0),
        ("Datasheet", part.get("datasheet", kisym.prop(sym, "Datasheet") or "~"), 0, 0),
        ("MPN", part.get("mpn", ""), 0, 0),
        ("LCSC", part.get("lcsc", ""), 0, 0),
    ]
    props = []
    for name, val, dx, dy in fields:
        hide = "" if name in ("Reference", "Value") else " hide"
        props.append(f'(property {kisym.quote(name)} {kisym.quote(val)} (at {fmt(x + dx)} {fmt(y + dy)} 0) '
                     f'(effects (font (size 1.27 1.27)){hide}))')
    pin_nums = sorted({p["num"] for p in kisym.pins(sym)})
    pins = " ".join(f'(pin {kisym.quote(n)} (uuid "{uid(ref + "/p/" + n)}"))' for n in pin_nums)
    dnp = "yes" if part.get("dnp") else "no"
    in_bom = "no" if part.get("no_bom") else "yes"
    on_board = "no" if part.get("no_board") else "yes"
    return (f'(symbol (lib_id {kisym.quote(lib_id)}) (at {fmt(x)} {fmt(y)} 0) (unit 1) '
            f'(exclude_from_sim no) (in_bom {in_bom}) (on_board {on_board}) (dnp {dnp}) (uuid "{uid(ref)}") '
            + " ".join(props) + " " + pins +
            f' (instances (project "{PROJECT}" (path "/{root}" (reference "{ref}") (unit 1)))))')


def check_footprints():
    base = "/usr/share/kicad/footprints"
    for part in PARTS:
        fp = part.get("footprint")
        if part.get("no_board") or not fp:
            continue
        lib, name = fp.split(":")
        path = os.path.join(base, lib + ".pretty", name + ".kicad_mod")
        if not os.path.exists(path):
            raise SystemExit(f'{part["ref"]}: footprint {fp} not found')


if __name__ == "__main__":
    check_footprints()
    os.makedirs(OUT_DIR, exist_ok=True)
    sch = build()
    with open(os.path.join(OUT_DIR, PROJECT + ".kicad_sch"), "w") as f:
        f.write(sch)
    with open(os.path.join(OUT_DIR, LOCAL_LIB + ".kicad_sym"), "w") as f:
        f.write('(kicad_symbol_lib (version 20231120) (generator "gen_schematic")\n')
        for sym in local_syms.values():
            f.write("  " + kisym.dump(sym, 1) + "\n")
        f.write(")\n")
    with open(os.path.join(OUT_DIR, "sym-lib-table"), "w") as f:
        f.write('(sym_lib_table\n  (version 7)\n  (lib (name "%s")(type "KiCad")(uri "${KIPRJMOD}/%s.kicad_sym")'
                '(options "")(descr "Rev A symbols with board-specific pin types"))\n)\n' % (LOCAL_LIB, LOCAL_LIB))
    pro = os.path.join(OUT_DIR, PROJECT + ".kicad_pro")
    if not os.path.exists(pro):
        with open(pro, "w") as f:
            f.write('{\n  "meta": {"filename": "%s.kicad_pro", "version": 1}\n}\n' % PROJECT)
    print(f"wrote {len(PARTS)} parts to {OUT_DIR}")
