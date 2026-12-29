#!/usr/bin/env python3
"""Writes data/own.bin, our own data in the NEX: src/view/inside.h has its layout.
Nothing in it is from the original."""
import os
import random

from paint import ROOT

CARPET = 208
WALL_TRIM = 200


def carpet():
    """32 x 16: a skirting board, then the floor with a carpet that goes along the wall."""
    p = []
    for y in range(16):
        row = []
        for x in range(32):
            if y == 0:
                c = WALL_TRIM + 5
            elif y < 3:
                c = WALL_TRIM + 3
            elif y == 3:
                c = WALL_TRIM
            elif y in (4, 15):
                c = CARPET + 1
            elif y in (5, 14):
                c = 24 + 5
            else:
                d = abs((x + 8) % 16 - 8) + abs(y - 9.5) * 2
                c = CARPET + (5 if d < 3 else 2 if d < 5 else 4 if y < 10 else 3)
            row.append(c)
        p.append(row)
    return p


def main():
    page = bytearray(8192)
    rug = carpet()
    for y in range(16):
        page[0x0E00 + 32 * y:0x0E00 + 32 * y + 32] = bytes(rug[y])
    for y in range(384):
        page[0x1000 + y] = 144 + min(23, y * 24 // 384)
    rnd = random.Random(5)
    for c in range(240):
        for k in range(2):
            y = rnd.randrange(0, 250)
            page[0x1200 + 4 * c + 2 * k] = y
            page[0x1200 + 4 * c + 2 * k + 1] = 0x80 | rnd.choice((0, 0, 0, 1, 1, 2, 3)) << 3 | rnd.randrange(8) if rnd.random() < 0.4 else 0
    from panel import panel_map, frame_tiles
    page[0:2560] = panel_map()
    tiles = frame_tiles()
    page[0x0A00:0x0A00 + len(tiles)] = tiles
    menu = os.path.join(ROOT, 'build', 'art', 'menu.bin')
    data = open(menu, 'rb').read() if os.path.exists(menu) else bytes(10 * 8192)
    assert len(data) == 10 * 8192
    with open(os.path.join(ROOT, 'data', 'own.bin'), 'wb') as f:
        f.write(bytes(page) + data)


if __name__ == '__main__':
    main()
