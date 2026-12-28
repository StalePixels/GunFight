#!/usr/bin/env python3
"""Paints the men, the guns and the scenery over the original's pixels: art/men/*.png
and art/field/*.png. Then, for the masks:

    tools/masks.py palette men art/men/one.png
    tools/masks.py palette field art/field/all.png
    tools/masks.py make
"""
import os

from PIL import Image

import colours
import orig
from colours import man

CLEAR = 227
# The characters of each pose, two for each row of 8 pixels.
UP, DOWN, GUN_ONE, GUN_TWO = (orig.man(line) for line in (3000, 3010, 3020, 5020))


def save(name, rows, palette):
    path = os.path.join(orig.TOP, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette)
    im.putdata([v for r in rows for v in r])
    im.save(path)


# --- the men ---

LOOKS = {'one': dict(hat='green', band='gold', shirt='gold', vest='hair', legs='plum'),
         'two': dict(hat='red', band='white', shirt='white', vest='steel', legs='green')}


def paint(bits, pose, look):
    """A man of 16 x 40, facing right when he has his gun out."""
    w, h = 16, 40
    out = [[CLEAR] * w for _ in range(h)]
    belt = 27 if pose == 'down' else 26
    for y in range(h):
        on = [x for x in range(w) if bits[y][x]]
        if not on:
            continue
        a, b = on[0], on[-1]
        for x in range(a, b + 1):
            bit = bits[y][x]
            # 0 at his left, which has the light, to 1 at his right
            side = (x - a) / max(1, b - a)
            light = 1 if side < 0.3 else 0 if side < 0.7 else -1
            if y <= 6:                                          # hat
                c = man(look['hat'], 2 + light + (y in (1, 5))) if bit else man(look['band'], 2 + light)
            elif y <= 14:                                       # head
                if pose == 'up':
                    if y >= 13:
                        c = man('skin', 1 + light)
                    elif x in (a, a + 1, b - 1, b) and 9 <= y <= 11:
                        c = man('skin', 2 + light)
                    else:
                        c = man('hair', 1 + light) if bit else man('hair', 0 if (x + y) % 3 else 1)
                elif pose == 'down':
                    c = man('skin', 2 + light) if bit else man('hair', 0)
                    if y in (7, 8):
                        c = man('skin', 1 + light)
                    if y == 12 and bit and 8 <= x <= 12:
                        c = man('hair', 1)                      # moustache
                else:
                    c = man('skin', 2 + light if x < 7 else 3) if bit else man('hair', 0)
                    if x <= 3 and y <= 12:
                        c = man('hair', 1 + (bit and x > 1))
                    if y >= 13:
                        c = man('skin', 1 + light)
            elif y < belt:                                      # shirt
                c = man(look['shirt'], 3 + light) if bit else man(look['shirt'], 0)
                if pose == 'gun':
                    if 5 <= x <= 7 and y > 16 and bit:
                        c = man(look['vest'], 1)
                    elif x < 5 and y > 15 and bit:
                        c = man(look['vest'], 2)
                    if y in (19, 20, 21) and x >= 12:
                        c = man('skin', 2 if y < 21 else 1)
                    elif y == 21 and x > 7 and bit:
                        c = man(look['shirt'], 1)
                    elif y == 22 and x > 7:
                        c = man(look['shirt'], 0)
                else:
                    if y >= 21 and (x <= 5 or x >= 14):
                        c = man('skin', 2 + light)
                    elif pose == 'down' and 9 <= x <= 11:       # open vest
                        c = man(look['shirt'], 4 if x < 11 else 3) if bit else man(look['shirt'], 1)
                    elif 7 <= x <= 13 and y > 15:
                        c = man(look['vest'], 1 + light)
                    if pose == 'down' and y in (15, 16) and 8 <= x <= 12 and bit:
                        c = man('red' if look['hat'] == 'green' else 'cyan', 1 + light)
            elif y == belt:
                c = man('boot', 1 + light)
                if pose == 'down' and x in (9, 10):
                    c = man('gold', 3)
                elif bit:
                    c = man('boot', 0)
            else:                                               # legs and boots
                if y == 39:
                    bit = 1
                if not bit and y > belt + 2:
                    continue
                if y == 39 and not bits[38][x]:
                    continue
                left = x == a or not bits[y][x - 1]
                right = x == b or not bits[y][x + 1]
                shade = 3 if left else 1 if right else 2
                c = man('boot', shade - 1) if y >= 37 else man(look['legs'], shade if bit else 0)
            out[y][x] = c
    # A dark line around him parts him from every ground.
    edge = [(x, y) for y in range(h) for x in range(w) if out[y][x] == CLEAR and any(
        0 <= x + i < w and 0 <= y + k < h and out[y + k][x + i] not in (CLEAR, man('line', 0))
        for i, k in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
    for x, y in edge:
        out[y][x] = man('line', 0)
    return out


def mirror(rows):
    return [r[::-1] for r in rows]


def step(bits):
    """The other foot in front."""
    out = [r[:] for r in bits]
    for y in range(28, 40):                                     # his middle is between 10 and 11
        out[y] = [bits[y][19 - x] if 0 <= 19 - x < 16 else 0 for x in range(16)]
    return out


def men():
    palette = colours.png_palette({colours.FIRST[n] + i: c for n, r in colours.MEN.items() for i, c in enumerate(r)})
    for name, look in LOOKS.items():
        for foot in ('', '-step'):
            strip = [[CLEAR] * 8 for _ in range(40 * 8)]
            for codes, pose in ((UP, 'up'), (DOWN, 'down'), (GUN_ONE, 'gun'), (GUN_TWO, 'gun')):
                bits = orig.join(orig.FONT, codes, 2)
                if codes is GUN_TWO:
                    p = mirror(paint(mirror(bits), pose, look))
                else:
                    p = paint(step(bits) if foot and pose != 'gun' else bits, pose, look)
                orig.split(strip, codes, 2, p)
            save(f'men/{name}{foot}', strip, palette)
    # I to N: the gun of two, the gun of one, the shots, the fire and the smoke.
    strip = []
    for n in range(8, 14):
        c = orig.char(orig.UDG, n)
        for y in range(8):
            row = []
            for x in range(8):
                v = CLEAR
                if n in (8, 9):                                 # barrel, then hand
                    away = x if n == 8 else 7 - x
                    if c[y][x]:
                        v = man('skin', 3 - (y > 5) - (y > 6)) if away > 4 and y > 3 else man('steel', 3 if y == 1 else 2 if y == 2 else 1)
                    elif 1 <= y <= 6 and away > 2:
                        v = man('line', 0)
                elif n in (10, 13):                             # a shot
                    away = x if n == 10 else 7 - x
                    if c[y][x]:
                        v = man('gold', 4 - (y > 1) - (away > 5)) if away < 5 else man('fire', 1)
                elif c[y][x]:
                    v = man('fire', 4 - (x + y) % 3)
                row.append(v)
            strip.append(row)
    save('men/guns', strip, palette)


# --- the scenery: 128 + shade of the ink, 136 + shade of the paper ---

INK, PAPER = 128, 136


def solid(bits):
    """A plant, with light from the left. The gaps between its ribs are dark."""
    h, w = len(bits), len(bits[0])
    on = lambda x, y: 0 <= x < w and 0 <= y < h and bits[y][x]
    out = [[CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if bits[y][x]:
                out[y][x] = INK + 4 + (not on(x - 1, y) and not on(x - 2, y)) + (not on(x, y - 1)) - (not on(x + 1, y) and not on(x + 2, y))
            elif on(x - 1, y) and on(x + 1, y) or on(x, y - 1) and on(x, y + 1):
                out[y][x] = INK + 1
            elif on(x - 1, y) or on(x, y - 1):
                out[y][x] = INK
    return out


# Walls: the shade of the ink, or a dot for the dark of the paper. Each joins with all.
BRICK = """7666665. 6555554. 5444443. ........ 665.7666 554.6555 443.5444 ........"""
STONES = [
    """..6665.. .6776554 67765544 66655443 66554443 55444332 .4443332 ..33222.""",
    """6665.766 6554.655 5443.554 4332.443 ........ 76654.66 65543.65 54332.54""",
    """765.6654 654.5543 43..4432 ..665... 65.7654. 54.6543. 43.5432. ...332..""",
]


def wall(drawing):
    return [[PAPER + 1 if c == '.' else INK + int(c) for c in row] for row in drawing.split()]


def field():
    palette = colours.png_palette({**{INK + i: c for i, c in enumerate(colours.INKS[4])},
                                   **{PAPER + i: c for i, c in enumerate(colours.INKS[6])}})
    strip = [[CLEAR] * 8 for _ in range(21 * 8)]
    u = lambda s: [ord(c) - 65 for c in s]
    # The wagon: a sheet over two hoops.
    bits = orig.join(orig.UDG, u('AB'), 2)
    w = [[CLEAR] * 16 for _ in range(8)]
    for y in range(1, 8):
        on = [x for x in range(16) if bits[y][x]]
        for x in range(on[0], on[-1] + 1):
            fold = (x - 1) % 5
            w[y][x] = INK + (7 if y == 1 else [5, 6, 7, 6, 4][fold]) - (x > 11) if not bits[y][x] else INK + (3 if y > 1 else 5)
    orig.split(strip, u('AB'), 2, w)
    # The brick, and what a brick is in two other places.
    c = orig.char(orig.UDG, 2)
    orig.split(strip, [2], 1, wall(BRICK))
    wheel = [[INK + (5 if y == 0 else 4 if y == 1 else 2)] * 8 for y in range(3)] + [[CLEAR] * 8 for _ in range(5)]
    for y in range(8):
        for x in range(8):
            d = ((x - 3.5) ** 2 + (y - 4) ** 2) ** 0.5
            if 2.7 <= d <= 3.9:
                wheel[y][x] = PAPER + (5 if y < 4 else 3)
            elif d < 1.2:
                wheel[y][x] = PAPER + 6
            elif d < 2.7 and (x in (3, 4) or y == 4):
                wheel[y][x] = PAPER + 4
            elif d < 2.7:
                wheel[y][x] = PAPER
    save('field/wheel', wheel, palette)
    plank = [[INK + (5 if y % 4 == 0 else 2 if y % 4 == 3 else 4 if c[y][x] or (x * 3 + y) % 5 else 3) for x in range(8)] for y in range(8)]
    for y in range(8):
        if x_nail(y):
            plank[y][x_nail(y)] = INK + 1
    save('field/plank', plank, palette)
    # Cactus and tuft.
    p = solid(orig.join(orig.UDG, u('DFEG'), 2))
    orig.split(strip, u('DFEG'), 2, p)
    orig.split(strip, u('H'), 1, solid(orig.join(orig.UDG, u('H'), 1)))
    # Three kinds of rubble.
    for i, n in enumerate(u('OPQ')):
        orig.split(strip, [n], 1, wall(STONES[i]))
    # The doors of the inn.
    bits = orig.join(orig.UDG, u('RTSU'), 2)
    doors = [[INK + (6 if not (x and bits[y][x - 1]) else 5 if x < 8 else 4) if bits[y][x] else INK + 1 for x in range(16)] for y in range(16)]
    orig.split(strip, u('RTSU'), 2, doors)
    # Guns and shots are sprites. Their places here stay clear.
    save('field/all', strip, palette)


def x_nail(y):
    return {1: 1, 5: 6}.get(y, 0)


men()
field()
