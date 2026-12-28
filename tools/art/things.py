"""Paints the things that are not men: 4-bit colours, in tiles of 16 x 16.

    python3 tools/art/things.py       a sheet in build/art/things.png

THINGS has for each its name, size in tiles, palette and picture. The program knows them by their number."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'map')]
import orig                                                     # noqa: E402
from people import rgb                                          # noqa: E402

PALETTES = {
    'machine': [0, 0o000, 0o111, 0o223, 0o445, 0o667, 0o777, 0o010, 0o130, 0o241, 0o463, 0o200, 0o500, 0o730, 0o134, 0o357],
    'chute': [0, 0o222, 0o333, 0o544, 0o655, 0o777, 0o200, 0o400, 0o620, 0o731, 0o100, 0o321, 0o432, 0o543, 0o112, 0o556],
    'fire': [0, 0o200, 0o400, 0o510, 0o620, 0o730, 0o750, 0o773, 0o777, 0o000, 0o111, 0o333, 0o555, 0o666, 0o300, 0o640],
}


def two(rows):
    """Light on nothing: 2 where the original draws, 0 elsewhere."""
    return [[2 * (b >> (7 - i) & 1) for b in r for i in range(8)] for r in rows]


def masked(at, high):
    """Mask and picture bytes in pairs, two pairs in a row of 16, rows right then left."""
    out = []
    for y in range(high):
        m, a, n, b = orig.MEM[at:at + 4]
        at += 4
        if y & 1:
            m, a, n, b = n, b, m, a
        out.append([2 if (a << 8 | b) >> (15 - i) & 1 else 0 if (m << 8 | n) >> (15 - i) & 1 else 1 for i in range(16)])
    return out


def under(at, mask, wide, high):
    a, k = orig.zigzag(at, wide, high), orig.zigzag(mask, wide, high)
    return [[2 if p >> (7 - i) & 1 else 0 if q >> (7 - i) & 1 else 1 for p, q in zip(r, s) for i in range(8)] for r, s in zip(a, k)]


def grow(c):
    """Adds a dark line round a thing that has none."""
    h, w = len(c), len(c[0])
    at = lambda y, x: c[y][x] if 0 <= y < h and 0 <= x < w else 0
    return [[c[y][x] or (1 if any(at(y + j, x + i) == 2 for j, i in ((0, 1), (0, -1), (1, 0), (-1, 0))) else 0) for x in range(w)]
            for y in range(h)]


def inside(c):
    """Fills what a line shuts in: 0 becomes 3."""
    h, w = len(c), len(c[0])
    out = [r[:] for r in c]
    seen, todo = set(), [(y, x) for y in range(h) for x in (0, w - 1)] + [(y, x) for y in (0, h - 1) for x in range(w)]
    while todo:
        y, x = todo.pop()
        if (y, x) in seen or not (0 <= y < h and 0 <= x < w) or c[y][x]:
            continue
        seen.add((y, x))
        todo += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    for y in range(h):
        for x in range(w):
            if not c[y][x] and (y, x) not in seen:
                out[y][x] = 3
    return out


def shapes():
    """[(name, tiles wide, tiles high, palette, classes)]. A class is 0 nothing, 1 dark, 2 light."""
    w = orig.word
    knife, dart = 0xA112, 0xCF54
    out = [
        ('gyro', 4, 2, 'machine', two(orig.zigzag(w(0xB7B2), 7, 32))),
        ('chute', 4, 2, 'chute', two(orig.zigzag(w(0xB7BA), 7, 32))),
        ('truck', 4, 3, 'machine', two(orig.zigzag(0xC8B0, 7, 40))),
        ('flame right', 4, 1, 'fire', two(orig.zigzag(0xCB92, 7, 8))),
        ('flame left', 4, 1, 'fire', two(orig.zigzag(0xCBCA, 7, 8))),
        ('nose', 2, 1, 'machine', two(orig.zigzag(w(0xA0DC), 3, 16))),
        ('mine 1', 2, 1, 'fire', under(w(0xA0D4) + 0x60, w(0xA0D4), 3, 6)),
        ('mine 2', 2, 1, 'fire', under(w(0xA0D4) + 0xC0, w(0xA0D4), 3, 6)),
        ('knife right', 1, 1, 'machine', masked(w(knife), 8)),
        ('knife left', 1, 1, 'machine', masked(w(knife + 2), 8)),
        ('rocket right', 1, 1, 'machine', masked(w(knife + 4), 8)),
        ('rocket left', 1, 1, 'machine', masked(w(knife + 6), 8)),
        ('bomb', 1, 1, 'machine', masked(w(knife + 8), 8)),
        ('grenade', 1, 1, 'machine', masked(w(knife + 10), 8)),
        ('shot', 1, 1, 'fire', two(orig.zigzag(dart, 2, 4))),
    ]
    full = []
    for name, a, b, pal, c in out:
        c = [r + [0] * (16 * a - len(r)) for r in c] + [[0] * (16 * a)] * (16 * b - len(c))
        full.append((name, a, b, pal, c))
    return full


def paint(name, c):
    """The picture of a thing from its classes."""
    h, w = len(c), len(c[0])
    at = lambda y, x: c[y][x] if 0 <= y < h and 0 <= x < w else 0
    out = [[0] * w for _ in range(h)]
    if name in ('gyro', 'chute', 'truck', 'nose', 'shot'):
        c = inside(grow(c)) if name != 'chute' else inside(c)
        at = lambda y, x: c[y][x] if 0 <= y < h and 0 <= x < w else 0
    for y in range(h):
        for x in range(w):
            v = c[y][x]
            if not v:
                continue
            up, down = at(y - 1, x), at(y + 1, x)
            lit = 1 if up != 2 and v == 2 else -1 if down != 2 and v == 2 else 0
            if name == 'gyro':
                col = 1 if v == 1 else 4 + lit if v == 2 else 3
                if v == 2 and y > 13 and x > 28:
                    col = 9 + lit                       # the engine's frame is green
                if v == 2 and x < 17 and y > 20:
                    col = 12 + (lit > 0)                # the seat
                if v == 2 and y < 12 and x < 17:
                    col = 5 + (lit > 0)
            elif name == 'chute':
                band = (x - 4) // 6 & 1
                if y > 18:
                    col = 15 if v == 2 else 0
                elif v == 2:
                    col = (8 if band else 4) + lit
                else:
                    col = 6 if band else 2
                if v == 3 and y > 14:
                    col = 0
            elif name == 'truck':
                if y < 20 and x < 42:                   # the cover
                    fold = x % 8
                    col = 10 if fold < 2 else 9 if fold < 4 else 8 if v == 2 else 7
                    if v == 1:
                        col = 1
                elif y > 24 and (abs(x - 10) < 9 or abs(x - 46) < 9):
                    col = 1 if v != 2 else 3 + lit
                elif x >= 42 and y < 20:
                    col = 15 if v == 3 else 1 if v == 1 else 9 + lit
                else:
                    col = 1 if v != 2 else 9 + lit
            elif name.startswith('flame'):
                k = (x if name.endswith('right') else 55 - x) // 9
                col = (8, 7, 6, 5, 4, 3, 2)[min(k, 6)] + (0 if lit <= 0 or k < 1 else 1)
            elif name == 'nose':
                col = 1 if v == 1 else (12 + (lit > 0) if y < 7 else 5 + (x < 11)) if v == 2 else 4
            elif name.startswith('mine'):
                col = 9 if v == 1 else (12 if name.endswith('1') else 13) + (0 if lit <= 0 else 0)
                if v == 2 and y < 2:
                    col = 5 if name.endswith('1') else 2
            elif name.startswith('knife'):
                col = 1 if v == 1 else 6 if lit > 0 else 5
            elif name.startswith('rocket'):
                col = 1 if v == 1 else 13 if (x > 9) == name.endswith('right') else 9
            elif name == 'bomb':
                col = 1 if v == 1 else 9 + lit
            elif name == 'grenade':
                col = 1 if v == 1 else 10 if lit > 0 else 8
            else:
                col = 9 if v == 1 else 8 if v == 2 and lit >= 0 else 6
            out[y][x] = col
    return out


def main():
    from PIL import Image
    im = Image.new('RGB', (300 * 4, 100 * 4), (90, 150, 200))
    x = y = 0
    for name, a, b, pal, c in shapes():
        p = paint(name, c)
        if x + 16 * a > 300:
            x, y = 0, y + 50
        q = Image.new('RGB', (16 * a, 16 * b), (90, 150, 200))
        for j in range(16 * b):
            for i in range(16 * a):
                if p[j][i]:
                    q.putpixel((i, j), rgb(PALETTES[pal][p[j][i]]))
        im.paste(q.resize((q.width * 4, q.height * 4), 0), (x * 4, y * 4))
        x += 16 * a + 3
    os.makedirs('build/art', exist_ok=True)
    im.save('build/art/things.png')


if __name__ == '__main__':
    main()
