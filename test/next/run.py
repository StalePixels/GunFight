#!/usr/bin/env python3
"""Runs the release or the debug NEX on NextZXOS in MAME, with pinesy-harness.

usage: test/next/run.py [--debug] PROBE.lua SECONDS [NAME=VALUE ...]

PROBE.lua gets the map of the program (GF_MAP) and writes to GF_OUT. The values are more
variables for it. PINESY_HARNESS is the folder of pinesy-harness, and GF_IMAGES a
folder for the SD card images. TAPE=no leaves the tape out, so the program downloads it
from the real server, at real speed. Logs and snapshots go to build/test/next/NAME, where NAME
is RUN=NAME, or the name of the probe. The exit status is 0 when GF_OUT has the line
PASS and no FAIL.
"""
import os
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def setting(name, what):
    return os.environ.get(name) or sys.exit(f'{name}: {what}')


def main(args):
    build = 'debug' if args[0] == '--debug' else 'release'
    if build == 'debug':
        args.pop(0)
    probe, seconds, more = os.path.abspath(args[0]), args[1], dict(a.split('=', 1) for a in args[2:])
    name = more.pop('RUN', os.path.splitext(os.path.basename(probe))[0])
    out = os.path.join(TOP, 'build', 'test', 'next', name)
    os.makedirs(out, exist_ok=True)
    scenario = os.path.join(out, name + '.scn')
    snaps = more.pop('SNAPS', '').replace(',', ' ')
    download = more.pop('TAPE', '') == 'no'
    with open(scenario, 'w') as f:
        f.write('put $GF_NEX /gf/GunFight.nex\nautostart CD "/gf"\n'
                + ('live cdn.nextbestnetwork.com\n' if download else
                   'put $GF_TAPE /gf/TAPE.TAP\nautostart MOVE "TAPE.TAP" TO "Gun Fight.TAP"\nno-network\nmame -nothrottle\n')
                + 'autostart .nexload GunFight.nex\n'
                f'seconds {seconds}\ntimeout 240\n' + (f'snap {snaps}\n' if snaps else ''))
    log = os.path.join(out, 'out.txt')
    open(log, 'w').close()
    env = dict(os.environ, GF_NEX=f'{TOP}/build/{build}/GunFight.nex', GF_TAPE=f'{TOP}/original/Gun Fight.TAP',
               GF_MAP=os.path.join(TOP, 'build', build, 'tmp', 'GunFight.map'), GF_OUT=log, PINESY_HARNESS_PROBE=probe,
               PINESY_HARNESS_RUNS=os.path.join(out, 'runs'), **more,
               PINESY_HARNESS_IMAGES=os.path.join(setting('GF_IMAGES', 'a folder for the SD card images'), name))
    run = subprocess.run([sys.executable, os.path.join(setting('PINESY_HARNESS', 'the folder of pinesy-harness'), 'run.py'), scenario],
                         env=env, capture_output=True, text=True)
    with open(os.path.join(out, 'harness.txt'), 'w') as f:
        f.write(run.stdout + run.stderr)
    text = open(log).read()
    good = 'PASS' in text.split() and 'FAIL' not in text
    return not good, text


if __name__ == '__main__':
    bad, output = main(sys.argv[1:])
    print(output, end='')
    print('FAILED' if bad else 'passed')
    sys.exit(bad)
