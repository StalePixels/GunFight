#!/usr/bin/env python3
"""Plays the games of test/rules on the NEX, and compares the state at each turn.

usage: test/next/play.py [--release] [LEVEL.SEED ...]

With no name, one game from each level. The settings are those of run.py. It needs a C
compiler for the rules on the computer.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import run

OUT = os.path.join(run.TOP, 'build', 'test', 'next')
HOST = os.path.join(OUT, 'host')
TURNS = 90
FRAME = 69888 / 3500000             # seconds, on the original


def build_host():
    src = os.path.join(run.TOP, 'src')
    subprocess.run(['cc', '-O1', '-Wall', '-Wextra', '-I', src, os.path.join(run.TOP, 'test', 'rules', 'host.c'),
                    *(os.path.join(src, 'rules', n + '.c') for n in ('rules', 'scene', 'sweep', 'text', 'state')), '-o', HOST], check=True)


def prepare(name):
    """The keys of a game, and its states."""
    level, seed = name.split('.')
    keys, ours = os.path.join(OUT, name + '.keys'), os.path.join(OUT, name + '.ours')
    with open(ours, 'w') as f:
        subprocess.run([HOST, os.devnull, os.path.join(run.TOP, 'original', 'Gun Fight.TAP'), keys, level, seed, str(TURNS)],
                       stdout=f, check=True)
    return keys, ours


def compare(name, ours, text):
    want, steps = [], {}
    for line in open(ours):
        w = line.split()
        if w[0] == 'STATE':
            want.append(w[1:])
        elif w[0] == 'STEP':
            steps.setdefault(int(w[4]), []).append(int(w[3]) * FRAME / 256)
            if w[1] == '7':
                steps[int(w[4])].append(1000)       # a hit: a new level comes
    have = [line.split() for line in text.splitlines() if line.startswith('STATE')]
    for w, h in zip(want, have):
        if w != h[1:9]:
            what = [n for n, a, b in zip(('turn', 'seed', 'cells', 'level', 'row 1', 'row 2', 'score 1', 'score 2'), w, h[1:9]) if a != b]
            return False, f'{name}: turn {w[0]}: other {", ".join(what)}'
    if len(have) < len(want):
        return False, f'{name}: {len(have)} turns of {len(want)}'
    off, total, shown, gone = 0, 0, 0, 0
    for a, b in zip(have, have[1:]):
        t = sum(steps[int(a[1])])
        if t < 900:
            off += float(b[10]) - float(a[10]) - t
            total += t
            shown += (int(b[12]) - int(a[12])) & 0xFFFF
            gone += (int(b[13]) - int(a[13])) & 0xFFFF
    return True, f'{name}: the same in {len(have)} turns. Time {100 * off / total:+.2f} %. {shown} pictures in {gone} frames'


def game(name, build):
    keys, ours = prepare(name)
    _, text = run.main(build + [os.path.join(run.TOP, 'test', 'next', 'play.lua'), '75', f'RUN={name}', f'GF_KEYS={keys}',
                                f'GF_LEVEL={name.split(".")[0]}'])
    return compare(name, ours, text)


def main():
    names = [a for a in sys.argv[1:] if a[0] != '-'] or [f'{n}.1' for n in range(1, 9)]
    os.makedirs(OUT, exist_ok=True)
    build_host()
    with ThreadPoolExecutor(3) as pool:
        results = list(pool.map(lambda n: game(n, [] if '--release' in sys.argv else ['--debug']), names))
    print('\n'.join(text for _, text in results))
    return not all(good for good, _ in results)


if __name__ == '__main__':
    sys.exit(main())
