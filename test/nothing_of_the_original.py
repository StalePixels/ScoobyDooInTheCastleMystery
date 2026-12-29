#!/usr/bin/env python3
"""Proves that no part of the original is in the NEX or in a file that git would take.

usage: nothing_of_the_original.py [NEX]

Every row of 16 bytes of the tape's block with at least 8 different values is looked
for, and so are the texts of the game. Needs original/SCOOBYDO.TAP.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TAPE = open(os.path.join(ROOT, 'original', 'SCOOBYDO.TAP'), 'rb').read()[163:]


def main():
    nex = sys.argv[1] if sys.argv[1:] else os.path.join(ROOT, 'build', 'release', 'ScoobyDooInTheCastleMystery.nex')
    out = subprocess.run(['git', '-C', ROOT, 'ls-files', '-co', '--exclude-standard'], stdout=subprocess.PIPE, check=True).stdout.decode()
    files = [nex] + [os.path.join(ROOT, f) for f in out.split('\n') if f and os.path.isfile(os.path.join(ROOT, f))]
    rows = {TAPE[n:n + 16] for n in range(len(TAPE) - 15) if len(set(TAPE[n:n + 16])) >= 8}
    # The letters in the order of the keyboard are in z88dk's own library too.
    texts = [t for t in re.findall(rb'[A-Z !;-]{12,}', TAPE) if t != b'ZXCVASDFGQWERT']
    bad = 0
    for f in files:
        d = open(f, 'rb').read()
        hits = [n for n in range(len(d) - 15) if d[n:n + 16] in rows]
        found = [t for t in texts if t in d]
        if hits or found:
            bad = 1
            print('%s: %d rows, first at %s; %s' % (os.path.relpath(f, ROOT), len(hits), hits[:3], [t.decode() for t in found]))
    print('%d files, %d rows and %d texts of the original: %s' % (len(files), len(rows), len(texts), 'FOUND' if bad else 'none is there'))
    return bad


if __name__ == '__main__':
    sys.exit(main())
