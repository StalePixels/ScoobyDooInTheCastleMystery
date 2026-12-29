#!/usr/bin/env python3
"""Paints the player and the ghosts: art/player/ and art/ghosts/, with the colours of
the set "figures". A sheet of them goes to build/art/figures.png.

Each has 15 colours at 16 times the number of its palette. Colour 3 of 16 is the
transparent one of the sprites, so nothing has it.
"""
import os

from paint import ROOT, Palette, Shape, sheet

P = Palette()
SHAPES = []


def mask_of(s, number):
    """What the original's AND mask leaves of the background is outside."""
    from shapes import rows
    return {(x, y) for y, r in enumerate(rows(number)) for x, v in enumerate(r) if v}


def start(name, mask):
    s = Shape(name)
    s.clear = mask_of(s, mask) - s.all(1)
    s.body = s.all() - s.clear
    s.lines = s.all(1) & s.body
    s.flat = s.body - s.lines
    SHAPES.append(s)
    return s


def line_light(s, dark, soft):
    """Lines inside the figure are softer than those around it."""
    for x, y in s.lines:
        edge = any(not s.inside(x + a, y + b) or (x + a, y + b) in s.clear for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        s.out[y][x] = dark if edge else soft


# ---- the player: brown fur, dark spots, a blue collar with a gold tag

FUR = P.put(0, '100', '210', '310', '-', '420', '530', '641', '752', '025', '257', '760', '777', '112', '522', '321', '000')
DOG = [2, 4, 5, 6, 7]
C_LINE, C_SOFT, C_COLLAR, C_COLLAR2, C_TAG, C_WHITE, C_NOSE, C_TONGUE, C_SPOT = 0, 1, 8, 9, 10, 11, 12, 13, 14

# For each frame: its mask; the collar as rows between two lines, [y, x0, x1]; the tag;
# spots as [x, y]; the nose and the eyes.
PLAYER = {
    'walk1': (0x1F, [[17, 12, 17]], [], [[12, 20], [11, 24], [13, 28]], [[18, 6], [19, 6]], [[14, 8]]),
    'walk2': (0x20, [[16, 13, 19]], [], [[13, 22], [12, 26], [10, 31]], [[20, 5], [21, 6]], [[16, 8]]),
    'walk3': (0x21, [[15, 13, 18]], [], [[12, 20], [11, 24], [12, 29]], [[19, 5], [20, 6]], [[15, 8]]),
    'walk4': (0x22, [[16, 13, 19]], [], [[12, 22], [11, 27], [9, 32]], [[20, 5], [21, 6]], [[16, 8]]),
    'leap': (0x23, [[15, 8, 14]], [], [[13, 20], [15, 25], [12, 30]], [[15, 5], [16, 6]], [[12, 8]]),
    'roll': (0x24, [[15, 7, 13]], [], [[13, 20], [17, 24], [22, 20]], [[14, 5], [15, 6]], [[11, 7]]),
    'duck': (0x25, [], [], [[4, 14], [7, 18], [11, 12]], [], []),
    'climb1': (0x26, [[13, 14, 20]], [], [[16, 18], [19, 23], [15, 28]], [], []),
    'climb2': (0x27, [[13, 12, 18]], [], [[14, 18], [16, 23], [13, 28]], [], []),
    'stand': (0x28, [[17, 13, 18], [18, 14, 19]], [[15, 20]], [[14, 28], [12, 32], [17, 30]], [[23, 6], [24, 7]], [[17, 6]]),
    'punch1': (0x29, [[17, 12, 17], [18, 13, 18]], [[14, 22], [14, 23]], [[10, 27], [13, 31], [17, 28]], [[22, 6], [22, 7]], [[15, 6]]),
    'punch2': (0x2A, [[17, 12, 18], [18, 14, 19]], [[18, 21]], [[10, 27], [13, 31], [17, 28]], [[22, 6], [22, 7]], [[15, 6]]),
    'bump': (0x2B, [[17, 25, 31]], [], [[24, 30], [27, 34], [23, 36]], [], [[27, 9]]),
    'flat': (0x2C, [], [], [[14, 26], [27, 24], [24, 26]], [], []),
    'tumble1': (0x2D, [], [], [[24, 18], [21, 13], [27, 21]], [], []),
    'tumble2': (0x2E, [[16, 18, 23]], [], [[17, 6], [20, 10], [14, 9]], [], []),
    'tumble3': (0x2F, [], [], [[8, 20], [13, 16], [10, 14]], [], []),
}
for name, (mask, collar, tag, spots, nose, eyes) in PLAYER.items():
    s = start('player/' + name, mask)
    s.light(s.flat, DOG)
    line_light(s, C_LINE, C_SOFT)
    for x, y in spots:
        for a, b in ((0, 0), (1, 0), (0, 1), (1, 1)):
            if (x + a, y + b) in s.flat:
                s.out[y + b][x + a] = C_SPOT
    for y, x0, x1 in collar:
        for x in range(x0, x1 + 1):
            if (x, y) in s.flat:
                s.out[y][x] = C_COLLAR2 if x < (x0 + x1) // 2 else C_COLLAR
    for points, colour in ((tag, C_TAG), (nose, C_NOSE), (eyes, C_WHITE)):
        for x, y in points:
            if (x, y) in s.flat:
                s.out[y][x] = colour
    # the black nose is the small area at the right end of the head
    if eyes:
        areas = [s.flood([q]) & s.flat for q in s.flat if q[1] < 10]
        areas = [a for a in areas if 3 <= len(a) <= 7]
        if areas:
            tip = max(areas, key=lambda a: max(x for x, _ in a))
            s.fill(tip, C_NOSE)
            s.fill({min(tip, key=lambda q: (q[1], q[0]))}, 9)


# ---- the ghosts

def fades(name, mask, ramp):
    """A ghost that was hit: every second pixel is open."""
    s = start(name, mask)
    pale = s.body - {p for p in s.body if (p[0] + p[1]) & 1}
    s.light(s.body, ramp)
    for x, y in s.body - pale:
        s.out[y][x] = 227


# a white spirit
P.put(16, '012', '124', '235', '-', '346', '457', '567', '677', '777', '000', '731')
WHITE = [18, 20, 22, 23, 24]
s = start('ghosts/spirit', 0x52)
s.light(s.flat, WHITE)
line_light(s, 17, 18)
s.fill({p for p in s.lines if 7 <= p[1] <= 9}, 25)
fades('ghosts/spirit_fades', 0x52, WHITE)

# a spring with a head: pink and purple, its eyes on stalks, steel below
P.put(32, '102', '203', '314', '-', '425', '536', '647', '757', '223', '334', '556', '777', '700', '000', '760')
PINK, STEEL = [34, 36, 37, 38, 39], [40, 41, 42, 42, 43]
for name, mask, cut in (('spring1', 0x59, 23), ('spring2', 0x5A, 25), ('spring3', 0x5B, 25)):
    s = start('ghosts/' + name, mask)
    s.light({p for p in s.flat if p[1] < cut}, PINK)
    s.light({p for p in s.flat if p[1] >= cut}, STEEL)
    line_light(s, 32, 33)
    s.fill({p for p in s.lines if p[1] >= cut}, 40)
    s.fill({p for p in s.flat if p[1] < 5 and 9 < p[0] < 24}, 43)
    s.fill({p for p in s.lines if 9 <= p[1] <= 12 and 12 <= p[0] <= 20}, 45)
    s.fill({p for p in s.flat if 10 <= p[1] <= 11 and 13 <= p[0] <= 18}, 44)
fades('ghosts/spring_fades', 0x5A, PINK)

# bats: their ink is the body
P.put(48, '001', '102', '203', '-', '304', '415', '526', '637', '700')
for name, mask in (('bat1', 0x40), ('bat2', 0x41)):
    s = start('ghosts/' + name, mask)
    s.light(s.lines, [49, 50, 52, 54, 55])

# a ball with a gleam
P.put(64, '001', '012', '023', '-', '034', '145', '256', '467', '777')
for name in ('ball1', 'ball2', 'ball3'):
    s = start('ghosts/' + name, 0x45)
    for x, y in s.body:
        d = ((x - 5.5) ** 2 + (y - 5) ** 2) ** 0.5
        s.out[y][x] = [70, 69, 69, 68, 68, 66, 66, 65, 65, 64, 64, 64, 64][int(d)]
    s.fill(s.flat, 72)

# iron balls on a bar
P.put(80, '000', '111', '222', '-', '333', '444', '555', '666', '777')
for name, mask in (('bone1', 0x62), ('bone2', 0x63), ('bone3', 0x64), ('bone4', 0x65)):
    s = start('ghosts/' + name, mask)
    s.light(s.lines, [80, 81, 82, 84, 86])
    s.fill(s.flat, 88)

# a fish that is all mouth
P.put(96, '010', '020', '031', '-', '142', '253', '364', '575', '200', '400', '611', '777', '000', '760')
GREEN = [98, 100, 101, 102, 103]
for name, mask in (('fish1', 0x47), ('fish2', 0x47)):
    s = start('ghosts/' + name, mask)
    s.light(s.flat, GREEN)
    line_light(s, 96, 97)
    s.fill({p for p in s.body if 17 <= p[1] <= 23 and p[0] >= 21 and p in s.lines}, 104)
    s.fill({p for p in s.flat if 11 <= p[1] <= 13 and 21 <= p[0] <= 24}, 107)
s = start('ghosts/fish_front', 0x4A)
s.light(s.flat, GREEN)
line_light(s, 96, 97)
mouth = s.flood([(16, 20)], 1)
s.fill({p for p in mouth if 14 <= p[1] <= 25 and 6 <= p[0] <= 25}, lambda x, y: 105 if y > 21 else 104)
s.fill({p for p in s.flat if 10 <= p[1] <= 12 and (7 <= p[0] <= 10 or 21 <= p[0] <= 24)}, 107)
fades('ghosts/fish_fades', 0x4A, GREEN)

# a head on a post
P.put(112, '100', '211', '322', '-', '433', '544', '654', '765', '420', '640', '760', '777', '000', '200', '001')
SKIN, BRASS = [114, 116, 117, 118, 119], [120, 120, 121, 122, 123]
for name, mask, neck, foot in (('bust1', 0x4D, 20, 28), ('bust2', 0x4E, 16, 24)):
    s = start('ghosts/' + name, mask)
    s.light({p for p in s.flat if p[1] < neck}, SKIN)
    s.light({p for p in s.flat if p[1] >= foot}, BRASS)
    s.fill({p for p in s.flat if neck <= p[1] < foot}, 118)
    line_light(s, 112, 113)
    s.fill({p for p in s.lines if neck <= p[1] < foot}, lambda x, y: 125 if x > 6 else 113)
    s.fill({p for p in s.lines if p[1] >= foot}, 112)
fades('ghosts/bust_fades', 0x4E, SKIN)

# a ghoul with a great mouth
P.put(128, '110', '220', '330', '-', '441', '552', '663', '774', '200', '400', '611', '777', '000')
SLIME = [130, 132, 133, 134, 135]
s = start('ghosts/ghoul', 0x55)
s.light(s.flat, SLIME)
line_light(s, 128, 129)
mouth = s.flood([(20, 20)], 1, limit=lambda x, y: 15 <= x <= 25 and 10 <= y <= 26)
s.fill(mouth, lambda x, y: 137 if y > 21 else 136)
s.fill({p for p in s.flat if 11 <= p[1] <= 15 and 18 <= p[0] <= 23}, 139)
fades('ghosts/ghoul_fades', 0x55, SLIME)

# a mad monk: a brown habit, a pale face
P.put(144, '100', '110', '210', '-', '321', '431', '542', '653', '322', '543', '654', '765', '777', '600', '000')
HABIT, FACE = [146, 148, 149, 150, 151], [152, 153, 154, 154, 155]
s = start('ghosts/monk', 0x67)
s.light(s.flat, HABIT)
line_light(s, 144, 145)
s.light(s.flood([(22, 12), (24, 18), (28, 15), (20, 20), (26, 22)]) | s.flood([(8, 24), (10, 22)]), FACE)
s.fill({p for p in s.flat if 9 <= p[1] <= 11 and 22 <= p[0] <= 26}, 156)
s = start('ghosts/monk_front', 0x6A)
s.light(s.flat, HABIT)
line_light(s, 144, 145)
s.light(s.flood([(16, 8), (16, 13), (12, 14), (20, 14), (16, 16)]) | s.flood([(7, 24), (24, 24)]), FACE)
s.fill({p for p in s.flat if 8 <= p[1] <= 10 and (12 <= p[0] <= 14 or 19 <= p[0] <= 21)}, 156)
fades('ghosts/monk_fades', 0x67, HABIT)

if __name__ == '__main__':
    for s in SHAPES:
        s.save(P)
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    print(sheet(SHAPES, P, os.path.join(ROOT, 'build', 'art', 'figures.png'), 3, 9))
