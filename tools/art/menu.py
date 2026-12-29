#!/usr/bin/env python3
"""Paints what is behind the menu: a castle at night, 320 x 256. It is our own, and goes
to build/art/menu.bin in columns, for own.py. build/art/menu.png shows the whole menu."""
import math
import os
import random

from PIL import Image

from paint import CLEAR, ROOT
from title import GOLD, GREEN, MOON, P, PAGE, RIM, SHADE, SHAPES, SKY, WHITE

W, H = 320, 256
rnd = random.Random(11)
p = [[SKY[min(15, y * 16 // 235)] for x in range(W)] for y in range(H)]


def put(x, y, c):
    if 0 <= x < W and 0 <= y < H:
        p[y][x] = c


def stars():
    for _ in range(90):
        x, y = rnd.randrange(W), int(rnd.random() ** 1.6 * 170)
        put(x, y, WHITE[rnd.choice((3, 4, 5, 6, 7))])


def moon(cx, cy, r):
    for y in range(cy - r - 6, cy + r + 7):
        for x in range(cx - r - 6, cx + r + 7):
            d = math.hypot(x - cx, y - cy)
            if d <= r:
                k = 6 - (x - cx + y - cy > r * 0.7) - (x - cx + y - cy > r * 1.1)
                for a, b, q in ((-5, -3, 4), (4, 5, 3), (3, -7, 2), (-4, 7, 3)):
                    if math.hypot(x - cx - a, y - cy - b) < q:
                        k -= 1
                put(x, y, MOON[max(1, k)])
            elif d <= r + 4 and 0 <= y < H and 0 <= x < W:
                put(x, y, SKY[min(15, p[y][x] - SKY[0] + 2)])


def tower(x, w, top, colour, roof, windows=()):
    """A tower with a pointed roof, its right side darker."""
    for y in range(top, H):
        for a in range(w):
            put(x + a, y, SHADE[colour] if a < w * 2 // 3 else SHADE[colour - 1])
    for k in range(roof):
        half = (w // 2 + 2) * (k + 1) // roof
        for a in range(-half, half + 1):
            put(x + w // 2 + a, top - roof + k, SHADE[colour - 1 if a > 0 else colour + 1])
    for wx, wy in windows:
        for b in range(5):
            for a in range(3):
                if not (b == 0 and a != 1):
                    put(x + wx + a, top + wy + b, SHADE[7])


def wall(x0, x1, top, colour):
    for x in range(x0, x1):
        for y in range(top - (3 if x // 4 % 2 else 0), H):
            put(x, y, SHADE[colour])


def hill(base, high, colour, phase, freq):
    for x in range(W):
        t = base - high * (0.5 + 0.5 * math.sin(phase + x * freq)) - 2 * math.sin(x * 0.21 + phase)
        for y in range(int(t), H):
            put(x, y, SHADE[colour])


def tree(x, y, n, angle, size):
    """A bare tree, against the sky."""
    if n == 0 or size < 2:
        return
    ex, ey = x + math.cos(angle) * size, y + math.sin(angle) * size
    for k in range(int(size) + 1):
        t = k / max(1, int(size))
        for a in range(max(1, n - 2)):
            put(int(x + (ex - x) * t) + a, int(y + (ey - y) * t), SHADE[0])
    for d in (-0.55, 0.45):
        tree(ex, ey, n - 1, angle + d + rnd.uniform(-0.2, 0.2), size * rnd.uniform(0.6, 0.8))


def bat(x, y, s):
    for a in range(-4 * s, 4 * s + 1):
        h = int(abs(math.sin(a * 0.75 / s)) * 2 * s)
        for b in range(-h, 1 - h + s // 2 + 1):
            put(x + a, y + b, SHADE[0])


def grave(x, y, w, h):
    for b in range(h):
        for a in range(w):
            if b == 0 and a in (0, w - 1):
                continue
            put(x + a, y + b, SHADE[5 if a == 0 or b == 0 else 3 if a < w - 1 else 1])


stars()
moon(292, 26, 17)
hill(226, 26, 4, 1.2, 0.017)
wall(4, 78, 176, 3)
tower(8, 16, 140, 3, 22, ((6, 10), (6, 26)))
tower(30, 22, 118, 3, 30, ((5, 14), (13, 14), (9, 32)))
tower(58, 14, 150, 3, 20, ((5, 10),))
wall(250, 318, 182, 3)
tower(256, 18, 150, 3, 24, ((7, 10), (7, 24)))
tower(290, 20, 128, 3, 28, ((4, 14), (12, 14), (8, 30)))
hill(244, 14, 2, 4.0, 0.024)
tree(24, 240, 7, -1.45, 26)
tree(300, 242, 7, -1.75, 24)
for x, y, w, h in ((70, 236, 9, 12), (92, 240, 8, 10), (226, 238, 9, 12), (248, 241, 8, 10), (150, 241, 8, 10)):
    grave(x, y, w, h)
hill(255, 7, 1, 2.0, 0.05)
for x, y, s in ((262, 20, 2), (24, 18, 1), (60, 12, 1), (46, 22, 2), (300, 60, 1)):
    bat(x, y, s)

# the frame of gold around the picture: 80,40 to 239,135 is the picture
X0, Y0, X1, Y1 = 80, 40, 239, 135
for d in range(1, 9):
    k = (0, 2, 6, 7, 5, 4, 6, 3, 1)[d]
    for x in range(X0 - d, X1 + d + 1):
        for y in (Y0 - d, Y1 + d):
            put(x, y, RIM[max(0, k - (1 if y > Y1 else 0)) if d != 1 else 0])
    for y in range(Y0 - d, Y1 + d + 1):
        for x in (X0 - d, X1 + d):
            put(x, y, RIM[max(0, k - (1 if x > X1 else 0)) if d != 1 else 0])
for y in range(Y0, Y1 + 1):
    for x in range(X0, X1 + 1):
        put(x, y, PAGE[7])
# a shield for the line of text
for y in range(149, 163):
    for x in range(76, 244):
        put(x, y, SHADE[1] if 150 <= y <= 161 and 77 <= x <= 242 else RIM[2 if y < 155 else 1])


def picture(name, x0, y0):
    for s in SHAPES:
        if s.name == 'title/' + name:
            for y in range(s.h):
                for x in range(s.w):
                    if s.out[y][x] != CLEAR:
                        put(x0 + x, y0 + y, s.out[y][x])


if __name__ == '__main__':
    out = os.path.join(ROOT, 'build', 'art')
    with open(os.path.join(out, 'menu.bin'), 'wb') as f:
        f.write(bytes(p[y][x] for x in range(W) for y in range(H)))
    # as the program shows it
    for y in range(96):
        for x in range(160):
            t = y / 95
            put(X0 + x, Y0 + y, GREEN[1 + int(t * 2)] if y > 74 else SKY[2 + int(t * 12)])
    picture('gang', X0, Y0)
    picture('statue', 32, 32)
    picture('statue', 256, 32)
    picture('maker', 34, 176)
    picture('logo', 88, 168)
    picture('face', 246, 168)
    im = Image.new('P', (W, H))
    im.putpalette(P.bytes())
    im.putdata([c for r in p for c in r])
    im.convert('RGB').resize((W * 3, H * 3), Image.NEAREST).save(os.path.join(out, 'menu.png'))
