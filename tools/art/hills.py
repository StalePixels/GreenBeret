"""The far country behind the stages, and the sky. All of it is drawn here from nothing.

    python3 tools/art/hills.py        previews in build/art/hills.png

A country is 320 x 136 pixels, for the lines 32 to 167 of the screen, with 16 colours: 0 is the
sky, and the copper gives it a colour for each line. It goes on the tilemap, so it joins with
itself at 320 and uses few different tiles."""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from people import rgb                                          # noqa: E402

W, H = 320, 136
SKY = 0


def mix(a, b, t):
    """Between two colours of 9 bits, t from 0 to 1."""
    out = 0
    for s in (6, 3, 0):
        p, q = a >> s & 7, b >> s & 7
        out |= int(p + (q - p) * t + 0.5) << s
    return out


SKIES = [       # colours at even distances from line 32 to line 167
    (0o013, 0o124, 0o235, 0o346, 0o457, 0o667),
    (0o024, 0o035, 0o146, 0o257, 0o467, 0o677),
    (0o112, 0o123, 0o234, 0o345, 0o556, 0o766),
    (0o102, 0o202, 0o412, 0o521, 0o631, 0o752),
]
COLOURS = [     # what 1 to 14 are. 15 is transparent
    [0o345, 0o456, 0o567, 0o777, 0o234, 0o123, 0o223, 0o112, 0o022, 0o011, 0o334, 0o445, 0o012, 0o001],
    [0o356, 0o467, 0o134, 0o145, 0o256, 0o024, 0o013, 0o345, 0o234, 0o123, 0o112, 0o777, 0o667, 0o556],
    [0o344, 0o234, 0o133, 0o123, 0o132, 0o121, 0o111, 0o021, 0o020, 0o010, 0o455, 0o566, 0o243, 0o011],
    [0o501, 0o401, 0o301, 0o300, 0o200, 0o201, 0o101, 0o100, 0o621, 0o732, 0o001, 0o000, 0o763, 0o210],
]


def ridge(peaks, base):
    """Heights for each column: straight slopes between (x, y) points, joined at the end."""
    pts = sorted(peaks)
    pts = [(pts[-1][0] - W, pts[-1][1])] + pts + [(pts[0][0] + W, pts[0][1])]
    out = []
    for x in range(W):
        for (a, p), (b, q) in zip(pts, pts[1:]):
            if a <= x < b:
                out.append(int(p + (q - p) * (x - a) / (b - a)))
                break
    return out


def mountains(im, tops, lit, dark, snow=None):
    for x in range(W):
        rising = tops[(x + 6) % W] < tops[x - 6]
        for y in range(tops[x], H):
            d = y - tops[x]
            c = lit if rising else dark
            if snow and d < 7 + (x * 5 // 4 % 5) and tops[x] < 70:
                c = snow if rising else snow - 1
            im[y][x] = c


def flat(im, y0, y1, c):
    for y in range(y0, y1):
        im[y] = [c] * W


def woods(im, base, c, step=8, tall=9):
    """A row of fir trees, one in each `step` pixels."""
    for x in range(W):
        t = x % step
        k = (x // step * 5) % 3
        h = max(0, tall - 2 * k - abs(t - step // 2) * tall // (step // 2 + 1))
        for y in range(base - h, base):
            im[y][x] = c


def box(im, x0, y0, x1, y1, c):
    for y in range(y0, y1):
        for x in range(x0, x1):
            im[y][x % W] = c


def country(n):
    im = [[SKY] * W for _ in range(H)]
    if n == 0:                      # snow on far mountains, and dark firs
        mountains(im, ridge([(0, 78), (40, 40), (72, 72), (104, 52), (136, 84), (184, 36), (224, 76), (264, 56), (296, 84)], H), 2, 1, 4)
        mountains(im, ridge([(16, 104), (64, 84), (112, 108), (176, 88), (232, 112), (280, 90)], H), 5, 6)
        flat(im, 116, H, 9)
        woods(im, 116, 9)
        flat(im, 124, H, 10)
    if n == 1:                      # the sea, with ships and cranes
        mountains(im, ridge([(0, 92), (48, 80), (96, 92), (160, 86), (224, 94), (272, 82)], H), 1, 1)
        flat(im, 96, H, 5)
        for y, c in ((97, 5), (100, 4), (106, 3), (116, 6), (126, 7)):
            flat(im, y, H, c)
        for x in range(0, W, 16):
            box(im, x + 2, 103, x + 8, 104, 2)
            box(im, x + 9, 111, x + 15, 112, 4)
        for at in (24, 184):        # a ship
            for k in range(8):
                box(im, at + k // 2, 92 + k, at + 64 - k, 93 + k, 10 if k > 1 else 9)
            box(im, at + 40, 80, at + 54, 92, 13)
            box(im, at + 40, 83, at + 54, 84, 10)
            box(im, at + 44, 74, at + 49, 80, 9)
            box(im, at + 14, 78, at + 15, 92, 9)
        for at in (104, 272):       # a crane on the quay
            box(im, at, 56, at + 2, 98, 9)
            box(im, at + 10, 56, at + 12, 98, 9)
            box(im, at - 24, 54, at + 24, 56, 9)
            for k in range(0, 40, 8):
                for i in range(8):
                    box(im, at + 2 + i, 58 + k + i, at + 3 + i, 59 + k + i, 9)
            box(im, at + 4, 46, at + 6, 54, 9)
            for i in range(20):
                box(im, at + 5 - i, 47 + i * 7 // 20, at + 6 - i, 48 + i * 7 // 20, 8)
            box(im, at - 16, 56, at - 15, 74, 8)
    if n == 2:                      # hills one behind the other, in mist
        mountains(im, ridge([(0, 72), (64, 40), (128, 72), (192, 56), (256, 72), (288, 64)], H), 1, 1)
        mountains(im, ridge([(32, 88), (96, 56), (160, 88), (224, 72), (288, 88)], H), 2, 3)
        mountains(im, ridge([(0, 104), (64, 88), (128, 104), (192, 88), (256, 104), (288, 96)], H), 5, 6)
        woods(im, 116, 8)
        flat(im, 116, H, 8)
        flat(im, 124, H, 9)
    if n == 3:                      # evening, a low sun and the towers of the camp
        for y in range(H):
            for x in range(W):
                if (x - 216) ** 2 + (y - 78) ** 2 < 15 ** 2:
                    im[y][x] = 13
        mountains(im, ridge([(0, 88), (64, 72), (128, 88), (192, 72), (256, 88), (288, 80)], H), 1, 2)
        mountains(im, ridge([(32, 104), (64, 96), (128, 112), (192, 96), (256, 112)], H), 3, 4)
        flat(im, 112, H, 5)
        for at in (56, 200):        # a watch tower
            box(im, at, 72, at + 16, 74, 12)
            box(im, at + 1, 74, at + 15, 84, 8)
            box(im, at + 3, 76, at + 13, 80, 10)
            box(im, at, 84, at + 16, 86, 12)
            for k in range(28):
                box(im, at + 2 - (k > 13), 86 + k, at + 4 - (k > 13), 87 + k, 12)
                box(im, at + 12 + (k > 13), 86 + k, at + 14 + (k > 13), 87 + k, 12)
                if k % 14 < 12:
                    box(im, at + 3 + k % 14 * 10 // 14, 86 + k, at + 4 + k % 14 * 10 // 14, 87 + k, 12)
        for x in range(0, W, 16):   # the wire
            box(im, x, 102, x + 1, 114, 12)
        for y in (104, 107, 110):
            flat_wire = [12 if v == 12 or (x + y) % 2 == 0 else v for x, v in enumerate(im[y])]
            im[y] = flat_wire
        flat(im, 114, H, 7)
        flat(im, 124, H, 8)
    return im


def tiles(im, flips=True):
    """(tiles, map): the different tiles of 8 x 8, and for each cell the tile's number and its
    mirror bits (1 across, 2 down)."""
    seen, out, cells = {}, [], []
    for ty in range(H // 8):
        for tx in range(W // 8):
            t = tuple(tuple(im[8 * ty + j][8 * tx:8 * tx + 8]) for j in range(8))
            forms = [(t, 0), (tuple(r[::-1] for r in t), 1), (t[::-1], 2), (tuple(r[::-1] for r in t[::-1]), 3)]
            for f, m in forms:
                if f in seen:
                    cells.append((seen[f], m))
                    break
            else:
                seen[t] = len(out)
                cells.append((len(out), 0))
                out.append(t)
    return out, cells


def sky(n):
    """A colour of 9 bits for each of the 136 lines."""
    s = SKIES[n]
    out = []
    for y in range(H):
        # lines of two colours in turn, where one goes over to the next
        t = max(0, y + (3 if y & 1 else -3)) / (H + 3) * (len(s) - 1)
        i = min(int(t), len(s) - 2)
        out.append(mix(s[i], s[i + 1], t - i))
    return out


def main():
    from PIL import Image
    im = Image.new('RGB', (W * 2 + 8, H * 2 + 8))
    for n in range(4):
        p, s = country(n), sky(n)
        t, _ = tiles(p)
        print(n, len(t), 'tiles')
        q = Image.new('RGB', (W, H))
        for y in range(H):
            for x in range(W):
                q.putpixel((x, y), rgb(s[y] if not p[y][x] else COLOURS[n][p[y][x] - 1]))
        im.paste(q, (n % 2 * (W + 8), n // 2 * (H + 8)))
    os.makedirs('build/art', exist_ok=True)
    im.resize((im.width * 2, im.height * 2), 0).save('build/art/hills.png')


if __name__ == '__main__':
    main()
