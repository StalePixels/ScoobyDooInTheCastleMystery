"""The original's pictures: the table at 0xB404, as the start-up of the game leaves it."""
from orig import MEM, SRC

TABLE, COUNT = 0xB404, 201
# The start-up inverts these before the game uses them.
INVERTED = list(range(0x1F, 0x33)) + [
    0x40, 0x41, 0x45, 0x47, 0x4A, 0x4D, 0x4E, 0x52, 0x55, 0xC3, 0xC4, 0xC5,
    0x59, 0x5A, 0x5B, 0x61, 0x62, 0x63, 0x64, 0x65, 0x67, 0x6A]


def entry(n):
    """(address, height in characters, width in characters) of picture n, or None."""
    a = TABLE + 4 * n
    h, w = MEM[a + 2] & 127, MEM[a + 3] & 127
    return ((MEM[a] | MEM[a + 1] << 8) + 0xB806 & 0xFFFF, h, w) if h and w else None


def rows(n):
    """The picture as rows of pixels, 0 or 1."""
    a, h, w = entry(n)
    flip = 255 if n in INVERTED else 0
    return [[(MEM[a + y * w + x // 8] ^ flip) >> (7 - x % 8) & 1 for x in range(8 * w)] for y in range(8 * h)]
