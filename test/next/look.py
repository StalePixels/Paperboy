#!/usr/bin/env python3
"""Saves pictures of a case: look.py CASE PLACE [PLACE ...], for questions about
the look. A place is a pass, `120+0.5` with seconds, or title, ticker, crash,
results, scores, wait (the picture in the border)."""
import glob
import os
import sys

from PIL import Image

from next import OUT, rules, run

name, places = sys.argv[1], sys.argv[2:]
keys, pokes = rules.CASES[name]
last = max([int(p.split('+')[0]) for p in places if p[0].isdigit()] or [0])
if not {'results', 'scores', 'wait'} & {p.split('+')[0] for p in places}:
    keys = keys[:last + 12]
folder, _, end = run('look_' + name, keys, [p for p in pokes if p[0] < len(keys)], 60 + len(keys) // 4,
                     BOY_SNAPS=' '.join(places), **{k: os.environ[k] for k in ('BOY_60', 'BOY_HOLD') if k in os.environ})
files = sorted(glob.glob(os.path.join(folder, 'snap', '**', '*.png'), recursive=True))
print(end)
for f in files:
    im = Image.open(f).convert('RGB')
    im.resize((im.width, im.height * 2), 0).save(f[:-4] + '-tall.png')
    print(f[:-4] + '-tall.png')
