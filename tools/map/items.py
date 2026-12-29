#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the tape image, with its place in the file.

The items that have a table in the original come from that table, so this program
stops when a table leads to a place that another item has.
"""
import json
import os

from levels import LEVELS, floor, height, word
from orig import MEM, ROOT, SRC
from shapes import COUNT, entry
from tables import NAMES

ITEMS = []


def item(name, kind, first, length, what, **more):
    """An item at an address of the running game."""
    assert SRC[first] >= 0 and SRC[first + length - 1] - SRC[first] == length - 1, name
    ITEMS.append(dict(id=name, kind=kind, pieces=[dict(file=1, offset=SRC[first], length=length)],
                      address='0x%04X' % first, used_by=what, **more))


def raw(name, kind, offset, length, what):
    ITEMS.append(dict(id=name, kind=kind, pieces=[dict(file=1, offset=offset, length=length)], used_by=what))


def end_of(a, value):
    while MEM[a] != value:
        a += 1
    return a + 1


def main():
    for n, (at, size) in enumerate(((0, 19), (21, 116), (139, 19), (160, 7170), (7332, 19), (7353, 40467))):
        raw('tape/length%d' % (n + 1), 'tape', at, 2, 'the length of the block')
        if size == 19:
            raw('tape/header%d' % (n + 1), 'tape', at + 2, 19, 'a header block of the ROM')
        else:
            raw('tape/flag%d' % (n + 1), 'tape', at + 2, 1, 'the flag of the block')
            raw('tape/sum%d' % (n + 1), 'tape', at + 1 + size, 1, 'the checksum of the block')
    raw('loader/basic', 'code', 24, 114, 'the BASIC loader')
    item('loading/screen', 'screen', 0x4000, 6912, 'the loading screen')
    raw('loading/rest', 'unknown', 163 + 6912, 256, 'loads to 0x5B00, the printer buffer. The game does not use it')

    # levels
    for n in range(8):
        item('levels/record%d' % (n + 1), 'record', 0x6290 + 14 * n, 14, 'rules_start')
    rows, maps, lists, kinds = set(), {}, set(), {}
    for n, l in enumerate(LEVELS):
        for r in range(height(n)):
            rows.add(l['rows'] + 8 * r)
            wall, _, _, p = floor(n, r)
            maps[word(l['rows'] + 8 * r)] = p + 1
        lists |= set(l['lists'])
    for a in sorted(rows):
        item('floors/record_%04x' % a, 'record', a, 8, 'the map, the wall and the attributes of a floor')
    for a, e in sorted(maps.items()):
        item('floors/map_%04x' % a, 'map', a, end_of(a, 0xFF) - a, 'pairs: a character column, a picture')
    for a in sorted(lists):
        item('ghosts/list_%04x' % a, 'list', a, end_of(a, 0xFF) - a, 'the ghosts that can come')
    item('ghosts/table', 'pointers', 0x6D3E, 32, 'a pointer for each kind, from 1')
    for n in range(1, 17):
        kinds.setdefault(word(0x6D3C + 2 * n), []).append(n)
    for a, n in sorted(kinds.items()):
        p = a + 5
        while MEM[p]:                           # frames are pairs; the marks are single
            p += 1 if MEM[p] in (0x21, 0x25, 0x26, 0x28, 0x29, 0x2B, 0x2D) else 2
        item('ghosts/kind%s' % '_'.join(map(str, n)), 'script', a, p + 1 - a, 'points, speed, behaviour, height, script')
    item('flags/twice', 'list', 0x6280, 14, 'pictures that stand twice, then those that do something')
    item('flags/deadly', 'list', 0x628E, 2, 'the picture that takes a life, and how many there are')
    item('flags/above', 'list', 0x625E, 15, 'pairs: up to a picture, its height above the ground')
    item('flags/colour', 'list', 0x626D, 19, 'pairs: up to a picture, its attribute')

    # the player
    item('player/frames', 'pairs', 0x722A, 42, 'picture and mask of each frame')
    for a, name in ((0x7485, 'jump'), (0x74B6, 'leap'), (0x74E6, 'punch'), (0x737F, 'lost')):
        item('player/script_' + name, 'script', a, end_of(a, 0x5E) - a, 'the frames of the player')
    item('figures/script_door', 'script', 0x85E2, 8, 'the pictures of a door')
    item('figures/script_frame', 'script', 0x8671, 8, 'the pictures of a picture on the wall')
    item('figures/routines', 'list', 0x8973, 12, 'what each figure does')

    # texts
    for a, b, name in ((0x784B, 0x7851, 'level'), (0x7B98, 0x7BB2, 'names'), (0x7BB2, 0x7C0C, 'scores'), (0x7C13, 0x7C27, 'key_places'),
                       (0x7C29, 0x7C59, 'key_names'), (0x7C59, 0x7D5F, 'lines'), (0x7FAB, 0x7FE2, 'joystick'),
                       (0x801D, 0x80AE, 'practice'), (0x80EB, 0x812E, 'keys'), (0x81DE, 0x81F9, 'saved'),
                       (0x8214, 0x8222, 'mad'), (0x824E, 0x8258, 'free'), (0x825B, 0x8273, 'score')):
        item('texts/' + name, 'text', a, b - a, 'the menu')
    item('texts/font', 'font', 0xB228, 0xB404 - 0xB228, 'characters 0x20 to 0x5A', width_bytes=1, height=8)
    item('keys/default', 'record', 0x95E6, 15, 'for each control: row, key, bit')

    # sound
    item('sound/table', 'record', 0x9496, 40, 'for each sound: periods, cycles - 1, notes')
    for n in range(10):
        a = 0x9496 + 4 * n
        item('sound/sound%d' % (n + 1), 'sound', word(a), 2 * MEM[a + 3], 'the interrupt', cycles=MEM[a + 2] + 1)

    # pictures
    item('pictures/table', 'record', 0xB404, 4 * COUNT, 'every plotter')
    ids = {k: '%s/%s' % (g, n) for g, t in NAMES.items() for k, n in t.items()}
    done = {}
    for n in range(COUNT):
        e = entry(n)
        if not e:
            continue
        a, h, w = e
        if a in done:
            continue
        done[a] = n
        item(ids.get(n, 'masks/%02x' % n if n < 0x6D else 'parts/%02x' % n), 'bitmap', a, 8 * h * w,
             'the table, number 0x%02X' % n, width_bytes=w, height=8 * h)

    # what the game writes: buffers and variables
    for a, b, name in ((0x61AB, 0x625E, 'state'), (0x6CAB, 0x6CC8, 'snacks'), (0x94C0, 0x94C8, 'sound'), (0x969B, 0x96BC, 'patch')):
        if name != 'patch':
            item('variables/' + name, 'variables', a, b - a, 'the game writes here')
    item('variables/buffer', 'variables', 0x985E, 0xB1CC - 0x985E, 'the picture of the window, its attributes and what is behind the ghosts')
    item('variables/ghosts', 'variables', 0xB728, 0xB806 - 0xB728, '7 ghosts of 18 bytes, and nothing behind them')
    item('system/variables', 'variables', 0xFA11, 0x5A8 - 0x121, 'the system variables, which the start copies to 0x5C00')
    item('code/start', 'code', 0xFA00, 17, 'the loader jumps here')

    # the code is what is left between them, from 0x61A8 to 0x985D
    taken = [0] * len(open(os.path.join(ROOT, 'original', 'SCOOBYDO.TAP'), 'rb').read())
    for i in ITEMS:
        for p in i['pieces']:
            for k in range(p['offset'], p['offset'] + p['length']):
                assert not taken[k], (i['id'], hex(k))
                taken[k] = 1
    a = 0x61A8
    while a < 0x985E:
        if taken[SRC[a]]:
            a += 1
            continue
        b = a
        while b < 0x985E and not taken[SRC[b]]:
            b += 1
        item('code/%04x' % a, 'code', a, b - a, 'code of the original, and its own bytes between it')
        a = b
    ITEMS.sort(key=lambda i: i['pieces'][0]['offset'])
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()
