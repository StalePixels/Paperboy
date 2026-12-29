#!/usr/bin/env python3
"""Writes map.json and gfx/pictures.json: what is where in the original."""
import json
import os

from orig import BLOCKS, ROOT, mem, pieces, unpack, word

items = []


def item(id, kind, address, length, **more):
    d = {'id': id, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in pieces(address, length)],
         'address': '0x%04X' % address}
    d.update(more)
    items.append(d)


def raw(id, offset, length, kind, **more):
    items.append(dict({'id': id, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]}, **more))


# --- the tape
for n, (at, length) in enumerate([(3, 17), (24, 1456), (1484, 17), (1505, 300), (1809, 48616), (50429, 1000)]):
    raw('tape/frame%d' % n, at - 3, 3, 'frame')
    raw('tape/sum%d' % n, at + length, 1, 'frame')
raw('tape/header_basic', 3, 17, 'header')
raw('tape/basic', 24, 1456, 'basic', note='a loader, and messages of its author in REM lines')
raw('tape/header_loader', 1484, 17, 'header')
raw('tape/loader', 1505, 300, 'code', address='0xFDE8')
raw('tape/rest', BLOCKS[1][0] + BLOCKS[1][1], 1000 - BLOCKS[1][1], 'unknown', note='loads over the ROM: nothing')

# --- pictures
item('loading/screen', 'screen', 0x4000, 6912)
item('unused/a', 'unknown', 0x5B00, 0x1E, note='zeros')
item('course/cells', 'tiles', 0x5B1E, 8 * 128, count=128, rows='bottom-up', used_by='0xEA8F, with 0xC941')
item('course/more', 'tiles', 0x5F1E, 16, count=2, rows='bottom-up', note='the map of the course does not use them')
item('unused/b', 'unknown', 0x5F2E, 6)
item('map/course', 'map', 0x5F34, 80 * 29, width=29, height=80)
item('unused/c', 'unknown', 0x6844, 12)
SPRITES = {0: 'rider/right', 1: 'rider/straight', 2: 'rider/left', 3: 'rider/right2', 4: 'rider/straight2',
           5: 'rider/left2', 6: 'rider/fallen', 7: 'things/skater', 8: 'things/skater_down', 9: 'things/kart',
           10: 'things/kart_down', 11: 'things/man1', 12: 'things/man2', 13: 'things/man_down', 14: 'things/tyre1',
           15: 'things/tyre2', 16: 'things/tyre3', 17: 'things/biker1', 18: 'things/biker2', 19: 'things/biker_down',
           23: 'things/mower1', 24: 'things/mower2', 25: 'things/car_back', 26: 'things/car_nose',
           27: 'things/front_car', 28: 'things/front_roof', 29: 'things/cat1', 30: 'things/cat2', 31: 'things/papers',
           32: 'things/bomb', 33: 'things/boom', 34: 'marks/coin', 35: 'marks/zap', 36: 'marks/star', 37: 'marks/ouch',
           38: 'marks/splosh'}
for n, id in SPRITES.items():
    item(id, 'sprite', 0x6850 + 144 * n, 144, width=24, height=24, rows='bottom-up', number=n,
         note='72 bytes of pixels, then 72 of an AND mask', used_by='0xEAC4')
item('tune/start', 'tune', 0x7390, 0x4B)
item('tune/scores', 'tune', 0x73DB, 0x2A)
item('tune/crash', 'tune', 0x7405, 0x27)
item('tune/end', 'tune', 0x742C, 0x4B)
item('tune/periods', 'table', 0x7477, 0x4B, used_by='0x74C2')
item('table/rows', 'table', 0x7E40, 32, used_by='0x7F43')
item('table/stop_paper', 'table', 0x7E60, 84, used_by='0xC978')
item('table/paper_icons', 'table', 0x7EB4, 20, used_by='0xC628')
item('state/first', 'table', 0x7EC8, 52, used_by='0xBB35, 0xBB41, 0xBB4D')
item('table/stop_course', 'table', 0x7EFC, 31, used_by='0xC948')
item('state/papers', 'state', 0x7F1B, 40)
item('things/scripts', 'table', 0x7F74, 140, used_by='0xC2A1, from the table at 0xCE1C')
_, n = unpack(0x8000, 0x1B00)
item('panel/packed', 'packed', 0x8000, n, unpacked=0x1B00)
item('unused/d', 'unknown', 0x8000 + n, 0x8C80 - 0x8000 - n)
item('map/street', 'map', 0x8C80, 0xBAE3 - 0x8C80, width=29)
item('table/keys', 'table', 0xBD2D, 36, used_by='0xBD1A, 0xBCFE')
item('table/windows', 'table', 0xCA34, 44, used_by='0xCA0E')
item('state/pair', 'state', 0xCC33, 9)
item('state/game', 'state', 0xCC6A, 0xCCB5 - 0xCC6A)
item('table/tiles', 'table', 0xCCB5, 0xCCE7 - 0xCCB5, used_by='0xBD51, 0xC100')
item('state/stack', 'state', 0xCCE7, 0xCDEC - 0xCCE7)
item('table/plan', 'table', 0xCDEC, 48, used_by='0xC290')
item('table/things', 'table', 0xCE1C, 20, used_by='0xCBEF')
item('text/ticker', 'text', 0xCEFD, 0xCF66 - 0xCEFD)
item('text/title', 'text', 0xD0AD, 22)
item('text/menu', 'text', 0xD131, 22)
item('text/controls', 'text', 0xD147, 36)
item('table/fade', 'table', 0xD1E9, 27, used_by='0xD1CF')
item('map/houses', 'table', 0xD417, 60, used_by='0xC8B1, 0xC9DF')
item('text/results', 'text', 0xD599, 0xD5F7 - 0xD599)
item('text/days', 'text', 0xD5F7, 69)
_, n = unpack(0xD63C, 0x1800)
item('title/packed', 'packed', 0xD63C, n, unpacked=0x1800)
item('text/scores', 'text', 0xE531, 40)
item('text/initials', 'text', 0xE650, 11)
item('scores/table', 'table', 0xE65F, 99, used_by='0xE559')
item('scores/border', 'table', 0xE74C, 180, used_by='0xE72C')
item('text/panel', 'text', 0xE968, 37)
item('paper/turns', 'tiles', 0xE9B2, 64, count=4, note='8 bytes of pixels, then 8 of an AND mask', used_by='0xEC02')
item('font/letters', 'tiles', 0xED01 + 8 * 0x20, 8 * 120, count=120, first=0x20, used_by='0xECDD')
item('street/a', 'tiles', 0xF600, 1024, count=128, rows='bottom-up', used_by='0xEA8F')
item('street/b', 'tiles', 0xFA00, 0xFE00 - 0xFA00, count=128, rows='bottom-up', used_by='0xEA8F')
item('table/lines', 'table', 0xFE00, 0x200, used_by='0xEB50', note='addresses of the lines of the work buffer')

# --- what is left between the items is code, with some state
have = sorted((int(d['address'], 16), sum(p['length'] for p in d['pieces'])) for d in items
              if 'address' in d and d['id'] != 'tape/loader')
at, code = 0x4000, []
for a, n in have + [(0x10000, 0)]:
    if a < at:
        raise SystemExit('two items at 0x%04X' % a)
    if a > at:
        code.append((at, a - at))
    at = a + n
for a, n in code:
    zero = not any(mem[a:a + n])
    item(('unused/%04x' if zero else 'code/%04x') % a, 'unknown' if zero else 'code', a, n)

with open(os.path.join(ROOT, 'tools/map/map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(d) for d in items) + '\n]\n')

# --- gfx/pictures.json
pics = []
for d in items:
    row = {'id': d['id'], 'region': 'street', 'address': d.get('address')}
    if d['kind'] == 'sprite':
        row.update(kind='bitmap', width_bytes=3, height=24, rows='bottom-up', sets=['sprites'])
    elif d['id'] in ('course/cells', 'street/a', 'street/b'):
        row.update(kind='font', width_bytes=1, height=8, count=128, rows='bottom-up', sets=['street'])
    else:
        continue
    pics.append(row)
for n, name in ((0xBC, 'can_left'), (0xBE, 'can_right'), (0xC0, 'flat'), (0xC3, 'dent_left'), (0xC5, 'dent_right'),
                (0xC7, 'bath'), (0xE7, 'glass')):
    pics.append({'id': 'over/' + name, 'region': 'street', 'address': '0x%04X' % (0xF600 + 8 * n), 'kind': 'bitmap',
                 'width_bytes': 1, 'height': 8, 'rows': 'bottom-up', 'sets': ['street']})
for n in range(4):
    pics.append({'id': 'paper/turn%d' % n, 'region': 'street', 'address': '0x%04X' % (0xE9B2 + 16 * n), 'kind': 'bitmap',
                 'width_bytes': 1, 'height': 8, 'rows': 'bottom-up', 'sets': ['sprites']})
tables = {
    'regions': [{'name': 'street', 'page': 48, 'first': '0x4000',
                 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n, _ in BLOCKS]}],
    'groups': [{'name': 'street', 'region': 'street', 'page': 54, 'pages': 7,
                'pictures': ['street', 'course', 'rider', 'things', 'marks', 'over', 'paper']}],
    'sets': [{'name': 'street', 'first': 0, 'count': 256}, {'name': 'sprites', 'first': 0, 'count': 256},
             {'name': 'title', 'first': 0, 'count': 256}],
    'pictures': pics,
    'data': [{'id': 'letters', 'region': 'street', 'address': '0xED01', 'length': 8 * 152}],
}
with open(os.path.join(ROOT, 'gfx/pictures.json'), 'w') as f:
    f.write('{\n')
    for i, (k, v) in enumerate(tables.items()):
        f.write(' "%s": [\n' % k + ',\n'.join('  ' + json.dumps(d) for d in v) + '\n ]' + (',\n' if i < 4 else '\n'))
    f.write('}\n')
print(len(items), 'items,', len(pics), 'pictures;', 'code:', ' '.join('%04x+%x' % c for c in code))
