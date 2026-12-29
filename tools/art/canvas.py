"""Pictures as grids of palette indexes, for the art programs: grid[y][x], from
the top. The original's pixels come from original/ through tools/map."""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.path.insert(0, HERE)
from orig import mem, unpack                                                # noqa: E402
from palette import CLEAR, STREET                                           # noqa: E402,F401


def bits(address, bytes_, h, bottom_up=True):
    g = [[mem[address + bytes_ * y + x // 8] >> (7 - x % 8) & 1 for x in range(8 * bytes_)] for y in range(h)]
    return g[::-1] if bottom_up else g


def sprite(n):
    """(pixels, mask) of a picture of 24 x 24. Mask 1: what is behind shows."""
    a = 0x6850 + 144 * n
    return bits(a, 3, 24), bits(a + 72, 3, 24)


def screen(address, size=0x1800):
    d, _ = unpack(address, size)
    return [[d[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(256)]
            for y in range(192)]


def save(id, g, palette=STREET):
    path = os.path.join(ROOT, 'art', id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(g[0]), len(g)))
    im.putpalette(palette.flat())
    im.putdata([v for r in g for v in r])
    im.save(path)


def parts(g, value, corners=False):
    """The sets of points with this value that join. Largest first."""
    h, w = len(g), len(g[0])
    left = {(x, y) for y in range(h) for x in range(w) if g[y][x] == value}
    near = [(1, 0), (-1, 0), (0, 1), (0, -1)] + ([(1, 1), (-1, -1), (1, -1), (-1, 1)] if corners else [])
    out = []
    while left:
        todo = [left.pop()]
        one = set(todo)
        while todo:
            x, y = todo.pop()
            for dx, dy in near:
                p = (x + dx, y + dy)
                if p in left:
                    left.remove(p)
                    one.add(p)
                    todo.append(p)
        out.append(one)
    return sorted(out, key=len, reverse=True)
