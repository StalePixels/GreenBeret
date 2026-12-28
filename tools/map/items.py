#!/usr/bin/env python3
"""Writes map.json: every known thing in the tape, with its place in the file and in memory.

    python3 tools/map/items.py

The code is found by following it from its entries (dis.py). The rest is named here."""
import json
import os

import dis
import levels
from orig import MEM, TAPE, TOP, pieces, word

ENTRIES = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'entries.txt')
ITEMS, OWNED = [], {}


def add(name, kind, at, n, **more):
    for a in range(at, at + n):
        if a in OWNED:
            raise SystemExit('%s and %s both have %04x' % (name, OWNED[a], a))
        OWNED[a] = name
    ITEMS.append(dict({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': k} for o, k in pieces(at, n)],
                       'address': '0x%04X' % at}, **more))


def tape_parts():
    """What is on the tape beside the game's memory."""
    at = 0
    names = ['basic header', 'basic', 'loader header', 'loader', 'extra block', 'screen', 'block 1', 'block 2', 'block 3', 'block 4']
    for n in names:
        size = TAPE[at] | TAPE[at + 1] << 8
        ITEMS.append({'id': 'tape/' + n + ' start', 'kind': 'frame', 'pieces': [{'file': 1, 'offset': at, 'length': 3}]})
        if not n.startswith('block'):
            ITEMS.append({'id': 'tape/' + n, 'kind': 'screen' if n == 'screen' else 'loader',
                          'pieces': [{'file': 1, 'offset': at + 3, 'length': size - 2}]})
        ITEMS.append({'id': 'tape/' + n + ' sum', 'kind': 'frame', 'pieces': [{'file': 1, 'offset': at + 1 + size, 'length': 1}]})
        at += 2 + size


def main():
    tape_parts()
    # pictures
    seen = {}
    for f in range(36):
        at, half, out = word(0x5B3F + 4 * f), MEM[0x5B41 + 4 * f], MEM[0x5B42 + 4 * f]
        if half:
            seen.setdefault(at, []).append((f, half))
            seen.setdefault(word(0xA080 + 2 * out), []).append((-out, half))
    for at in sorted(seen):
        f, half = seen[at][0]
        for c in range(4):
            a = at + c * 8 * half
            if a + 8 * half <= 0xFEB0 and all(x not in OWNED for x in range(a, a + 8 * half)):
                add('figure/%s%02d copy %d' % ('frame ' if f >= 0 and at == word(0x5B3F + 4 * f) else 'outline ', abs(f), c), 'zigzag', a, 8 * half,
                    width_bytes=4, height=2 * half, used_by='0xA78F, from the table at 0x5B3F')
    for n in range(4):
        add('things/gyro %d' % n, 'zigzag', word(0xB7B2 + 2 * n), 224, width_bytes=7, height=32, used_by='0xAB60')
        add('things/parachute %d' % n, 'zigzag', word(0xB7BA + 2 * n), 224, width_bytes=7, height=32, used_by='0xAB60')
        add('things/nose %d' % n, 'zigzag', word(0xA0DC + 2 * n), 48, width_bytes=3, height=16, used_by='0xADB0')
        for k, m in enumerate(('outline', 'one', 'two')):
            add('things/mine %s %d' % (m, n), 'zigzag', word(0xA0D4 + 2 * n) + 0x60 * k, 18, width_bytes=3, height=6, used_by='0xAE39')
        add('things/shot %d' % n, 'zigzag', 0xCF54 + 8 * n, 8, width_bytes=2, height=4, used_by='0xAFA5')
    add('things/truck', 'zigzag', 0xC8B0, 280, width_bytes=7, height=40, used_by='0xAB60')
    add('things/truck again', 'zigzag', 0xC9C8, 280, width_bytes=7, height=40, used_by='0xAB60: to take the old one off')
    add('things/flame right', 'zigzag', 0xCB92, 56, width_bytes=7, height=8, used_by='0xAB60')
    add('things/flame left', 'zigzag', 0xCBCA, 56, width_bytes=7, height=8, used_by='0xAB60')
    for n, m in enumerate(('knife right', 'knife left', 'rocket right', 'rocket left', 'bomb', 'grenade')):
        add('things/' + m, 'pairs', word(0xA112 + 2 * n), 128, width_bytes=2, height=8, used_by='0xA8BA: four copies of outline and picture')
    add('scenery/characters', 'characters', 0x7048, 0x7D00 + 0x60 * 8 - 0x7048, used_by='0x6692. 0x7D00 is also the letters, less 0x20')
    # the tables
    for name, at, n, use in (
            ('table/panel column', 0x5B27, 16, 'the next column: colours, characters'), ('table/stages', 0x5B37, 8, '4 records at 0x5BF5'),
            ('table/frames', 0x5B3F, 144, '36 frames: picture, half its height, outline'), ('table/gyros', 0x5BCF, 18, '3 records of speed'),
            ('table/sounds', 0x5BE1, 20, 'a row of bytes for each sound'), ('table/stage records', 0x5BF5, 56, '7 lists for each stage'),
            ('table/ladders', 0x5C2D, 0x5CE5 - 0x5C2D, ''), ('table/floors', 0x5CE5, 0x5DB5 - 0x5CE5, ''),
            ('table/mines and parachutes', 0x5DB5, 0x5E0B - 0x5DB5, ''), ('table/throwers and chiefs', 0x5E0B, 0x5E70 - 0x5E0B, ''),
            ('table/sound bytes', 0x5E70, 0x5ECF - 0x5E70, ''), ('table/steps', 0x5ECF, 10, 'x and frame for left and right, then two bytes of work'),
            ('table/keys', 0x61A3, 64, 'what the player does for each of 32 key states'), ('table/text calls', 0x67E2, 0x6824 - 0x67E2, ''),
            ('table/script calls', 0x6824, 24, ''), ('scenery/objects', 0x683C, 0x6890 - 0x683C, 'the scripts of the objects'),
            ('scenery/object scripts', 0x6890, 0x6D35 - 0x6890, ''), ('scenery/script pairs', 0x6D77, 32, ''),
            ('scenery/work', 0x6D97, 0x6DF9 - 0x6D97, 'places, stacks and counts'), ('scenery/stage scripts', 0x6DF9, 0x7048 - 0x6DF9, ''),
            ('text/key names', 0x828A, 40, ''), ('text/key sets', 0x82B2, 52, ''), ('table/state', 0xA000, 0x173, 'the state of a game'),
            ('text/stage names', 0xA304, 48, ''), ('text/best score', 0xA530, 6, ''), ('table/wave', 0xCAE0, 0xCB92 - 0xCAE0, 'half of a wave'),
            ('table/key rows', 0xC348, 6, '')):
        add(name, 'table', at, n, used_by=use)
    # the code
    ent = [int(x, 16) for x in open(ENTRIES).read().split()]
    code, _ = dis.follow(MEM, ent, lo=0x5B00, hi=0xFEB0)
    run = None
    for a in range(0x5B00, 0xFEB1):
        inside = False
        if a not in OWNED:
            inside = any((a - k) in code and code[a - k][0] > k and all((a - j) not in OWNED for j in range(k + 1)) for k in range(4))
        if inside and run is None:
            run = a
        elif not inside and run is not None:
            add('code/%04x' % run, 'code', run, a - run)
            run = None
    # texts that follow a call, and tables among the code
    for name, at, n in (
            ('text/off 1', 0x5F06, 3), ('text/mission done', 0x5F0F, 57), ('text/off 2', 0x5F52, 3), ('text/letters again', 0x6488, 6),
            ('text/authors', 0x805E, 34), ('text/control', 0x80D5, 26), ('text/choose keys', 0x814E, 20), ('text/keys so far', 0x81AE, 4),
            ('text/happy', 0x81D1, 18), ('text/stab to start', 0xA195, 24), ('text/game over', 0xA1C1, 9), ('text/off 3', 0xA21A, 3),
            ('text/rescue', 0xA236, 44), ('text/play', 0xA278, 10), ('text/panel', 0xA4E1, 23), ('text/lives', 0xA5C5, 6),
            ('text/one life', 0xA5D2, 11), ('text/life off', 0xA5E3, 2), ('text/gun icons', 0xB0AE, 86), ('text/gun icon call', 0xB994, 5),
            ('table/knife places', 0x6032, 8), ('table/panel shapes', 0x6679, 8), ('table/key found', 0x8219, 1), ('table/key names less 5', 0x8285, 1),
            ('table/picture place', 0xA78D, 2), ('table/small copies', 0xA8B6, 4), ('table/shot steps', 0xAF38, 12), ('table/ladder ends', 0xB120, 6),
            ('table/gun places', 0xB15F, 30), ('table/floor lines', 0xB361, 3), ('table/parachute fall', 0xB460, 19), ('table/turns', 0xB491, 2),
            ('table/guns', 0xB791, 113), ('table/gun hits', 0xB8D2, 6), ('table/points', 0xB9DF, 28), ('table/hop', 0xBBDD, 8),
            ('table/foe calls', 0xBD21, 34), ('table/foe kinds', 0xBF13, 4), ('table/end calls', 0xC10D, 4), ('table/end again calls', 0xC135, 8),
            ('code/c157', 0xC157, 14), ('table/end limits', 0xC192, 12), ('table/mine hits', 0xC212, 8), ('table/end first calls', 0xC24B, 8)):
        add(name, 'text' if name.startswith('text') else 'code' if name.startswith('code') else 'table', at, n)
    ITEMS.sort(key=lambda i: i['pieces'][0]['offset'])
    with open(os.path.join(TOP, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()
