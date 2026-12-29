#!/usr/bin/env python3
"""The game on the Next beside the rules on this computer.

    next.py [CASE[:PASSES] ...]         the names of test/rules/rules.py

The program starts from NextZXOS in Pinesy and gets the keys and changes of the
case. Its state must be that of the rules on this computer in each pass, which
rules.py compares with the original. It also gives the time beside the
original's, and the frames without a new picture.

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder
for the copies of the SD card. BOY_BUILD is `release` or `debug`."""
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules                                                                # noqa: E402

HARNESS = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
IMAGES = os.environ.get('PINESY_HARNESS_IMAGES') or sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
OUT = os.path.join(ROOT, 'build', 'test', 'next')
BUILD = os.path.join(ROOT, 'build', os.environ.get('BOY_BUILD', 'release'))
SIZE = rules.STATE + 8


def run(name, keys, pokes=(), seconds=120, more='', **env):
    """One run. Returns the folder that it wrote in, the log, and how it ended."""
    os.makedirs(OUT, exist_ok=True)
    base = os.path.join(OUT, name)
    with open(base + '.keys', 'wb') as f:
        f.write(keys)
    with open(base + '.scn', 'w') as f:
        f.write('put %s/Paperboy.nex /boy/Paperboy.nex\nput %s/original/PAPERBOY.TAP /boy/PAPERBOY.TAP\n'
                'autostart .cd "/boy"\nautostart .nexload Paperboy.nex\nno-network\nmame -nothrottle\nseconds %d\n'
                'timeout 900\n%s' % (BUILD, ROOT, seconds, more))
    e = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
             BOY_MAP=os.path.join(BUILD, 'tmp', 'Paperboy.map'), BOY_LOG=base + '.log', BOY_KEYS=base + '.keys',
             BOY_POKES=' '.join('%d:%s=%d' % p for p in pokes), **env)
    r = subprocess.run([sys.executable, os.path.join(HARNESS, 'run.py'), base + '.scn'], env=e, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    folder = os.path.realpath(os.path.join(OUT, name, 'latest'))
    log = open(os.path.join(folder, 'mame.log'), errors='replace').read()
    end = [x[9:] for x in log.splitlines() if x.startswith('harness: END')]
    image = os.path.join(folder, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    return folder, base + '.log', end[0] if end else 'no end: ' + r.stdout[-300:]


def compare(arg):
    name, n = (arg.split(':') + [''])[:2]
    keys, pokes = rules.CASES[name]
    keys = keys[:int(n or 600)]
    pokes = [p for p in pokes if p[0] < len(keys)]
    ours, _ = rules.host(name + '.next', keys, pokes)
    folder, log, end = run(name, keys, pokes, 60 + len(keys) // 5, BOY_FRAMES=os.path.join(OUT, name + '.frames'))
    data = open(log, 'rb').read()
    got = len(data) // SIZE
    for i in range(min(got, len(ours) // rules.RECORD)):
        a, b = data[i * SIZE:i * SIZE + rules.STATE], ours[i * rules.RECORD:i * rules.RECORD + rules.STATE]
        if a != b:
            return False, '%s: DIFFERENT at pass %d: here %s' % (name, i, rules.show(a, b))
    if got < min(len(keys), len(ours) // rules.RECORD):
        return False, '%s: only %d passes of %d; %s' % (name, got, len(keys), end)
    t = [struct.unpack_from('<d', data, i * SIZE + rules.STATE)[0] for i in range(got)]
    text = '%s: %d passes are the same, in %.2f s' % (name, got, t[-1] - t[0])
    times = os.path.join(rules.OUT, name + '.times')
    if os.path.exists(times):
        o = [int(x) for x in open(times)][1:got]
        text += ', the original in %.2f s' % (sum(o) / 3.5e6)
    return True, '%s; %s' % (text, end)


if __name__ == '__main__':
    rules.build()
    good = True
    names = sys.argv[1:] or ['still', 'wander2', 'course1', 'finish1:1100', 'late']
    with ThreadPoolExecutor(2) as pool:
        for ok, text in pool.map(compare, names):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
