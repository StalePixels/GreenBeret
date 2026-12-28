#!/usr/bin/env python3
"""Runs the program on the emulated Next from NextZXOS, with a Lua probe.

    next.py PROBE [SECONDS] [key=value ...]

Variables of the shell: GREENBERET_HARNESS, the folder of pinesy-harness; PINESY_HARNESS_IMAGES, a folder for the
copies of the SD card; GREENBERET_BUILD, debug or release (release). The original is in original/.
The pairs go to the probe in its table `opt`. tape=none leaves the original out. The run's folder is build/test/runs/."""
import os
import shutil
import subprocess
import sys

TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
TAPE = 'Green Beret.tap'


def symbols(build):
    out = {}
    for line in open(os.path.join(TOP, 'build', build, 'tmp', 'GreenBeret.map')):
        part = line.split()
        if len(part) > 3 and part[1] == '=' and part[2][0] == '$':
            name = part[0]              # a static name has its file in front: people_c__sprites
            name = name[1:] if name[0] == '_' else name.replace('_c__', '.', 1)
            out[name] = int(part[2][1:], 16)
    return out


def main():
    for v in ('GREENBERET_HARNESS', 'PINESY_HARNESS_IMAGES'):
        if v not in os.environ:
            sys.exit(v + ' is missing: see the top of this file')
    build = os.environ.get('GREENBERET_BUILD', 'release')
    name = sys.argv[1]
    seconds = sys.argv[2] if len(sys.argv) > 2 else '40'
    pairs = [a.split('=', 1) for a in sys.argv[3:]]
    tag = dict(pairs).get('tag', name)
    work = os.path.join(TOP, 'build', 'test', 'work', tag)
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    tape = os.path.join(work, 'orig.tap')
    shutil.copy(os.path.join(TOP, 'original', TAPE), tape)
    with open(os.path.join(work, 'probe.lua'), 'w') as f:
        f.write('local pinesy = ...\nlocal sym = {\n')
        f.writelines(' ["%s"] = 0x%X,\n' % s for s in symbols(build).items())
        f.write('}\nlocal opt = {%s}\nlocal out = "%s/"\n' % (', '.join('%s = "%s"' % tuple(p) for p in pairs), work))
        for n in ('common', name):
            f.write(open(os.path.join(TOP, 'test', 'next', n + '.lua')).read())
    scn = os.path.join(work, tag + '.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/GreenBeret.nex /gb/GreenBeret.nex\n' % (TOP, build))
        if ['tape', 'none'] in pairs:           # the program downloads it
            f.write('autostart .cd "/gb"\n')
        else:
            f.write('put %s /gb/orig.tap\nno-network\nmame -nothrottle\n' % tape)
            f.write('autostart .cd "/gb"\nautostart MOVE "orig.tap" TO "%s"\n' % TAPE)
        f.write('autostart .nexload GreenBeret.nex\nseconds %s\n' % seconds)
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(work, 'probe.lua'),
               PINESY_HARNESS_RUNS=os.path.join(TOP, 'build', 'test', 'runs'))
    r = subprocess.run([os.path.join(os.environ['GREENBERET_HARNESS'], 'run.py'), scn], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    run = [l.split(None, 2)[2] for l in r.stdout.split('\n') if l.startswith('run dir')]
    if not run:
        print(r.stdout)
        return 1
    shutil.copy(os.path.join(run[0], 'mame.log'), os.path.join(work, 'mame.log'))
    for d, _, files in os.walk(os.path.join(run[0], 'snap')):
        for f in files:
            shutil.copy(os.path.join(d, f), os.path.join(work, 'snap-' + f))
    for l in open(os.path.join(run[0], 'mame.log')):
        if l.startswith('probe:'):
            print(l.rstrip())
    return r.returncode


if __name__ == '__main__':
    sys.exit(main())
