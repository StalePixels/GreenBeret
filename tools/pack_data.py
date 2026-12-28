#!/usr/bin/env python3
"""Makes data/game.bin, our own data that goes after the program in the NEX, and src/game/data.h with its places.

A picture over the original's is stored as the difference from the original, so nothing of it can be seen without the
player's file. A tile of the scenery is XORed with the original's character, 255 for a set bit. A figure has a half byte
for each pixel, XORed with the original's own picture: 0 for nothing, 1 for dark and 2 for light."""
import os
import struct
import sys

import numpy as np

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(TOP, 'tools', 'art'), os.path.join(TOP, 'tools', 'map')]
import hills                                                    # noqa: E402
import levels                                                   # noqa: E402
import people                                                   # noqa: E402
import ramps                                                    # noqa: E402
import stages                                                   # noqa: E402
import things                                                   # noqa: E402

PAGE = 8192


def two_bytes(c):
    """A colour of 9 bits as the hardware takes it: RRRGGGBB, then the low bit of blue."""
    return bytes((c >> 1, c & 1))


def ground(n):
    """8 lines of ground, 32 pixels long. Drawn from nothing."""
    looks = [('grass', 'earth'), ('stone', 'iron'), ('grass', 'earth'), ('earth', 'earth')]
    top, low = looks[n]
    out = np.zeros((8, 32), np.uint8)
    for y in range(8):
        for x in range(32):
            k = (x * 7 + y * 13 + (x * y) % 5) % 8
            if y == 0:
                v = ramps.index(top, 6 if k < 5 else 7)
            elif y < 3:
                v = ramps.index(top, 5 - y + (k < 2))
            else:
                v = ramps.index(low, 4 - y // 2 + (k == 3) + (k == 6 and y < 6))
            if n == 1 and (x % 16 == 15 or y == 4):
                v = ramps.index('iron', 1)
            out[y, x] = v
    return out


def stage(n):
    """columns, tiles | first tile of each character | which of them, for each cell | tiles | the ground"""
    s = stages.paint(n)
    cells = s.cells
    groups = {}
    where = []
    for x, (cs, _, second, _) in enumerate(cells):
        for y in range(8):
            code = cs[y] + 256 * second
            t = s.out[8 * y:8 * y + 8, 8 * x:8 * x + 8].tobytes()
            g = groups.setdefault(code, {})
            where.append((code, g.setdefault(t, len(g))))
    first, count, tiles = [0] * 512, 0, bytearray()
    for code in sorted(groups):
        first[code] = count
        count += len(groups[code])
        ink = np.unpackbits(np.frombuffer(levels.char(code & 255, code >> 8), np.uint8)) * 255
        for t in groups[code]:
            tiles += (np.frombuffer(t, np.uint8) ^ ink).tobytes()
        assert len(groups[code]) < 256
    g = ground(n if n != 'intro' else 2)
    strip = b''.join(g[:, x:x + 8].tobytes() for x in range(0, 32, 8))
    head = struct.pack('<HH', len(cells), count) + struct.pack('<512H', *first)
    print('stage', n, len(cells), 'columns,', count, 'tiles, most of one character', max(map(len, groups.values())))
    return head + bytes(v for _, v in where), bytes(tiles) + strip


def halves(rows, base):
    """4 bits for each pixel, XORed with the classes in base."""
    out = bytearray()
    for r, b in zip(rows, base):
        for i in range(0, len(r), 2):
            out.append((r[i] ^ b[i]) << 4 | r[i + 1] ^ b[i + 1])
    return bytes(out)


def figures():
    """For each pose 32 x 32: the difference, in rows."""
    out = b''
    for f, k in people.POSES:
        h, p = people.paint(f, k)
        _, c = people.classes(f, k)
        full = halves(p + [[0] * 32] * (32 - h), c + [[0] * 32] * (32 - h))
        assert len(full) == 512
        out += full
    return out


def objects():
    out, sizes = b'', []
    for name, a, b, pal, c in things.shapes():
        p = things.paint(name, c)
        base = [[v if v < 3 else 0 for v in r] for r in c]
        out += halves(p, base)
        sizes.append((name, a, b))
    return out, sizes


def country(n):
    """tiles | the colours of 136 lines | 16 colours | tiles of 4 bits | 17 x 40 cells of 2 bytes, less the first tile"""
    im = hills.country(n)
    t, cells = hills.tiles(im)
    out = struct.pack('<H', len(t))
    out += b''.join(two_bytes(c) for c in hills.sky(n))
    out += b''.join(two_bytes(c) for c in [0] + hills.COLOURS[n] + [0])
    for tile in t:
        for r in tile:
            out += bytes(r[i] << 4 | r[i + 1] for i in range(0, 8, 2))
    out += b''.join(struct.pack('<H', i | (m & 1) << 11 | (m & 2) << 9) for i, m in cells)
    print('country', n, len(t), 'tiles')
    return out


def main():
    items = {}
    items['colours'] = b''.join(two_bytes(c) for c in ramps.colours())
    pals = [people.PALETTES[k] for k in ('player', 'runner', 'gunner', 'hopper', 'thrower', 'chief', 'dog', 'blast')]
    pals += [things.PALETTES[k] for k in ('machine', 'chute', 'fire')]
    items['sprites'] = b''.join(two_bytes(c) for p in pals for c in p)
    for n in range(4):
        items['country%d' % n] = country(n)
    items['figures'] = figures()
    items['objects'], sizes = objects()
    for n in (0, 1, 2, 3, 'intro'):
        a, b = stage(n)
        items['map%s' % (4 if n == 'intro' else n)] = a
        items['tiles%s' % (4 if n == 'intro' else n)] = b
    blob, places = bytearray(), {}
    for k, v in items.items():
        if k.startswith('tiles') or len(v) > PAGE - len(blob) % PAGE:   # an item that fits in a page stays in one
            blob += bytes(-len(blob) % PAGE)
        places[k] = len(blob)
        blob += v
    blob += bytes(-len(blob) % 512)
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    with open(os.path.join(TOP, 'data', 'game.bin'), 'wb') as f:
        f.write(blob)
    with open(os.path.join(TOP, 'src', 'game', 'data.h'), 'w') as f:
        f.write('/* Written by tools/pack_data.py. Places in data/game.bin: pages of 8K from PAGE_DATA, and offsets. */\n'
                '#ifndef DATA_H\n#define DATA_H\n\n')
        f.write('#define DATA_SIZE %dUL\n#define DATA_PAGES %d\n\n' % (len(blob), (len(blob) + PAGE - 1) // PAGE))
        for k, at in places.items():
            f.write('#define D_%s_PAGE %d\n#define D_%s_AT 0x%04X\n' % (k.upper(), at // PAGE, k.upper(), at % PAGE))
        f.write('\n#define N_POSES %d\n' % len(people.POSES))
        at = 0
        for i, (name, a, b) in enumerate(sizes):
            f.write('#define T_%s %d\n' % (name.upper().replace(' ', '_'), i))
            at += a * b
        f.write('#define N_THINGS %d\n#define THING_TILES %d\n\n#endif\n' % (len(sizes), at))
    print(len(blob), 'bytes,', (len(blob) + PAGE - 1) // PAGE, 'pages')


if __name__ == '__main__':
    main()
