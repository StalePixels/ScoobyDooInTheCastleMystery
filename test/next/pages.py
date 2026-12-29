#!/usr/bin/env python3
"""The pages of the menu on the emulated Next: a high score gets the name that is typed,
and new keys work. Needs what next.py needs."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE]
import next as runner  # noqa: E402


def main():
    code, said, folder, text = runner.run('pages', 53, os.path.join(HERE, 'pages.lua'), ['snap 25.5 29.5 34 41.5 52'])
    got = dict(l.split(None, 1) for l in said if ' ' in l)
    # SAM with 31250 points is the first of the table, and the one that was first is the second
    bad = 0
    for name, want in (('TABLE', '53414d2e0000031250'), ('KEYS', 'fdfdfbfe7f' + '0102010201'), ('MOVED', None)):
        have = got.get(name, 'nothing')
        ok = have.startswith(want) if want else have.lstrip('-').isdigit() and int(have) > 0
        bad |= not ok
        print(name, have, '' if ok else 'WRONG, not ' + str(want))
    print(got.get('STATE'))
    print(folder)
    if not got:
        print(said[-3:], text[-600:])
    return bad


if __name__ == '__main__':
    sys.exit(main())
