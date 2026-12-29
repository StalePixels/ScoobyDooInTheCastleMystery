#!/usr/bin/env python3
"""The sounds on the emulated Next: each has the original's notes, one in each
fiftieth of a second, and the speaker is on for as long as the ROM's routine has it on.
The game never asks for
the tenth, which is longer than an interrupt. Needs what next.py needs."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(os.path.dirname(HERE)), 'tools', 'map')]
import next as runner  # noqa: E402
from orig import MEM  # noqa: E402


def main():
    word = lambda a: MEM[a] | MEM[a + 1] << 8
    code, said, _, text = runner.run('sound', 34, os.path.join(HERE, 'sound.lua'))
    got = {int(l.split()[1]): [int(v) for v in l.split()[2:]] for l in said if l.startswith('S ')}
    bad = 0
    for n in range(1, 10):
        at = 0x9496 + 4 * (n - 1)
        cycles, notes = MEM[at + 2] + 1, MEM[at + 3]
        want = [cycles * 4 * (word(word(at) + 2 * k) + 30.125) for k in range(notes)]
        have = got.get(n, [])
        worst = max([abs(a - b) for a, b in zip(want, have)] or [1e9])
        ok = len(have) == notes and worst < 700
        bad |= not ok
        print('sound %d: %d of %d notes, at most %d T-states away%s' % (n, len(have), notes, worst, '' if ok else '  WRONG'))
    if not got:
        print(said[-5:], text[-600:])
    return bad


if __name__ == '__main__':
    sys.exit(main())
