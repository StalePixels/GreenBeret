"""Paints the loading screen: the original's lines and areas, with shades for its colours.

    python3 tools/art/loading.py         writes art/loading/screen.png, and a preview in build/art/
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(HERE, '..', 'map'))
import orig                                                     # noqa: E402

SCREEN = 2023                   # in the tape

RAMPS = {                       # from dark to light, each colour 0 to 7
    'night': ((0, 0, 1), (0, 0, 3), (0, 1, 5), (1, 2, 6), (3, 4, 7)),
    'fire': ((4, 1, 0), (6, 2, 0), (7, 4, 0), (7, 6, 1), (7, 7, 5)),
    'smoke': ((0, 1, 2), (0, 2, 3), (1, 3, 4), (2, 5, 5), (5, 6, 6)),
    'cloth': ((0, 1, 0), (0, 2, 0), (1, 3, 1), (2, 5, 1), (4, 6, 3)),
    'beret': ((0, 2, 0), (0, 3, 1), (0, 5, 1), (2, 6, 2), (5, 7, 4)),
    'skin': ((2, 0, 0), (4, 1, 1), (5, 3, 1), (7, 4, 3), (7, 6, 4)),
    'steel': ((0, 1, 3), (1, 3, 5), (3, 5, 6), (5, 6, 7), (7, 7, 7)),
    'gold': ((3, 1, 0), (5, 3, 0), (7, 5, 0), (7, 6, 2), (7, 7, 5)),
    'flame': ((3, 0, 0), (5, 0, 0), (7, 1, 0), (7, 3, 0), (7, 5, 1)),
    'white': ((3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)),
    'army': ((0, 1, 0), (1, 2, 0), (1, 4, 1), (3, 5, 1), (5, 6, 3)),
    'glass': ((0, 2, 4), (1, 3, 5), (2, 5, 7), (4, 6, 7), (7, 7, 7)),
}


def shade(name, f):
    r = RAMPS[name]
    t = max(0.0, min(1.0, f)) * (len(r) - 1)
    i = min(int(t), len(r) - 2)
    return tuple(int(a + (b - a) * (t - i) + 0.5) for a, b in zip(r[i], r[i + 1]))


def paint():
    s = orig.TAPE[SCREEN:SCREEN + 6912]
    bit = [[s[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]

    def colour(x, y):
        a = s[6144 + (y >> 3) * 32 + (x >> 3)]
        return a & 7 if bit[y][x] else a >> 3 & 7
    c = [[colour(x, y) for x in range(256)] for y in range(192)]
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            v = c[y][x]
            if not v:
                row.append((0, 0, 0))
                continue
            n = [c[j][i] for j in range(max(0, y - 2), min(192, y + 3)) for i in range(max(0, x - 2), min(256, x + 3))]
            part = sum(1 for k in n if k == v) / len(n)         # how much of it is around
            above = c[y - 1][x] if y else 0
            below = c[y + 1][x] if y < 191 else 0
            rim = 0.14 * (above != v) - 0.12 * (below != v)
            far = ((x - 192) ** 2 + ((y - 92) * 1.1) ** 2) ** .5  # from the middle of the blast
            if x < 152 and y < 86 and v not in (1, 4) and not (x > 104 and y > 72):             # the name, in riveted steel and gold
                band = y / 85
                k = 'gold' if v == 6 else 'white' if v == 7 else 'steel'
                f = 0.85 - 0.45 * abs((band * 4) % 2 - 1) + rim
            elif x < 100 and y > 132 or 55 < x < 96 and y > 178:    # the maker, and the artist's name
                k, f = 'steel', 0.35 + 0.5 * x / 100 + rim
            elif x < 80:                                        # Konami
                k, f = 'white', 1 - max(0, y - 100) / 20
            elif v == 1:
                k, f = 'night', 0.95 - far / 85
            elif v == 6 and x < 140 and y < 98 and x > 104:     # a badge on the shoulder
                k, f = 'cloth', 0.95
            elif v == 6:
                if 182 < x < 220 and y < 88:                    # the missile
                    k, f = 'white', 0.5 + 0.5 * part
                elif x > 212 and y > 150:
                    k, f = 'gold', 0.9
                else:
                    k, f = 'fire', 1.05 - far / 115
            elif v == 5:
                k, f = ('glass', 0.9 - (y - 88) / 30) if y < 100 and x > 180 else ('smoke', 0.95 - (y - 118) / 85)
                if 150 < x < 215 and 118 < y < 160 and part < 0.7:
                    k, f = 'steel', 0.35 + 0.6 * part           # the gun
            elif v == 2:
                if x > 212:                                     # its flame
                    k, f = 'flame', 1 - abs((x - 216) * 0.55 - (y - 152)) / 26
                else:
                    k, f = 'skin', 0.15 + 0.75 * part + rim + (x - 150) / 500
            elif v == 4:
                if y < 71 and 140 < x < 175:
                    k = 'beret'
                    f = 1.05 - (((x - 153) / 24) ** 2 + ((y - 56) / 17) ** 2) ** .5 * 0.75
                elif x > 183 and y < 135:
                    k, f = 'army', 0.8 - (y - 88) / 60 + rim
                else:
                    k, f = 'cloth', 0.1 + 0.65 * part + rim + (x - 140) / 260 - max(0, y - 140) / 200
            else:
                k, f = 'white', 0.4 + 0.6 * part
            row.append(shade(k, round(f * 12) / 12))
        out.append(row)
    return out


def main():
    from PIL import Image
    px = paint()
    colours = sorted({c for r in px for c in r})
    index = {c: n + (n >= 227) for n, c in enumerate(colours)}
    im = Image.new('P', (256, 192))
    im.putdata([index[c] for r in px for c in r])
    pal = [0] * 768
    for c, n in index.items():
        pal[3 * n:3 * n + 3] = [v * 255 // 7 for v in c]
    im.putpalette(pal)
    os.makedirs(os.path.join(TOP, 'art', 'loading'), exist_ok=True)
    os.makedirs(os.path.join(TOP, 'build', 'art'), exist_ok=True)
    im.save(os.path.join(TOP, 'art', 'loading', 'screen.png'))
    im.convert('RGB').resize((1024, 768), 0).save(os.path.join(TOP, 'build', 'art', 'loading.png'))
    print(len(colours), 'colours')


if __name__ == '__main__':
    main()
