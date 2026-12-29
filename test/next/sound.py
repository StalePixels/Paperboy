#!/usr/bin/env python3
"""Each change of the speaker on the Next beside the original's.

The changes are compared one by one, in their order. Their number must be the
same. A time between two changes is right when it is within 3% or 40 us, which
is a DMA copy of the picture. In the noise of a throw the original has changes
19 us apart, which is too fast for the interrupt. There the sum counts. Silences
are left out: the original works in them, and here the picture goes on."""
import os
import sys

from next import OUT, rules, run

KEYS = rules.CASES['wander2'][0][:140]
POKES = [p for p in rules.CASES['wander2'][1] if p[0] < 140]
SILENCE = .008


def original():
    from original import PASS, Original
    o = Original()
    o.tracer.speaker = []
    for i, k in enumerate(KEYS):
        o.tracer.key = k
        o.to(PASS)
        for t, v, x in POKES:
            if t == i + 1:
                o.poke(v, x)
        o.step()
    events, level = [], 0
    for t, v in o.tracer.speaker:
        if v != level:
            level = v
            events.append(t / 3.5e6)
    return events


def main():
    name = os.path.join(OUT, 'sound.txt')
    end = run('sound', KEYS, POKES, 90, BOY_SOUND=name)[2]
    here = [float(line.split()[1]) for line in open(name)]
    there = original()
    print('%d changes here, %d in the original; %s' % (len(here), len(there), end))
    pairs = [(b - a, d - c) for a, b, c, d in zip(here, here[1:], there, there[1:]) if d - c < SILENCE and b - a < SILENCE]
    slow = [(a, b) for a, b in pairs if b > 100e-6]
    fast = [(a, b) for a, b in pairs if b <= 100e-6]
    right = sum(abs(a - b) < max(40e-6, .03 * b) for a, b in slow)
    whole = [100 * (sum(a for a, _ in p) / sum(b for _, b in p) - 1) for p in (slow, fast)]
    print('%d times above 100 us: %.1f%% are right, the sum differs by %.2f%%' % (len(slow), 100 * right / len(slow), whole[0]))
    print('%d shorter ones: the sum differs by %.2f%%' % (len(fast), whole[1]))
    return len(here) == len(there) and right > .98 * len(slow) and abs(whole[0]) < 1 and abs(whole[1]) < 15


if __name__ == '__main__':
    sys.exit(not main())
