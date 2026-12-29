"""What the painting programs share: the original's pixels, colours, regions and light.

A picture is a list of rows of palette indexes. CLEAR is transparent. The shapes come
from the player's own file; nothing of them is in these programs.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
from orig import ROOT  # noqa: E402
from shapes import rows  # noqa: E402
from tables import NAMES  # noqa: E402

CLEAR = 227
NUMBER = {'%s/%s' % (g, n): k for g, t in NAMES.items() for k, n in t.items()}


class Palette:
    """256 colours of 3 bits for each of red, green and blue."""

    def __init__(self):
        self.colours = [(0, 0, 0)] * 256
        self.colours[CLEAR] = (7, 0, 7)

    def put(self, first, *colours):
        """Colours as texts of three digits 0-7, such as '731'. '-' leaves one out."""
        for n, c in enumerate(colours):
            if c != '-':
                assert c != '707', 'this colour is transparent on Layer 2'
                self.colours[first + n] = tuple(int(d) for d in c)
        return list(range(first, first + len(colours)))

    def ramp(self, first, dark, light, n=8, middle=None):
        """n colours from dark to light, in even steps, through `middle`."""
        d, l = [int(x) for x in dark], [int(x) for x in light]
        m = [int(x) for x in middle] if middle else [(a + b) / 2 for a, b in zip(d, l)]
        out = []
        for k in range(n):
            t = 2 * k / (n - 1)
            a, b, t = (d, m, t) if t <= 1 else (m, l, t - 1)
            c = [int(x + (y - x) * t + 0.5) for x, y in zip(a, b)]
            out.append('%d%d%d' % tuple(c))
        return self.put(first, *out)

    def bytes(self):
        out = []
        for r, g, b in self.colours:
            out += [r * 255 // 7, g * 255 // 7, b * 255 // 7]
        return out


class Shape:
    """A picture of the original: ink[y][x] is 1 for a set bit."""

    def __init__(self, name, *more):
        self.name = name
        self.ink = rows(NUMBER[name])
        self.h, self.w = len(self.ink), len(self.ink[0])
        self.out = [[CLEAR] * self.w for _ in range(self.h)]

    def inside(self, x, y):
        return 0 <= x < self.w and 0 <= y < self.h

    def flood(self, seeds, value=0, diagonal=False, limit=None):
        """The pixels with this ink value that are joined to one of the seeds."""
        seen, todo = set(), [p for p in seeds if self.inside(*p) and self.ink[p[1]][p[0]] == value]
        steps = [(1, 0), (-1, 0), (0, 1), (0, -1)] + ([(1, 1), (-1, 1), (1, -1), (-1, -1)] if diagonal else [])
        while todo:
            p = todo.pop()
            if p in seen or (limit and not limit(*p)):
                continue
            seen.add(p)
            for dx, dy in steps:
                q = p[0] + dx, p[1] + dy
                if self.inside(*q) and q not in seen and self.ink[q[1]][q[0]] == value:
                    todo.append(q)
        return seen

    def outside(self, value=0, sides='lrtb', limit=None):
        """The background: what is joined to the edges."""
        e = []
        for x in range(self.w):
            e += [(x, 0)] * ('t' in sides) + [(x, self.h - 1)] * ('b' in sides)
        for y in range(self.h):
            e += [(0, y)] * ('l' in sides) + [(self.w - 1, y)] * ('r' in sides)
        return self.flood(e, value, limit=limit)

    def all(self, value=None):
        return {(x, y) for y in range(self.h) for x in range(self.w) if value is None or self.ink[y][x] == value}

    def fill(self, points, colour):
        """colour: an index, or a function of x and y."""
        for x, y in points:
            self.out[y][x] = colour(x, y) if callable(colour) else colour

    def light(self, points, ramp, wide=1, base=None):
        """A surface with its light from the top left: ramp has 5 colours, dark to light."""
        points = set(points)
        for x, y in points:
            up = down = 0
            while up < 4 and (x - up - 1, y - up - 1) in points and (x, y - up - 1) in points:
                up += 1
            while down < 4 and (x + down + 1, y + down + 1) in points and (x, y + down + 1) in points:
                down += 1
            k = 2 if base is None else base
            if down == 0 and up > 0:
                k = 0
            elif down <= wide and up > 1:
                k = 1
            elif up == 0 and down > 0:
                k = 4
            elif up <= wide and down > 1:
                k = 3
            self.out[y][x] = ramp[k]

    def density(self, x, y, r=2, value=1):
        n = k = 0
        for v in range(max(0, y - r), min(self.h, y + r + 1)):
            for u in range(max(0, x - r), min(self.w, x + r + 1)):
                n += 1
                k += self.ink[v][u] == value
        return k / n

    def rect(self, x0, y0, x1, y1):
        return {(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1) if self.inside(x, y)}

    def frame(self, x0, y0, x1, y1, light, dark):
        """The edge of a rectangle: its top and left in one colour, the others in another."""
        for x in range(x0, x1 + 1):
            self.out[y0][x], self.out[y1][x] = light, dark
        for y in range(y0, y1 + 1):
            self.out[y][x0], self.out[y][x1] = light if y < y1 else dark, dark

    def save(self, palette, part=None):
        """The PNG in art/. A picture of two halves is in tables.py as _top and _low."""
        todo = [(self.name, self.out)]
        if self.w > 144:
            m = self.h // 2
            todo = [(self.name + '_top', self.out[:m]), (self.name + '_low', self.out[m:])]
        for name, pixels in todo:
            path = os.path.join(ROOT, 'art', name + '.png')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            im = Image.new('P', (self.w, len(pixels)))
            im.putpalette(palette.bytes())
            im.putdata([c for r in pixels for c in r])
            im.save(path)


def sheet(shapes, palette, path, scale=4, across=8, behind=(70, 90, 60), original=True):
    """The painted pictures, each beside the original's, for a look at them."""
    cw = max(s.w for s in shapes) * (2 if original else 1) * scale + 12
    ch = max(s.h for s in shapes) * scale + 8
    im = Image.new('RGB', (cw * across, ch * ((len(shapes) + across - 1) // across)), (30, 30, 30))
    pal = palette.bytes()
    for k, s in enumerate(shapes):
        ox, oy = k % across * cw + 4, k // across * ch + 4
        one = Image.new('RGB', (s.w * (2 if original else 1), s.h))
        for y in range(s.h):
            for x in range(s.w):
                c = s.out[y][x]
                one.putpixel((x, y), behind if c == CLEAR else tuple(pal[3 * c:3 * c + 3]))
                if original:
                    one.putpixel((s.w + x, y), (0, 0, 0) if s.ink[y][x] else (220, 220, 220))
        im.paste(one.resize((one.width * scale, one.height * scale), Image.NEAREST), (ox, oy))
    im.save(path)
    return im.size
