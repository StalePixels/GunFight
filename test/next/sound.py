#!/usr/bin/env python3
"""Compares the samples of the first sounds of a game with the tones of the original.

usage: test/next/sound.py [--release]

The sounds are those of a new game, of level 1, and of the first shot. The tones come
from the machine code on the tape, by docs/map.md.
"""
import os
import sys

import run

LINE = 224                          # T-states for a sample
GAP = 428                           # from a tone to the next


def tones(tape, address, border):
    code = tape[390 + address - 31832:]
    first, cycles, end = code[4] | code[5] << 8, code[7] + 1, code[17] | code[18] << 8
    for _ in range(code[1]):
        period = first
        while period < end:
            yield period, cycles
            period += (period & 0x100) + 8 + border


def samples(tape, address, border):
    out, on, room = [], 0, LINE

    def hold(level, t):
        nonlocal on, room
        while t >= room:
            out.append(0x40 + ((on + level * room) >> 1))
            t -= room
            on, room = 0, LINE
        on += level * t
        room -= t

    for period, cycles in tones(tape, address, border):
        for half in range(2 * cycles - 1):
            hold(1 - half % 2, 4 * period + 120)
        hold(0, GAP)
    if room != LINE:
        out.append(0x40 + (on >> 1))
    return out


def judge(text):
    with open(os.path.join(run.TOP, 'original', 'Gun Fight.TAP'), 'rb') as f:
        tape = f.read()
    have = [[int(x) for x in line.split()[1:]] for line in text.splitlines() if line.startswith('SOUND')]
    good = len(have) >= 3
    for name, address, border, got in zip(('start', 'level', 'shot'), (32350, 32300, 32200), (0, 2, 2), have):
        want = samples(tape, address, border)
        same = want == got
        good &= same
        print(f'{name}: {len(got)} samples, {"the same" if same else "the original has %d" % len(want)}')
        if not same:
            print('  first at', next((i for i, (a, b) in enumerate(zip(want, got)) if a != b), min(len(want), len(got))))
    return good


if __name__ == '__main__':
    _, text = run.main(([] if '--release' in sys.argv else ['--debug']) + [os.path.join(run.TOP, 'test', 'next', 'sound.lua'), '30'])
    sys.exit(not judge(text))
