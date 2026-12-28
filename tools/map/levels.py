"""The scenery of a stage. Two scripts write it a column of characters at a time: one for
the upper four rows and one for the lower four. docs/map.md has the commands."""
from orig import MEM, word

START = 0x6D77                  # eight words for a script pair, 16 bytes in each record
SUBS = 0x683C                   # the scripts that command 3 calls


class Script:
    def __init__(self, at, seen):
        self.at, self.stack, self.loops = at, [], []
        self.subs = []          # the numbers of the scripts that are running
        self.attr, self.seen = [0] * 4, seen

    def byte(self):
        v = MEM[self.at]
        self.seen.add(self.at)
        self.at += 1
        return v

    def column(self, world):
        out, sub = [], None
        while len(out) < 4:
            c = self.byte()
            if c >= 0x20:
                out.append(c)
                sub = self.subs[-1] if self.subs else None
            elif c == 0:
                return None
            elif c == 1:
                self.attr = [self.byte() for _ in range(4)]
            elif c == 2:
                self.attr[len(out)] = self.byte()
            elif c == 3:
                n = self.byte()
                self.seen.update((SUBS + 2 * n, SUBS + 2 * n + 1))
                self.stack.append(self.at)
                self.subs.append(n)
                self.at = word(SUBS + 2 * n)
            elif c == 4:
                if not self.stack:      # past the first script: the original finds a 0 there
                    return None
                self.at = self.stack.pop()
                self.subs.pop()
            elif c == 5:
                lo = self.byte()
                to = lo | self.byte() << 8
                self.stack.append(self.at)
                self.subs.append(None)
                self.at = to
            elif c == 6:
                out += [0x2B] * (4 - len(out))
            elif c == 7:
                self.loops.append([self.byte(), self.at])
            elif c == 8:
                self.loops[-1][0] -= 1
                if self.loops[-1][0] & 255:
                    self.at = self.loops[-1][1]
                else:
                    self.loops.pop()
            elif c == 9:
                out += [self.byte()] * (4 - len(out))
            elif c == 10:
                world.second = not world.second
            elif c == 11:
                self.attr = [self.byte()] * 4
            else:
                raise SystemExit('command %02x at %04x' % (c, self.at - 1))
        self.sub = sub
        return out


class World:
    second = False


def stage(n, seen=None):
    """[(8 characters, 8 attributes, second set of characters, (upper object, lower object))]
    from left to right. An object is the number of the script that wrote the column."""
    seen = set() if seen is None else seen
    if n == 'intro':
        a, b = 0x708D, 0x70DC
    else:
        a, b = word(0x6D87 + 4 * n), word(0x6D87 + 4 * n + 2)
    w, up, low, out = World(), Script(a, seen), Script(b, seen), []
    while True:
        u = up.column(w)
        l = u and low.column(w)
        if not l:
            return out
        out.append((u + l, list(up.attr) + list(low.attr), w.second, (up.sub, low.sub)))


def char(c, second):
    a = (0x7748 if second else 0x7048) + 8 * c
    return bytes(MEM[a:a + 8])


if __name__ == '__main__':
    import os
    from PIL import Image
    from orig import TOP
    os.makedirs(os.path.join(TOP, 'build', 'map'), exist_ok=True)
    C = [(0, 0, 0), (0, 0, 205), (205, 0, 0), (205, 0, 205), (0, 205, 0), (0, 205, 205), (205, 205, 0), (205, 205, 205)]
    for n in (0, 1, 2, 3, 'intro'):
        s = stage(n)
        im = Image.new('RGB', (8 * len(s), 64))
        for x, (cs, at, f, _) in enumerate(s):
            for y in range(8):
                g, t = char(cs[y], f), at[y]
                k = 255 / 205 if t & 64 else 1
                ink, paper = [tuple(int(v * k) for v in C[q]) for q in (t & 7, t >> 3 & 7)]
                for i in range(64):
                    im.putpixel((x * 8 + (i & 7), y * 8 + (i >> 3)), ink if g[i >> 3] & 128 >> (i & 7) else paper)
        w = 640
        rows = (im.width + w - 1) // w
        o = Image.new('RGB', (w, rows * 70), (90, 0, 90))
        for r in range(rows):
            o.paste(im.crop((r * w, 0, min((r + 1) * w, im.width), 64)), (0, r * 70))
        o = o.resize((o.width * 2, o.height * 2), 0)
        o.save(os.path.join(TOP, 'build', 'map', 'stage-%s.png' % n))
        keys = {(c, f, a) for cs, at, f, _ in s for c, a in zip(cs, at)}
        print(n, len(s), 'columns', len(keys), 'char+colour', len({k[:2] for k in keys}), 'chars', sorted({k[2] for k in keys}))
