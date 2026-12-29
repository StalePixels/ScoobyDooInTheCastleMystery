#!/usr/bin/env python3
"""Compares our rules with the original, pass by pass.

usage: run.py [PASSES] [LEVEL:SEED ...]     1500 passes of each of the 8 levels when not given

A random player plays the original in MAME's 48K Spectrum. Our rules, built for this
computer, get the same keys and random numbers. After each pass, everything that the
rules know must be the same, with the original's faults switched on (WITH_FAULTS): the player, the score, every figure and every ghost.

Needs a C compiler, original/SCOOBYDO.TAP, PINESY (the emulator) and SCOOBY_ROMS
(the folder with MAME's ROM set "spectrum"). The logs go to build/test/rules/.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test', 'rules')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))


def one(job):
    level, seed, passes = job
    log = os.path.join(OUT, '%s-%s.log' % (level, seed))
    subprocess.run(['sh', os.path.join(HERE, 'original.sh'), log], env=dict(
        os.environ, SD_IMAGE=os.path.join(OUT, 'image.bin'), SD_LEVEL=level, SD_SEED=seed, SD_PASSES=passes, SD_CHEAT='50'))
    with open(log) as f:
        p = subprocess.run([os.path.join(OUT, 'host'), os.path.join(OUT, 'memory.bin'), level], stdin=f,
                           stdout=subprocess.PIPE, universal_newlines=True)
    return level, seed, p.returncode, p.stdout.strip()


def main():
    from orig import MEM
    a = sys.argv[1:]
    passes = a.pop(0) if a and ':' not in a[0] else '1500'
    runs = [x.split(':') for x in a] or [[str(n), str(40 + n)] for n in range(1, 9)]
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'memory.bin'), 'wb') as f:
        f.write(MEM)
    with open(os.path.join(OUT, 'image.bin'), 'wb') as f:
        f.write(MEM[0x5C00:])
    subprocess.run([os.environ.get('CC', 'cc'), '-DHOST', '-DWITH_FAULTS', '-Wall', '-Wextra', '-O1', '-o', os.path.join(OUT, 'host'), os.path.join(HERE, 'host.c'),
                    os.path.join(ROOT, 'src', 'rules', 'rules.c'), os.path.join(ROOT, 'src', 'rules', 'state.c')], check=True)
    bad = 0
    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
        for level, seed, code, text in pool.map(one, [(l, s, passes) for l, s in runs]):
            print('level %s, seed %s: %s' % (level, seed, text))
            bad |= code
    return bad


if __name__ == '__main__':
    sys.exit(main())
