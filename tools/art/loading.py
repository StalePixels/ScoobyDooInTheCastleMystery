#!/usr/bin/env python3
"""Paints the loading screen: art/loading/screen.png, with a palette of its own. The
original's colour of each pixel says what it is. build/art/loading.png is for a look."""
import os
import random

from PIL import Image

from paint import CLEAR, ROOT, Palette
from orig import MEM

W, H = 256, 192
P = Palette()
SKY = P.put(0, '000', '001', '001', '002', '002', '102', '102', '103', '113', '203', '213', '214', '314', '324', '424', '534')
STONE = P.ramp(16, '001', '667', 16, '224')
HILL = P.ramp(32, '001', '536', 12, '213')
RED = P.put(48, '100', '300', '400', '500', '600', '710', '720', '730', '740', '751', '762', '774')
SIDE = P.put(60, '100', '201', '302', '403')
PAPER = P.ramp(64, '420', '776', 8, '763')
GREEN = P.ramp(72, '010', '575', 8, '142')
GLOW = P.put(80, '620', '740', '760', '775')
GLASS = P.ramp(84, '013', '577', 4)
CHROME = P.ramp(88, '001', '777', 8, '147')
GOLD = P.ramp(96, '210', '775', 8, '640')
BOLT = P.put(104, '777', '667', '446', '225', '777')
ORANGE = P.put(112, '510', '620', '730')
STARS = P.put(116, '334', '445', '667')

bit = [[MEM[0x4000 + ((y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3)] >> (7 - x % 8) & 1 for x in range(W)] for y in range(H)]
attr = [[MEM[0x5800 + (y >> 3) * 32 + x] for x in range(32)] for y in range(H)]
col = [[(attr[y][x >> 3] & 7 if bit[y][x] else attr[y][x >> 3] >> 3 & 7) for x in range(W)] for y in range(H)]
out = [[SKY[min(15, y * 16 // 150)] for x in range(W)] for y in range(H)]
rnd = random.Random(3)


def near(x, y, c, r):
    n = k = 0
    for v in range(max(0, y - r), min(H, y + r + 1)):
        for u in range(max(0, x - r), min(W, x + r + 1)):
            n += 1
            k += col[v][u] in c
    return k / n


for _ in range(70):
    x, y = rnd.randrange(W), rnd.randrange(110)
    if near(x, y, (0,), 2) == 1:
        out[y][x] = STARS[rnd.choice((0, 0, 1, 2))]

for y in range(H):
    for x in range(W):
        c = col[y][x]
        castle = x > 164 - max(0, y - 100) * 0.6 and y < 176
        ground = y >= 168
        if c == 7 and y < 60:                                   # lightning
            out[y][x] = BOLT[0]
        elif c == 0 and y < 60 and 134 < x and near(x, y, (7,), 2) > 0:
            out[y][x] = BOLT[2 if near(x, y, (7,), 1) > 0 else 3]
        elif c == 2:                                            # the logo
            if near(x, y, (2,), 1) > 0.7 or near(x, y, (2,), 2) > 0.6:
                t = y / 36 if y < 29 or x < 46 else (y - 26) / 28
                out[y][x] = RED[11 - min(9, max(0, int(t * 9)))]
                if y == 0 or col[y - 1][x] != 2:
                    out[y][x] = RED[11]
            else:
                out[y][x] = SIDE[1]
        elif c == 6 and y < 94:                                 # the banners
            out[y][x] = PAPER[6 - (y % 24) // 8] if col[y - 1][x] == 6 or bit[y - 1][x] else PAPER[7]
        elif c == 0 and 64 <= y < 94 and x < 135 and near(x, y, (6,), 2) > 0.3:
            out[y][x] = SIDE[0]
        elif c == 6 and y < 106:
            out[y][x] = GOLD[7 - (y - 96) // 2]
        elif c in (5, 4, 6, 7) and x > 168 and 134 <= y < 176:  # the maker
            out[y][x] = CHROME[max(2, 7 - (y - 136) // 4)] if y < 160 else GOLD[max(2, 7 - (y - 160) // 3)]
        elif c == 0 and x > 180 and 136 <= y < 176 and near(x, y, (5, 6, 7), 1) > 0:
            out[y][x] = CHROME[0]
        elif c == 4:                                            # the van
            out[y][x] = GREEN[6 if y < 147 else 5 if y < 156 else 4]
            if 158 <= y < 161:
                out[y][x] = ORANGE[2]
            if 62 <= x <= 72 and 147 <= y < 156:
                out[y][x] = GLASS[3 if x + y < 218 else 2]
        elif c == 1 and 40 <= x < 76 and 143 <= y < 168 and near(x, y, (4,), 2) > 0.2:
            out[y][x] = ORANGE[1] if y < 158 else GREEN[1]
        elif c == 5:                                            # lights
            if 100 <= x < 122:
                out[y][x] = PAPER[6]
            else:
                out[y][x] = GLOW[3 if near(x, y, (5,), 1) > 0.6 else 2]
        elif c == 1:
            d = near(x, y, (1,), 1)
            if castle:
                # light from the left, dark where the original has its pattern
                k = 9
                left = 0
                while left < 6 and x - left - 1 >= 0 and col[y][x - left - 1] == 1:
                    left += 1
                k += 3 - left // 2 if left < 6 else -1
                k -= int((1 - near(x, y, (1,), 2)) * 9)
                k -= (x - 200) // 24
                out[y][x] = STONE[min(15, max(1, k))]
            elif ground:
                out[y][x] = HILL[max(1, int(d * 5) - (y - 168) // 4)]
            else:
                far = min(1.0, max(0.0, (y - 108) / 60))
                out[y][x] = HILL[max(2, int((10 - 5 * far) * (0.45 + 0.55 * near(x, y, (1,), 2))))]
        elif c == 0 and y >= 106:                               # lines, the tree, shadows
            if near(x, y, (1, 4), 2) > 0.12 or y >= 134:
                out[y][x] = STONE[1] if castle else HILL[0]
            if ground:
                out[y][x] = HILL[0]
        elif c == 0 and x > 164 and near(x, y, (1,), 3) > 0.45:
            d = near(x, y, (1,), 2)
            out[y][x] = STONE[1 + int(d * 4)]
for y in range(176, H):
    for x in range(W):
        out[y][x] = HILL[0] if y > 177 else HILL[1]

path = os.path.join(ROOT, 'art', 'loading', 'screen.png')
im = Image.new('P', (W, H))
im.putpalette(P.bytes())
im.putdata([c for r in out for c in r])
os.makedirs(os.path.dirname(path), exist_ok=True)
im.save(path)
im.convert('RGB').resize((W * 4, H * 4), Image.NEAREST).save(os.path.join(ROOT, 'build', 'art', 'loading.png'))
