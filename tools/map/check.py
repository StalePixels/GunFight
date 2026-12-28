#!/usr/bin/env python3
"""Decodes every item of map.json from the tape in original/, to build/map/.

usage: tools/map/check.py

It stops when an item is outside the file or over another one, when a header does not
describe its block, when a program does not end where its block does, when a sound is not
the routine that src/rules/sweep.c reads, or when a level uses something that
src/rules/scene.c does not know. It then lists the bytes that are in no item.
"""
import json
import os
import re
import sys
import zlib

import tape

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, 'build', 'map')
SIZE, CRC = 16575, 0xC37E2E72


def fail(text):
    sys.exit('map: ' + text)


def pgm(name, rows):
    with open(os.path.join(OUT, name.replace('/', '-') + '.pgm'), 'wb') as f:
        f.write(b'P5 %d %d 255\n' % (len(rows[0]) * 4, len(rows) * 4))
        for r in rows:
            f.write(b''.join(bytes([255 * v]) * 4 for v in r) * 4)


def font(item, data):
    """16 characters to a row."""
    cells = [[[data[c * 8 + y] >> (7 - x) & 1 for x in range(8)] for y in range(8)] for c in range(item['count'])]
    while len(cells) % 16:
        cells.append([[0] * 8] * 8)
    pgm(item['id'], [sum((cells[r + k][y] for k in range(16)), []) for r in range(0, len(cells), 16) for y in range(8)])


def sound(item, d):
    """The routine without its numbers must be the same each time."""
    plain = bytearray(d)
    for i in (1, 4, 5, 7, 8):
        plain[i] = 0
    if zlib.crc32(plain) != sound.first and sound.first:
        fail(item['id'] + ' is another routine')
    sound.first = zlib.crc32(plain)
    return 'B %d, HL %d, DE %d' % (d[1], d[4] | d[5] << 8, d[7] | d[8] << 8)


sound.first = 0


def program(item, data):
    last = 0
    text = []
    for at, number, line in tape.lines(data):
        if number < last or line[-1:] != b'\r':
            fail('%s: line %d' % (item['id'], number))
        last, end = number, at + len(line)
        text.append('%d %s' % (number, tape.show(line)))
    if end != len(data):
        fail('%s ends at %d of %d' % (item['id'], end, len(data)))
    with open(os.path.join(OUT, item['id'].replace('/', '-') + '.txt'), 'w') as f:
        f.write('\n'.join(text) + '\n')
    return '%d lines, to %d' % (len(text), last)


def levels(data):
    """The words in the lines of the levels, from each start to its GO TO."""
    known = {'PRINT', 'AT', 'INK', 'PAPER', 'BORDER', 'CLS', 'FOR', 'TO', 'NEXT', 'AND', 'RND', 'GO SUB', 'GO TO'}
    lines = {n: t for _, n, t in tape.lines(data)}
    for level in range(1, 9):
        for n in sorted(k for k in lines if k >= 7000 + 50 * level):
            shown = re.sub(r'"[^"]*"', '', tape.show(lines[n]))
            words = set(re.findall(r'GO SUB|GO TO|[A-Z][A-Z$]+', shown))
            if words - known:
                fail('level %d, line %d: %s' % (level, n, words - known))
            if 'GO TO' in words:
                break
        else:
            fail('level %d has no end' % level)


def main():
    with open(os.path.join(TOP, 'original', 'Gun Fight.TAP'), 'rb') as f:
        data = f.read()
    if len(data) != SIZE or zlib.crc32(data) != CRC:
        fail('this is another tape')
    os.makedirs(OUT, exist_ok=True)
    blocks = {at: body for at, _, body in tape.blocks(data)}
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    at = 0
    unknown = []
    for item in items:
        piece = item['pieces'][0]
        start, end = piece['offset'], piece['offset'] + piece['length']
        if end > len(data):
            fail(item['id'] + ' is outside the file')
        if start < at:
            fail(item['id'] + ' is over the item before it')
        if start > at:
            unknown.append((at, start))
        at = end
        d, kind, note = data[start:end], item['kind'], ''
        if kind == 'header':
            name, n = d[4:14].decode().rstrip(), d[14] | d[15] << 8
            if d[:4] != bytes([19, 0, 0, d[3]]) or len(blocks[end + 3]) != n:
                fail(item['id'])
            note = '%s, %d bytes, to %d' % (name, n, d[16] | d[17] << 8)
        elif kind == 'block-start':
            if d[2] != 255 or (d[0] | d[1] << 8) != len(blocks[end]) + 2:
                fail(item['id'])
        elif kind == 'blank':
            if any(d):
                fail(item['id'] + ' is not blank')
        elif kind == 'font':
            font(item, d)
        elif kind == 'sound':
            note = sound(item, d)
        elif kind == 'basic':
            note = program(item, d)
            if item['id'] == 'basic/game':
                levels(d)
        print('%-24s %6d %5d  %s' % (item['id'], start, end - start, note))
    if at != len(data):
        unknown.append((at, len(data)))
    for a, b in unknown:
        print('in no item: %d to %d' % (a, b - 1))
    print('%d bytes are in no item' % sum(b - a for a, b in unknown))


if __name__ == '__main__':
    main()
