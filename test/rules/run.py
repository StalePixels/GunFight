#!/usr/bin/env python3
"""Compares the rules with the original: the screen at each turn, and the time.

usage: test/rules/run.py [LEVEL.SEED ...]

Each is one game of two players that aim, from LEVEL to the end or to TURNS turns. With
none, two games from each level. GF_ROMS is
a folder with MAME's ROM set `spectrum`. Logs go to build/test/rules/. The exit status
is 0 when every screen is the same.
"""
import os
import subprocess
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor

import original

OUT = os.path.join(original.TOP, 'build', 'test', 'rules')
SRC = os.path.join(original.TOP, 'src')
TURNS = 250
FRAME = 69888           # T-states of the original's frame


def cells(screen):
    b = bytes.fromhex(screen)
    return [(bytes(b[(r >> 3) << 11 | y << 8 | (r & 7) << 5 | c] for y in range(8)).hex(), b[6144 + r * 32 + c])
            for r in range(22) for c in range(32)]      # rows 22 and 23 have the colour of the border


def game(name):
    level, seed = name.split('.')
    keys, ours, theirs = (os.path.join(OUT, f'{name}.{x}') for x in ('keys', 'ours', 'orig'))
    with open(ours, 'w') as f:
        subprocess.run([os.path.join(OUT, 'host'), os.path.join(OUT, 'spectrum.rom'), original.TAPE, keys, level, seed, str(TURNS)],
                       stdout=f, check=True)
    original.run(keys, theirs, level)
    a, b, mine, over, at = [], [], {}, None, 0
    for line in open(ours):
        w = line.split()
        if w[0] == 'SCR':
            a.append(w[1:])
        elif w[0] == 'STEP':
            mine[int(w[4])] = mine.get(int(w[4]), 0) + int(w[3]) * FRAME / 256
        elif w[0] == 'OVER':
            over = w[1:]
    end = ''
    for line in open(theirs):
        w = line.split()
        if w[0] == 'SCR' and w[1] in ('2003', '4003'):
            b.append(w[1:])
        elif w[0] in ('REPORT', 'ERR', 'LONG'):
            end = line.strip()
    if len(a) != len(b):
        return False, f'{name}: {len(a)} turns, the original has {len(b)}. {end}'
    for i, (x, y) in enumerate(zip(a, b)):
        if x[:3] != [y[0], y[1], y[3]]:
            return False, f'{name}: turn {x[1]}, seed {x[2]}, the original has {y[:4]}'
        if x[3] != y[4]:
            wrong = [(n >> 5, n & 31, p, q) for n, (p, q) in enumerate(zip(cells(x[3]), cells(y[4]))) if p != q]
            if wrong:
                return False, f'{name}: turn {x[1]}: {len(wrong)} cells differ: {wrong[:4]}'
    # The time of a level: the turns in it, and what the original needs to draw it.
    off = [(mine[i + 1] - (int(b[i + 1][2]) - int(b[i][2])), i + 1) for i in range(len(b) - 1)
           if i + 1 in mine]
    normal = [x for x, _ in off if abs(x) < 1500000]
    total = sum(int(b[i + 1][2]) - int(b[i][2]) for i in range(len(b) - 1))
    new = [round(-x / FRAME) for x, _ in off if abs(x) >= 1500000]
    return True, (f'{name}: the same in {len(a)} turns, {len(new) + 1} levels, score {over}. {end}\n'
                  f'   time: {100 * sum(normal) / total:+.2f} % in all, a turn at most {max(map(abs, normal)) / FRAME:.2f} frames off.'
                  f' New levels, in frames: {new}')


def main():
    os.makedirs(OUT, exist_ok=True)
    with zipfile.ZipFile(os.path.join(os.environ.get('GF_ROMS') or sys.exit('GF_ROMS: the folder that has the spectrum ROM set of MAME'),
                                      'spectrum.zip')) as z, open(os.path.join(OUT, 'spectrum.rom'), 'wb') as f:
        f.write(z.read('spectrum.rom'))
    subprocess.run(['cc', '-O1', '-g', '-Wall', '-Wextra', '-fsanitize=address,undefined', '-I', SRC,
                    os.path.join(original.TOP, 'test', 'rules', 'host.c'),
                    *(os.path.join(SRC, 'rules', n + '.c') for n in ('rules', 'scene', 'sweep', 'text', 'state')), '-o', os.path.join(OUT, 'host')], check=True)
    with ThreadPoolExecutor(min(6, os.cpu_count() or 1)) as pool:
        results = list(pool.map(game, sys.argv[1:] or [f'{n}.{s}' for n in range(1, 9) for s in (1, 2)]))
    print('\n'.join(text for _, text in results))
    return not all(good for good, _ in results)


if __name__ == '__main__':
    sys.exit(main())
