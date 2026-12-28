#!/usr/bin/env python3
"""Plays the stages on the Next side by side, each from its start with keys at random, and then the same keys in the
rules on this computer. The state after each pass must be equal.

    play.py [PASSES]            1200 when it is left out. The variables are those of next.py."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import levels                                                   # noqa: E402
import orig                                                     # noqa: E402


def main():
    passes = int(sys.argv[1]) if len(sys.argv) > 1 else 1200
    os.makedirs(OUT, exist_ok=True)
    memory, exe = os.path.join(OUT, 'memory.bin'), os.path.join(OUT, 'replay')
    with open(memory, 'wb') as f:
        f.write(orig.MEM)
    subprocess.run(['cc', '-O1', '-w', '-fpack-struct', '-std=gnu99', '-DHOST', '-I' + os.path.join(TOP, 'src'), '-o', exe,
                    os.path.join(HERE, 'replay.c'), os.path.join(TOP, 'src/rules/rules.c'), os.path.join(TOP, 'src/game/state.c')], check=True)
    places = subprocess.run([exe, 'size'], stdout=subprocess.PIPE, text=True).stdout.split()
    columns = ','.join(str(len(levels.stage(n))) for n in range(4))

    def one(stage):
        tag = 'play%d' % stage
        a = subprocess.run([sys.executable, os.path.join(HERE, 'next.py'), 'play', str(50 + passes * 3 // 50 * 2), 'tag=' + tag,
                            'keys=22:3:0.5,26:0:0.5', 'stage=%d' % stage, 'seed=%d' % (stage + 5), 'passes=%d' % passes] + places, stdout=subprocess.PIPE, text=True)
        log = os.path.join(OUT, 'work', tag, 'play.log')
        b = subprocess.run([exe, memory, log, str(stage), columns], stdout=subprocess.PIPE, text=True)
        return b.returncode, 'stage %d: %s | %s' % (stage, b.stdout.strip(), a.stdout.strip().split('\n')[-1])
    with ThreadPoolExecutor(4) as pool:
        got = list(pool.map(one, range(4)))
    for bad, text in got:
        print('BAD  ' if bad else 'equal', text)
    return any(b for b, _ in got)


if __name__ == '__main__':
    sys.exit(main())
