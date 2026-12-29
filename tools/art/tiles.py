#!/usr/bin/env python3
"""Paints the tiles of the street and of the course.

A tile has a material for its set pixels and one for its clear ones. A material
is a function of the pixel. `special` has the tiles that need more: the parts of
a tile that join each get their own."""
import sys

from canvas import CLEAR, bits, parts, save
from palette import R

STREET, COURSE = 0xF600, 0x5B1E


def tile(n, base=STREET):
    return bits(base + 8 * n, 1, 8)


GRASS_DOTS = tile(0x0C)


def flat(ramp, step):
    return lambda x, y: R[ramp][step]


def grass(x, y):
    x, y = x % 8, y % 8
    if GRASS_DOTS[y][x]:
        return R['grass'][3]
    return R['grass'][0] if GRASS_DOTS[(y - 1) % 8][x] else R['grass'][1 + ((x + 2 * y) % 7 == 0)]


def front(x, y):                        # boards
    return R['front'][(1, 3, 2, 2)[y % 4]]


def roof_hi(x, y):
    return R['roof'][3 if y % 4 == 0 else 2]


def walk(x, y):
    return R['walk'][2 if (3 * x + 5 * y) % 11 else 1]


def bed(x, y):
    return R['leaf'][2 if (x * 3 + y * 5) % 7 < 4 else 1]


def flower(x, y):
    return R[('red', 'yellow', 'white')[(x // 3 + y // 3) % 3]][2]


M = {'g': grass, 'G': flat('grass', 3), 'w': walk, 'j': flat('walk', 0), 'R': flat('road', 1), 'L': flat('line', 0),
     'k': flat('walk', 3), 'f': front, 'F': flat('front', 0), 'r': roof_hi, 'q': flat('roof', 0), 'Q': flat('roof', 1),
     's': flat('side', 2), 'S': flat('side', 3), 't': flat('side', 0), 'd': flat('dim', 1), 'D': flat('dim', 0),
     'e': flat('dim', 3), 'b': flat('brick', 1), 'm': flat('brick', 3), 'c': flat('glass', 1), 'C': flat('glass', 3),
     'i': flat('metal', 2), 'I': flat('metal', 0), 'o': flat('wood', 2), 'O': flat('wood', 1), 'W': flat('white', 2),
     'n': flat('stone', 3), 'N': flat('stone', 1), 'B': bed, 'x': flower, 'u': flat('red', 1), 'v': flat('water', 1),
     'V': flat('water', 3), 'K': flat('black', 0), 'z': flat('road', 0), 'h': flat('wood', 0), 'y': flat('yellow', 2),
     'E': flat('earth', 2), 'l': flat('leaf', 3), 'H': flat('leaf', 1), 'T': flat('orange', 1), 'p': flat('skin', 2)}

# set, clear
SIMPLE = {'gg': '0c 0d 46 d2 d1', 'wR': '01 16 0b 17 33 34 3b 43 44 50 51 6c 6e 6b 91 f2 f3 b4 b5 b6 b7 bb d3 fe 78 79 7a',
          'wj': '3a 3d 3e 11 0f', 'wg': '0e 52 f4 f5', 'rg': '45', 'rd': '09', 'LR': '00 0a 12 3f 92 ea eb ff f0 f1 71', 'ff': '08 14 29 32 41',
          'rq': '03', 'rQ': '74 75 76 77 7b', 'mb': '39 cc cd 2a 4f', 'sR': '60 42 70 7f 48 81 21 5f', 'st': '49 4a', 'ed': '02 82 6f a9 aa c9 ca',
          'Wd': '2b 2c e4 e5 e6', 'og': '22 23 24 25', 'Wg': 'f8 f9 fa fb', 'Wu': '37 38 68 69', 'sh': '64 65 66 6a d0',
          'WQ': 'b2 b3', 'sz': '61', 'dd': '3c', 'sQ': '73'}
MATERIAL = {int(t, 16): k for k, v in SIMPLE.items() for t in v.split()}


def paint(n, pair, base=STREET):
    g = tile(n, base)
    return [[M[pair[0] if g[y][x] else pair[1]](x, y) for x in range(8)] for y in range(8)]


def put(out, points, m):
    for x, y in points:
        out[y][x] = M[m](x, y)


def edges(points):
    return {'left': any(x == 0 for x, y in points), 'right': any(x == 7 for x, y in points),
            'top': any(y == 0 for x, y in points), 'bottom': any(y == 7 for x, y in points)}


def window(n, wall, clear='c', frame=None):
    """The big parts are the wall or the frame, the small ones light on the glass."""
    g = tile(n)
    out = paint(n, 'C' + clear)
    for p in parts(g, 1):
        if len(p) > 6:
            put(out, p, frame or wall)
    return out


def roof_edge(n, side):
    """The end of a roof at the right: the last part is the wall."""
    g = tile(n)
    out = paint(n, 'rq')
    value = 1 if side == 's' else 0
    for p in parts(g, value):
        if edges(p)['right'] and len(p) > 3:
            put(out, p, side)
    return out


def roof_start(n, wall):
    """The start of a roof at the left, after a dark wall."""
    g = tile(n)
    out = paint(n, 'rq')
    for p in parts(g, 0):
        if edges(p)['left'] and len(p) > 5:
            put(out, p, wall)
    return out


def ridge(n, below):
    """A thin line that falls to the right: grass above, a wall below."""
    g = tile(n)
    if below == 's':                    # the wall is light here, and the line dark
        out = paint(n, 'Gg')
        for x in range(8):
            line = [y for y in range(8) if not g[y][x] and (y == 7 or g[y + 1][x]) and all(g[b][x] for b in range(y + 1, 8))]
            if line and (g[7][x] or line[0] == 7) and any(len(p) > 3 and (x, 7) in p for p in parts(g, 1)):
                for y in range(line[0], 8):
                    put(out, [(x, y)], 's')
                put(out, [(x, line[0])], 'Q')
        return out
    out = paint(n, 'Gg')
    line = max(parts(g, 1, True), key=lambda p: len({x for x, y in p}))
    low = {}
    for x, y in line:
        low[x] = max(low.get(x, 0), y)
    for x in range(8):
        if x in low:
            for y in range(low[x], 8):
                out[y][x] = M[below](x, y)
    put(out, line, 'e')
    return out


def garden(n, ground='g'):
    """A bed: leaves, with a flower in each small hole."""
    g = tile(n)
    out = paint(n, 'Bx')
    for p in parts(g, 0):
        if len(p) > 6:
            put(out, p, ground)
    return out


def on_grass(tiles, w, lit, dark, inside=None, base=STREET):
    """An object of w x h tiles. Clear pixels that join the edge are grass."""
    h = len(tiles) // w
    g = [[tile(tiles[y // 8 * w + x // 8], base)[y % 8][x % 8] for x in range(8 * w)] for y in range(8 * h)]
    out = [[M[dark](x, y) for x in range(8 * w)] for y in range(8 * h)]
    for p in parts(g, 0):
        if any(x in (0, 8 * w - 1) or y in (0, 8 * h - 1) for x, y in p):
            for x, y in p:
                out[y][x] = M['g'](x % 8, y % 8)
        elif inside and len(p) > 2:
            for x, y in p:
                out[y][x] = M[inside](x, y)
    ramp = R[lit]
    for p in parts(g, 1):
        for x, y in p:
            if len(p) < 3 and out[y][min(x + 1, 8 * w - 1)] in R['grass']:
                out[y][x] = R['grass'][3]
            else:
                left = min(a for a, b in p if b == y)
                out[y][x] = ramp[3 if x - left < 2 else 2 if x - left < 7 else 1]
    return {t: [[out[y // 1][x] for x in range(i % w * 8, i % w * 8 + 8)] for y in range(i // w * 8, i // w * 8 + 8)]
            for i, t in enumerate(tiles)}


def split(n, low_left, up_right, line=None):
    """Two materials with a line from the top left to the bottom right."""
    return [[M[low_left if y > x else up_right if y < x or not line else line](x, y) for x in range(8)] for y in range(8)]


def kerb(out, g):
    """The walk has a light edge where it meets the road."""
    for y in range(8):
        for x in range(8):
            if g[y][x] and any(0 <= a < 8 and 0 <= b < 8 and not g[b][a] for a, b in ((x + 1, y), (x, y + 1), (x + 1, y + 1))):
                out[y][x] = M['k'](x, y)


def street():
    t = {n: paint(n, MATERIAL.get(n, 'wR')) for n in range(256)}
    for n in [int(v, 16) for v in '0b 17 43 44 50 51 6c 6e 91 f2 f3 bb fe'.split()]:
        kerb(t[n], tile(n))
    for n in (0x18, 0x19, 0x1A, 0x1B, 0x98, 0x99, 0x9A, 0x9B):
        t[n] = window(n, 'f', frame='W')
    for n in (0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC):
        t[n] = window(n, 's')
    for n in (0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0x15):
        t[n] = paint(n, 'ed')
    for n in (0x04, 0x05):
        t[n] = roof_edge(n, 's')
    for n in (0x55, 0x56, 0x84, 0x85, 0xD5, 0xD6):
        t[n] = roof_edge(n, 'd')
    for n in (0x40, 0x5E, 0xA7, 0xA8):
        t[n] = roof_start(n, 'd')
    for n in (0x26, 0x27, 0x28, 0x2F, 0x47, 0x10, 0x13, 0x36, 0xA6):
        t[n] = garden(n)
    for n in (0x5D, 0x8F, 0x95, 0xDD):
        t[n] = garden(n, 'd')
    t[0x72] = split(0x72, 'f', 'Q')
    t[0x67] = [[M['g' if x + y < 7 else 'f' if x + y > 7 else 'Q'](x, y) for x in range(8)] for y in range(8)]
    t[0x0F] = garden(0x0F, 's')
    t[0x35] = garden(0x35)
    b = garden(0x7E)                    # the walk ends in a bed
    t[0x7E] = [[M['w'](x, y) if x + y < 7 else b[y][x] for x in range(8)] for y in range(8)]
    for n in (0x06, 0x07, 0x86, 0x87, 0xB0, 0xB1):
        t[n] = ridge(n, 'd')
    for n in (0x30, 0x31):
        t[n] = ridge(n, 's')
    for n, m in ((0x2D, 's'), (0x2E, 'd'), (0xAD, 'd'), (0xAE, 'd')):
        t[n] = paint(n, 'er' if m == 'd' else 'sr')
        if m == 'd':
            t[n] = paint(n, 'rd')
    for n in (0x53, 0x54, 0x8C, 0x8D):          # the ends of a fence
        t[n] = paint(n, 'Gg')
        for p in parts(tile(n), 1):
            if len(p) > 3:
                put(t[n], p, 'o')
    t.update(on_grass([0x4D, 0x4E, 0x4B, 0x4C], 2, 'metal', 'I'))
    t.update(on_grass([0x88, 0x89, 0x8A, 0x8B], 2, 'stone', 'N', 'v'))
    t.update(on_grass([0x7D, 0x7C], 1, 'stone', 'N', 'N'))
    box = on_grass([0x63, 0x62], 1, 'glass', 'D', 'c')
    for n, g in box.items():
        for y in range(8):
            for x in range(8):
                if g[y][x] in R['grass'] or x in (0, 7):
                    g[y][x] = M['w'](x, y)
        t[n] = g
    return t


def rock(x, y):
    return R['stone'][(2, 3, 2, 1)[(x // 2 + y) % 4]]


def course():
    M['a'] = rock
    M['P'] = lambda x, y: R[('red', 'glass', 'yellow', 'white')[(x // 4 + 2 * (y // 4)) % 4]][1]     # clothes
    names = {'gg': '0c 0d 2f 07 7f', 'Eg': '08 10 11 12 13 14 15 16 17', 'ag': '01 02 03 04 05 06 09 20 21 62 32 30 2e 2d', 'og': '22 23 24 25',
             'mb': '39 38 34', 'Vv': '26 27 28 29 47 2a 2b 2c', 'Lg': '70 71', 'LR': '7d 3f 7e 64 65 76 77 00 0a 4a 4e 5f',
             'iD': '4d 63 3c 60 61 33', 'eD': '74 7a 7b', 'pP': '0e 0f 1e 1f 35 36 37 44 45 57 58', 'ed': '0b',
             'yK': '51 52 53 54 55 50'}
    pair = {int(v, 16): k for k, x in names.items() for v in x.split()}
    t = {n: paint(n, pair.get(n, 'Eg'), COURSE) for n in range(128)}
    for n in (0x70, 0x71):              # a line on the grass, with its blades
        for p in parts(tile(n, COURSE), 1, True):
            if len(p) < 4:
                put(t[n], p, 'G')
    for cells in ([0x1B, 0x18, 0x1A, 0x19], [0x5B, 0x59, 0x5A, 0x5C]):
        for n, g in on_grass(cells, 2, "white3", "g", None, COURSE).items():
            t[n] = g
    ring = {0x1B: (8, 8), 0x18: (0, 8), 0x1A: (8, 0), 0x19: (0, 0), 0x5B: (8, 8), 0x59: (0, 8), 0x5A: (8, 0), 0x5C: (0, 0)}
    for n, (cx, cy) in ring.items():    # a target: red, white, and its middle
        g = tile(n, COURSE)
        for y in range(8):
            for x in range(8):
                far = max(abs(x + .5 - cx) * 1.3, abs(y + .5 - cy))
                if g[y][x] and far < 9:
                    t[n][y][x] = R['red'][1] if far > 4 or n > 0x50 else R['yellow'][2]
                elif not g[y][x] and far < 5:
                    t[n][y][x] = R['white'][2]
    t[0x5D] = paint(0x5D, 'og', COURSE)
    t.update(on_grass([0x40, 0x41, 0x43, 0x42], 2, 'orange3', 'T', None, COURSE))
    return t


def column(t, first, count):
    return [row for n in range(first + count - 1, first - 1, -1) for row in t[n]]


OVER = {'can_left': 0xBC, 'can_right': 0xBE, 'flat': 0xC0, 'dent_left': 0xC3, 'dent_right': 0xC5, 'bath': 0xC7, 'glass': 0xE7}
OVER_M = {'can_left': 'nN', 'can_right': 'nN', 'flat': 'BH', 'dent_left': 'iI', 'dent_right': 'iI', 'bath': 'nN', 'glass': 'CK'}

if __name__ == '__main__':
    t = street()
    save('street/a', column(t, 0, 128))
    save('street/b', column(t, 128, 128))
    save('course/cells', column(course(), 0, 128))
    for name, n in OVER.items():
        g, mask = tile(n), tile(n + 1)
        out = paint(n, OVER_M[name])
        save('over/' + name, [[CLEAR if mask[y][x] and not g[y][x] else out[y][x] for x in range(8)] for y in range(8)])
