#!/usr/bin/env python3
"""Paints the title's pictures: art/title/, with the colours of the set "title".

Index 0 to 79 are the tiles: 16 colours for each kind, and colour 3 is transparent.
From 80 up they are those of Layer 2 in the menu. A sheet goes to build/art/title.png.
"""
import os

from paint import CLEAR, ROOT, Palette, Shape, sheet

P = Palette()
# tiles: 0x00 the frame, 0x10 a life, 0x20 text, 0x30 the logo, 0x40 the face
P.put(0x00, '000', '011', '112', '-', '122', '223', '233', '334', '445', '556', '210', '420', '631', '752', '775', '002')
P.put(0x10, '000', '100', '210', '-', '310', '420', '531', '642', '753', '777', '700', '025', '257', '112')
P.put(0x20, '000', '100', '210', '-', '000', '000', '000', '000', '777', '776', '775', '763', '751', '740', '630', '520')
P.put(0x30, '000', '100', '201', '-', '302', '403', '400', '500', '600', '710', '720', '730', '740', '751', '762', '774')
P.put(0x40, '000', '100', '210', '-', '310', '420', '531', '642', '753', '777', '222', '445', '112')
SKY = P.put(0x50, '001', '001', '002', '002', '102', '102', '103', '113', '203', '213', '214', '314', '324', '424', '434', '534')
SHADE = P.put(0x60, '000', '001', '101', '111', '112', '122', '223', '740')
GOLD = P.ramp(0x68, '210', '775', 8, '640')
SKIN = P.ramp(0x70, '310', '776', 8, '653')
BROWN = P.ramp(0x78, '100', '753', 8, '421')
ORANGE = P.ramp(0x80, '200', '763', 8, '620')
RED = P.ramp(0x88, '200', '744', 8, '511')
GREEN = P.ramp(0x90, '010', '463', 8, '241')
PURPLE = P.ramp(0x98, '102', '657', 8, '425')
BLUE = P.ramp(0xA0, '001', '467', 8, '135')
WHITE = P.ramp(0xA8, '112', '777', 8, '556')
BLOND = P.ramp(0xB0, '310', '776', 8, '652')
MOON = P.ramp(0xB8, '333', '776', 8, '665')
RIM = P.ramp(0xC0, '200', '776', 8, '641')
CHROME = P.ramp(0xC8, '001', '777', 8, '147')
TEXT = P.put(0xD0, '777', '776', '775', '763', '751', '740', '630', '520')
TEXT2 = P.put(0xD8, '777', '677', '577', '467', '357', '246', '136', '025')
TEXT3 = P.put(0xE8, '777', '757', '747', '737', '727', '616', '515', '414')
PAGE = P.put(0xF0, '001', '101', '102', '112', '113', '203', '213', '000')
SHAPES = []


def start(name):
    s = Shape('title/' + name)
    SHAPES.append(s)
    return s


# ---- the logo: letters that go from yellow to red, and their sides in purple

s = start('logo')
back = s.outside()
s.fill(s.all() - back, 0x34)
letters = {p for p in s.all(1) if s.density(*p, 1) > 0.75 or s.density(*p, 2) > 0.62}
s.fill(s.all(1), 0x30)
for x, y in letters:
    t = y / 36 if y < 29 or x < 46 else (y - 26) / 28
    s.out[y][x] = 0x3F - min(8, max(0, int(t * 8.5)))
    if s.inside(x, y - 1) and (x, y - 1) not in letters and (x, y + 1) in letters:
        s.out[y][x] = 0x3F
s.fill({p for p in s.all(0) - back if s.density(*p, 1) < 0.5}, 0x35)

# ---- the face and the small one of a life: light ink on black in the original


def dog(name, base, nose):
    s = start(name)
    back = s.outside()
    inside = s.all() - back
    s.fill(inside, base)
    s.light(s.all(1), [base + 4, base + 5, base + 6, base + 7, base + 8], 2)
    s.fill({p for p in s.all(0) - back}, base + 1)
    s.fill(nose, base + 1)
    return s, back


s, back = dog('face', 0x40, set())
s.light(s.flood([(7, 16)], 0, limit=lambda x, y: 3 <= x <= 12 and 11 <= y <= 24), [0x40, 0x4C, 0x4A, 0x4A, 0x4B])
s.fill(s.rect(6, 13, 7, 14), 0x49)
s, back = dog('life', 0x10, set())
s.fill({p for p in s.flood([(10, 14)], 0, limit=lambda x, y: 6 <= x <= 13 and 10 <= y <= 17)}, 0x1D)
s.fill({(9, 12), (10, 12)}, 0x19)

# ---- the statue: gold, on a plinth with its name

s = start('statue')
back = s.outside() | s.outside(sides='lr')
s.fill(s.all() - back, GOLD[0])
s.light({p for p in s.all(1) if p[1] < 106}, [GOLD[2], GOLD[3], GOLD[4], GOLD[5], GOLD[7]], 2)
s.fill({p for p in s.all(0) - back if p[1] < 106}, GOLD[1])
s.fill(s.rect(12, 11, 21, 18) & s.all(0), SHADE[2])
s.fill({(14, 12), (15, 12), (14, 13)}, WHITE[6])
s.fill({(x, y) for x, y in s.rect(0, 107, 31, 127)}, lambda x, y: RIM[5 - (y - 107) // 6])
s.frame(0, 107, 31, 127, RIM[7], RIM[1])
s.frame(1, 108, 30, 126, RIM[5], RIM[2])
s.fill(s.rect(3, 110, 28, 124), SHADE[1])
s.fill({(x, y) for x, y in s.rect(3, 111, 28, 124) if s.ink[y][x]}, lambda x, y: GOLD[7 if y < 118 else 6])

# ---- the maker's name in chrome

s = start('maker')
back = s.outside()
s.fill(s.all() - back, lambda x, y: CHROME[7 - y // 4 if y < 20 else 2 + (y - 20) // 2])
s.fill(s.all(1), lambda x, y: CHROME[1 if y < 18 else 0 if y < 21 else 1])
s.fill({p for p in s.all(0) - back if p[1] > 20}, lambda x, y: ORANGE[min(7, 3 + (y - 20) // 3)])

# ---- the five

s = start('gang')
back = s.outside(sides='ltr') | s.flood([(35, 40), (66, 60), (97, 20), (126, 70), (58, 20), (70, 75), (24, 70), (30, 60), (97, 70), (101, 80), (122, 80), (155, 70), (125, 60)], 0)
net = set()                                     # the original's pattern of every second pixel
for x, y in s.all():
    n = [(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)) if s.inside(x + a, y + b)]
    if sum(s.ink[b][a] != s.ink[y][x] for a, b in n) >= 3 and s.density(x, y, 1) not in (0, 1):
        net.add((x, y))
# boxes, the first that has the pixel: x0, y0, x1, y1, colours
WHO = [
    # Velma
    (12, 20, 20, 27, SKIN), (0, 10, 24, 27, BROWN), (0, 45, 4, 50, SKIN), (24, 45, 29, 50, SKIN), (0, 27, 30, 59, ORANGE),
    (0, 58, 28, 67, RED), (6, 68, 20, 73, SKIN), (6, 74, 20, 88, ORANGE),
    # the dog
    (46, 43, 60, 50, None), (55, 54, 60, 59, None), (22, 16, 67, 96, BROWN),
    # Shaggy
    (83, 5, 90, 17, SKIN), (76, 0, 92, 14, BROWN), (74, 17, 92, 59, GREEN), (68, 17, 96, 32, GREEN), (68, 33, 74, 66, SKIN),
    (88, 33, 97, 66, SKIN), (72, 58, 96, 90, RED), (66, 88, 100, 96, BROWN),
    # Daphne
    (109, 18, 117, 27, SKIN), (106, 10, 124, 28, ORANGE), (110, 27, 116, 42, GREEN), (96, 36, 107, 42, SKIN),
    (96, 27, 129, 47, PURPLE), (98, 47, 117, 63, PURPLE), (100, 64, 118, 90, SKIN),
    # Fred
    (137, 7, 146, 17, SKIN), (135, 1, 149, 17, BLOND), (134, 17, 145, 23, ORANGE), (148, 34, 158, 42, SKIN), (127, 50, 133, 56, SKIN),
    (132, 46, 152, 88, BLUE), (127, 17, 160, 56, WHITE), (127, 86, 152, 96, BROWN),
]


def who(x, y):
    for x0, y0, x1, y1, ramp in WHO:
        if x0 <= x <= x1 and y0 <= y <= y1:
            return ramp
    return WHITE


groups = {}
for p in (s.all(0) - back) | net:
    r = who(*p)
    if r:
        groups.setdefault(id(r), (r, set()))[1].add(p)
for ramp, points in groups.values():
    s.light(points, [ramp[2], ramp[3], ramp[4], ramp[5], ramp[6]])
s.fill(s.all(1) - net, SHADE[0])
s.fill({p for p in s.all(0) - back if 46 <= p[0] <= 60 and 43 <= p[1] <= 50 and who(*p) is None}, BROWN[4])
s.fill({p for p in s.flood([(50, 45), (54, 49), (58, 51)], 0, limit=lambda x, y: 46 <= x <= 61 and 42 <= y <= 53)}, BLUE[5])
s.fill({p for p in s.flood([(58, 56)], 0, limit=lambda x, y: 54 <= x <= 61 and 53 <= y <= 60)}, GOLD[6])
s.fill({p for p in net if 22 <= p[0] <= 67 and 40 < p[1]}, BROWN[2])

if __name__ == '__main__':
    for s in SHAPES:
        s.save(P)
    print(sheet(SHAPES, P, os.path.join(ROOT, 'build', 'art', 'title.png'), 3, 2, (20, 20, 60)))
