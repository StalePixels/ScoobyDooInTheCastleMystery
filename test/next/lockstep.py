#!/usr/bin/env python3
"""The program on the emulated Next against the original, pass by pass.

usage: lockstep.py [PASSES] [LEVEL:SEED ...]     300 passes of levels 1 to 4 when not given

The original plays with random keys (test/rules/original.lua). The program gets the same
keys and random numbers. Compared: the state after each pass; at some passes, every
pixel of the window with the level that tools/map and the PNGs in art/ give, and the
places of the sprites. It also counts the frames that showed no new picture.

The list of the snacks that are gone is left out: the original has faults there.
Needs what test/rules/run.py and test/next/next.py need, and Pillow.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test', 'lockstep')
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]

from PIL import Image  # noqa: E402

import next as runner  # noqa: E402
from levels import flags, floor, height  # noqa: E402
from orig import MEM  # noqa: E402
from tables import NAMES  # noqa: E402

OWN = open(os.path.join(ROOT, 'data', 'own.bin'), 'rb').read()
F, ART = flags(), {}
for number, name in NAMES['world'].items():
    im = Image.open(os.path.join(ROOT, 'art', 'world', name + '.png'))
    ART[number] = im.width, im.height, im.tobytes()


def level_picture(level):
    """The level as world.c has to make it: rows of 1920 pixels. Pixels that change
    in the game, where a figure stands, are None."""
    n = (level - 1) if level < 9 else (level - 1) % 4 + 4
    out = [[OWN[0x1000 + y]] * 1920 for y in range(384)]
    for c in range(240):
        for k in range(2):
            y, v = OWN[0x1200 + 4 * c + 2 * k], OWN[0x1201 + 4 * c + 2 * k]
            if v:
                out[y][8 * c + (v & 7)] = 184 + (v >> 3 & 3)
    first_wall = floor(n, 0)[0]
    for r in range(height(n)):
        wall, attrs, things, _ = floor(n, r)
        top = 64 * (5 - r)
        things = [t for t in things if t[0] != 255]
        inside = [x for x, t, _ in things if t == 0xB3]
        columns = range(min(inside), max(inside) + 2) if attrs[0] else range(12, 228)
        w, _, p = ART[wall if attrs[0] else first_wall]
        b = ART[0xB4][2]
        for c in columns:
            for x in range(8 * c, 8 * c + 8):
                for y in range(64):
                    if attrs[0] or y >= 56:
                        out[top + y][x] = p[y * w + x % 16] if y < 40 else OWN[0x0E00 + (y - 40) * 32 + x % 32] if y < 56 else b[(y - 56) * 32 + x % 32]
        for x, t, _ in things:
            f = F[t]
            if t == 0x84:
                t = 0x83 + min(level, 5)
            if t not in ART:
                continue
            w, h, p = ART[t]
            for dx, mirror in [(0, 0)] + ([(w, 1)] if (f & 3) + 1 != w // 8 else []):
                for y in range(h):
                    for i in range(w):
                        c = p[y * w + (w - 1 - i if mirror else i)]
                        if c != 227:
                            out[top + 64 - h - (f * 2 & 24) + y][8 * x + dx + i] = None if f & 0x80 else c
                        elif f & 0x80:
                            out[top + 64 - h - (f * 2 & 24) + y][8 * x + dx + i] = None
    return out


def picture_check(level, path, line):
    d = open(path, 'rb').read()
    layer2, sprites = d[:81920], d[81923:]
    sx, sx8, sy = d[81920:81923]
    part = line.split()
    y0, x0 = int(part[1], 16), int(part[2], 16)
    want, wrong = level_picture(level), 0
    for x in range(256):
        m = (x + 32 + sx + 256 * (sx8 & 1)) % 320
        for y in range(128):
            v = want[264 - y0 + y][x0 - 128 + x]
            wrong += v is not None and layer2[256 * m + (y + 32 + sy) % 256] != v
    # each ghost and the player has a sprite at its place
    shown = {(sprites[n] | (sprites[n + 2] & 1) << 8, sprites[n + 1]) for n in range(0, 240, 5) if sprites[n + 3] & 0x80}
    lost = 0
    jump, frame = int(part[3][:2], 16), int(part[3][2:4], 16)
    if frame and jump < 60:
        lost += (160 - 16, 32 + 120 - jump - 16) not in shown
    return wrong, lost


def one(level, seed, passes):
    name = 'level%s-%s' % (level, seed)
    folder = os.path.join(OUT, name)
    os.makedirs(folder, exist_ok=True)
    log = os.path.join(folder, 'original.log')
    for f in os.listdir(folder):
        if f.startswith('dump'):
            os.remove(os.path.join(folder, f))
    subprocess.run(['sh', os.path.join(ROOT, 'test', 'rules', 'original.sh'), log], env=dict(
        os.environ, SD_IMAGE=os.path.join(OUT, 'image.bin'), SD_LEVEL=level, SD_SEED=seed, SD_PASSES=passes))
    code, said, where, text = runner.run(name, 27 + int(passes) // 10 + 5, os.path.join(HERE, 'lockstep.lua'),
                                         env=dict(SD_LOG=log, SD_OUT=folder, SD_LEVEL=level))
    want = [' '.join(p for n, p in enumerate(l.split()[1:]) if n not in (1, 9)) for l in open(log) if l.startswith('P ')]
    ours = [' '.join(p for n, p in enumerate(l[2:].split()) if n != 8) for l in said if l.startswith('P ')]
    same = 0
    for a, b in zip(want, ours):
        if a != b:
            print('%s: pass %d\n original %s\n ours     %s' % (name, same + 1, a, b))
            return 1
        same += 1
    late = [l for l in said if l.startswith('LATE')]
    bad = same < min(len(want), int(passes)) - 3
    out = []
    for f in sorted(os.listdir(folder)):
        if f.startswith('dump'):
            wrong, lost = picture_check(int(level), os.path.join(folder, f), ours[int(f[4:]) - 1])
            out.append('%s: %d' % (f[4:], wrong) + (' NO PLAYER' if lost else ''))
            bad |= bool(wrong or lost)
            os.remove(os.path.join(folder, f))
    print('%s: %d of %d passes equal; wrong pixels at pass %s; %s' % (name, same, len(want), ', '.join(out), late or 'no end'))
    if not ours:
        print('\n'.join(said[-5:]), text[-800:])
    return int(bad)


def main():
    a = sys.argv[1:]
    passes = a.pop(0) if a and ':' not in a[0] else '300'
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'image.bin'), 'wb') as f:
        f.write(MEM[0x5C00:])
    bad = 0
    for run in a or ['1:1', '2:2', '3:3', '4:4']:
        bad |= one(*run.split(':'), passes)
    return bad


if __name__ == '__main__':
    sys.exit(main())
