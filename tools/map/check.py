#!/usr/bin/env python3
"""Decodes every item of map.json from the tape image, and lists what is in none.

Pictures, texts and sounds go to build/map/items/. It stops when an item is outside the
file, when a table leads to no item, or when a stream does not end where its item ends.
"""
import json
import os
import struct
import sys
import wave

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'map', 'items')
TAPE = open(os.path.join(ROOT, 'original', 'SCOOBYDO.TAP'), 'rb').read()
ITEMS = json.load(open(os.path.join(HERE, 'map.json')))


def bad(i, why):
    sys.exit('%s: %s' % (i['id'], why))


def data(i):
    out = b''
    for p in i['pieces']:
        if p['offset'] + p['length'] > len(TAPE):
            bad(i, 'outside the file')
        out += TAPE[p['offset']:p['offset'] + p['length']]
    return out


def save(i, end, content):
    path = os.path.join(OUT, i['id'] + end)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if isinstance(content, Image.Image):
        content.save(path)
    else:
        with open(path, 'w') as f:
            f.write(content)


def bitmap(d, w, h):
    im = Image.new('1', (8 * w, h))
    im.putdata([d[y * w + x // 8] >> (7 - x % 8) & 1 for y in range(h) for x in range(8 * w)])
    return im


def main():
    at = {int(i['address'], 16): i for i in ITEMS if 'address' in i}
    count = {}
    for i in ITEMS:
        d, k = data(i), i['kind']
        count[k] = count.get(k, 0) + 1
        word = lambda n: d[n] | d[n + 1] << 8
        if k == 'tape' and i['id'].startswith('tape/header'):
            x = 0
            for v in d:
                x ^= v
            if x:
                bad(i, 'wrong checksum')
        elif k == 'bitmap':
            if len(d) != i['width_bytes'] * i['height']:
                bad(i, 'wrong size')
            save(i, '.png', bitmap(d, i['width_bytes'], i['height']))
        elif k == 'font':
            save(i, '.png', bitmap(d, 1, len(d)))
        elif k == 'screen':
            im = Image.new('1', (256, 192))
            im.putdata([d[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - x % 8) & 1 for y in range(192) for x in range(256)])
            save(i, '.png', im)
        elif i['id'].startswith('levels/record'):
            for n, what in ((0, 'floors/record_'), (6, 'ghosts/list_'), (8, 'ghosts/list_')):
                if word(n) not in at or not at[word(n)]['id'].startswith(what):
                    bad(i, 'leads to no item: %04x' % word(n))
        elif i['id'].startswith('floors/record'):
            if word(0) not in at or at[word(0)]['kind'] != 'map':
                bad(i, 'leads to no map')
        elif k == 'map':
            if d[-1] != 0xFF or len(d) % 2 != 1:
                bad(i, 'has no end')
            pairs = [(d[n], d[n + 1]) for n in range(0, len(d) - 1, 2)]
            if [x for x, _ in pairs] != sorted({x for x, _ in pairs}):
                bad(i, 'is not in order')
            save(i, '.txt', '\n'.join('%3d %02x%s' % (x, t if t & 128 else 256 - t, '' if t & 128 else ' behind') for x, t in pairs) + '\n')
        elif k == 'list' and 'ghosts/' in i['id'] and d[-1] != 0xFF:
            bad(i, 'has no end')
        elif k == 'pointers':
            for n in range(0, len(d), 2):
                if word(n) not in at or at[word(n)]['kind'] != 'script':
                    bad(i, 'leads to no script')
        elif i['id'] == 'sound/table':
            for n in range(0, len(d), 4):
                s = at.get(word(n))
                if not s or s['kind'] != 'sound' or s['pieces'][0]['length'] != 2 * d[n + 3]:
                    bad(i, 'leads to no sound')
        elif k == 'sound':
            # a note in each fiftieth of a second, as the routine of the ROM makes it
            rate, out = 44100, bytearray()
            for n in range(0, len(d), 2):
                half = (word(n) + 30.125) * 4 / 3500000
                for s in range(rate // 50):
                    t = s / rate
                    out += struct.pack('<h', 12000 if t < 2 * half * i['cycles'] and int(t / half) % 2 == 0 else 0)
            path = os.path.join(OUT, i['id'] + '.wav')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with wave.open(path, 'wb') as f:
                f.setnchannels(1), f.setsampwidth(2), f.setframerate(rate)
                f.writeframes(bytes(out))
        elif k == 'text':
            save(i, '.txt', ''.join(chr(v & 127) if 32 <= v & 127 < 127 else '<%02x>' % v for v in d) + '\n')
    print(', '.join('%d %s' % (n, k) for k, n in sorted(count.items())))
    taken = bytearray(len(TAPE))
    for i in ITEMS:
        for p in i['pieces']:
            for n in range(p['offset'], p['offset'] + p['length']):
                if taken[n]:
                    bad(i, 'another item has byte %d' % n)
                taken[n] = 1
    n = 0
    print('in no item:')
    while n < len(TAPE):
        if not taken[n]:
            m = n
            while m < len(TAPE) and not taken[m]:
                m += 1
            a = 0x61A8 + n - 7356
            print('  %d:%d  0x%04X to 0x%04X  %s' % (n, m - n, a, a + m - n - 1, 'zeros' if not any(TAPE[n:m]) else TAPE[n:min(m, n + 8)].hex(' ')))
            n = m
        else:
            n += 1


if __name__ == '__main__':
    main()
