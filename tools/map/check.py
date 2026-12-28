#!/usr/bin/env python3
"""Checks map.json: decodes every item, writes the pictures and texts to build/map/, and lists what no item has."""
import json
import os
import sys

import levels
from orig import AT, MEM, TAPE, TOP, word, zigzag

OUT = os.path.join(TOP, 'build', 'map')
UNKNOWN = {}


def picture(name, rows):
    from PIL import Image
    im = Image.new('L', (8 * len(rows[0]), len(rows)))
    for y, r in enumerate(rows):
        for x in range(8 * len(r)):
            im.putpixel((x, y), 255 * (r[x >> 3] >> (7 - (x & 7)) & 1))
    im.save(os.path.join(OUT, name.replace('/', '-').replace(' ', '_') + '.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    items = json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))
    owned, bad, heads = [None] * len(TAPE), [], set()
    for i in items:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(TAPE):
                bad.append(i['id'] + ' is outside the file')
            for o in range(p['offset'], min(len(TAPE), p['offset'] + p['length'])):
                if owned[o]:
                    bad.append('%s and %s share %d' % (i['id'], owned[o], o))
                owned[o] = i['id']
        if 'address' not in i:
            continue
        a = int(i['address'], 16)
        heads.add(a)
        n = sum(p['length'] for p in i['pieces'])
        if AT[a] != i['pieces'][0]['offset']:
            bad.append(i['id'] + ' has another place in memory')
        if i['kind'] == 'zigzag':
            if n != i['width_bytes'] * i['height']:
                bad.append(i['id'] + ' has the wrong size')
            picture(i['id'], zigzag(a, i['width_bytes'], i['height']))
    # each block of the tape is whole
    at, blocks = 0, 0
    while at < len(TAPE):
        size, x = TAPE[at] | TAPE[at + 1] << 8, 0
        for v in TAPE[at + 2:at + 2 + size]:
            x ^= v
        if x:
            bad.append('block at %d has a wrong sum' % at)
        at += 2 + size
        blocks += 1
    # pointers lead to items
    for f in range(36):
        if MEM[0x5B41 + 4 * f]:
            for p in (word(0x5B3F + 4 * f), word(0xA080 + 2 * MEM[0x5B42 + 4 * f])):
                if owned[AT[p]] is None:
                    bad.append('frame %d leads to %04x, which has no item' % (f, p))
    # every byte that the stage scripts read is in an item, and the stages end
    read = set()
    for n, wide in ((0, 240), (1, 390), (2, 364), (3, 499)):
        s = levels.stage(n, read)
        if len(s) != wide:
            bad.append('stage %d has %d columns' % (n, len(s)))
    for a in read:
        if not (owned[AT[a]] or '').startswith('scenery/'):
            bad.append('a script reads %04x' % a)
    for s in range(4):
        r = word(0x5B37 + 2 * s)
        for k in range(7):
            if not 0x5C2D <= word(r + 2 * k) < 0x5E70:
                bad.append('stage %d list %d' % (s, k))
    for n in range(1, 10):
        a = word(0x5BDF + 2 * n)
        while MEM[a] != 255 and a < 0x5ECF:
            a += 1
        if not 0x5E70 <= a < 0x5ECF:
            bad.append('sound %d has no end' % n)
    print(len(items), 'items,', blocks, 'blocks,', len(bad), 'errors')
    for b in bad[:20]:
        print(' ', b)
    run, total = None, 0
    for o in range(len(TAPE) + 1):
        free = o < len(TAPE) and owned[o] is None
        if free and run is None:
            run = o
        elif not free and run is not None:
            adr = [a for a in range(65536) if AT[a] == run]
            d = TAPE[run:o]
            what = 'one value' if len(set(d)) == 1 else ''
            print('  no item: %d:%d at %04x %s' % (run, o - run, adr[0] if adr else 0, what))
            total += o - run
            run = None
    print(total, 'bytes in no item')
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
