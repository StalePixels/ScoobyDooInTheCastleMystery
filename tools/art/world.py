#!/usr/bin/env python3
"""Paints the castle: art/world/, with the colours of the sets "world" (0 to 191) and
"gold", "green" and "blue" (192 to 223, one for each colour of wall).

A sheet goes to build/art/world.png, and a part of a level to build/art/scene.png.
"""
import os

from PIL import Image

from paint import CLEAR, ROOT, Palette, Shape, sheet

P = Palette()
STONE = P.ramp(0, '111', '766', 8, '443')           # warm grey
WOOD = P.ramp(8, '100', '753', 8, '421')
DEEP = P.ramp(16, '100', '632', 8, '311')           # red wood
GOLD = P.ramp(24, '210', '775', 8, '640')
STEEL = P.ramp(32, '011', '777', 8, '345')
GLASS = P.ramp(40, '012', '677', 8, '256')
SLIME = P.ramp(48, '010', '573', 8, '150')
RED = P.ramp(56, '200', '743', 8, '611')
SKIN = P.ramp(64, '310', '765', 8, '643')
FIRE = P.put(72, '200', '400', '610', '720', '740', '760', '773', '777')
BONE = P.ramp(80, '210', '776', 8, '653')
BRICK = P.ramp(88, '100', '654', 8, '322')
DARK = P.put(96, '000', '001', '101', '102', '112', '203', '013', '124')
GLOW = P.put(104, '000', '001', '011', '021', '032', '043', '154', '265')
PURPLE = P.ramp(112, '101', '647', 8, '324')
BLUE = P.ramp(120, '001', '467', 8, '125')
MOSS = P.ramp(128, '010', '452', 8, '231')
BLOND = P.ramp(136, '310', '775', 8, '651')
NIGHT = P.put(144, '001', '001', '001', '001', '001', '002', '002', '002', '002', '102', '102', '102', '103', '103', '113', '113',
              '203', '213', '213', '214', '314', '314', '324', '424')
CASTLE = P.ramp(168, '011', '556', 8, '223')        # the outside in the moon
P.put(184, '334', '445', '667', '777')               # stars
P.put(188, '666', '665', '776', '554')               # the moon
WALL, TRIM, CARPET, SPOT = list(range(192, 200)), list(range(200, 208)), list(range(208, 216)), list(range(216, 224))


def theme(p, wall, trim, carpet, spot):
    p.ramp(192, *wall)
    p.ramp(200, *trim)
    p.ramp(208, *carpet)
    p.ramp(216, *spot)


THEMES = {
    'gold': (('210', '653', 8, '531'), ('200', '753', 8, '421'), ('200', '632', 8, '411'), ('420', '776', 8, '752')),
    'green': (('010', '353', 8, '131'), ('110', '652', 8, '330'), ('100', '532', 8, '311'), ('020', '464', 8, '242')),
    'blue': (('012', '357', 8, '134'), ('111', '666', 8, '333'), ('101', '425', 8, '203'), ('023', '577', 8, '245')),
}
theme(P, *THEMES['gold'])
SHAPES = []


def start(name):
    s = Shape('world/' + name)
    SHAPES.append(s)
    return s


def bevel(s, x0, y0, x1, y1, ramp, up, face):
    """A panel: raised when up, sunk when not."""
    s.fill(s.rect(x0, y0, x1, y1), ramp[face])
    s.frame(x0, y0, x1, y1, ramp[face + 2 if up else face - 2], ramp[face - 2 if up else face + 2])


# ---- walls and floors

s = start('panels')
s.fill(s.all(), lambda x, y: WALL[5 if y < 20 else 4])
s.fill(s.rect(0, 0, 15, 0), TRIM[1])
s.fill(s.rect(0, 1, 15, 1), TRIM[6])
for y0, y1 in ((4, 16), (21, 36)):
    bevel(s, 2, y0, 13, y1, WALL, 0, 3)
    s.frame(3, y0 + 1, 12, y1 - 1, WALL[2], WALL[5])
    bevel(s, 4, y0 + 2, 11, y1 - 2, WALL, 1, 5)
s.fill(s.rect(0, 38, 15, 38), TRIM[6])
s.fill(s.rect(0, 39, 15, 39), TRIM[1])

s = start('dots')
s.fill(s.all(), lambda x, y: WALL[4 if x & 8 else 3])
s.fill({(x, y) for x, y in s.all(1) if y < 39}, SPOT[5])
for x, y in s.all(1):
    if y < 38:
        s.out[y + 1][x] = WALL[1]
        if s.inside(x + 1, y):
            s.out[y][x + 1] = SPOT[3]
s.fill(s.rect(0, 0, 15, 0), TRIM[1])
s.fill(s.rect(0, 1, 15, 1), TRIM[6])
s.fill(s.rect(0, 38, 15, 38), TRIM[6])
s.fill(s.rect(0, 39, 15, 39), TRIM[1])


def bricks(name, ramp, mortar):
    s = start(name)
    face = s.all(0) - s.outside()
    s.fill(s.all(), mortar)
    for p in sorted(face | s.all(1)):
        x, y = p
        up = (x, y - 1) in face or (x, y - 1) in s.all(1)
        n = 4 + (x * 7 + y * 3 + x // 5) % 3 % 2
        if p in s.all(1):
            down = s.inside(x, y + 1) and (x, y + 1) in s.all(1) | face
            n = 6 if not up else 2 if not down else 3
        s.out[y][x] = ramp[n]
    return s


bricks('wall', STONE, STONE[0])
bricks('floor', BRICK, BRICK[0])

s = start('gap')
s.fill(s.all(), lambda x, y: DARK[1] if y > 2 else DARK[0])
s.fill(s.all(1), lambda x, y: STONE[5 - y // 2])
s.fill({(x, y) for x, y in s.all(0) if x < 5}, lambda x, y: BRICK[2] if x < 4 else BRICK[1])
s.fill({(4, 1), (5, 0), (4, 5), (5, 6), (6, 7)}, BRICK[3])

s = start('stairs_top')
s.fill({(x, y) for x, y in s.all() if y >= 12}, lambda x, y: DEEP[3 if s.ink[y][x] == 0 else 0])
s.fill({(x, y) for x, y in s.rect(1, 5, 4, 15)}, lambda x, y: WOOD[(5, 6, 4, 2)[x - 1]])
s.fill({(x, y) for x, y in s.rect(1, 5, 4, 5)}, GOLD[6])
s.fill({(x, y) for x, y in s.rect(1, 6, 4, 6)}, GOLD[3])
s.fill({(5, 11), (6, 11), (7, 11)} | s.rect(5, 11, 15, 11), WOOD[1])

# ---- doors

s = start('door')
s.fill(s.rect(0, 0, 31, 41), WOOD[1])
for x0 in (1, 25):
    for x, y in s.rect(x0, 1, x0 + 5, 41):
        s.out[y][x] = TRIM[(5, 6, 4, 3, 2, 1)[x - x0]]
    for y in range(1, 40):
        k = (y // 2) % 2
        s.out[y][x0 + 2 + k] = TRIM[7]
        s.out[y][x0 + 3 - k] = TRIM[1]
s.fill(s.rect(8, 1, 23, 39), lambda x, y: WOOD[4 if (x * 5 + y // 7) % 4 else 3])
s.frame(8, 1, 23, 39, WOOD[6], WOOD[2])
for x0 in (10, 17):
    for y0, y1 in ((3, 16), (22, 35)):
        bevel(s, x0, y0, x0 + 4, y1, WOOD, 0, 3)
        bevel(s, x0 + 1, y0 + 1, x0 + 3, y1 - 1, WOOD, 1, 4)
s.fill(s.rect(18, 18, 22, 20), GOLD[2])
s.fill(s.rect(18, 18, 21, 18), GOLD[6])
s.fill(s.rect(18, 19, 21, 19), GOLD[4])
s.fill(s.rect(0, 40, 31, 41), TRIM[1])
s.fill(s.rect(7, 40, 24, 41), STONE[2])
DOOR = s


def glow(s, points):
    """What is behind: dark at the top, a green light on the ground."""
    s.fill(points, lambda x, y: GLOW[min(7, int(s.density(x, y, 2, 0) * 9 * (0.35 + y / s.h)))])


s = start('door_ajar')
glow(s, s.rect(0, 0, 15, 41))
leaf = {(x, y) for x, y in s.rect(0, 0, 7, 39) if y >= x // 2 and y <= 39 - x // 3}
s.fill(leaf, lambda x, y: WOOD[5 - x // 3 if s.ink[y][x] == 0 else 1])
s.fill({(x, y) for x, y in leaf if x == 7}, WOOD[6])

s = start('door_open')
glow(s, s.rect(0, 0, 15, 41))

# ---- the picture on the wall: its face opens

s = start('frame')
for k, ramp, up, face in ((0, GOLD, 1, 3), (2, GOLD, 1, 5), (4, GOLD, 0, 3), (6, WOOD, 0, 2)):
    bevel(s, k, k, 31 - k, 31 - k, ramp, up, face)
    s.frame(k + 1, k + 1, 30 - k, 30 - k, ramp[face + 1], ramp[face - 1])
s.fill(s.rect(8, 8, 23, 23), lambda x, y: MOSS[3 if (x - 15.5) ** 2 + (y - 15) ** 2 < 60 else 2])


def face_of(s, ox, oy, h):
    """The face in the picture: white eyes that look at you, a thin mouth."""
    for x0 in (2, 9):
        for x, y in s.rect(ox + x0, oy + 2, ox + x0 + 4, oy + 12):
            if y >= oy + h:
                continue
            edge = x in (ox + x0, ox + x0 + 4) or y in (oy + 2, oy + 12)
            s.out[y][x] = MOSS[0] if edge else BONE[7 if s.ink[y][x] == 0 else 1]
            if not edge and oy + 6 <= y <= oy + 9 and x in (ox + x0 + 2, ox + x0 + 3):
                s.out[y][x] = RED[3]
    for x in range(ox + 6, ox + 10):
        if h > 14:
            s.out[oy + 14][x] = RED[1]


face_of(s, 8, 8, 16)
FRAME = s
s = start('frame_shut')
s.fill(s.all(), lambda x, y: FRAME.out[y + 8][x + 8])
s = start('frame_half')
s.fill(s.rect(0, 0, 15, 7), lambda x, y: FRAME.out[y + 16][x + 8])
s.fill(s.rect(0, 7, 15, 7), MOSS[0])
glow(s, s.rect(0, 8, 15, 15))
s = start('frame_open')
glow(s, s.all())

# ---- the furniture

s = start('fireplace')
s.fill(s.rect(0, 0, 15, 42), BRICK[1])
for x, y in s.rect(4, 5, 15, 42):
    if s.ink[y][x] == 0:
        s.out[y][x] = RED[2 + (x + y // 4) % 2]
        if s.ink[y - 1][x]:
            s.out[y][x] = RED[4]
hole = s.rect(10, 19, 15, 40) | s.rect(9, 21, 9, 40)
s.fill(hole, DARK[0])
s.fill({(x, y) for x, y in hole if y < 33 and s.ink[y][x] == 0}, lambda x, y: FIRE[min(7, 2 + (y - 18) // 2)])
s.fill({(x, y) for x, y in hole if 26 <= y <= 31 and s.ink[y][x]}, lambda x, y: FIRE[1])
s.fill({(x, y) for x, y in hole if y >= 32 and s.ink[y][x] == 0}, lambda x, y: STEEL[4])
s.fill(s.rect(0, 0, 3, 44), lambda x, y: STONE[(6, 7, 5, 2)[x]])
s.fill(s.rect(0, 0, 15, 1), STONE[7])
s.fill(s.rect(0, 2, 15, 2), STONE[5])
s.fill(s.rect(0, 3, 15, 4), lambda x, y: STONE[2 if s.ink[y][x] else 4])
s.fill(s.rect(0, 43, 3, 44), STONE[4])

s = start('stairs')
s.fill(s.rect(0, 0, 15, 47), lambda x, y: DEEP[0])
s.fill({(x, y) for x, y in s.rect(5, 0, 15, 47) if s.ink[y][x] == 0}, lambda x, y: (RED if x > 9 else WOOD)[min(7, 2 + y // 11 + (0 if s.inside(x, y - 1) and s.ink[y - 1][x] == 0 else 1))])
s.fill({(x, y) for x, y in s.rect(0, 0, 5, 26)}, lambda x, y: WOOD[1 + (s.ink[y][x] == 0) * 2] if x > 3 or (x + y) % 6 < 2 else CLEAR)
s.fill({(x, y) for x, y in s.rect(4, 0, 6, 47) if s.ink[y][x] == 0 and y < 28}, WOOD[6])
s.fill(s.rect(0, 24, 6, 47), lambda x, y: WOOD[(1, 5, 6, 4, 3, 2, 1)[x]])
s.fill(s.rect(0, 24, 6, 25), GOLD[5])
s.fill(s.rect(0, 26, 6, 26), WOOD[0])
s.fill(s.rect(0, 46, 6, 47), WOOD[2])

s = start('armour')
niche = s.rect(2, 0, 15, 41)
s.fill(niche, DARK[4])
for x, y in s.rect(4, 2, 15, 41):
    d = s.density(x, y, 1, 0)
    if s.ink[y][x] == 0:
        s.out[y][x] = STEEL[min(7, 3 + x // 4 + (1 if s.inside(x, y - 1) and s.ink[y - 1][x] else 0))]
    elif d > 0.25:
        s.out[y][x] = STEEL[2 if x < 10 else 3]
    else:
        s.out[y][x] = STEEL[1]
s.fill({(x, y) for x, y in s.rect(4, 2, 9, 9) if s.ink[y][x]}, DARK[1])
s.fill(s.rect(2, 0, 3, 41), lambda x, y: STONE[6 if x == 2 else 3])
s.fill(s.rect(2, 0, 15, 1), lambda x, y: STONE[6 if y == 0 else 3])

s = start('machine')
s.fill(s.rect(1, 0, 15, 42), WOOD[2])
s.fill(s.rect(1, 1, 5, 44), lambda x, y: GOLD[6 if s.ink[y][x] == 0 else 2])
s.fill({(x, y) for x, y in s.rect(6, 1, 15, 41)}, lambda x, y: DEEP[5 if s.ink[y][x] == 0 else 1])
s.fill({(x, y) for x, y in s.rect(9, 12, 15, 21)}, lambda x, y: BONE[6] if s.ink[y][x] == 0 else BONE[1])
s.fill(s.rect(9, 5, 15, 9), lambda x, y: GLASS[6] if s.ink[y][x] == 0 else GLASS[1])
s.fill(s.rect(9, 27, 14, 39), lambda x, y: SLIME[6] if s.ink[y][x] == 0 else SLIME[2])
s.fill(s.rect(1, 42, 15, 42), WOOD[0])

s = start('clock')
body = {(x, y) for x, y in s.all() if 2 <= y <= 45 and not (y < 6 and x < 4 - (y - 2)) and not (17 <= y <= 31 and x < 3)}
s.fill(body, lambda x, y: WOOD[1 if s.ink[y][x] else 5 if x < 5 else 4])
s.fill({(x, y) for x, y in s.rect(4, 8, 7, 15)}, lambda x, y: BONE[7] if s.ink[y][x] == 0 else GOLD[4])
s.fill({(7, 10), (7, 11), (6, 11)}, DARK[0])
s.fill(s.rect(5, 19, 7, 29), lambda x, y: GOLD[6] if s.ink[y][x] == 0 else DARK[1])
s.fill({(x, y) for x, y in s.rect(2, 38, 7, 43)}, lambda x, y: WOOD[6 if x == 2 and s.ink[y][x] == 0 else 4 if s.ink[y][x] == 0 else 1])

s = start('pillar')
s.fill(s.rect(0, 0, 7, 44), lambda x, y: STONE[(3, 5, 7, 6, 5, 4, 3, 1)[x]])
s.fill({(x, y) for x, y in s.all(1) if y < 45 and (y < 7 or y > 36)}, STONE[1])
s.fill({(x, y) for x, y in s.rect(2, 8, 2, 35)}, STONE[4])
s.fill({(x, y) for x, y in s.rect(5, 8, 5, 35)}, STONE[2])
s.fill({(0, y) for y in range(7, 37)} | {(7, y) for y in range(7, 37)}, CLEAR)

s = start('shelves')
s.fill(s.rect(0, 0, 7, 36), lambda x, y: WOOD[1 if s.ink[y][x] else 4])
books = (RED, SLIME, BLUE, GOLD, PURPLE)
for k in range(5):
    y0 = 2 + 5 * k
    for x, y in s.rect(2, y0, 7, y0 + 3):
        if s.inside(x, y) and y < 23:
            s.out[y][x] = books[(x * 3 + k * 2) % 5][5 if y > y0 else 3] if (x + k) % 5 != 4 else WOOD[0]
    s.fill({(x, y0 + 4) for x in range(1, 8) if y0 + 4 < 23}, WOOD[5])
s.fill(s.rect(2, 24, 7, 30), lambda x, y: DEEP[4 if s.ink[y][x] == 0 else 2])
s.fill(s.rect(0, 0, 7, 0), WOOD[6])
s.fill(s.rect(0, 0, 0, 34), WOOD[5])


def flask(name, top, low, liquid):
    s = start(name)
    back = s.outside()
    dots = set()
    for p in s.all(1):                              # single pixels are sparks
        q = s.flood([p], 1, diagonal=False)
        if len(q) < 3 and (p[0] < 4 or p[0] > 11 or p[1] < 6):
            dots |= q
    glass = s.all() - back - dots
    s.fill(glass, lambda x, y: GLASS[1] if s.ink[y][x] else GLASS[5])
    s.fill({(x, y) for x, y in glass if low <= y and 0 < s.density(x, y, 1) < 1 and s.density(x, y, 2) > .3},
           lambda x, y: liquid[min(7, 6 - (y - low) // 4 + (s.ink[y][x] == 0))])
    s.fill({(x, y) for x, y in glass if s.ink[y][x] == 0 and x < 7 and s.inside(x - 1, y) and s.ink[y][x - 1]}, GLASS[7])
    s.fill(dots, SLIME[6])
    return s


flask('flask', 12, 29, SLIME)
flask('bowl', 5, 16, PURPLE)

s = start('snack')
back = s.outside()
s.fill(s.all() - back, lambda x, y: RED[4 if y < 4 else 3] if s.ink[y][x] else BLOND[7])
s.fill({(x, y) for x, y in s.rect(1, 1, 7, 13) if (x, y) not in back}, lambda x, y: BLUE[4 if s.ink[y][x] == 0 else 2])
s.fill({(x, 1) for x in range(1, 16) if (x, 1) not in back}, RED[6])
s.fill({(15, y) for y in range(2, 14) if (15, y) not in back}, RED[1])

s = start('skull')
back = s.outside()
s.fill(s.all() - back, lambda x, y: BONE[1] if s.ink[y][x] else BONE[7 if y < 6 else 6 if y < 10 else 5])
s.fill(s.rect(8, 6, 11, 9) & s.all(1), DARK[0])
s.fill({(9, 7), (10, 7)} & s.all(0), RED[4])


# ---- outside: the original has light ink on black here

def outdoors(name, base):
    s = start(name)
    back = s.outside(limit=lambda x, y: y < base)
    for x, y in s.all() - back:
        d = s.density(x, y, 1)
        if y >= base:
            k = int(d * 6) + (s.ink[y][x] and s.inside(x, y - 1) and not s.ink[y - 1][x])
        else:
            k = 1 + int(s.density(x, y, 2) * 6)
        s.out[y][x] = CASTLE[min(7, k)]
    return s


outdoors('urn', 47)
outdoors('rail', 47)
outdoors('stones', 0)


# ---- the scientists

def jar(name, hair, cloth, hair_low, skin_low, glasses=False, dark_hair=False):
    s = start(name)
    back = s.flood([(0, 0), (15, 0), (0, 8), (15, 8)])
    s.fill(s.all() - back, lambda x, y: GLASS[3])
    s.fill(s.rect(1, 9, 14, 38), lambda x, y: GLASS[4 if x > 3 else 6])
    s.fill({(x, y) for x, y in s.rect(1, 0, 14, 11) if (x, y) not in back}, lambda x, y: STEEL[(3, 5, 6, 7, 6, 5, 5, 4, 4, 4, 3, 3, 2, 2)[x - 1]] if s.ink[y][x] == 0 or y < 4 else STEEL[1])
    s.fill({(x, y) for x, y in s.all(1) if y > 9 and x in (0, 15)}, GLASS[1])
    who = {(x, y) for x, y in s.rect(2, 16, 13, 37)} - s.flood([(1, 12), (14, 12), (8, 13), (2, 36), (13, 36)], 0, limit=lambda x, y: 1 <= x <= 14 and y > 11)
    for x, y in who:
        ramp = hair if y <= hair_low else SKIN if y <= skin_low else cloth
        if s.ink[y][x] == 0:
            s.out[y][x] = ramp[6 if x < 8 else 5]
        else:
            s.out[y][x] = ramp[1 if ramp is SKIN else 2]
    if glasses:
        s.fill({(x, y) for x, y in who if s.ink[y][x] == 0 and 26 <= y <= 28}, GLASS[7])
    s.fill(s.rect(1, 38, 14, 39) - back, lambda x, y: STEEL[4 if y == 38 else 1])
    return s


jar('jar_velma', WOOD, FIRE, 25, 33, True)
jar('jar_fred', BLOND, BLUE, 22, 32)
jar('jar_daphne', FIRE, PURPLE, 22, 32)
jar('jar_shaggy', WOOD, SLIME, 21, 32)
s = start('jar_mark')
back = s.outside()
s.fill(s.all() - back, lambda x, y: (WOOD if y < 7 else SKIN if y < 22 else BLUE if y < 35 else DEEP)[5 if s.ink[y][x] == 0 else 1])


# ---- a part of level 1, as the program puts it together

def scene(path, lv=0, x0=0x54, wide=48, name='gold'):
    from levels import LEVELS, flags, floor
    F, by = flags(), {}
    from paint import NUMBER
    for s in SHAPES:
        by[NUMBER[s.name]] = s.out
    n = 2
    pix = [[0] * (wide * 8) for _ in range(64 * n)]
    from own import carpet
    rug = carpet()
    for r in range(n):
        wall, _, things, _ = floor(lv, r)
        top = (n - 1 - r) * 64
        for y in range(64):
            for x in range(wide * 8):
                X = x + x0 * 8
                pix[top + y][x] = by[wall][y][X % 16] if y < 40 else rug[y - 40][X % 32] if y < 56 else by[0xB4][y - 56][X % 32]
        for x, t, _ in things:
            if x == 255 or t not in by:
                continue
            p, f = by[t], F[t]
            h, w = len(p), len(p[0])
            for dx, m in [(0, 0)] + ([(w, 1)] if (f & 3) + 1 != w // 8 else []):
                for y in range(h):
                    for i in range(w):
                        X, Y = (x - x0) * 8 + dx + i, top + 64 - h - (f * 2 & 24) + y
                        c = p[y][w - 1 - i if m else i]
                        if 0 <= X < wide * 8 and Y >= 0 and c != CLEAR:
                            pix[Y][X] = c
    pal = Palette()
    pal.colours = list(P.colours)
    theme(pal, *THEMES[name])
    im = Image.new('P', (wide * 8, 64 * n))
    im.putpalette(pal.bytes())
    im.putdata([c for r in pix for c in r])
    im.convert('RGB').resize((im.width * 3, im.height * 3), Image.NEAREST).save(path)


if __name__ == '__main__':
    for s in SHAPES:
        s.save(P)
    # each theme's colours come from a PNG that has them
    for name, colours in THEMES.items():
        pal = Palette()
        pal.colours = list(P.colours)
        theme(pal, *colours)
        im = Image.new('P', (8, 8))
        im.putpalette(pal.bytes())
        im.save(os.path.join(ROOT, 'build', 'art', name + '.png'))
    out = os.path.join(ROOT, 'build', 'art')
    print(sheet(SHAPES, P, os.path.join(out, 'world.png'), 3, 9))
    scene(os.path.join(out, 'scene1.png'))
    scene(os.path.join(out, 'scene2.png'), 1, 0x2C, 48, 'green')
