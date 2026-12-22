"""Check the row codec, fallback and exact pixel indices for shipped backgrounds."""
import re
from pathlib import Path
from dataclasses import replace
from sprite_encoding import EncodedSheet, compress_rows


def check_policy():
    # 192 x 256 single-byte indices are exactly 48 KiB.
    full = EncodedSheet(8, 192, 256, [0, 1], [0] * 49152, [],
                        [('full', 0, 0, 192, 256)], None)
    assert compress_rows(full).row_rle
    small = replace(full, sheet_height=255, pixels=full.pixels[:-192],
                    regions=[('full', 0, 0, 192, 255)])
    multi = replace(full, regions=[('a', 0, 0, 96, 256), ('b', 96, 0, 96, 256)])
    noisy = replace(full, pixels=[0, 1] * 24576)
    # At 200 pixels per row, 79 runs plus the offset save exactly 20%.
    boundary = replace(full, sheet_width=200, regions=[('full', 0, 0, 200, 256)],
                       pixels=([0, 1] * 39 + [0] * 122) * 256)
    assert compress_rows(boundary).row_rle
    # One extra run per row saves only 19% and must stay unpacked.
    marginal = replace(boundary, pixels=([0, 1] * 40 + [1] * 120) * 256)
    for sheet in (small, multi, noisy, marginal):
        assert compress_rows(sheet) is sheet
    print("RLE size, region and savings checks passed")


def check(name, source):
    text = (Path(__file__).resolve().parent.parent / 'src' / f'image_{name}.h').read_text()
    block = text.split(name + 'Pixels[')[1].split('};')[0]
    stored = bytes(int(x, 16) for x in re.findall(r'0x([a-fA-F0-9]+)', block))
    from sprite_encoding import encode_sheet
    from PIL import Image
    with Image.open(Path(__file__).resolve().parent.parent / 'assets' / source) as image:
        sheet = encode_sheet(image.convert('RGBA'), [('full', 0, 0, 240, 320)], 8, None)
    assert stored == bytes(compress_rows(sheet).pixels), name
    for y in range(320):
        pos = int.from_bytes(stored[2*y:2*y+2], 'little')
        row = []
        while len(row) < 240:
            end, index = stored[pos:pos+2]
            assert len(row) < end <= 240 and index < len(sheet.palette)
            row.extend([index] * (end - len(row)))
            pos += 2
        assert row == sheet.pixels[240*y:240*y+240], (name, y)
    print(f'{name}: {len(stored)} bytes, all rows match')

if __name__ == '__main__':
    check_policy()
    check('pet_forest', 'pet_meadow.png')
    check('acorn_catch_bg', 'acorn_catch_bg_preview.png')
    check('susuwatari', 'susuwatari.png')
