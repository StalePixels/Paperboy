#!/usr/bin/env python3
"""The rules beside the original, pass by pass, with the same keys.

    rules.py [CASE ...]     compares the state, the map and the street's picture
    rules.py --fit          finds the times of cost.h, after a run of all cases. Needs numpy"""
import os
import random
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import mem                                                        # noqa: E402

OUT = os.path.join(ROOT, 'build', 'test', 'rules')
HOST = os.path.join(OUT, 'host')
NAMES = ('x y dx sprite sprite_h pedal pedal_h jump speed speed_now fine crashed safe hit_tile paper_n papers_left '
         'throw_wait paper_turn papers_fly thing_n things_on plan plan_h pair strips x1 y1 x2 y2 x1_ lives day '
         'houses_gone training on_course course_wait course_edge day_over map map_h').split()
NAMES += ['%s%d' % (n, i) for n in ('score', 'bonus', 'timer') for i in range(6)] + ['house%d' % i for i in range(20)]
NAMES += ['paper%d.%s' % (i, n) for i in range(4) for n in ('x', 'y', 'speed')]
NAMES += ['thing%d.%s' % (i, n) for i in range(2) for n in ('on', 'script', 'script_h', 'x', 'y', 'sprite', 'sprite_h',
                                                            'mode', 'left')]
NAMES += ['map_sum%d' % i for i in range(4)]
STATE = len(NAMES)
PICTURE = 120 * 22
N_COUNT = 18
RECORD = STATE + PICTURE + 4 * N_COUNT
RIGHT, LEFT, DOWN, UP, FIRE = 1, 2, 4, 8, 16


def wander(seed, n, fire=0.5, up=0.4):
    """Keys that somebody could press: each for some passes."""
    r, out = random.Random(seed), bytearray()
    while len(out) < n:
        k = r.choice((0, 0, LEFT, LEFT, RIGHT, 0)) | (UP if r.random() < up else 0)
        if not k and r.random() < 0.3:
            k = DOWN
        if r.random() < fire:
            k |= FIRE
        out += bytes([k]) * r.randint(2, 25)
    return bytes(out[:n])


def often(name, v, n, step=10):
    return [(t, name, v) for t in range(step, n, step)]


def on_course(seed, day, n):
    """The street and the course with no crash, for n passes."""
    return wander(seed, n, 0.9, 0.5), [(1, 'day', day)] + often('safe', 5, n, 7) + often('papers', 10, n, 40)


def finish(seed, day, end, lives):
    """The same as far as the end of the course, which comes at pass `end`, and into the next day."""
    r = random.Random(seed)
    keys = bytearray()
    while len(keys) < end + 200:
        keys += bytes([r.choice((0, 1, 2, 1, 2)) | r.choice((8, 8, 8, 0)) | r.choice((0, 16))]) * r.randint(2, 14)
    return bytes(keys), [(1, 'day', day), (3, 'lives', lives), (400, 'house', 0xE1), (end - 4, 'safe', 1)] + [
        (t, 'safe', 5) for t in range(10, end - 4, 7)] + often('papers', 10, end, 40)


# name: (keys, [(pass, variable, value)])
CASES = {
    'course1': on_course(11, 1, 1200),
    'course2': on_course(12, 3, 900),
    'course3': on_course(13, 5, 1300),
    'course4': on_course(14, 2, 1300),
    'finish1': finish(3, 1, 965, 3),
    'finish2': finish(5, 3, 965, 4),
    'finish3': finish(21, 1, 986, 2),
    'finish4': finish(22, 2, 965, 1),
    'still': (bytes(1500), []),
    'fast': (bytes([UP | FIRE]) * 1500, often('lives', 5, 1500)),
    'wander1': (wander(1, 3000), []),
    'wander2': (wander(2, 6000), often('lives', 5, 6000)),
    'safe1': (wander(3, 9000, 0.8), often('safe', 5, 9000, 20) + often('papers', 10, 9000, 50)),
    'safe2': (wander(4, 9000, 0.9, 0.7), often('safe', 5, 9000, 20) + often('papers', 10, 9000, 50)),
    'late': (wander(5, 9000, 0.9), [(1, 'day', 4)] + often('safe', 5, 9000, 15) + often('papers', 10, 9000, 40)),
    'last': (wander(6, 9000, 0.9), [(1, 'day', 6)] + often('safe', 5, 9000, 15) + often('papers', 10, 9000, 40)),
    'left': (bytes(LEFT | FIRE if i % 40 < 6 else FIRE for i in range(6000)), often('lives', 5, 6000) + often('papers', 10, 6000)),
    'right': (bytes(RIGHT | FIRE if i % 40 < 9 else FIRE | UP for i in range(6000)), often('lives', 5, 6000)
              + often('papers', 10, 6000)),
}


def build():
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, 'memory.bin'), 'wb') as f:
        f.write(mem)
    src = [os.path.join(ROOT, 'src', 'rules', n + '.c') for n in ('state', 'rules', 'houses', 'flow')]
    subprocess.check_call(['cc', '-O1', '-Wall', '-Wextra', '-DHOST', '-I', os.path.join(ROOT, 'src'), '-o', HOST,
                           os.path.join(HERE, 'host.c')] + src)


def host(name, keys, pokes):
    base = os.path.join(OUT, name)
    with open(base + '.keys', 'wb') as f:
        f.write(keys)
    said = subprocess.check_output([HOST, os.path.join(OUT, 'memory.bin'), base + '.keys', base + '.out']
                                   + ['%d:%s=%d' % p for p in pokes], text=True)
    with open(base + '.out', 'rb') as f:
        return f.read(), said


def show(theirs, ours):
    return ', '.join(['%s %d, ours %d' % (n, a, b) for n, a, b in zip(NAMES, theirs, ours) if a != b][:12])


def compare(name):
    from original import PASS, SCORES, Original
    keys, pokes = CASES[name]
    ours, said = host(name, keys, pokes)
    if said:
        return False, '%s: %s' % (name, said.splitlines()[0])
    o = Original()
    times, last, days, lives = [], 0, set(), set()
    n = len(ours) // RECORD
    for i in range(n):
        o.tracer.key = keys[i]
        if not o.to(PASS):
            return False, '%s: the original does not come to the end of pass %d' % (name, i)
        a, b = o.state(), ours[i * RECORD:i * RECORD + STATE]
        if a != b:
            return False, '%s: DIFFERENT at pass %d: %s' % (name, i, show(a, b))
        a, b = o.picture(), ours[i * RECORD + STATE:i * RECORD + STATE + PICTURE]
        if a != b:
            k = [j for j in range(PICTURE) if a[j] != b[j]]
            return False, '%s: another picture at pass %d: %d bytes, first line %d column %d' % (
                name, i, len(k), k[0] // 22, k[0] % 22)
        times.append(o.t - last)
        last = o.t
        days.add(o.m[0xCC7E])
        lives.add(o.m[0xCC7D])
        for t, v, x in pokes:
            if t == i + 1:
                o.poke(v, x)
        o.step()
    end = ''
    if ours[n * RECORD:n * RECORD + 6] == b'SCORES':
        o.tracer.key = keys[n] if n < len(keys) else 0
        if not o.to(SCORES):
            return False, name + ': the original does not end'
        if bytes(o.m[0xE668:0xE6C2]) != ours[n * RECORD + 7:]:
            return False, name + ': other high scores'
        end = ', and the high scores, place %d' % ours[n * RECORD + 6]
    with open(os.path.join(OUT, name + '.times'), 'w') as f:
        f.write('\n'.join(map(str, times)))
    return True, '%s: %d passes are the same%s; days %s, lives %s' % (name, n, end, sorted(days), sorted(lives))


def fit():
    import numpy as np
    names = 'PASS MOVE1 MOVE2 MOVE4 STRIP PAPER PAPER_SHIFT THING SLOT SHIFT PAIR DIGITS STAMP OVERLAY LOOK'.split()
    rows, times = [], []
    for case in CASES:
        with open(os.path.join(OUT, case + '.out'), 'rb') as f:
            data = f.read()
        with open(os.path.join(OUT, case + '.times')) as f:
            t = [int(v) for v in f]
        for i in range(2, len(t) - 1):
            c = np.frombuffer(data[(i + 1) * RECORD - 4 * N_COUNT:(i + 1) * RECORD], '<u4')
            # a sound has a time of its own, and so has a new day
            if c[0] == 1 and not c[len(names):].any() and t[i] < 450000:
                rows.append(c[:len(names)])
                times.append(t[i])
    a, b = np.array(rows, float), np.array(times, float)
    a[:, 1] = 0                     # part of PASS
    x = np.linalg.lstsq(a, b, rcond=None)[0]
    e = abs(b - a @ x)
    with open(os.path.join(ROOT, 'src/rules/cost.h'), 'w') as f:
        f.write('/* The original\'s time for each part of its work, in units of 8 T-states.\n'
                ' * test/rules/rules.py --fit finds them. */\n#ifndef COST_H\n#define COST_H\n\n')
        for n, v in zip(names, x):
            f.write('#define C_%s %d\n' % (n, round(v / 8)))
        f.write('#define C_PAY 800\n#define C_HIDDEN 13600\n\n#endif\n')
    print('%d passes: half are within %d T-states of %d, nine tenths within %d' % (
        len(b), np.percentile(e, 50), b.mean(), np.percentile(e, 90)))


if __name__ == '__main__':
    build()
    if sys.argv[1:] == ['--fit']:
        fit()
        sys.exit()
    good = True
    with ProcessPoolExecutor(8) as pool:
        for ok, text in pool.map(compare, sys.argv[1:] or CASES):
            print(text, flush=True)
            good &= ok
    sys.exit(not good)
