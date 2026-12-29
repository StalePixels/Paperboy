"""The original's memory as the running game has it, from the tape file."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TAPE = os.path.join(ROOT, 'original', 'PAPERBOY.TAP')

# (offset in the file, length, address)
BLOCKS = [(1809, 0xFDE8 - 0x4000, 0x4000), (50429, 0x10000 - 0xFDE8, 0xFDE8)]

with open(TAPE, 'rb') as f:
    tape = f.read()

mem = bytearray(65536)
for offset, length, address in BLOCKS:
    mem[address:address + length] = tape[offset:offset + length]


def pieces(address, length):
    """The places in the file of `length` bytes at `address`."""
    out = []
    while length:
        for offset, size, first in BLOCKS:
            if first <= address < first + size:
                n = min(length, first + size - address)
                out.append([offset + address - first, n])
                address += n
                length -= n
                break
        else:
            raise ValueError('0x%04X is not in the file' % address)
    return out


def word(a):
    return mem[a] | mem[a + 1] << 8


def unpack(address, n):
    """A packed screen: after each 0 comes how many more there are. Returns it, and its size in the file."""
    out, a = bytearray(), address
    while len(out) < n:
        v = mem[a]
        a += 1
        out.append(v)
        if not v and len(out) < n:
            out += bytes(min(mem[a], n - len(out)))
            a += 1
    return bytes(out), a - address
