#!/usr/bin/env python3
"""Generates src/ClockFont.h, the smooth outlined glyphs for the home screen clock.

Each glyph is pre-rendered from Nunito Black at its final on-screen size, with
4x supersampling, so the firmware only blends: every pixel is one byte holding
the outline coverage (high nibble) and the fill coverage (low nibble), 0..15.
The outline is the fill grown by a disk, so overlapping neighbours merge by
taking the larger coverage.

Usage (from GameBase/):
  curl -L -o /tmp/Nunito.ttf \
    'https://github.com/google/fonts/raw/main/ofl/nunito/Nunito%5Bwght%5D.ttf'
  python3 tools/gen_clock_font.py /tmp/Nunito.ttf > src/ClockFont.h

Needs Pillow and numpy. Nunito is licensed under the SIL Open Font License 1.1.
"""
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

SS = 4  # supersampling factor
SCREEN_W = 240

WEEKDAYS = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"]
MONTHS = ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"]


def load_font(path, px):
    font = ImageFont.truetype(path, px)
    font.set_variation_by_name(b"Black")
    return font


def font_for_digit_height(path, digit_h):
    px = digit_h
    seen = set()
    for _ in range(40):
        font = load_font(path, px)
        box = font.getbbox("0123456789", anchor="ls")
        h = box[3] - box[1]
        if h == digit_h or px in seen:
            return font, -box[1]
        seen.add(px)
        px = max(px + (1 if h < digit_h else -1), int(round(px * digit_h / h))) if h < digit_h \
            else min(px - 1, int(round(px * digit_h / h)))
    raise SystemExit("could not hit digit height %d" % digit_h)


def disk_dilate(mask, radius):
    out = np.zeros_like(mask)
    h, w = mask.shape
    for dy in range(-radius, radius + 1):
        for dx in range(-radius, radius + 1):
            if dx * dx + dy * dy > radius * radius:
                continue
            ys, yd = (slice(0, h - dy), slice(dy, h)) if dy >= 0 else (slice(-dy, h), slice(0, h + dy))
            xs, xd = (slice(0, w - dx), slice(dx, w)) if dx >= 0 else (slice(-dx, w), slice(0, w + dx))
            np.maximum(out[yd, xd], mask[ys, xs], out=out[yd, xd])
    return out


def downsample(a):
    h, w = a.shape
    return a.reshape(h // SS, SS, w // SS, SS).mean(axis=(1, 3))


def render_glyph(path, ch, digit_h, stretch, outline):
    """Returns (x, y, w, h, advance, bytes) relative to the pen and the line top."""
    font, digit_top = font_for_digit_height(path, digit_h * SS)
    advance = round(font.getlength(ch) * stretch / SS)
    if ch == " ":
        return 0, 0, 0, 0, advance, b""
    pad = (outline + 2) * SS
    size = font.size
    img = Image.new("L", (size * 2 + pad * 2, size * 2 + pad * 2), 0)
    # Baseline at y = size + pad; the digit tops land at size + pad - digit_top.
    ImageDraw.Draw(img).text((pad, size + pad), ch, font=font, fill=255, anchor="ls")
    fill = np.asarray(img, dtype=np.float32) / 255.0
    if stretch != 1.0:
        new_w = int(round(fill.shape[1] * stretch))
        fill = np.asarray(Image.fromarray((fill * 255).astype(np.uint8)).resize(
            (new_w, fill.shape[0]), Image.LANCZOS), dtype=np.float32) / 255.0
    line_top = size + pad - digit_top
    pen_x = int(round(pad * stretch))
    # Align the supersampled grid so the pen and the line top sit on pixel edges.
    x_shift = pen_x % SS
    y_shift = line_top % SS
    fill = fill[y_shift:, x_shift:]
    pen_x -= x_shift
    line_top -= y_shift
    h, w = fill.shape
    fill = fill[: h - h % SS, : w - w % SS]
    outl = disk_dilate(fill, outline * SS)

    f = np.clip(np.rint(downsample(fill) * 15), 0, 15).astype(np.uint8)
    o = np.clip(np.rint(downsample(outl) * 15), 0, 15).astype(np.uint8)
    ys, xs = np.nonzero(o)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    f, o = f[y0:y1, x0:x1], o[y0:y1, x0:x1]
    data = ((o << 4) | f).astype(np.uint8).tobytes()
    return (int(x0 - pen_x // SS), int(y0 - line_top // SS), int(x1 - x0), int(y1 - y0),
            advance, data)


def text_width(glyphs, text):
    return sum(glyphs[c][4] for c in text)


def emit(name, chars, glyphs, digit_h, outline, out):
    blob = bytearray()
    rows = []
    for c in chars:
        x, y, w, h, adv, data = glyphs[c]
        rows.append("  {%d, %d, %d, %d, %d, %d},  // '%s'" % (len(blob), w, h, x, y, adv, c))
        blob += data
    out.append("static const uint8_t %sBits[] PROGMEM = {" % name)
    for i in range(0, len(blob), 20):
        out.append("  " + ", ".join("0x%02x" % b for b in blob[i:i + 20]) + ",")
    out.append("};")
    out.append("static const ClockGlyph %sGlyphs[] PROGMEM = {" % name)
    out.extend(rows)
    out.append("};")
    out.append('static const ClockFont %s = {"%s", %sGlyphs, %sBits, %d, %d};' % (
        name, chars, name, name, digit_h, outline))
    out.append("")
    return len(blob) + 8 * len(chars)


def build(path, chars, digit_h, stretch, outline):
    return {c: render_glyph(path, c, digit_h, stretch, outline) for c in chars}


def main():
    path = sys.argv[1]

    times = ["%d:%02d" % (h, m) for h in range(1, 13) for m in range(60)]
    times += ["%02d:%02d" % (h, m) for h in range(24) for m in range(60)]
    time_chars = "0123456789:"
    time_glyphs = build(path, time_chars, 40, 1.0, 3)
    widest = max(text_width(time_glyphs, t) for t in times)
    stretch = min(1.4, 214.0 / widest)
    time_glyphs = build(path, time_chars, 40, stretch, 3)
    widest = max(text_width(time_glyphs, t) for t in times)

    dates = ["%s %s %d  %s" % (w, m, d, ap) for w in WEEKDAYS for m in MONTHS
             for d in range(1, 32) for ap in ("AM", "PM")]
    date_chars = "".join(sorted(set("".join(dates))))
    date_glyphs = build(path, date_chars, 13, 1.0, 2)
    widest_date = max(text_width(date_glyphs, d) for d in dates)
    if widest > 220 or widest_date > 232:
        raise SystemExit("text too wide: time %d, date %d" % (widest, widest_date))

    out = [
        "// Generated by tools/gen_clock_font.py from Nunito Black - do not edit.",
        "// Nunito: Copyright 2014 The Nunito Project Authors, SIL Open Font License 1.1.",
        "// Widest time %d px (x-stretch %.3f), widest date %d px." % (widest, stretch, widest_date),
        "#pragma once",
        "",
        "#include <Arduino.h>",
        "",
        "// One byte per pixel: outline coverage in the high nibble, fill coverage in",
        "// the low nibble. x/y place the box relative to the pen and the digit tops.",
        "struct ClockGlyph {",
        "  uint16_t offset;",
        "  uint8_t w, h;",
        "  int8_t x, y;",
        "  uint8_t advance;",
        "};",
        "",
        "struct ClockFont {",
        "  const char *chars;",
        "  const ClockGlyph *glyphs;",
        "  const uint8_t *bits;",
        "  uint8_t digitHeight;",
        "  uint8_t outline;",
        "};",
        "",
    ]
    total = emit("clockTimeFont", time_chars, time_glyphs, 40, 3, out)
    total += emit("clockDateFont", date_chars, date_glyphs, 13, 2, out)
    sys.stderr.write("time %d px, date %d px, %d bytes\n" % (widest, widest_date, total))
    print("\n".join(out))


if __name__ == "__main__":
    main()
