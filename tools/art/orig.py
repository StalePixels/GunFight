"""The original's pixels, from the tape in original/."""
import os
import re
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
with open(os.path.join(TOP, 'original', 'Gun Fight.TAP'), 'rb') as f:
    TAPE = f.read()
FONT, UDG = 390, 1033
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import tape  # noqa: E402

BASIC = {number: text for _, number, text in tape.lines(TAPE[1226:1226 + 7572])}


def man(line):
    """The characters of a man, from the space, two for each row: the strings of two
    characters in the line that shows him, less the one that clears two cells."""
    text = re.sub(rb'\x0e.{5}', b'', BASIC[line], flags=re.S)
    parts = [s.replace(b'""', b'"') for s in re.findall(rb'"((?:[^"]|"")*)"', text)]
    return [c - 32 for s in parts if len(s) == 2 and s != b'HH' for c in s]


def char(start, n):
    """8 rows of 8 values."""
    return [[TAPE[start + n * 8 + y] >> (7 - x) & 1 for x in range(8)] for y in range(8)]


def join(start, codes, wide):
    """Characters beside and below each other, as one picture of 0 and 1."""
    out = []
    for r in range(0, len(codes), wide):
        cells = [char(start, c) for c in codes[r:r + wide]]
        out += [sum((c[y] for c in cells), []) for y in range(8)]
    return out


def split(strip, codes, wide, picture):
    """Puts the characters of a picture back in their places in a strip."""
    for i, c in enumerate(codes):
        for y in range(8):
            strip[c * 8 + y] = picture[i // wide * 8 + y][i % wide * 8:i % wide * 8 + 8]
