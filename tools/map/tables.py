#!/usr/bin/env python3
"""Writes gfx/pictures.json and src/game/shapes.h from the original's picture table.

NAMES has the number that the original gives each picture. The order in a group
is the order in the pages.
"""
import json
import os

from orig import ROOT, SRC
from shapes import entry

FIRST, LAST = 0xB806, 0xF9D6            # all pictures of the table
REGION_PAGE, GROUP_PAGE = 48, 51
GROUPS = ['player', 'ghosts', 'world', 'title']
NAMES = {
    'player': {0x01: 'walk1', 0x02: 'walk2', 0x03: 'walk3', 0x04: 'walk4', 0x05: 'leap', 0x06: 'roll', 0x07: 'duck',
               0x08: 'climb1', 0x09: 'climb2', 0x0A: 'stand', 0x0B: 'punch1', 0x0C: 'punch2', 0x0D: 'bump',
               0x0E: 'flat', 0x0F: 'tumble1', 0x10: 'tumble2', 0x11: 'tumble3'},
    'ghosts': {0x50: 'spirit', 0x51: 'spirit_fades', 0x56: 'spring1', 0x57: 'spring2', 0x58: 'spring3',
               0x6B: 'spring_fades', 0x3D: 'bat1', 0x3E: 'bat2', 0x42: 'ball1', 0x43: 'ball2', 0x44: 'ball3',
               0x5D: 'bone1', 0x5E: 'bone2', 0x5F: 'bone3', 0x60: 'bone4', 0x46: 'fish1', 0x48: 'fish2',
               0x49: 'fish_front', 0x6C: 'fish_fades', 0x4B: 'bust1', 0x4C: 'bust2', 0x4F: 'bust_fades',
               0x53: 'ghoul', 0x54: 'ghoul_fades', 0x66: 'monk', 0x68: 'monk_fades', 0x69: 'monk_front'},
    'world': {0x84: 'jar_velma', 0x85: 'jar_fred', 0x86: 'jar_daphne', 0x87: 'jar_shaggy', 0x88: 'jar_mark',
              0x91: 'shelves', 0x92: 'flask', 0x93: 'bowl', 0x94: 'pillar', 0x95: 'clock', 0x96: 'fireplace',
              0x97: 'stairs', 0x98: 'armour', 0x99: 'machine', 0x9B: 'door', 0x9C: 'door_ajar', 0x9D: 'door_open',
              0x9E: 'frame', 0x9F: 'frame_half', 0xA0: 'frame_open', 0xA1: 'frame_shut', 0xA3: 'panels',
              0xA5: 'dots', 0xA9: 'snack', 0xAB: 'skull', 0xB3: 'wall', 0xB4: 'floor', 0xBB: 'urn',
              0xBC: 'rail', 0xBD: 'stones', 0xC1: 'gap', 0xC2: 'stairs_top'},
    'title': {0x8A: 'statue', 0x8B: 'gang', 0x81: 'logo', 0x82: 'face', 0x8D: 'maker', 0x8C: 'life'},
}
SETS = [('figures', 0, 176), ('world', 0, 192), ('gold', 192, 32), ('green', 192, 32), ('blue', 192, 32),
        ('title', 0, 256)]
USES = {'player': ['figures'], 'ghosts': ['figures'], 'world': ['world', 'gold'], 'title': ['title']}


def parts():
    """(group, name, number, address, width in bytes, height) of each entry of the table."""
    for group in GROUPS:
        for number, name in NAMES[group].items():
            a, h, w = entry(number)
            h *= 8
            if w > 18:                          # more than 8192 pixels: two halves
                yield group, name + '_top', number, a, w, h // 2
                yield group, name + '_low', number, a + w * (h // 2), w, h - h // 2
            else:
                yield group, name, number, a, w, h


def main():
    pictures, pages, used = [], {}, {}
    for group, name, number, a, w, h in parts():
        size = w * 8 * h
        page, at = used.get(group, (0, 0))
        if at + size > 8192:
            page, at = page + 1, 0
        used[group] = page, at + size
        pictures.append({'id': '%s/%s' % (group, name), 'region': 'pictures', 'address': '0x%04X' % a,
                         'kind': 'bitmap', 'width_bytes': w, 'height': h, 'sets': USES[group]})
    groups, page = [], GROUP_PAGE
    for group in GROUPS:
        n = used[group][0] + 1
        groups.append({'name': group, 'region': 'pictures', 'page': page, 'pages': n, 'pictures': [group]})
        page += n
    assert page <= 96
    table = {'regions': [{'name': 'pictures', 'page': REGION_PAGE, 'first': '0x%04X' % FIRST,
                          'pieces': [{'file': 1, 'offset': SRC[FIRST], 'length': LAST - FIRST}]}],
             'groups': groups,
             'sets': [{'name': n, 'first': f, 'count': c} for n, f, c in SETS],
             'pictures': pictures, 'data': []}
    text = '{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(x) for x in v)) for k, v in table.items()) + '\n}\n'
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        f.write(text)
    # The original's number of each picture that the game draws by its number.
    lines = ['/* Written by tools/map/tables.py: the picture of each number of the original. */',
             '#ifndef SHAPES_H', '#define SHAPES_H', '', '#include "disk/pics.h"', '',
             '#define SHAPE_FIRST 0x01', '#define SHAPE_LAST 0xC2', '#define NO_SHAPE 0xFF', '', '#define SHAPES \\']
    number_of = {}
    for group in ('player', 'ghosts', 'world'):
        for number, name in NAMES[group].items():
            number_of[number] = 'PIC_%s_%s' % (group.upper(), name.upper())
    row = [number_of.get(n, 'NO_SHAPE') for n in range(1, 0xC3)]
    lines += ['    ' + ', '.join(row[i:i + 6]) + (', \\' if i + 6 < len(row) else '') for i in range(0, len(row), 6)]
    lines += ['', '#endif', '']
    os.makedirs(os.path.join(ROOT, 'src', 'game'), exist_ok=True)
    with open(os.path.join(ROOT, 'src', 'game', 'shapes.h'), 'w') as f:
        f.write('\n'.join(lines))
    print('groups end at page', page, {g['name']: (g['page'], g['pages']) for g in groups}, len(pictures), 'pictures')


if __name__ == '__main__':
    main()
