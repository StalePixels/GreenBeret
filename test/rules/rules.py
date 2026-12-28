#!/usr/bin/env python3
"""The rules beside the original's own code: all stages, with many random players.

    rules.py [SEEDS [PASSES]]           4 and 8000 when they are left out

It needs the original in original/ and a C compiler. Its output goes to build/test/."""
import itertools
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
sys.dont_write_bytecode = True
import levels                                                   # noqa: E402
import orig                                                     # noqa: E402

# as in compare.c: 1 cannot be hit, 4 finds guns, 16 lives never end, 32 never lies down
MODES = (0, 5, 20, 33, 37, 52)


def main():
    seeds = int(sys.argv[1]) if len(sys.argv) > 1 else 4
    passes = sys.argv[2] if len(sys.argv) > 2 else '8000'
    os.makedirs(OUT, exist_ok=True)
    memory, exe = os.path.join(OUT, 'memory.bin'), os.path.join(OUT, 'compare')
    with open(memory, 'wb') as f:
        f.write(orig.MEM)
    subprocess.run(['cc', '-O1', '-w', '-std=gnu99', '-DHOST', '-fsanitize=address,undefined', '-I' + os.path.join(TOP, 'src'), '-o', exe]
                   + [os.path.join(TOP, n) for n in ('test/rules/compare.c', 'src/rules/rules.c', 'src/game/state.c')], check=True)
    columns = ','.join(str(len(levels.stage(n))) for n in range(4))

    def one(case):
        seed, mode, stage = case
        r = subprocess.run([exe, memory, str(stage), str(seed), passes, str(mode), columns], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True)
        return case, r.returncode, r.stdout
    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as pool:
        got = list(pool.map(one, itertools.product(range(1, seeds + 1), MODES, range(5))))
    bad = [g for g in got if g[1]]
    for case, _, text in bad[:10]:
        print('seed %d mode %d stage %d:' % case, '\n  '.join(text.split('\n')[:8]))
    print('%d games, %d not equal, %d stop where the original falls through the ground, %d stages ended' % (
        len(got), len(bad), sum('falls' in g[2] for g in got),
        sum(int(g[2].split('cleared ')[1].split(',')[0]) for g in got if 'cleared ' in g[2])))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
