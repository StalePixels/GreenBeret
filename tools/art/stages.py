"""Paints the scenery of the stages over the original's own, in whole pictures.

    python3 tools/art/stages.py [show]

paint(n) gives a picture of indexes, 64 lines high, for the stage n (0 to 3, or 'intro'). `show` writes previews to
build/art/. tools/pack_data.py cuts the pictures into tiles."""
import os
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'map')]
import levels                                                    # noqa: E402
from ramps import CLEAR, index                                   # noqa: E402

SKIES = (0x68, 0x70)            # the colours of open sky


def look(a, dy, dx, fill=0):
    """a, moved: the value of the neighbour at (dy, dx)."""
    o = np.full_like(a, fill)
    h, w = a.shape
    o[max(0, -dy):h - max(0, dy), max(0, -dx):w - max(0, dx)] = a[max(0, dy):h - max(0, -dy), max(0, dx):w - max(0, -dx)]
    return o


class Scene:
    def __init__(self, n):
        self.n = n
        cells = levels.stage(n)
        self.cells = cells = cells[:28] if n == 'intro' else cells
        w = 8 * len(cells)
        self.bits = np.zeros((64, w), np.uint8)
        self.attr = np.zeros((64, w), np.uint8)
        self.code = np.zeros((64, w), np.int16)
        self.obj = np.full((64, w), -1, np.int8)
        for x, (cs, at, second, sub) in enumerate(cells):
            for y in range(8):
                g = levels.char(cs[y], second)
                self.attr[8 * y:8 * y + 8, 8 * x:8 * x + 8] = at[y]
                self.code[8 * y:8 * y + 8, 8 * x:8 * x + 8] = cs[y] + 256 * second
                s = sub[y >> 2]
                self.obj[8 * y:8 * y + 8, 8 * x:8 * x + 8] = -1 if s is None else s
                for i in range(8):
                    for j in range(8):
                        self.bits[8 * y + i, 8 * x + j] = g[i] >> (7 - j) & 1
        self.out = np.zeros((64, w), np.uint8)
        self.sky = self.flood()
        self.shapes()

    def flood(self):
        """Paper that joins the top of the picture, in the colours of the sky."""
        free = (self.bits == 0) & np.isin(self.attr, SKIES)
        sky = np.zeros_like(free)
        sky[0] = free[0]
        o, x = self.obj, np.arange(free.shape[1])
        if self.n == 0:                         # below the missiles, and between the wheels
            sky[27:31] |= free[27:31] & (o[27:31] == 22)
            sky[58:] |= free[58:] & (o[58:] == 23)
        if self.n == 2:                         # below the arch
            free |= (self.bits == 0) & (self.attr == 0x28) & (x >= 336 * 8)
            sky[60:] |= free[60:] & (x >= 336 * 8)
        while True:
            more = (sky | look(sky, 1, 0) | look(sky, -1, 0) | look(sky, 0, 1) | look(sky, 0, -1)) & free
            if (more == sky).all():
                return sky
            sky = more

    def shapes(self):
        b = self.bits
        u, d, l, r = [look(b, *v, fill=0) for v in ((-1, 0), (1, 0), (0, -1), (0, 1))]
        self.u, self.d, self.l, self.r = u, d, l, r
        n = (u != b).astype(int) + (d != b) + (l != b) + (r != b)
        self.checks = n >= 4                    # a pixel of a checker pattern
        c = self.checks
        near = look(c, -1, 0) | look(c, 1, 0) | look(c, 0, -1) | look(c, 0, 1)
        self.checks = c & near | (n == 3) & near & (look(c, -1, 0).astype(int) + look(c, 1, 0) + look(c, 0, -1) + look(c, 0, 1) >= 2)
        ink = b.astype(int)
        self.mass = sum(look(ink, y, x, 1) for y in (-1, 0, 1) for x in (-1, 0, 1)) == 9      # ink with ink all round
        flat = 1 - ink
        self.plain = sum(look(flat, y, x, 1) for y in (-1, 0, 1) for x in (-1, 0, 1)) == 9
        self.y, self.x = np.mgrid[0:b.shape[0], 0:b.shape[1]]

    def put(self, where, ramp, step):
        s = np.broadcast_to(np.clip(step, 0, 7), self.out.shape).astype(int)
        self.out[where] = (index(ramp, 0) + s)[where]

    def solid(self, where, light, dark, base=4, line=0, mix=None, slope=0, mass=1, top=0):
        """A thing with lit faces (paper) in ramp `light` and lines and holes (ink) in `dark`.
        slope: steps lost from the top line `top` to 32 lines below it."""
        fall = -((self.y - top) * slope // 32) if slope else 0
        paper, ink = where & (self.bits == 0), where & (self.bits == 1)
        face = base + fall + self.u.astype(int) - self.d + (self.l & ~self.r & 1) * 0
        self.put(paper, light, face)
        edge = line + ((self.u == 0) & (self.d == 0)).astype(int)
        self.put(ink, dark, edge)
        self.put(ink & self.mass, dark, mass)
        mid = where & self.checks
        self.put(mid, mix or light, base - 2 + fall)

    def clear(self):
        self.out[self.sky] = CLEAR


def trees(s, w):
    ink = w & (s.bits == 1)
    lit = (s.u == 0).astype(int) + (s.l == 0) * 2 - (s.r == 0)
    s.put(ink, 'tree', 2 + lit)
    s.out[w & (s.bits == 0)] = CLEAR
    # gaps deep in the wood are dark
    deep = sum(look(s.bits.astype(int), y, x, 0) for y in (-1, 0, 1) for x in (-2, -1, 0, 1, 2))
    s.put(w & (s.bits == 0) & (deep >= 6), 'tree', 1)


def earth(s, w, top):
    """Terraces of soil and stones, with grass on the edge of each."""
    p, i = w & (s.bits == 0), w & (s.bits == 1)
    line = (s.y - top) % 8
    s.put(p, 'earth', 5 - line // 3)
    s.put(i, 'earth', 2 - line // 4 + (s.u == 0))
    s.put(i & s.mass, 'earth', 0)
    turf = w & (s.y - top < 5)
    s.put(turf & (s.bits == 0), 'grass', 6 - (s.y - top))
    s.put(turf & (s.bits == 1), 'grass', 3 - (s.y - top) // 2)


def bricks(s, w, ramp='brick'):
    p, i = w & (s.bits == 0), w & (s.bits == 1)
    row, col = s.y // 4, s.x // 8 + (s.y // 4 & 1)
    tone = (row * 7 + (s.x + 4 * (row & 1)) // 8 * 5) % 5
    s.put(p, ramp, 3 + (tone == 1) - (tone == 3) + s.u - s.d)
    s.put(i, 'mortar', 1 + (s.u == 1))
    return col


def ladder(s, w):
    p, i = w & (s.bits == 0), w & (s.bits == 1)
    s.put(p, 'steel', 5 + s.u - s.d)
    s.put(i, 'iron', 1)
    s.put(w & s.checks, 'iron', 3)


def is_ladder(s):
    """The ladders have characters of their own: find them by their place in the tables."""
    out = np.zeros_like(s.sky)
    if s.n == 'intro':
        return out
    at = levels.word(levels.word(0x5B37 + 2 * s.n))
    while True:
        v = levels.word(at)
        at += 2
        if v == 0xFFFF:
            return out
        y0, y1 = ((32, 64), (0, 32), (0, 64))[v >> 14]
        c = (2 * (v & 0x3FFF) - 1) // 8         # a man 24 pixels wide stands in the middle of it
        out[y0:y1, 8 * c:8 * (c + 2)] = True


def paint(n):
    s = Scene(n)
    o, up = s.obj, s.y < 32
    every = np.ones_like(s.sky)
    s.solid(every, 'steel', 'iron', slope=1)
    m = lambda *subs: np.isin(o, subs)
    dim = s.attr == 0x28

    if n == 0:
        s.solid(m(0), 'steel', 'iron', 4, slope=1)
        s.put(m(0) & s.mass, 'iron', 1)
        pier = m(2) | (o == -1) & ~up & (s.x < 660)
        s.solid(pier & (s.attr == 0x38), 'stone', 'iron', 5)
        s.solid(~up & (s.x < 576) & (s.attr == 0x78), 'steel', 'iron', 5)
        s.put(~up & dim & (s.bits == 0), 'shade', 6 - (s.y - 40) // 8)
        s.put(~up & dim & (s.bits == 1), 'shade', 1)
    if n == 1:
        s.solid(m(37), 'steel', 'iron', 4, slope=2)
        s.put(m(37) & s.mass, 'shade', 1 + (s.y > 24))
        for c in (15, 37, 59, 81, 103, 271, 293):       # round tanks: the light is left of the middle
            w = up & (s.x >= 8 * c) & (s.x < 8 * c + 48)
            side = np.abs(s.x - (8 * c + 18))
            hoop = (s.bits == 1) & look(s.bits, 0, 1) & look(s.bits, 0, -1) & (s.u == 0)
            dot = (s.bits == 1) & (side < 14)
            s.put(w, 'ochre', 7 - side // 5 - 2 * hoop - 2 * (dot & ~hoop))
            s.put(w & ((s.x == 8 * c) | (s.x == 8 * c + 47)), 'ochre', 0)
        s.solid(m(38), 'steel', 'iron', 4)
        s.solid(m(21), 'wood', 'wood', 5, line=1)
        s.solid((s.attr == 0x30) & ~up, 'ochre', 'ochre', 5)
        s.put(~up & dim & (s.bits == 0), 'shade', 4)
        s.put(~up & dim & (s.bits == 1), 'shade', 1)
        s.put(~up & dim & (s.bits == 0) & (s.y < 36), 'steel', 5)
        col = s.x // 8
        box = np.zeros_like(col) - 1
        gap = np.zeros_like(s.sky)
        for first, last in ((111, 150), (175, 214), (239, 270), (301, 349)):
            here = (col >= first) & (col < last)
            box[here] = ((col - first) // 8 + 3 * (s.y // 32) + first)[here]
            gap |= here & ((col - first) % 8 == 7)
        for t, r in enumerate(('rust', 'navy', 'army', 'ochre')):
            w = (box >= 0) & (box % 4 == t)
            s.put(w & (s.bits == 0), r, 5 - s.y % 32 // 12)
            s.put(w & (s.bits == 1), r, 2 - s.y % 32 // 20)
        s.put(gap, 'shade', 1)
        s.solid(m(41), 'olive', 'iron', 5, slope=1)
        sub = (s.x >= 348 * 8)
        s.put(sub & dim & (s.bits == 0), 'sea', 5 - (s.y - 48) // 4)
        s.put(sub & (s.bits == 1), 'iron', 1 + 3 * (s.u == 0))
        s.put(sub & s.mass, 'iron', 2 - (s.y > 56))
        s.solid(sub & (s.attr != 0x28), 'steel', 'iron', 4, line=1)
        s.put(sub & (s.attr != 0x28) & s.mass, 'iron', 2)
    if n == 2:
        s.solid(m(10) | (o == -1) & up, 'steel', 'iron', 4, slope=1)
        s.put(m(10) & s.mass, 'shade', 1)
        bricks(s, (s.attr == 0x50))
        fence = m(11, 12, 13, 14)
        s.put(fence & (s.bits == 1), 'steel', 4 + (s.u == 0) - (s.d == 0))
        s.out[fence & (s.bits == 0)] = CLEAR
        mesh = (s.x >= 137 * 8) & (s.x < 234 * 8) & (o == -1)
        s.put(mesh & (s.bits == 1), 'steel', 4 + (s.u == 0) - (s.d == 0))
        s.out[mesh & (s.bits == 0)] = CLEAR
        for c in range(137, 234):               # the boards
            if o[40, 8 * c] == 12 and o[40, 8 * c - 1] != 12:
                w = (s.x >= 8 * c) & (s.x < 8 * c + 24) & (s.y >= 41) & (s.y < 57)
                s.put(w & (s.bits == 0), 'white', 6)
                s.put(w & (s.bits == 1), 'brick', 2)
                s.put(w & (s.bits == 1) & (s.y < 47), 'rust', 3)
        s.solid(s.x >= 336 * 8, 'steel', 'iron', 4, slope=1)
        s.put((s.x >= 336 * 8) & (s.attr == 0x28) & (s.bits == 0), 'steel', 2)
    if n == 3:
        s.solid(m(16, 17) | (o == -1) & (s.attr == 0x38) & (s.x < 1150), 'wood', 'wood', 6, line=3, mass=2)
        s.solid(m(39, 40), 'olive', 'iron', 5, slope=1)
        s.put((s.x < 1120) & (s.attr == 0x38) & (s.bits == 0) & (s.u == 1) & (s.d == 1), 'wood', 5)
        block = ((s.y - 16) % 12 == 11) | ((s.x + (s.y - 16) // 12 * 16) % 32 == 31)
        s.solid(m(33, 34), 'stone', 'stone', 6, line=1, slope=1)
        s.put(m(33, 34) & s.plain & block & (s.y > 30), 'stone', 4)
        s.solid(m(35) | (s.attr == 0x38) & (s.x > 2100), 'stone', 'iron', 5, slope=1)
        s.solid(m(32), 'white', 'iron', 6, slope=1)
        bricks(s, s.attr == 0x50)
    if n == 'intro':
        bricks(s, every)
        return s
    trees(s, m(26, 27, 30, 31, 28, 29, 25, 15) & (s.attr != 0x78) & (s.attr != 0x38))
    earth(s, m(24, 25, 28, 29, 15) & np.isin(s.attr, (0x78, 0x38)), 32)
    s.solid(m(22), 'white', 'iron', 6, slope=0)
    s.solid(m(23), 'army', 'rubber', 5, slope=1)
    s.solid(m(23) & (s.attr == 0x68), 'army', 'rubber', 6, slope=1)
    s.solid(m(23) & (s.attr == 0x68) & (s.y < 44) & ((s.x // 8 - 112) % 17 > 10), 'glass', 'rubber', 5)
    s.put(m(22) & (s.bits == 0) & (s.y < 25) & ((s.x // 8 - 112) % 17 >= 14), 'rust', 5 + s.u - s.d)
    s.solid(m(3, 4), 'white', 'iron', 5)
    mid = np.abs((s.x // 8 - 185) % 15 * 8 + s.x % 8 - 24)
    s.put(m(3) & (s.bits == 0) & (s.y > 14) & (mid > 10), 'rust', 4 + s.u - s.d)
    s.put(s.mass & (o == -1) & (np.isin(s.attr, (0x38, 0x78))) & ~up & ~((n == 3) & (s.x < 1120)), 'stone', 1 + (s.y % 8 == 0) + (s.l == 0))
    s.solid(m(5), 'ochre', 'iron', 5)
    if n == 1:
        s.put(gap & ~is_ladder(s), 'shade', 1)
    ladder(s, is_ladder(s) & ~s.sky & ~((n == 3) & (s.x < 1120)) & ~((n == 2) & (s.y < 32) & (s.bits == 0)))
    s.clear()
    return s


def sheet(s, name, back=(90, 150, 200)):
    from PIL import Image
    from ramps import colours, rgb
    pal = [rgb(c) for c in colours()]
    pal[CLEAR] = back
    w = s.out.shape[1]
    a = np.array(pal, np.uint8)[s.out]
    n = (w + 479) // 480
    im = np.zeros((n * 68, 480, 3), np.uint8)
    for i in range(n):
        p = a[:, i * 480:(i + 1) * 480]
        im[i * 68:i * 68 + 64, :p.shape[1]] = p
    out = os.path.join(HERE, '..', '..', 'build', 'art')
    os.makedirs(out, exist_ok=True)
    im = Image.fromarray(im)
    im.resize((im.width * 3, im.height * 3), 0).save(os.path.join(out, 'stage-%s.png' % name))


if __name__ == '__main__':
    for n in (0, 1, 2, 3, 'intro'):
        if len(sys.argv) < 3 or sys.argv[2] == str(n):
            sheet(paint(n), n)
