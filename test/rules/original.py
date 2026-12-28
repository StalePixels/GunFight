#!/usr/bin/env python3
"""Runs the original in MAME with a list of keys.

usage: test/rules/original.py KEYS LOG

KEYS has the keys of one turn to a line, "-" for none, and then "NAME " and the
letters of the names. LOG gets the screen at each turn. With GF_LINES set, it has
the time of each BASIC line too. GF_ROMS is a folder with MAME's ROM set `spectrum`,
PINESY the emulator when it is not in its usual place.
"""
import os
import subprocess
import sys
import tempfile

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.path.join(TOP, 'original', 'Gun Fight.TAP')
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')


def run(keys, log, level=1):
    roms = os.environ.get('GF_ROMS') or sys.exit('GF_ROMS: the folder that has the spectrum ROM set of MAME')
    with tempfile.TemporaryDirectory(dir=os.path.join(TOP, 'build')) as w:
        env = dict(os.environ, GF_KEYS=os.path.abspath(keys), GF_LOG=os.path.abspath(log), GF_LEVEL=str(level), SDL_VIDEODRIVER='dummy')
        tape = os.path.join(w, 'tape.tap')
        with open(TAPE, 'rb') as f, open(tape, 'wb') as g:
            g.write(f.read())
        subprocess.run(['timeout', '-k', '5', '900', PINESY, '--', 'spectrum', '-rompath', roms, '-cass', tape,
                        '-video', 'none', '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins',
                        '-autoboot_script', os.path.join(TOP, 'test', 'rules', 'original.lua'), '-autoboot_delay', '0',
                        '-cfg_directory', w, '-nvram_directory', w, '-snapshot_directory', w],
                       env=env, stdout=open(log + '.out', 'w'), stderr=subprocess.STDOUT)


if __name__ == '__main__':
    run(sys.argv[1], sys.argv[2])
