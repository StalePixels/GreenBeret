"""Paints the figures over the original's own. A pose is 32 x 24 with 4-bit colours, and the colours
mean the same for every figure, so that a palette makes another kind of man of it.

    python3 tools/art/people.py       a sheet in build/art/people.png
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'map')]
import orig                                                     # noqa: E402

TABLE = 0x5B3F                  # for each frame: picture, half its height, number of its outline
OUTLINES = 0xA080

# What each colour is. 0 is transparent.
LINE, SKIN1, SKIN2, SKIN3, HAT1, HAT2, COAT1, COAT2, COAT3, LEG1, LEG2, BOOT, METAL, BELT, LIGHT = range(1, 16)

# Frames with copies that are drawings for one place: they stay as they are.
FIXED = (2, 29, 32, 33)

# (frame, copy) of each picture. The other copies of a frame are the same one, moved.
POSES = [(0, 0), (0, 1), (0, 2), (0, 3), (1, 0), (1, 1), (1, 2), (1, 3), (2, 0), (2, 1), (2, 2), (2, 3),
         (4, 0), (5, 0), (6, 0), (7, 0), (8, 0), (9, 0), (10, 0), (11, 0), (12, 0), (13, 0),
         (14, 0), (15, 0), (16, 0), (17, 0), (18, 0), (19, 0), (20, 0), (21, 0), (22, 0), (23, 0), (24, 0), (25, 0),
         (26, 0), (27, 0), (28, 0), (29, 0), (29, 2), (30, 0), (31, 0),
         (32, 0), (32, 1), (32, 2), (32, 3), (33, 0), (33, 1), (33, 2), (33, 3), (34, 0), (34, 2), (35, 0)]


def bits(frame, copy):
    """(height, ink, outline): lists of rows of 32 values. The figure is moved back to where copy 0 has it, but for
    the FIXED ones."""
    at, half, out = orig.word(TABLE + 4 * frame), orig.MEM[TABLE + 4 * frame + 2], orig.MEM[TABLE + 4 * frame + 3]
    size = 8 * half
    back = 0 if frame in FIXED else 2 * copy
    ink = orig.zigzag(at + copy * size, 4, 2 * half)
    paper = orig.zigzag(orig.word(OUTLINES + 2 * out) + copy * size, 4, 2 * half)

    def rows(z):
        r = []
        for row in z:
            v = int.from_bytes(row, 'big')
            r.append([v >> (31 - x - back) & 1 if x + back < 32 else None for x in range(32)])
        return r
    a, b = rows(ink), rows(paper)
    a = [[v or 0 for v in r] for r in a]
    b = [[1 if v is None else v for v in r] for r in b]
    return 2 * half, a, b


def classes(frame, copy):
    """The original's own picture: 0 nothing, 1 dark, 2 light."""
    h, a, b = bits(frame, copy)
    return h, [[2 if a[y][x] else 0 if b[y][x] else 1 for x in range(32)] for y in range(h)]


def paint(frame, copy):
    h, c = classes(frame, copy)
    get = lambda y, x: c[y][x] if 0 <= y < h and 0 <= x < 32 else 0
    ys = [y for y in range(h) if any(c[y])]
    top, last = ys[0], ys[-1]
    out = [[0] * 32 for _ in range(h)]
    lying = frame in (8, 9, 12, 13, 35)
    left = frame in (1, 5, 9, 11, 13, 16, 17, 19, 24, 25, 27, 28, 30, 31, 33)      # it looks to the left
    dog = frame in (32, 33)

    def light(y, x):
        """2 lit, 1 plain, 0 in shade."""
        n = (get(y - 1, x) == 2) + (get(y - 1, x) != 0)
        d = get(y + 1, x) != 2
        return 2 if n < 2 and not d else 0 if d and n == 2 else 1

    def check(y, x):
        return sum(get(y + j, x + i) == 1 for j, i in ((0, 1), (0, -1), (1, 0), (-1, 0))) >= 3

    xs = [x for y in range(top, min(top + 7, h)) for x in range(32) if c[y][x]]
    head = (min(xs) + max(xs)) / 2
    for y in range(h):
        body = [x for x in range(32) if c[y][x]]
        for x in body:
            v, k = c[y][x], y - top
            edge = any(get(y + j, x + i) == 0 for j, i in ((0, 1), (0, -1), (1, 0), (-1, 0)))
            s = light(y, x)
            if dog:
                col = (COAT1, COAT2, COAT3)[s] if v == 2 else COAT1 if not edge else LINE
            elif frame == 29:                       # a blast: from the middle out
                r = ((x - 15.5) ** 2 + (y - 11.5) ** 2) ** .5
                col = LIGHT if r < 4 else SKIN3 if r < 7 else HAT2 if r < 10 else HAT1
                if v == 1:
                    col = LINE if edge else HAT1 if r > 7 else SKIN2
            elif frame in (20, 21):                 # a gun in the player's hands
                col = (METAL if s else BOOT) if v == 2 else LINE
            elif lying:
                d = (x - 3) if left else (28 - x)   # from the head on
                if frame == 35:
                    d = 28 - x
                if d < 9:
                    part = (HAT1, HAT2, HAT2) if k < 3 else (SKIN1, SKIN2, SKIN3)
                elif d < 19:
                    part = (COAT1, COAT2, COAT3)
                elif d < 26:
                    part = (LEG1, LEG2, LEG2)
                else:
                    part = (BOOT, BOOT, BOOT)
                col = part[s] if v == 2 else LINE if edge else part[0]
            else:
                if k < 3:
                    part = (HAT1, HAT2, HAT2)
                elif k < 7:
                    part = (SKIN1, SKIN2, SKIN3) if abs(x - head) < 6 else (COAT1, COAT2, COAT3)
                    if frame in (6, 7, 34) and k < 6:
                        part = (HAT1, HAT1, HAT2)           # seen from behind
                elif k < 14:
                    hand = 7 <= k <= 12 and (x - min(body) < 3 or max(body) - x < 3) and max(body) - min(body) > 13
                    part = (SKIN1, SKIN2, SKIN3) if hand else (COAT1, COAT2, COAT3)
                elif k == 14:
                    part = (BELT, BELT, BELT)
                elif y >= last - 2 or (y >= last - 6 and (x == min(body) or x <= min(body) + 2 and frame != 1)
                                       and max(body) - min(body) > 17):
                    part = (BOOT, BOOT, BOOT)
                else:
                    part = (LEG1, LEG2, LEG2)
                if v == 2:
                    col = part[s]
                    if check(y, x) and part[1] in (COAT2, LEG2):
                        col = part[1]
                else:
                    col = LINE if edge else part[0]
                    if not edge and sum(get(y + j, x + i) == 2 for j, i in ((0, 1), (0, -1), (1, 0), (-1, 0))) >= 3 \
                            and part[1] in (COAT2, LEG2):
                        col = part[0]
            out[y][x] = col
    return h, out


# Palettes: 9 bits of red, green and blue for each colour.
def pal(hat, coat, leg, belt=0o330, boot=0o111, skin=(0o421, 0o643, 0o765), metal=0o556, light=0o777):
    return [0, 0o000, *skin, *hat, *coat, *leg, boot, metal, belt, light]


PALETTES = {
    'player': pal((0o130, 0o251), (0o013, 0o135, 0o257), (0o012, 0o024), belt=0o420),
    'runner': pal((0o211, 0o433), (0o221, 0o443, 0o665), (0o210, 0o321), belt=0o200),
    'gunner': pal((0o001, 0o113), (0o223, 0o445, 0o667), (0o112, 0o334), belt=0o500),
    'hopper': pal((0o200, 0o600), (0o100, 0o410, 0o630), (0o110, 0o220), belt=0o660),
    'thrower': pal((0o110, 0o330), (0o120, 0o341, 0o563), (0o110, 0o231), belt=0o630),
    'chief': pal((0o300, 0o710), (0o320, 0o641, 0o765), (0o200, 0o420), belt=0o000, boot=0o100),
    'dog': pal((0o200, 0o400), (0o210, 0o431, 0o653), (0o210, 0o431)),
    'blast': pal((0o400, 0o720), (0o222, 0o444, 0o666), (0o222, 0o444), skin=(0o510, 0o740, 0o773)),
}
KIND = {0: 'player', 1: 'player', 2: 'player', 14: 'gunner', 15: 'gunner', 16: 'gunner', 17: 'gunner', 18: 'runner', 19: 'runner',
        20: 'thrower', 21: 'thrower', 22: 'runner', 23: 'runner', 24: 'runner', 25: 'runner', 26: 'thrower', 27: 'thrower',
        28: 'hopper', 29: 'blast', 30: 'chief', 31: 'chief', 32: 'dog', 33: 'dog', 34: 'runner', 35: 'thrower'}


def rgb(c):
    return tuple((c >> s & 7) * 255 // 7 for s in (6, 3, 0))


def main():
    from PIL import Image
    n = 11
    im = Image.new('RGB', (n * 33 * 4, 5 * 26 * 4), (90, 150, 200))
    for i, (f, k) in enumerate(POSES):
        h, p = paint(f, k)
        q = Image.new('RGB', (32, 24), (90, 150, 200))
        for y in range(h):
            for x in range(32):
                if p[y][x]:
                    q.putpixel((x, y), rgb(PALETTES[KIND.get(f, 'player')][p[y][x]]))
        im.paste(q.resize((128, 96), 0), (i % n * 132, i // n * 104))
    os.makedirs('build/art', exist_ok=True)
    im.save('build/art/people.png')


if __name__ == '__main__':
    main()
