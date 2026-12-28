"""The colours, as red, green and blue from 0 to 7.

Every ramp goes from dark to light. The field has one ramp of eight for each ink of the
Spectrum, at 128 + 8 * ink in the Layer 2 palette of every level. The sprites have a
palette of their own.
"""
INKS = [
    [(0, 0, 0), (0, 0, 1), (1, 1, 1), (1, 1, 2), (2, 2, 2), (2, 2, 3), (3, 3, 3), (3, 3, 4)],     # black
    [(0, 0, 2), (0, 1, 3), (1, 1, 4), (1, 2, 5), (2, 3, 6), (2, 4, 7), (3, 5, 7), (5, 6, 7)],     # blue
    [(1, 0, 0), (2, 0, 0), (3, 1, 0), (4, 1, 1), (5, 2, 1), (6, 3, 2), (7, 4, 3), (7, 5, 4)],     # red
    [(1, 0, 2), (2, 0, 3), (3, 1, 4), (4, 1, 4), (5, 2, 5), (6, 3, 6), (7, 4, 6), (7, 6, 7)],     # magenta
    [(0, 1, 0), (0, 2, 0), (0, 3, 1), (1, 4, 1), (2, 5, 1), (3, 6, 2), (4, 7, 3), (6, 7, 4)],     # green
    [(0, 1, 2), (0, 2, 3), (0, 3, 3), (1, 4, 4), (1, 5, 5), (2, 6, 6), (4, 7, 7), (6, 7, 7)],     # cyan
    [(2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 0), (6, 5, 1), (7, 6, 2), (7, 7, 3), (7, 7, 5)],     # yellow
    [(2, 1, 2), (3, 2, 2), (4, 3, 3), (5, 4, 4), (6, 5, 5), (6, 6, 6), (7, 7, 6), (7, 7, 7)],     # white
]

# The sprites: name, first index, ramp.
MEN = {
    'line': [(1, 0, 0)],
    'skin': [(4, 2, 1), (5, 3, 2), (6, 4, 3), (7, 5, 4)],
    'hair': [(2, 1, 0), (3, 1, 0), (4, 2, 1)],
    'gold': [(4, 2, 0), (5, 4, 0), (6, 5, 1), (7, 6, 2), (7, 7, 4)],
    'white': [(4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)],
    'green': [(0, 2, 0), (0, 3, 1), (1, 4, 1), (2, 5, 2), (4, 6, 3)],
    'plum': [(2, 0, 2), (3, 1, 3), (4, 1, 4), (5, 2, 5), (6, 4, 6)],
    'red': [(3, 0, 0), (4, 0, 0), (5, 1, 1), (6, 2, 1), (7, 4, 3)],
    'boot': [(2, 1, 0), (3, 2, 1), (5, 3, 1)],
    'steel': [(1, 2, 2), (3, 3, 4), (5, 5, 6), (7, 7, 7)],
    'fire': [(6, 1, 0), (7, 3, 0), (7, 5, 0), (7, 7, 2), (7, 7, 6)],
    'smoke': [(3, 3, 3), (4, 4, 4), (6, 6, 6)],
    'cyan': [(0, 3, 4), (1, 5, 5), (4, 7, 7)],
    'shade': [(1, 1, 1)],
}
FIRST, _n = {}, 0
for _name, _ramp in MEN.items():
    FIRST[_name] = _n
    _n += len(_ramp)
assert _n <= 64


def man(name, shade):
    return FIRST[name] + max(0, min(shade, len(MEN[name]) - 1))


def rgb8(c):
    return tuple((v << 5 | v << 2 | v >> 1) for v in c)


def png_palette(entries):
    """{index: colour} to the 768 bytes of a PNG's palette. Index 227 is magenta."""
    out = bytearray(768)
    for i, c in {**entries, 227: (7, 0, 6)}.items():
        out[i * 3:i * 3 + 3] = bytes(rgb8(c))
    return bytes(out)
