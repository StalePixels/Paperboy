#!/usr/bin/env python3
"""What goes to sprite memory on the Next: the rider in each picture, with his
patterns and his place, and that each pattern is the picture in art/. Needs
Pillow, art/ (tools/art/all.sh) and what next.py needs."""
import os
import sys

from PIL import Image

from next import OUT, ROOT, rules, run

CLEAR = 0xE3


def art(name, x, y):
    im = Image.open(os.path.join(ROOT, 'art', name + '.png'))
    px = im.load()
    out = []
    for b in range(y, y + 16):
        for a in range(x, x + 16):
            v = px[a, b] if a < im.width and b < im.height else CLEAR
            out.append(3 if v == CLEAR else v & 15)
    return bytes(p << 4 | q for p, q in zip(out[::2], out[1::2]))


def main():
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'art'))
    from sprites import NAMES
    keys, pokes = rules.CASES['late']
    name = os.path.join(OUT, 'sprites.txt')
    _, _, end = run('sprites', keys[:300], [p for p in pokes if p[0] < 300], 110, BOY_SPRITES=name)
    patterns, frames = {}, []
    for line in open(name):
        w = line.split()
        if w[0] == 'P':
            slot = int(w[1])
            data = bytes(map(int, w[2].split(',')))
            for i in range(0, len(data), 128):
                patterns[((slot & 63) << 1 | slot >> 7) + i // 128] = data[i:i + 128]
        else:
            frames.append((int(w[1]), list(map(int, w[2].split(',')))))
    known = {}
    for n in NAMES:
        if n:
            for k in range(4):
                known.setdefault(art(n, 16 * (k & 1), 16 * (k >> 1)), (n, k))
    empty = bytes([0x33] * 128)
    strange = [p for p, d in patterns.items() if d not in known and d != empty and p < 120]
    papers = {art('paper/turn%d' % k, 0, 0) for k in range(4)}
    strange = [p for p in strange if patterns[p] not in papers]
    seen, most, wrong = set(), 0, 0
    for _, b in frames:
        shown = [b[i:i + 5] for i in range(0, len(b) - 4, 5) if b[i + 3] & 0x80]
        most = max(most, len(shown))
        for x, y, c, d, e in shown:
            p = (d & 63) << 1 | e >> 6 & 1
            who = known.get(patterns.get(p, b''))
            if who:
                seen.add(who[0])
            elif patterns.get(p) not in papers:
                wrong += 1
    print('%d patterns, %d unknown; %d lists, at most %d sprites, %d with an unknown pattern; seen: %s; %s' % (
        len(patterns), len(strange), len(frames), most, wrong, ', '.join(sorted(seen)), end))
    return not strange and not wrong and len(frames) > 100


if __name__ == '__main__':
    sys.exit(not main())
