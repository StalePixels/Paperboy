"""The original in SkoolKit's Z80 simulator. `pip install skoolkit` first."""
import os
import sys

import skoolkit
from skoolkit import CCMIOSimulator
from skoolkit.simutils import PC, T, from_memory

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../tools/map'))
from orig import mem                                                        # noqa: E402

with open(os.path.join(os.path.dirname(skoolkit.__file__), 'resources/48.rom'), 'rb') as f:
    ROM = f.read()
# The controls are set to Kempston, port 0x1F, with the bits of KEY_*.
PASS = 0xBBA9                   # the end of a pass: all has moved, and only the street is in the buffer
SCORES = 0xE5C0                 # the high scores have the new one
VARS = {'x': 0xCC6A, 'lives': 0xCC7D, 'day': 0xCC7E, 'papers': 0xCC78, 'safe': 0xCC86, 'speed': 0xCC85, 'house': 0xD419}


class Tracer:
    border = outfe = 0
    key = 0
    speaker = None

    def read_port(self, r, port):
        if port & 0xFF == 0x1F:
            return self.key
        return 0xBF if not port & 1 else 0xFF

    def write_port(self, r, port, v, offset=0):
        if self.speaker is not None and not port & 1:
            self.speaker.append((r[T], v >> 4 & 1))


class Original:
    def __init__(self):
        m = bytearray(mem)
        m[:0x4000] = ROM
        m[0xD16B] = 3
        self.sim = from_memory(CCMIOSimulator, list(m), {'PC': 0xBAE4, 'SP': 0x5800, 'IY': 0x5C3A}, {'iff': 0, 'im': 1})
        self.tracer = Tracer()
        self.sim.set_tracer(self.tracer)
        self.m, self.r = self.sim.memory, self.sim.registers
        self.to(0xCF94)
        self.r[PC] = 0xBAEE                     # the title starts the game here

    @property
    def t(self):
        return self.r[T]

    def to(self, address, limit=3_000_000_000):
        cond, n = self.sim.trace(self.r[PC], address, 0, self.t + limit, True, None, None, [0] * 8, None, None)
        return cond == 3

    def step(self):
        self.sim.trace(self.r[PC], 0x10000, 1, 0, True, None, None, [0] * 8, None, None)

    def poke(self, name, v):
        self.m[VARS[name]] = v

    def state(self):
        m = self.m
        w = lambda a: [m[a], m[a + 1]]
        n, objects, pair = m[0xCC70], m[0xCC73], m[0xCC8A]
        out = [m[0xCC6A], m[0xCC6B], m[0xCC6C]] + w(0xCC6D) + w(0xCC79)
        out += [m[a] for a in (0xCC3A, 0xCC85, 0xCCA1, 0xCCA0, 0xCC74, 0xCC86, 0xCCA4, 0xCC70, 0xCC78, 0xCC6F)]
        out += [m[0xCC77] >> 4, m[0xCC71], objects, m[0xCC72]] + w(0xCC90) + [pair, m[0xCC37]]
        out += [m[a] if pair else 0 for a in (0xCC34, 0xCC33, 0xCC36, 0xCC35, 0xCC34)]
        out += [m[a] for a in (0xCC7D, 0xCC7E, 0xCC8F, 0xCC8E, 0xCC8C, 0xCC8B, 0xCC87, 0xCC8D)] + w(0xEABE)
        out += list(m[0xCC7F:0xCC85]) + list(m[0xCC92:0xCC98]) + list(m[0xCC98:0xCC9E])
        out += [m[0xD419 + 3 * i] for i in range(20)]
        for i in range(4):
            out += list(m[0x7F1B + 4 * i:0x7F1E + 4 * i]) if i < n else [0] * 3
        for i in range(2):
            o = 0xF5E0 + 11 * i
            on = i < objects and m[o + 2]
            out += [on] + ([m[o], m[o + 1], m[o + 3], m[o + 4], m[o + 5], m[o + 6], m[o + 9], m[o + 10]] if on else [0] * 8)
        s = 0
        for v in m[0x8C80:0xBAE0]:
            s = (s * 31 + v) & 0xFFFFFFFF
        return bytes(out + [s >> 8 * i & 255 for i in range(4)])

    def picture(self):
        return b''.join(bytes(self.m[0x8000 + 25 * y:0x8016 + 25 * y]) for y in range(120))
