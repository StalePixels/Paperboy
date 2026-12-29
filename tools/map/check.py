#!/usr/bin/env python3
"""Decodes every item of map.json from the tape and writes it to build/map/.
Stops at an error, and lists the bytes of the file that are in no item. Needs
Pillow."""
import json
import os
import sys

from PIL import Image

from orig import ROOT, mem, pieces, tape, unpack, word

OUT = os.path.join(ROOT, 'build', 'map', 'check')
items = json.load(open(os.path.join(ROOT, 'tools/map/map.json')))
BY = {d['id']: d for d in items}
errors = []


def bad(d, text):
    errors.append('%s: %s' % (d['id'] if isinstance(d, dict) else d, text))


def address(id):
    return int(BY[id]['address'], 16)


def length(id):
    return sum(p['length'] for p in BY[id]['pieces'])


def picture(id, rows):
    path = os.path.join(OUT, id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('L', (len(rows[0]), len(rows)))
    im.putdata([v for r in rows for v in r])
    im.save(path)


def row(data):
    return [255 * (b >> k & 1) for b in data for k in range(7, -1, -1)]


def screen(d):
    return [row(d[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2:][:32]) for y in range(192)]


def letters(data):
    s = ''
    for c in data:
        if 0x51 <= c < 0x85:
            c = 0x21 + (c - 0x51) // 2
        s += '\n' if c == 0xFF else chr(c + 32) if 0x21 <= c <= 0x3A else chr(c - 0x3B + 48) if 0x3B <= c <= 0x44 else ' '
    return s


def tune(id):
    a, end, n = address(id), address(id) + length(id), 0
    while mem[a] != 0xFF:
        if 2 * mem[a] >= 0x48:
            bad(id, 'note %d is not in the table' % mem[a])
        a, n = a + 3, n + 1
    if not a < end:
        bad(id, 'ends after its item')
    if any(mem[a + 1:end]):
        bad(id, 'has more after its end')
    return n


def strips(id, start, count):
    """The tiles that a map shows are inside it, or in front of it for its first strips."""
    first, end = address(id), address(id) + length(id)
    for k in range(count):
        p = start + 29 * k
        if not (first <= p - 22 and p < end):
            bad(id, 'strip %d is outside' % k)
            return


covered = bytearray(len(tape))
for d in items:
    data = b''
    for p in d['pieces']:
        if p['offset'] + p['length'] > len(tape):
            bad(d, 'is after the end of the file')
        for i in range(p['offset'], p['offset'] + p['length']):
            if covered[i]:
                bad(d, 'byte %d is in two items' % i)
                break
            covered[i] = 1
        data += tape[p['offset']:p['offset'] + p['length']]
    kind = d['kind']
    if 'address' in d and d['id'] != 'tape/loader' and [[p['offset'], p['length']] for p in d['pieces']] != pieces(int(d['address'], 16), len(data)):
        bad(d, 'its address and its place do not agree')
    if kind == 'tiles':
        rows = [data[i:i + 8] for i in range(0, len(data), 8)]
        if d.get('rows') == 'bottom-up':
            rows = [r[::-1] for r in rows]
        picture(d['id'], [row(bytes([b])) for r in rows for b in r])
    elif kind == 'sprite':
        picture(d['id'], [row(data[3 * y:3 * y + 3]) + row(data[72 + 3 * y:75 + 3 * y]) for y in range(23, -1, -1)])
    elif kind == 'screen':
        picture(d['id'], screen(data))
    elif kind == 'packed':
        out, n = unpack(int(d['address'], 16), d['unpacked'])
        if n != len(data):
            bad(d, 'the stream has %d bytes and not %d' % (n, len(data)))
        picture(d['id'], screen(out))
    elif kind == 'text':
        path = os.path.join(OUT, d['id'] + '.txt')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, 'w').write(letters(data))
    elif kind == 'tune':
        tune(d['id'])
    elif kind == 'header':
        if data[0] not in (0, 3) or len(data) != 17:
            bad(d, 'is no header')

# the blocks of the tape: length, flag, checksum
at = 0
while at < len(tape):
    n = tape[at] | tape[at + 1] << 8
    x = 0
    for v in tape[at + 2:at + 2 + n]:
        x ^= v
    if x:
        bad('tape', 'the block at %d has a wrong checksum' % at)
    at += 2 + n

# tables that point to something
scripts = range(address('things/scripts'), address('things/scripts') + length('things/scripts'))
sprites = {d['number'] for d in items if d['kind'] == 'sprite'}
kinds = {v >> 4 for v in mem[address('table/plan'):address('table/plan') + length('table/plan')]}
for k in sorted(kinds - {0}):               # kind 0 points at code: a fault, in docs/map.md
    a = word(address('table/things') + 2 * k)
    if a not in scripts:
        bad('table/things', 'kind %d is not in things/scripts' % k)
    elif word(a + 1) % 144 or word(a + 1) // 144 not in sprites:
        bad('table/things', 'kind %d has no picture' % k)
street = range(address('map/street'), address('map/street') + length('map/street'))
for n in range(20):
    a = word(address('map/houses') + 3 * n)
    if a not in street:
        bad('map/houses', 'house %d is not in the street' % n)
        continue
    a += 1
    while mem[a] not in (0x12, 0x34):
        a += 1
    if a not in street:
        bad('map/houses', 'house %d has no end' % n)
strips('map/street', 0x8CD0, 195)
strips('map/course', 0x5F34 + 29, 78)

with open(os.path.join(OUT, 'list.txt'), 'w') as f:
    for d in items:
        f.write('%-24s %-8s %s %s\n' % (d['id'], d['kind'], d.get('address', '-'), ' '.join('%d:%d' % (p['offset'], p['length']) for p in d['pieces'])))
gaps, i = [], 0
while i < len(covered):
    j = i
    while j < len(covered) and not covered[j]:
        j += 1
    if j > i:
        gaps.append('%d:%d' % (i, j - i))
    i = j + 1
print('%d items. In no item: %s' % (len(items), ' '.join(gaps) or 'nothing'))
print('\n'.join(errors) or 'no error')
sys.exit(bool(errors))
