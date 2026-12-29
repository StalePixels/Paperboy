#!/usr/bin/env python3
"""Paints the sprites and the marks. A picture has a colour for its set pixels
and one for its clear ones, and boxes with other colours. Each uses one group of
16 colours of the palette. It also writes src/view/colours.c."""
import os

from canvas import CLEAR, ROOT, bits, save, sprite
from palette import GROUPS, R, S, STREET

NAMES = ['rider/right', 'rider/straight', 'rider/left', 'rider/right2', 'rider/straight2', 'rider/left2', 'rider/fallen',
         'things/skater', 'things/skater_down', 'things/kart', 'things/kart_down', 'things/man1', 'things/man2',
         'things/man_down', 'things/tyre1', 'things/tyre2', 'things/tyre3', 'things/biker1', 'things/biker2',
         'things/biker_down', None, None, None, 'things/mower1', 'things/mower2', 'things/car_back', 'things/car_nose',
         'things/front_car', 'things/front_roof', 'things/cat1', 'things/cat2', 'things/papers', 'things/bomb',
         'things/boom', 'marks/coin', 'marks/zap', 'marks/star', 'marks/ouch', 'marks/splosh']

LEAN = [(0, 0, 23, 23, 'yellow'), (11, 0, 16, 3, 'red'), (5, 4, 15, 10, 'blue'), (16, 4, 21, 7, 'white'),
        (10, 10, 16, 15, 'skin'), (8, 11, 10, 18, 'yellow'), (0, 14, 8, 23, 'light'), (17, 8, 23, 17, 'light')]
UP = [(0, 0, 23, 23, 'yellow'), (6, 0, 14, 3, 'red'), (5, 4, 12, 10, 'blue'), (12, 3, 16, 5, 'white'), (13, 6, 20, 12, 'light'),
      (5, 11, 12, 13, 'skin'), (3, 16, 11, 23, 'light')]
SIDE = [(0, 0, 23, 23, 'skin'), (11, 0, 16, 3, 'red'), (8, 4, 18, 11, 'blue'), (12, 4, 15, 5, 'white'), (12, 12, 16, 15, 'yellow'),
        (12, 16, 15, 23, 'light')]
KART = [(0, 0, 23, 23, 'green'), (0, 16, 4, 23, 'light'), (16, 14, 23, 23, 'light')]
MAN = [(0, 0, 23, 23, 'blue'), (15, 0, 23, 6, 'white'), (0, 0, 6, 7, 'white')]
BIKER = [(0, 0, 23, 23, 'silver'), (8, 0, 17, 3, 'red'), (5, 4, 19, 11, 'blue'), (6, 20, 19, 23, 'hair'), (12, 12, 13, 23, 'light')]
MOWER = [(0, 0, 23, 23, 'red'), (0, 0, 9, 13, 'silver'), (4, 13, 13, 16, 'orange'), (1, 20, 14, 23, 'light')]


class Changed:
    """A file that is written only when its text is new, so that make has nothing to do."""
    def __init__(self, path):
        self.path, self.text = os.path.join(ROOT, path), ''

    def __enter__(self):
        return self

    def write(self, text):
        self.text += text

    def __exit__(self, *error):
        if not error[0] and not (os.path.exists(self.path) and open(self.path).read() == self.text):
            with open(self.path, 'w') as f:
                f.write(self.text)


def moved(boxes, dx, dy=0):
    return boxes[:1] + [(a + dx, b + dy, c + dx, d + dy, m) for a, b, c, d, m in boxes[1:]]


# number: group, colour of the clear pixels, boxes for the set ones, boxes for the clear ones
LOOK = {
    0: ('people', 'black', LEAN), 3: ('people', 'black', LEAN), 1: ('people', 'black', UP),
    4: ('people', 'black', moved(UP, 1)), 2: ('people', 'black', SIDE), 5: ('people', 'black', SIDE),
    6: ('people', 'black', [(0, 0, 23, 23, 'yellow'), (9, 0, 18, 7, 'red'), (9, 3, 20, 7, 'blue'), (8, 8, 16, 11, 'skin'),
                            (0, 15, 8, 23, 'light'), (17, 10, 23, 19, 'light')]),
    7: ('people', 'black', [(0, 0, 23, 23, 'yellow'), (3, 0, 9, 3, 'red'), (0, 9, 3, 12, 'skin'), (4, 11, 12, 18, 'blue'),
                            (3, 19, 12, 23, 'red')]),
    8: ('people', 'black', [(0, 0, 23, 23, 'yellow'), (0, 0, 15, 6, 'red'), (4, 7, 8, 9, 'skin'), (3, 15, 14, 23, 'blue')]),
    9: ('people', 'black', KART + [(0, 0, 4, 3, 'red'), (3, 0, 4, 15, 'silver'), (0, 0, 2, 3, 'red'), (5, 5, 11, 11, 'yellow')]),
    10: ('people', 'black', KART + [(0, 3, 4, 15, 'silver'), (0, 5, 2, 11, 'red'), (5, 6, 15, 12, 'yellow')]),
    11: ('people', 'black', MAN + [(6, 0, 14, 3, 'hair'), (8, 3, 12, 6, 'skin'), (10, 8, 11, 14, 'white'), (4, 12, 7, 15, 'skin'),
                                   (7, 16, 17, 20, 'grey'), (5, 21, 15, 23, 'hair')]),
    12: ('people', 'black', MAN + [(7, 0, 15, 3, 'hair'), (11, 3, 15, 6, 'skin'), (13, 8, 14, 14, 'white'), (4, 12, 7, 15, 'skin'),
                                   (20, 12, 23, 14, 'skin'), (9, 16, 17, 20, 'grey'), (8, 21, 17, 23, 'hair')]),
    13: ('people', 'black', [(0, 0, 23, 23, 'blue'), (13, 0, 22, 3, 'hair'), (16, 3, 21, 6, 'skin'), (5, 5, 8, 7, 'skin'),
                             (21, 11, 23, 14, 'skin'), (0, 12, 9, 20, 'grey'), (5, 19, 13, 23, 'grey')]),
    14: ('things', 'black', [(0, 0, 23, 23, 'grey')]), 15: ('things', 'black', [(0, 0, 23, 23, 'grey')]),
    16: ('things', 'black', [(0, 0, 23, 23, 'grey')]),
    17: ('people', 'black', BIKER), 18: ('people', 'black', BIKER),
    19: ('people', 'black', [(0, 0, 23, 23, 'blue'), (14, 0, 23, 4, 'red'), (17, 5, 21, 7, 'skin'), (0, 12, 11, 23, 'silver')]),
    23: ('things', 'black', MOWER), 24: ('things', 'black', MOWER),
    25: ('things', 'black', [(0, 0, 23, 23, 'red'), (3, 13, 11, 23, 'silver'), (12, 3, 17, 7, 'yellow'), (18, 3, 23, 9, 'glass')]),
    26: ('things', 'black', [(0, 0, 23, 23, 'red'), (9, 14, 16, 23, 'silver'), (18, 11, 23, 15, 'yellow')]),
    27: ('things', 'black', [(0, 0, 23, 23, 'yellow'), (12, 2, 18, 10, 'white')], [(9, 2, 23, 11, 'glass0'), (4, 10, 7, 12, 'orange'),
                                                                                 (19, 10, 22, 13, 'orange')]),
    28: ('things', 'black', [(0, 0, 23, 23, 'yellow'), (12, 8, 14, 11, 'white')], [(1, 8, 11, 11, 'glass0'), (2, 14, 9, 23, 'glass0')]),
    29: ('things', 'black', [(0, 0, 23, 23, 'orange'), (16, 9, 22, 11, 'white')]),
    30: ('things', 'black', [(0, 0, 23, 23, 'orange'), (16, 7, 22, 10, 'white')]),
    31: ('things', 'black', [(0, 0, 23, 23, 'white')], [(3, 4, 20, 18, 'brown')]),
    32: ('things', 'black', [(0, 0, 23, 23, 'grey'), (9, 6, 17, 10, 'yellow')]),
    33: ('marks', 'red', [(0, 0, 23, 23, 'yellow')]),
    34: ('marks', 'black', [(0, 0, 23, 23, 'yellow')], [(5, 7, 18, 15, 'red0')]),
    35: ('marks', 'orange', [(0, 0, 23, 23, 'yellow'), (4, 5, 19, 14, 'white')], [(4, 4, 20, 15, 'blue')]),
    36: ('marks', 'black', [(0, 0, 23, 23, 'yellow')], [(5, 7, 16, 13, 'red')]),
    37: ('marks', 'orange', [(0, 0, 23, 23, 'yellow'), (5, 6, 19, 15, 'white')], [(4, 5, 20, 15, 'red')]),
    38: ('marks', 'blue', [(0, 0, 23, 23, 'cyan'), (2, 5, 21, 11, 'white')]),
}
# the darker colour of a thing, at its right and its lower edge
DARK = {'red': 'red0', 'blue': 'blue0', 'yellow': 'yellow0', 'skin': 'skin0', 'glass': 'glass0', 'brown': 'brown0',
        'silver': 'grey', 'light': 'silver', 'grey': 'tyre', 'orange': 'brown'}


def box_colour(boxes, x, y, colour):
    for a, b, c, d, m in boxes:
        if a <= x <= c and b <= y <= d:
            colour = m
    return colour


def paint(n):
    group, clear, light = LOOK[n][:3]
    dark = LOOK[n][3] if len(LOOK[n]) > 3 else []
    g, mask = sprite(n)
    out = []
    for y in range(24):
        row = []
        for x in range(24):
            if not g[y][x]:
                row.append(CLEAR if mask[y][x] else S[group][box_colour(dark, x, y, clear)])
                continue
            c = box_colour(light, x, y, 'white')
            low = y == 23 or not g[y + 1][x]
            right = x == 23 or not g[y][x + 1]
            left = x == 0 or not g[y][x - 1]
            if group != 'marks' and low and right and not left and DARK.get(c) in S[group]:
                c = DARK[c]
            row.append(S[group][c])
        out.append(row)
    return group, out


def main():
    groups = [0] * 39
    for n, id in enumerate(NAMES):
        if id:
            group, g = paint(n)
            groups[n] = GROUPS[group][0] >> 4
            save(id, g)
    for k in range(4):                  # the paper in its turns
        a = 0xE9B2 + 16 * k
        g, mask = bits(a, 1, 8), bits(a + 8, 1, 8)
        p = S['people']
        save('paper/turn%d' % k, [[CLEAR if mask[y][x] and not g[y][x] else p['white'] if g[y][x] else p['tyre']
                                   for x in range(8)] for y in range(8)])
    cycle = ['700', '740', '770', '070', '077', '017', '707', '000']
    word = lambda t: (int(t[0]) << 5 | int(t[1]) << 2 | int(t[2]) >> 1) | (int(t[2]) & 1) << 8
    with Changed('src/view/colours.c') as f:
        f.write('/* Written by tools/art/sprites.py. */\n#include <stdint.h>\n#include "view/view.h"\n\n'
                '/* The group of the sprite palette for each picture of 24 x 24. */\n'
                'const uint8_t sprite_group[39] = {\n    %s\n};\n\n'
                '/* The headline of the title. Red, green and the high bits of blue, then its low bit. */\n'
                'const uint16_t title_cycle[8] = { %s };\n\n'
                '/* The other houses: the palette index for each of the first %d. */\n'
                'const uint8_t schemes[3][SCHEMES] = {\n%s\n};\n'
                % (', '.join(map(str, groups)), ', '.join('0x%03X' % word(t) for t in cycle), 12,
                   ',\n'.join('    { ' + ', '.join(str(12 * s + i) for i in range(12)) + ' }' for s in (1, 2, 3))))
    ramps = [('RAMP_LABEL', 'label', 0), ('RAMP_DIGIT', 'digit', 0), ('RAMP_LIFE', 'life', 0), ('RAMP_PAPER', 'paper', 0),
             ('RAMP_TICKER', 'ticker', 0), ('RAMP_TEXT', 'text', 0), ('COLOUR_BLACK', 'black', 0), ('COLOUR_WHITE', 'white', 2),
             ('COLOUR_GRASS', 'grass', 1), ('COLOUR_GRASS2', 'grass', 3), ('COLOUR_ROAD', 'road', 1), ('COLOUR_KERB', 'walk', 2),
             ('COLOUR_NIGHT', 'night', 0), ('COLOUR_BOX', 'night', 1), ('COLOUR_FRAME', 'walk', 2), ('COLOUR_ROOF_LIT', 'red', 1),
             ('COLOUR_ROOF_DARK', 'road', 2), ('COLOUR_HOUSE_LIT', 'side', 3), ('COLOUR_HOUSE_DARK', 'road', 0)]
    with Changed('src/view/ramps.h') as f:
        f.write('/* Written by tools/art/sprites.py: the palette indexes that the program uses. */\n#ifndef RAMPS_H\n#define RAMPS_H\n\n')
        for name, ramp, step in ramps:
            f.write('#define %-18s 0x%02X\n' % (name, R[ramp][step]))
        f.write('\n/* The first indexes are the colours of a house. */\n#define SCHEMES            12\n'
                '\n/* The title has its own palette. */\n#define TITLE_INK          2\n#define TITLE_CYCLE        1\n'
                '\n/* The picture in the border: a group whose colours 8 to 15 are those of the ZX Spectrum. */\n'
                '#define LOGO_GROUP         2\n#define LOGO_FIRST         8\n\n#endif\n')
    used = set(range(256)) - STREET.used
    print('free indexes:', len(used))


if __name__ == '__main__':
    main()
