#!/usr/bin/env python3
"""The frame of the screen and the places of the panel: tiles and their map. All of it
is our own. own.py puts them in data/own.bin."""

W, H = 40, 32
LOGO, FACE, NONE = 0x80, 0x60, 0
# 16 colours, from title.py: 0-2 dark, 4-9 stone, 10-14 gold, 15 the ground of the panel
STONES = ((0, 0, 15, 7), (0, 8, 7, 15), (8, 8, 15, 15))


def stone(x, y):
    """A wall of cut stones, 16 x 16 pixels, that joins with itself."""
    row = y // 8
    u = (x + 8 * row) % 16
    v = y % 8
    if v == 7 or u == 15:
        return 1
    if v == 0 or u == 0:
        return 6 if v == 0 and u == 0 else 5
    if v == 6 or u == 14:
        return 2
    return 4 if (u * 3 + v * 5 + row * 7) % 11 > 1 else 5


RIM = (1, 14, 12, 11, 10, 0, 0, 0)              # from the stones to the window


def tiles():
    """Rows of 8 x 8 colours for each tile, from tile 0."""
    t = [[[3] * 8 for _ in range(8)]]
    for r in (0, 8):
        for c in (0, 8):
            t.append([[stone(c + x, r + y) for x in range(8)] for y in range(8)])

    def edge(f):
        t.append([[f(x, y) for x in range(8)] for y in range(8)])
    rim = lambda d, x, y: RIM[d] if d < 5 else 0
    edge(lambda x, y: rim(y, x, y) if y < 5 else 0)                 # 5 top
    edge(lambda x, y: rim(7 - y, x, y))                             # 6 bottom
    edge(lambda x, y: rim(x, x, y))                                 # 7 left
    edge(lambda x, y: rim(7 - x, x, y))                             # 8 right
    edge(lambda x, y: rim(min(x, y), x, y))                         # 9 top left
    edge(lambda x, y: rim(min(7 - x, y), x, y))                     # 10 top right
    edge(lambda x, y: rim(min(x, 7 - y), x, y))                     # 11 bottom left
    edge(lambda x, y: rim(min(7 - x, 7 - y), x, y))                 # 12 bottom right
    edge(lambda x, y: 15)                                           # 13 the ground of the panel
    # 14 to 17: a boss of gold on the corners of the screen
    boss = lambda x, y: (lambda d: 14 if d < 9 and x + y < 13 else 12 if d < 20 else 11 if d < 34 else 10 if d < 46 else 0 if d < 56 else stone(x, y))((x - 7.5) ** 2 + (y - 7.5) ** 2)
    for r in (0, 8):
        for c in (0, 8):
            edge(lambda x, y: boss(c + x, r + y))
    return t


def frame_tiles():
    out = bytearray()
    for t in tiles():
        for row in t:
            out += bytes(row[x] << 4 | row[x + 1] for x in range(0, 8, 2))
    assert len(out) <= 1024
    return bytes(out)


def panel_map():
    m = [[1 + (r % 2) * 2 + c % 2 for c in range(W)] for r in range(H)]
    attr = [[0] * W for _ in range(H)]

    def frame(r0, c0, r1, c1, ground):
        for r in range(r0, r1 + 1):
            for c in range(c0, c1 + 1):
                top, bottom, left, right = r == r0, r == r1, c == c0, c == c1
                m[r][c] = (9 if left else 10 if right else 5) if top else (11 if left else 12 if right else 6) if bottom \
                    else 7 if left else 8 if right else ground
    frame(3, 3, 20, 36, 0)                      # the window
    frame(20, 3, 28, 36, 0)                     # the panel
    for c in range(4, 36):
        m[20][c] = 6
    m[20][3], m[20][36] = 7, 8
    for r, c in ((0, 0), (0, 38), (30, 0), (30, 38)):
        for k in range(4):
            m[r + k // 2][c + k % 2] = 14 + k
    for k in range(18 * 7):                     # 18 x 7 tiles
        r, c = 21 + k // 18, 11 + k % 18
        m[r][c], attr[r][c] = LOGO + k, 0x30
    for k in range(25):                         # 5 x 5
        r, c = 21 + k // 5, 30 + k % 5
        m[r][c], attr[r][c] = FACE + k, 0x40
    return bytes(v for r in range(H) for c in range(W) for v in (m[r][c], attr[r][c]))


if __name__ == '__main__':
    import os
    from PIL import Image
    from paint import ROOT
    from title import P
    t, m = tiles(), panel_map()
    pal = P.bytes()
    im = Image.new('RGB', (320, 256), (0, 0, 36))
    for r in range(H):
        for c in range(W):
            n = m[2 * (r * W + c)]
            if n < len(t):
                for y in range(8):
                    for x in range(8):
                        v = t[n][y][x]
                        if v != 3:
                            im.putpixel((c * 8 + x, r * 8 + y), tuple(pal[3 * v:3 * v + 3]))
    im.resize((960, 768), Image.NEAREST).save(os.path.join(ROOT, 'build', 'art', 'panel.png'))
