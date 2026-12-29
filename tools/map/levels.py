"""The original's levels: floors, what stands on them, and the flags of each picture."""
from orig import MEM

word = lambda a: MEM[a] | MEM[a + 1] << 8


def flags():
    """The flag byte of each picture, from 0x80 up, as the start-up makes it."""
    f = {n: 0 for n in range(256)}
    for n in range(0x49):                       # 97a9: width - 1
        f[0x80 + n] = MEM[0xB607 + 4 * n] - 1 & 255
    a = 0x6280                                  # 97bb: twice as wide, the right half mirrored
    while MEM[a] != 255:
        f[MEM[a]] = (f[MEM[a]] * 2 + 1) & 255
        a += 1
    a += 1                                      # 97d2: makes a figure
    while MEM[a] != 255:
        f[MEM[a]] |= 0x80
        a += 1
    for a, shift in ((0x625E, 3), (0x626D, 4)):    # 97e8, 9805
        ranges, start = [], 0x80
        while MEM[a] != 255:
            ranges.append((MEM[a], MEM[a + 1])); a += 2
        for first, value in ranges:
            pass
        yield_ranges(f, ranges, shift)
    return f


def yield_ranges(f, ranges, shift):
    """Each pair is the first picture that it is not for, and a value."""
    n = 0x80
    for stop, value in ranges:
        v = value >> 1 if shift == 3 else value << 4 & 0xF0
        while n < stop:
            f[n] |= v
            n += 1


LEVELS = []
for _n in range(8):
    _a = 0x6290 + 14 * _n
    LEVELS.append(dict(rows=word(_a), y=word(_a + 2), x=word(_a + 4), lists=(word(_a + 6), word(_a + 8)),
                       ink=MEM[_a + 10], ink2=MEM[_a + 11], floors=MEM[_a + 12], delay=MEM[_a + 13]))


def floor(level, n):
    """(wall picture, attributes, [(x, picture, solid)], the last x) of floor n."""
    a = LEVELS[level]['rows'] + 8 * n
    p, wall, attrs = word(a), MEM[a + 2], list(MEM[a + 3:a + 8]) + [0]
    things = []
    while True:
        x, t = MEM[p], MEM[p + 1]
        things.append((x, t if t & 128 else 256 - t & 255, t >> 7))
        p += 2
        if MEM[p] < x or len(things) > 200:
            break
    return wall, attrs, things, p


def height(level):
    """The number of its floors, with the roof: the one with 0 as its first attribute."""
    n = 0
    while floor(level, n)[1][0]:
        n += 1
    return n + 1


if __name__ == '__main__':
    F = flags()
    print({hex(k): hex(v) for k, v in F.items() if v})
    for n, l in enumerate(LEVELS):
        print(n + 1, {k: (hex(v) if isinstance(v, int) else v) for k, v in l.items()})
        for r in range(height(n)):
            w, at, th, end = floor(n, r)
            print('  ', r, hex(LEVELS[n]['rows'] + 8 * r), hex(w), [hex(a) for a in at], hex(end), ' '.join('%02x:%02x%s' % (x, t, '' if s else '-') for x, t, s in th))
