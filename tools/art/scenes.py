#!/usr/bin/env python3
"""Draws the backgrounds, 320 x 256, and packs them: data/scenes.bin and src/scenes.h.

usage: tools/art/scenes.py [--png FOLDER]

They are pictures of our own, with nothing of the original in them. The field of the game
is the 256 x 192 pixels from 32, 32; a fence is at y 64 to 71 and at 200 to 207, and the
men walk between. Indexes 128 to 191 are the ramps of the inks (colours.py).

The packed file has the scenes in the order of SCENES. A scene is its palette, 512 bytes in
the 9-bit form, then the length of each of ten streams, 2 bytes, then the streams: zx7, one
for each 8K of Layer 2, which has its columns from the left. After the last scene is a
table with the place of each, 4 bytes, as a negative offset from the end of the file.
zx7 runs in z88dk's Docker image.
"""
import math
import os
import struct
import subprocess
import sys
import tempfile

import colours

TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
W, H = 320, 256
FREE = [i for i in list(range(1, 128)) + list(range(192, 255)) if i != 227]


def chance(*key):
    """0 to 1, the same each time."""
    n = 2166136261
    for k in key:
        n = ((n ^ (int(k) & 0xFFFF)) * 16777619) & 0xFFFFFFFF
        n ^= n >> 13
    return (n * 0x5BD1E995 & 0xFFFFFFFF) / 4294967296


def wave(x, seed, length):
    """A smooth line between random heights, 0 to 1."""
    i, f = int(x // length), (x % length) / length
    f = f * f * (3 - 2 * f)
    return chance(i, seed) * (1 - f) + chance(i + 1, seed) * f


class Scene:
    def __init__(self):
        self.px = [[0] * W for _ in range(H)]
        self.index = {(0, 0, 0): 0}
        self.inks = list(colours.INKS)          # the ramps of the scenery

    def c(self, rgb):
        if rgb not in self.index:
            self.index[rgb] = FREE[len(self.index) - 1]
        return self.index[rgb]

    def dot(self, x, y, rgb):
        x, y = int(x), int(y)
        if 0 <= x < W and 0 <= y < H:
            self.px[y][x] = self.c(rgb)

    def box(self, x, y, w, h, rgb):
        for j in range(int(y), int(y + h)):
            for i in range(int(x), int(x + w)):
                self.dot(i, j, rgb)

    def sky(self, bands, bottom):
        """Colours from the top, with edges that go up and down like thin cloud."""
        n = len(bands)
        for y in range(bottom):
            for x in range(W):
                at = y / bottom * n + (wave(x, y // 3 + 50, 40) - 0.5) * 0.5
                self.dot(x, y, bands[max(0, min(n - 1, int(at)))])

    def disc(self, cx, cy, r, ramp):
        for y in range(int(cy - r), int(cy + r + 1)):
            for x in range(int(cx - r), int(cx + r + 1)):
                d = math.hypot(x - cx + 0.5, y - cy + 0.5)
                if d < r:
                    self.dot(x, y, ramp[min(len(ramp) - 1, int(d / r * len(ramp)))])

    def stars(self, n, bottom, seed, ramp):
        for i in range(n):
            self.dot(chance(i, seed, 1) * W, chance(i, seed, 2) * bottom, ramp[int(chance(i, seed, 3) * len(ramp))])

    def cloud(self, x, y, w, ramp):
        """Flat below, with round heaps above: light, middle, shade."""
        for i in range(w):
            k = math.sin(math.pi * i / w)
            top = k * (4 + 6 * wave(i, x, 9))
            for j in range(int(top)):
                self.dot(x + i, y - j, ramp[0] if j > top - 3 else ramp[1] if j > 1 else ramp[2])

    def mesas(self, seed, low, high, foot, ramp, wide=46, gap=0.35):
        """Flat hills in layers. ramp: light side, two layers, dark side, foot."""
        x = -int(chance(seed) * wide)
        k = 0
        while x < W:
            w = int(wide * (0.6 + 0.9 * chance(seed, k, 1)))
            if chance(seed, k, 2) > gap:
                h = low + (high - low) * chance(seed, k, 3)
                steps = 2 + int(chance(seed, k, 4) * 2)
                for i in range(w):
                    edge = min(i, w - 1 - i)
                    top = h if edge > steps * 2 + 3 else h * (0.45 + 0.5 * edge / (steps * 2 + 4))
                    top = int(top + (chance(seed, k, i // 4) * 2 if edge > 6 else 0))
                    crack = chance(seed, k, i // 3, 7) > 0.72
                    for j in range(top):
                        layer = (j + int(wave(x + i, seed, 30) * 3)) // 4 % 3
                        if edge < 6 and j < h * 0.4 and i > w / 2 or i > w * 0.78:
                            c = ramp[3]
                        elif i < w * 0.16:
                            c = ramp[0]
                        else:
                            c = ramp[1] if layer else ramp[2]
                        if crack and j < top - 3:
                            c = ramp[3] if c == ramp[2] else ramp[2]
                        if j >= top - 1:
                            c = ramp[0]
                        self.dot(x + i, foot - 1 - j, c)
            x += w + int(chance(seed, k, 5) * 22)
            k += 1
        for x in range(W):                                      # what fell from them
            for j in range(int(1 + 4 * wave(x, seed + 9, 17))):
                self.dot(x, foot - 1 - j, ramp[4])

    def ground(self, top, ramp, seed, stones=60, cracks=0, tufts=None):
        """ramp: base, light, dark, darker."""
        for y in range(top, H):
            near = (y - top) / (H - top)
            for x in range(W):
                v = wave(x + wave(y, seed + 3, 9) * 30, y // max(2, int(2 + near * 6)) + seed, 26 + 40 * near)
                self.dot(x, y, ramp[1] if v > 0.86 else ramp[2] if v < 0.12 else ramp[0])
        for i in range(stones):
            y = top + 4 + chance(i, seed, 11) * (H - top - 6)
            x = chance(i, seed, 12) * W
            w = 1 + int(chance(i, seed, 13) * 3 + (y - top) / 90)
            for k in range(w):
                self.dot(x + k, y, ramp[1])
                self.dot(x + k + 1, y + 1, ramp[3])
        for i in range(cracks):
            x, y = chance(i, seed, 21) * W, top + 8 + chance(i, seed, 22) * (H - top - 14)
            for k in range(8 + int(chance(i, seed, 23) * 18)):
                self.dot(x, y, ramp[2])
                x += 1
                y += int(chance(i, k, seed) * 3) - 1
        if tufts:
            for i in range(26):
                y = 210 + chance(i, seed, 31) * 42
                self.tuft(chance(i, seed, 32) * W, y, 3 + int((y - 200) / 12), tufts, i)

    def tuft(self, x, y, h, ramp, seed):
        for k in range(-3, 4):
            n = int(h * (1 - abs(k) * 0.2) * (0.6 + 0.5 * chance(seed, k)))
            for j in range(n):
                self.dot(x + k + k * j // 5, y - j, ramp[0] if j > n * 0.6 else ramp[1])

    def cactus(self, x, foot, h, ramp):
        """A tall one with two arms: light, middle, dark."""
        def limb(cx, a, b, w):
            for y in range(a, b):
                for i in range(w):
                    if (y == a) and i in (0, w - 1):
                        continue
                    self.dot(cx - w // 2 + i, y, ramp[0] if i == 1 or i == 0 and w < 6 else ramp[2] if i >= w - 2 else ramp[1] if (i % 3) else ramp[2])
        t = max(4, h // 7)
        a = max(3, t - 2)
        limb(x, foot - h, foot, t)
        l, r = x - t - a, x + t + a
        self.box(l, foot - h * 5 // 10, x - l, a - 1, ramp[1])
        self.box(x, foot - h * 6 // 10, r - x, a - 1, ramp[2])
        limb(l, foot - h * 8 // 10, foot - h * 5 // 10 + a - 1, a)
        limb(r, foot - h * 9 // 10, foot - h * 6 // 10 + a - 1, a)

    def boulder(self, x, y, w, h, ramp):
        for j in range(h):
            half = w / 2 * math.sqrt(max(0, 1 - (1 - (j + 1) / h) ** 2)) if j < h * 0.7 else w / 2
            for i in range(int(-half), int(half)):
                s = (i + half) / (2 * half) + j / h * 0.6
                self.dot(x + i, y - h + j, ramp[0] if s < 0.4 else ramp[1] if s < 0.95 else ramp[2])

    def skull(self, x, y):
        art = ["B........B", "BB.WWWW.BB", ".BWWWWWWB.", "..W.WW.W..", "..WWWWWW..", "...WSSW...", "...W..W...", "...SWWS..."]
        for j, row in enumerate(art):
            for i, k in enumerate(row):
                if k != '.':
                    self.dot(x + i, y + j, {'B': (6, 5, 4), 'W': (7, 7, 5), 'S': (4, 3, 2)}[k])

    def shape(self, x, y, rows, rgb, mirrored=False, scale=1):
        for j, row in enumerate(rows):
            for i, k in enumerate(row[::-1] if mirrored else row):
                if k != '.':
                    self.box(x + i * scale, y + j * scale, scale, scale, rgb)

    def house(self, x, foot, w, h, ramp, false_front=True, lit=None):
        """light, middle, dark, window"""
        self.box(x, foot - h, w, h, ramp[1])
        for j in range(0, h, 3):
            self.box(x, foot - h + j, w, 1, ramp[2])
        self.box(x, foot - h, 2, h, ramp[0])
        self.box(x + w - 2, foot - h, 2, h, ramp[2])
        if false_front:
            self.box(x - 1, foot - h - 2, w + 2, 2, ramp[0])
            self.box(x + w // 4, foot - h - 5, w // 2, 3, ramp[1])
            self.box(x + w // 4, foot - h - 6, w // 2, 1, ramp[0])
        else:
            for j in range(w // 3):
                self.box(x - 2 + j, foot - h - j, w + 4 - 2 * j, 1, ramp[2])
        for i in range(x + 5, x + w - 6, 11):
            self.box(i, foot - h + 5, 5, 6, lit or ramp[3])
            self.box(i + 2, foot - h + 5, 1, 6, ramp[2])
        self.box(x + w // 2 - 3, foot - 9, 6, 9, ramp[3])


SAND = [(6, 5, 3), (7, 6, 4), (5, 4, 2), (4, 3, 1)]
GREEN = [(3, 5, 1), (2, 4, 1), (1, 2, 0)]


def level1():                                                   # noon
    s = Scene()
    s.sky([(1, 3, 6), (2, 4, 7), (3, 5, 7), (4, 6, 7), (5, 7, 7)], 70)
    s.disc(304, 24, 12, [(7, 7, 7), (7, 7, 5), (7, 7, 3)])
    s.cloud(40, 38, 54, [(7, 7, 7), (6, 7, 7), (5, 6, 7)])
    s.cloud(180, 34, 34, [(7, 7, 7), (6, 7, 7), (5, 6, 7)])
    s.mesas(4, 8, 18, 66, [(6, 5, 5), (5, 4, 5), (5, 4, 4), (4, 3, 4), (5, 4, 4)], 60)
    s.mesas(9, 12, 27, 68, [(7, 5, 3), (6, 3, 2), (5, 3, 1), (4, 2, 1), (6, 4, 2)], 48, 0.45)
    s.ground(68, SAND, 1, 90, 6, [(4, 5, 1), (2, 3, 0)])
    s.cactus(300, 250, 38, GREEN)
    s.boulder(28, 250, 40, 20, [(6, 4, 3), (5, 3, 2), (3, 2, 1)])
    s.boulder(56, 253, 22, 11, [(6, 4, 3), (5, 3, 2), (3, 2, 1)])
    s.skull(150, 230)
    return s


def level2():                                                   # the red canyon
    s = Scene()
    s.sky([(1, 1, 3), (1, 1, 4), (2, 2, 5), (3, 2, 5), (5, 3, 5)], 70)
    s.mesas(21, 24, 44, 68, [(5, 2, 3), (4, 1, 2), (3, 1, 2), (2, 0, 2), (4, 1, 2)], 70, 0.1)
    s.mesas(33, 12, 30, 68, [(7, 3, 2), (5, 1, 1), (4, 1, 0), (3, 0, 0), (5, 2, 1)], 52, 0.4)
    s.ground(68, [(4, 2, 1), (5, 3, 2), (3, 1, 1), (2, 1, 0)], 2, 110, 14)
    for x, y, w, h in ((20, 252, 46, 28), (62, 255, 26, 13), (292, 250, 60, 34), (250, 255, 24, 12)):
        s.boulder(x, y, w, h, [(6, 2, 1), (4, 1, 1), (2, 0, 0)])
    return s


def level3():                                                   # the sun goes down
    s = Scene()
    s.sky([(2, 0, 3), (3, 0, 4), (5, 1, 4), (6, 2, 4), (7, 3, 3), (7, 5, 3)], 70)
    s.disc(160, 62, 26, [(7, 7, 4), (7, 6, 2), (7, 5, 1)])
    for y in (44, 50, 55, 59):
        s.box(130, y, 60, 1 + (y > 52), (7, 3, 3))
    s.mesas(41, 6, 16, 66, [(6, 2, 4), (5, 1, 4), (4, 1, 3), (3, 0, 3), (4, 1, 3)], 64, 0.35)
    s.mesas(52, 14, 32, 68, [(5, 1, 2), (3, 0, 2), (2, 0, 2), (1, 0, 1), (3, 0, 2)], 44, 0.55)
    s.ground(68, [(4, 2, 3), (5, 3, 3), (3, 1, 2), (2, 0, 1)], 3, 80, 8, [(3, 1, 2), (1, 0, 1)])
    s.cactus(24, 252, 44, [(4, 2, 3), (2, 1, 2), (1, 0, 1)])
    s.cactus(284, 246, 30, [(4, 2, 3), (2, 1, 2), (1, 0, 1)])
    return s


def level4():                                                   # the gold mine
    s = Scene()
    s.sky([(2, 4, 6), (3, 5, 6), (4, 6, 6), (6, 7, 6)], 70)
    s.mesas(61, 26, 46, 68, [(7, 6, 3), (6, 4, 1), (5, 3, 0), (3, 2, 0), (5, 4, 1)], 80, 0.0)
    for x in (66, 236):                                         # two ways into the hill
        s.box(x - 9, 50, 18, 18, (0, 0, 0))
        s.box(x - 11, 48, 22, 3, (4, 2, 0))
        s.box(x - 11, 50, 3, 18, (4, 2, 0))
        s.box(x + 8, 50, 3, 18, (3, 1, 0))
    s.ground(68, [(3, 3, 2), (4, 4, 2), (2, 2, 1), (1, 1, 0)], 4, 120, 4)
    for i in range(0, W, 9):                                    # rails for the carts
        s.box(i, 226, 4, 9, (3, 1, 0))
        s.box(i, 234, 4, 1, (1, 0, 0))
    for y in (227, 232):
        s.box(0, y, W, 1, (6, 6, 7))
        s.box(0, y + 1, W, 1, (2, 2, 3))
    s.box(236, 212, 36, 14, (3, 3, 4))
    s.box(233, 210, 42, 3, (5, 5, 6))
    for i in range(38):
        for j in range(int(6 * math.sin(math.pi * i / 38) * (0.7 + 0.6 * chance(i, 5)))):
            s.dot(235 + i, 209 - j + 1, (7, 6, 1) if (i + j) % 3 else (7, 7, 5))
    for x in (244, 264):
        s.disc(x, 227, 5, [(5, 5, 6), (2, 2, 3), (1, 1, 2)])
    for i in range(24):
        s.dot(chance(i, 6) * W, 212 + chance(i, 7) * 40, (7, 6, 1))
    return s


def level5():                                                   # the quarry by night
    s = Scene()
    s.sky([(0, 0, 1), (0, 0, 2), (0, 1, 3), (1, 1, 4)], 70)
    s.stars(90, 56, 5, [(7, 7, 7), (4, 4, 6), (3, 3, 5)])
    for x in range(W):                                          # a comet
        if 60 < x < 120:
            s.dot(x, 30 - (x - 60) // 5, (4, 5, 7) if x > 96 else (2, 3, 5) if (x % 3) else (1, 1, 4))
    s.disc(121, 18, 3, [(7, 7, 7), (5, 7, 7)])
    s.mesas(71, 14, 34, 68, [(2, 3, 5), (1, 1, 3), (1, 1, 2), (0, 0, 1), (1, 1, 3)], 40, 0.2)
    s.ground(68, [(1, 1, 2), (1, 2, 3), (0, 1, 1), (0, 0, 1)], 5, 90, 10)
    for x, y, w, h in ((34, 250, 54, 30), (300, 253, 44, 26), (262, 255, 24, 12)):
        s.boulder(x, y, w, h, [(2, 3, 5), (1, 2, 3), (0, 0, 1)])
    return s


def level6():                                                   # the salt flat: nowhere to hide
    s = Scene()
    s.sky([(1, 3, 5), (1, 3, 6), (3, 5, 7), (5, 7, 7)], 70)
    s.cloud(10, 34, 80, [(7, 7, 7), (6, 7, 7), (5, 6, 7)])
    s.cloud(120, 44, 60, [(7, 7, 7), (6, 7, 7), (5, 6, 7)])
    s.cloud(210, 32, 96, [(7, 7, 7), (6, 7, 7), (5, 6, 7)])
    s.mesas(81, 4, 11, 67, [(5, 6, 7), (4, 5, 6), (4, 5, 6), (3, 4, 6), (5, 6, 7)], 70, 0.3)
    s.ground(67, [(5, 6, 6), (6, 7, 7), (4, 5, 5), (3, 4, 5)], 6, 12, 0)
    # Plates of salt, larger the nearer they are.
    y, row = 72, 0
    while y < H:
        h = 5 + (y - 67) // 8
        w = h * 3
        for x in range(W):
            s.dot(x, y + (chance(x // 4, row) > 0.5), (4, 5, 5))
        for k in range(-1, W // w + 2):
            x = k * w + (row % 2) * w // 2 + int(chance(k, row) * w * 0.3)
            for j in range(h):
                s.dot(x + int(2 * chance(k, row, j // 2)), y + j, (4, 5, 5))
        y += h
        row += 1
    s.skull(252, 234)
    return s


def level7():                                                   # night
    s = Scene()
    s.sky([(0, 0, 0), (0, 0, 1), (0, 0, 2), (0, 1, 2)], 70)
    s.stars(120, 60, 8, [(7, 7, 7), (5, 5, 7), (3, 3, 4), (2, 2, 4)])
    s.disc(303, 26, 13, [(7, 7, 6), (7, 7, 5), (6, 6, 5)])
    for x, y, r in ((298, 22, 3), (307, 29, 4), (302, 34, 2), (309, 19, 2)):
        s.disc(x, y, r, [(5, 5, 4)])
    s.mesas(91, 8, 24, 68, [(0, 0, 1), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0)], 50, 0.25)
    for y in range(68, H):
        for x in range(W):
            s.dot(x, y, (0, 0, 1) if chance(x // 5, y // 2, 9) > 0.93 else (0, 0, 0))
    for x, h in ((30, 40), (290, 32)):
        s.cactus(x, 252, h, [(1, 1, 2), (0, 0, 1), (0, 0, 0)])
    return s


WOOD = [(6, 4, 2), (5, 3, 1), (3, 2, 1), (2, 1, 1)]


def level8():                                                   # the town, early
    s = Scene()
    s.inks[3] = [(2, 0, 1), (2, 1, 1), (3, 1, 1), (4, 1, 2), (5, 2, 2), (6, 3, 3), (6, 4, 4), (7, 5, 5)]    # the wood of the inn
    s.sky([(3, 4, 6), (5, 5, 6), (6, 5, 5), (7, 6, 4), (7, 7, 5)], 70)
    s.mesas(101, 6, 14, 60, [(6, 4, 5), (5, 4, 5), (5, 3, 4), (4, 3, 4), (5, 4, 4)], 60, 0.3)
    x, k = -8, 0
    while x < W:
        w = 26 + int(chance(k, 77) * 22)
        r = [WOOD, [(5, 5, 5), (4, 4, 4), (3, 3, 3), (1, 1, 1)], [(5, 3, 3), (4, 2, 2), (3, 1, 1), (1, 0, 0)]][k % 3]
        s.house(x, 68, w, 20 + int(chance(k, 78) * 13), r, k % 4 != 3, (7, 6, 2) if chance(k, 79) > 0.6 else None)
        x += w + 3 + int(chance(k, 80) * 9)
        k += 1
    s.ground(68, [(5, 4, 3), (6, 5, 4), (4, 3, 2), (3, 2, 1)], 8, 70, 0)
    for y in (216, 228, 243):                                   # tracks of wheels
        for x in range(W):
            j = int(3 * wave(x, y, 60))
            s.dot(x, y + j, (4, 3, 2))
            s.dot(x, y + j + 1, (6, 5, 4))
    for x in range(14, 100, 28):                                # a rail for the horses
        s.box(x, 222, 4, 22, WOOD[1])
        s.box(x, 222, 1, 22, WOOD[0])
        s.box(x + 3, 222, 1, 22, WOOD[2])
    s.box(8, 225, 86, 4, WOOD[1])
    s.box(8, 225, 86, 1, WOOD[0])
    s.box(8, 228, 86, 1, WOOD[2])
    for i, y in ((250, 224), (274, 230)):                       # barrels
        s.box(i, y, 18, 22, WOOD[1])
        for k in range(0, 18, 4):
            s.box(i + k, y, 1, 22, WOOD[2])
        s.box(i + 2, y, 3, 22, WOOD[0])
        s.box(i - 1, y + 4, 20, 2, (3, 3, 4))
        s.box(i - 1, y + 16, 20, 2, (3, 3, 4))
        s.box(i, y - 1, 18, 2, WOOD[3])
    return s


GUNMAN = [
    ".......####.........", "......######........", "......######........", "...############.....", "..##############....",
    "......######........", "......######........", ".......####.........", ".......####.........", ".....########.......",
    "....##########......", "...############.....", "...############.....", "..##.########.##....", "..##.########..##...",
    "..##.########..##...", "..##.########..##...", ".##..########...##..", ".##..########...##..", ".##..########..###..",
    ".##.##########.####.", ".#..##########..##..", "....##########..#...", "....###########.....", "....####.######.....",
    "....####..#####.....", "...#####...####.....", "...####....#####....", "...####.....####....", "...####.....####....",
    "..####.......####...", "..####.......####...", "..####.......####...", "..####........###...", "..####........####..",
    ".#####........#####.", "######.........#####",
]


def title():
    s = Scene()
    s.sky([(1, 0, 2), (2, 0, 3), (3, 0, 3), (5, 1, 2), (6, 2, 1), (7, 3, 1), (7, 5, 1)], 176)
    s.stars(40, 50, 3, [(6, 5, 6), (4, 2, 4)])
    s.disc(160, 150, 46, [(7, 7, 5), (7, 7, 3), (7, 6, 1), (7, 5, 0)])
    for i, y in enumerate((130, 140, 149, 157, 164)):
        s.box(110, y, 100, 1 + i // 2, (7, 4, 1))
    s.mesas(111, 10, 26, 172, [(5, 1, 2), (4, 0, 2), (3, 0, 2), (3, 0, 2), (3, 0, 2)], 60, 0.4)
    for y in range(170, H):                                     # the street, dark at the front
        for x in range(W):
            v = wave(x, y // 3, 40)
            k = min(3, (y - 170) // 22)
            s.dot(x, y, [(3, 1, 1), (2, 0, 1), (1, 0, 1), (0, 0, 0)][min(3, k + (v < 0.2))])
    for x in range(114, 206):                                   # the sun on it
        for y in range(171, 196):
            if (y % 3 == 0) and abs(x - 160) < 44 - (y - 171) * 1.4 and chance(x // 4, y) > 0.3:
                s.dot(x, y, (6, 3, 1))
    s.shape(6, 120, GUNMAN, (0, 0, 0), False, 2)
    s.shape(274, 120, GUNMAN, (0, 0, 0), True, 2)
    return s


def end():                                                      # boot hill
    s = Scene()
    s.sky([(0, 0, 1), (1, 0, 2), (2, 0, 3), (3, 1, 3), (5, 2, 3), (6, 3, 2)], 216)
    s.stars(70, 100, 12, [(6, 6, 7), (4, 3, 5)])
    s.disc(70, 48, 17, [(7, 7, 6), (7, 6, 5), (6, 5, 4)])
    s.disc(64, 44, 3, [(5, 4, 4)])
    s.disc(76, 54, 4, [(5, 4, 4)])
    s.mesas(121, 8, 22, 192, [(4, 1, 2), (3, 0, 2), (2, 0, 2), (2, 0, 2), (2, 0, 2)], 60, 0.3)
    for x in range(W):                                          # the hill
        top = int(212 - 26 * math.sin(math.pi * x / W) + 3 * wave(x, 5, 14))
        for y in range(top, H):
            s.dot(x, y, (3, 1, 2) if y < top + 2 else (1, 0, 1) if chance(x // 3, y // 2) > 0.1 else (2, 0, 1))
    for i, (x, h) in enumerate(((60, 20), (98, 26), (136, 22), (226, 26), (262, 20))):
        foot = int(214 - 26 * math.sin(math.pi * x / W))
        for k in range(h):
            s.box(x + (i % 2) * k // 9, foot - k, 4, 1, (0, 0, 0))
        s.box(x - 6 + (i % 2) * 2, foot - h + 6, 16, 4, (0, 0, 0))
        for k in range(-9, 13):
            s.box(x + k, foot - int(4 * math.cos(k / 8)), 1, 5, (0, 0, 0))

    def branch(x, y, a, n, t):
        for k in range(n):
            s.box(x, y, max(1, t), max(1, t), (0, 0, 0))
            x += math.cos(a)
            y -= math.sin(a)
        if n > 5:
            branch(x, y, a + 0.5 + 0.2 * chance(n, t), int(n * 0.62), t - 1)
            branch(x, y, a - 0.55, int(n * 0.66), t - 1)
    branch(182, 192, 1.62, 34, 5)
    return s


def name():                                                     # a paper on a wall
    s = Scene()
    for y in range(H):
        for x in range(W):
            b, j = x // 40, x % 40
            v = wave(y + 40 * chance(b), b * 7 + int(j / 6 + 1.2 * wave(y, b, 50)), 30)
            s.dot(x, y, (1, 0, 0) if j == 0 else (4, 2, 1) if j == 1 else (2, 1, 0) if v < 0.25 else (3, 2, 1) if v > 0.7 else (3, 1, 0))
    for y in range(24, 236):
        l, r = 26 + int(3 * wave(y, 1, 7)), 293 - int(3 * wave(y, 2, 6))
        for x in range(l, r):
            rim = min(x - l, r - 1 - x, y - 24, 235 - y)
            s.dot(x, y, (5, 4, 2) if rim < 2 else (6, 5, 3) if rim < 5 else (7, 6, 4))
        s.dot(r, y + 2, (1, 0, 0))
        s.dot(r + 1, y + 2, (1, 0, 0))
    for y in (34, 36, 223, 225):
        s.box(38, y, 244, 1, (4, 2, 1))
    for x, y in ((36, 30), (282, 30), (36, 228), (282, 228)):
        s.disc(x, y, 3, [(6, 6, 7), (4, 4, 5), (2, 2, 2)])
    return s


SCENES = [title, level1, level2, level3, level4, level5, level6, level7, level8, end, name]


def entries(s):
    out = {i: c for c, i in s.index.items()}
    for n, ramp in enumerate(s.inks):
        out.update({128 + n * 8 + k: c for k, c in enumerate(ramp)})
    return out


def pack(scenes):
    with tempfile.TemporaryDirectory(dir=os.path.join(TOP, 'build')) as tmp:
        for n, s in enumerate(scenes):
            columns = bytes(s.px[y][x] for x in range(W) for y in range(H))
            for k in range(10):
                with open(os.path.join(tmp, f'{n:02}-{k}'), 'wb') as f:
                    f.write(columns[k * 8192:k * 8192 + 8192])
        there = os.environ.get('Z88DK_CONTAINER')               # one that runs, with this folder at the same place
        subprocess.run((['docker', 'exec', '-w', tmp, there] if there else
                        ['docker', 'run', '--rm', '-v', f'{tmp}:{tmp}', '-w', tmp, os.environ.get('Z88DK_IMAGE', 'z88dk/z88dk:latest')])
                       + ['sh', '-c', 'ls | xargs -P 8 -n 1 z88dk-zx7 -f > /dev/null'], check=True)
        out, places = b'', []
        for n, s in enumerate(scenes):
            streams = []
            for k in range(10):
                with open(os.path.join(tmp, f'{n:02}-{k}.zx7'), 'rb') as f:
                    streams.append(f.read())
                assert len(streams[-1]) <= 8192, f'scene {n}, stream {k}'
            pal = entries(s)
            places.append(len(out))
            out += b''.join(struct.pack('<H', (c[0] << 5 | c[1] << 2 | c[2] >> 1) | (c[2] & 1) << 8)
                            for c in (pal.get(i, (0, 0, 0)) for i in range(256)))
            out += b''.join(struct.pack('<H', len(x)) for x in streams) + b''.join(streams)
    end_at = len(out) + 4 * len(places)
    return out + b''.join(struct.pack('<i', p - end_at) for p in places)


def main():
    scenes = [f() for f in SCENES]
    for f, s in zip(SCENES, scenes):
        assert not any(c[0] == 7 and c[1] == 0 and c[2] >= 6 for c in s.index), f.__name__
    if '--png' in sys.argv:
        from PIL import Image
        folder = sys.argv[sys.argv.index('--png') + 1]
        for f, s in zip(SCENES, scenes):
            im = Image.new('P', (W, H))
            im.putpalette(colours.png_palette(entries(s)))
            im.putdata([v for row in s.px for v in row])
            im.save(os.path.join(folder, f.__name__ + '.png'))
        return
    data = pack(scenes)
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    with open(os.path.join(TOP, 'data', 'scenes.bin'), 'wb') as f:
        f.write(data)
    with open(os.path.join(TOP, 'src', 'scenes.h'), 'w') as f:
        f.write('/* Written by tools/art/scenes.py. */\n#define SCENES_SIZE %dUL\n' % len(data))


if __name__ == '__main__':
    main()
