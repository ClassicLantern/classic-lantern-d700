#!/usr/bin/env python3
"""gen_scene.py OUT.raw [noise] [brightness] [black] : synthetic Live View image, 640x480, 8-bit luma. Sharp texture on the left,
the same texture out of focus on the right, black bands above and below. black = columns on the
right without light and without visible noise, like the dark parts of a real scene in low light. GPL-3.0-or-later."""
import random, sys
noise = float(sys.argv[2]) if len(sys.argv) > 2 else 1.0; k = float(sys.argv[3]) if len(sys.argv) > 3 else 1.0
black = int(sys.argv[4]) if len(sys.argv) > 4 else 0; r = random.Random(7); W, H = 640, 480; blocks = [[r.choice((40, 80, 130, 200)) for _ in range(W // 16)] for _ in range(H // 16)]
row = lambda y: [blocks[y // 16][x // 16] for x in range(W)]
def blur(v, n):                                              # moving average of n pixels
    s = [0]
    for a in v: s.append(s[-1] + a)
    return [(s[min(len(v), i + n // 2 + 1)] - s[max(0, i - n // 2)]) / (min(len(v), i + n // 2 + 1) - max(0, i - n // 2)) for i in range(len(v))]
img = [row(y) for y in range(H)]; soft = [blur(l, 13) for l in img]
soft = [list(c) for c in zip(*[blur(list(c), 13) for c in zip(*soft)])]
out = bytearray()
for y in range(H):
    for x in range(W):
        v = 0 if y < 28 or y >= 452 or x >= W - black else (img if x < W // 2 else soft)[y][x] * k + r.gauss(0, noise)
        out.append(max(0, min(255, round(v))))
open(sys.argv[1], 'wb').write(out)
