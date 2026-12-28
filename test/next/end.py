#!/usr/bin/env python3
"""Plays the last level to its end, types names, and checks the hall of fame.

usage: test/next/end.py [--release]
"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor

import play
import run

FIRST = [1800, 1600, 1400, 1200, 1000]
NAMES = 'ONE HAS TWENTY CHARSTWO HAS THEM AS WELL'


def expected(scores):
    table = [(s, None) for s in FIRST]
    names = [NAMES[:20], NAMES[20:]]
    for s in scores:
        for k, (t, _) in enumerate(table):
            if s >= t:
                table.insert(k, (s, names.pop(0)))
                table.pop()
                break
    return table, 2 - len(names)


def short_game():
    """The turns of the first game from level 8 that ends in TURNS turns, and its scores."""
    for seed in range(1, 200):
        keys, ours = play.prepare(f'8.{seed}')
        over = [w for w in map(str.split, open(ours)) if w[0] == 'OVER']
        if over:
            return open(keys).read().split('\n')[:-1], [int(x) for x in over[0][1:]]
    sys.exit('no short game')


def last(name, score, build, turns, points):
    keys = os.path.join(play.OUT, name + '.keys')
    scores = [score + x for x in points]
    table, count = expected(scores)
    with open(keys, 'w') as f:
        f.write('\n'.join(turns) + '\nNAME ' + NAMES[:20 * count] + '\n')
    _, text = run.main(build + [os.path.join(run.TOP, 'test', 'next', 'play.lua'), '90', f'RUN={name}', f'GF_KEYS={keys}',
                                'GF_LEVEL=8', f'GF_SCORE={score}'])
    best = [line.split() for line in text.splitlines() if line.startswith('BEST')]
    have = [(int(w[2]), bytes.fromhex(w[1]).decode()) for w in best]
    good = len(have) == 5 and all(s == t and (n is None or n == m) for (s, n), (t, m) in zip(table, have))
    return good, f'{name}: {scores} {"as expected" if good else "WRONG"}: {have}'


def main():
    build = [] if '--release' in sys.argv else ['--debug']
    play.TURNS = 120
    os.makedirs(play.OUT, exist_ok=True)
    play.build_host()
    game = short_game()
    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(lambda a: last(*a, build, *game), [('end-low', 300), ('end-high', 1500)]))
    print('\n'.join(text for _, text in results))
    return not all(good for good, _ in results)


if __name__ == '__main__':
    sys.exit(main())
