#!/usr/bin/env python3
"""Paints the loading screen, the title and the panel.

The boy is on the first two. His parts are outlines here, and each part has a
colour for the set pixels, one for the clear ones, and light from the left. The
rest takes the original's colours, with a tone in place of each dither. The title
and the panel are packed in the original, so their masks go to data/screens.bin."""
import os

from PIL import Image, ImageDraw

from canvas import CLEAR, ROOT, bits, mem, save, screen, unpack
from palette import R, STREET, rgb

W, H = 256, 192

# --- colours, as levels from 0 to 7


def mix(a, b, t):
    return tuple(p + (q - p) * t for p, q in zip(a, b))


def level(c):
    return tuple(max(0, min(7, int(v + .5))) for v in c)


class Own:
    """A palette made from the colours that a picture has."""
    def __init__(self, fixed=()):
        self.index, self.colours = {}, [(0, 0, 0)] * 256
        self.colours[CLEAR] = (255, 0, 255)
        self.free = [i for i in range(256) if i != CLEAR and i >= len(fixed)]
        for i, c in enumerate(fixed):
            self.colours[i] = rgb('%d%d%d' % c)

    def get(self, c):
        c = level(c)
        if c == (7, 0, 7):
            c = (7, 0, 6)
        if c not in self.index:
            i = self.index[c] = self.free.pop(0)
            self.colours[i] = rgb('%d%d%d' % c)
        return self.index[c]

    def flat(self):
        return [v for c in self.colours for v in c]


# --- the boy. Points of the title; on the loading screen he is 16 to the right and 16 higher

BOY = [
    ('back', [(64, 80), (152, 80), (152, 167), (64, 167)]),
    ('shirt', [(94, 133), (80, 144), (66, 160), (64, 168), (145, 168), (143, 152), (134, 145), (124, 139), (116, 136)]),
    ('neck', [(94, 130), (118, 130), (117, 148), (107, 154), (97, 151), (93, 146)]),
    ('hair', [(82, 112), (92, 102), (118, 102), (121, 112), (88, 112), (88, 126), (84, 129), (80, 124)]),
    ('face', [(88, 108), (98, 103), (118, 103), (121, 112), (121, 124), (117, 133), (110, 139), (101, 139), (93, 133), (88, 127), (85, 118)]),
    ('cap', [(97, 84), (108, 86), (115, 92), (119, 104), (107, 101), (97, 103), (87, 110), (80, 121), (84, 128), (66, 135), (65, 130),
             (78, 114), (79, 100), (86, 89)]),
    ('paper', [(125, 91), (145, 82), (150, 86), (147, 131), (139, 134), (135, 143), (127, 104), (123, 97)]),
    ('hand', [(133, 138), (140, 130), (148, 131), (152, 134), (152, 162), (147, 167), (143, 162), (139, 150), (134, 144)]),
]
# colour of the set pixels and of the clear ones
BOY_LOOK = {'back': ((2, 2, 3), (3, 6, 7)), 'shirt': ((2, 4, 7), (1, 2, 5)), 'neck': ((3, 1, 1), (6, 4, 3)), 'hair': ((2, 1, 0), (4, 2, 1)),
            'face': ((2, 1, 0), (7, 5, 3)), 'cap': ((7, 1, 0), (2, 0, 0)), 'paper': ((3, 3, 3), (7, 7, 6)), 'hand': ((3, 1, 0), (7, 5, 3))}
LIGHT = {'cap': (80, 119), 'face': (88, 122), 'neck': (94, 118), 'shirt': (64, 145), 'hand': (134, 152), 'paper': (124, 150)}


def boy_map(dx, dy):
    im = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(im)
    for i, (_, points) in enumerate(BOY):
        d.polygon([(x + dx, y + dy) for x, y in points], fill=i + 1)
    return im.load()


def dithered(g, x, y):
    """A pixel in a row of set and clear ones in turn, both ways."""
    v = g[y][x]
    n = [g[b][a] for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= a < W and 0 <= b < H]
    return sum(k != v for k in n) >= len(n) - (len(n) > 3) and sum(k != v for k in n) > 2


def boy(g, dx, dy, x, y, part):
    name = BOY[part - 1][0]
    on, off = BOY_LOOK[name]
    if name == 'paper' and dx:          # the loading screen has it the other way round
        return (7, 7, 6) if g[y][x] else (3, 3, 3)
    c = on if g[y][x] else off
    if name in ('shirt', 'cap', 'paper') and dithered(g, x, y):
        c = mix(off, on, .5)
    if name in LIGHT:
        a, b = LIGHT[name]
        t = (x - dx - a) / (b - a)          # 0 at the left
        lit = 1 - 2 * abs(t - .4)           # most a little left of the middle
        if name in ('face', 'neck', 'hand') and not g[y][x]:
            c = mix((5, 3, 2), (7, 6, 4), max(0, min(1, lit)))
            if name == 'face' and 8 < y - dy - 106 < 22 and (abs(x - dx - 95) < 5 or abs(x - dx - 114) < 4) and lit > .1:
                c = mix(c, (7, 4, 3), .5)
        elif name == 'cap' and g[y][x]:
            c = mix((4, 0, 0), (7, 2, 1), max(0, min(1, lit)))
        elif name == 'shirt':
            c = mix(c, (0, 1, 3), max(0, .5 - lit) * .8)
        elif name == 'paper' and not g[y][x]:
            c = mix((5, 5, 5), (7, 7, 6), max(0, min(1, 1.6 - 2 * t)))
    if name == 'back':
        c = mix(c, (1, 3, 6), (y - dy - 80) / 160) if not g[y][x] else c
    return c


# --- the loading screen

INK = [(0, 0, 0), (0, 1, 5), (6, 0, 0), (5, 0, 4), (0, 5, 0), (0, 5, 6), (6, 6, 0), (6, 6, 6)]
LIT = [(0, 0, 0), (1, 2, 7), (7, 1, 0), (7, 1, 5), (1, 6, 1), (1, 7, 7), (7, 7, 1), (7, 7, 7)]


def loading():
    m = mem[0x4000:0x5B00]
    g = [[m[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(W)] for y in range(H)]
    part, pal, out = boy_map(16, -16), Own(), []
    for y in range(H):
        row = []
        for x in range(W):
            a = m[6144 + (y >> 3) * 32 + (x >> 3)]
            t = LIT if a & 64 else INK
            on, off = t[a & 7], t[a >> 3 & 7]
            c = on if g[y][x] else off
            if part[x, y] and 80 <= x < 168 and 64 <= y < 152:
                c = boy(g, 16, -16, x, y, part[x, y])
            elif y < 40 and 48 <= x < 216:                      # the name
                if a & 7 == 2 or a >> 3 & 7 == 2:
                    c = c if c in ((7, 7, 7), (6, 6, 6)) else mix((7, 3, 0), (6, 0, 1), y / 40)
            elif x >= 184 and y >= 160 and (a & 7) != 4:        # the publisher
                c = c if not g[y][x] else mix((7, 7, 7), (1, 3, 7), (y - 160) / 32)
            elif dithered(g, x, y):
                c = mix(on, off, .5)
            elif c in (LIT[4], INK[4]):                         # grass
                c = mix((2, 6, 1), (0, 3, 0), ((3 * x + 5 * y) % 11 < 4) * .4 + y / 400)
            elif c in (LIT[7], INK[7]) and y > 63:              # the pavement and the papers
                c = mix((7, 7, 6), (4, 4, 5), (y - 64) / 200 + (x > 172) * .15)
            elif c in (LIT[1], INK[1]):
                c = mix((2, 3, 7), (0, 1, 4), (y % 40) / 40)
            elif c in (LIT[5], INK[5]):
                c = mix((2, 5, 7), (5, 7, 7), y / 64)
            elif c in (LIT[3], INK[3]):
                c = mix((7, 3, 6), (4, 1, 4), (y - 40) / 24)
            elif c in (LIT[0], INK[0]) and y > 63:              # the road
                c = (1, 1, 1)
            row.append(pal.get(c))
        out.append(row)
    save('loading/screen', out, pal)


# --- the title

def title():
    g = screen(0xD63C)
    part = boy_map(0, 0)
    # the ink of the picture, the headline that changes, and the ink of a letter for each of its rows
    pal = Own([(1, 1, 1), (7, 0, 0)] + [(1, 1, 1)] * 8)
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            page = (7, 7, 6)
            if (x * 7 + y * 13) % 61 == 0:
                page = (6, 6, 5)
            if part[x, y] and 64 <= x < 152 and 80 <= y < 168:
                row.append(pal.get(boy(g, 0, 0, x, y, part[x, y])))
            elif not g[y][x]:
                row.append(pal.get(page))
            elif 56 < y < 80 and 80 <= x < 152:
                row.append(1)
            elif y > 113 and (x < 60 and y < 156 or x > 163) and not (x > 200 and 127 < y < 146):
                row.append(pal.get((4, 4, 3)))          # small print
            elif y < 50 and 64 < x < 192:
                row.append(pal.get((1, 1, 4)))
            else:
                row.append(0)
        out.append(row)
    save('title/screen', out, pal)
    return g, out, pal


# --- the panel

def panel():
    d, _ = unpack(0x8000, 0x1B00)
    g = screen(0x8000, 0x1B00)
    fr, slot, label, black = R['frame'], R['slot'], R['label'], R['black'][0]
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            a = d[6144 + (y >> 3) * 32 + (x >> 3)]
            on, off = a & 7, a >> 3 & 7
            c = on if g[y][x] else off
            if c == 2:
                v = fr[2]
            elif c == 7:
                v = R['white'][2]
            elif c == 6:
                v = label[min(15, max(0, (y - 8) // 2 + 1))] if y < 44 else label[2]
            elif c == 4:
                v = slot[2 if y % 24 == 8 else 1]
            else:
                v = black
            row.append(v)
        out.append(row)
    # the place of each paper is a dark shape
    font = 0xED01
    for n in range(10):
        x0, y0 = (192 if n & 1 else 216), 160 - 24 * (n >> 1)
        for c, dx, dy in ((0x89, 8, 0), (0x8C, 16, 0), (0x8A, 0, 8), (0x8B, 8, 8)):
            b = bits(font + 8 * c, 1, 8, False)
            for y in range(8):
                for x in range(8):
                    if b[y][x]:
                        out[y0 + dy + y][x0 + dx + x] = slot[0]
    save('panel/screen', out)
    return g, out


def main():
    loading()
    data = b''
    for g, out in (title()[:2], panel()):
        data += bytes(v ^ (255 if g[y][x] else 0) for y, r in enumerate(out) for x, v in enumerate(r))
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    with open(os.path.join(ROOT, 'data/screens.bin'), 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    main()
