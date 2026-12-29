#!/usr/bin/env python3
"""The frame rate at 50 and 60 Hz, in a case with all that can be there."""
import sys

from next import rules, run

good = True
for hz in ({}, {'BOY_60': '1'}):
    keys, pokes = rules.CASES['late']
    _, _, end = run('frames' + ('60' if hz else '50'), keys[:400], [p for p in pokes if p[0] < 400], 120, **hz)
    print(end)
    w = end.split()
    good &= 'missed' in w and int(w[w.index('missed') + 1]) * 50 < int(w[w.index('shown') + 1])
sys.exit(not good)
