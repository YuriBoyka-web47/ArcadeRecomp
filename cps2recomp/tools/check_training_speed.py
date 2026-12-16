#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
"""Training with one set of controls: player 1's controls choose player 2's speed (Normal or Turbo) too.

A training session is started and only player 1's controls are pressed: right every other frame, and a button with it
every half second. On the grid that moves the cursor and takes a character; in a speed box right is Turbo (the box
takes no direction for its first 20 frames, so each button comes with a right). A box nobody answers runs out on
Normal, so player 2 ending on Turbo shows player 1's controls chose its speed. (In training only player 2 is asked:
player 1's choosing goes past its speed box.) Run from
the repository's top, after make GAME=mvsc (or GAME=mshvsf)."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
# The choosing records (the first byte the step, at the end the player all done), and the speed byte each player's
# first record keeps (0 Normal, 2 Turbo)
GAMES = {
    'mvsc': {'choosing': (0xFF4180, 0xFF41B0), 'finished': 11, 'speed': (0xFF32B3, 0xFF36B3)},
    'mshvsf': {'choosing': (0xFF4980, 0xFF49A0), 'finished': 10, 'speed': (0xFF3A93, 0xFF3E93)},
}
FRAMES = 3600
BASE = 0xFF3000


def movie(path):
    lines = ['0 0000 0000'] + [f'{f} {(f % 2 == 0) | (0x10 if f % 30 < 6 else 0):04x} 0000' for f in range(900, FRAMES)]
    path.write_text('\n'.join(lines) + '\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game', choices=GAMES, default='mvsc')
    parser.add_argument('--program', type=Path)
    parser.add_argument('--rom', type=Path)
    args = parser.parse_args()
    g = GAMES[args.game]
    program = (args.program or ROOT / f'build/{args.game}/{args.game}').resolve()
    rom = (args.rom or ROOT / f'rom/{args.game}').resolve()
    top = max(g['choosing']) + 0x2F
    stride = top - BASE + 1
    with tempfile.TemporaryDirectory(prefix='training-speed-') as tmp:
        work = Path(tmp)
        movie(work / 'input.txt')
        result = subprocess.run([program, '--rom', rom, '--headless', '--frames', str(FRAMES), '--movie', 'input.txt',
                                 '--features', 'free_play', '--keys', '5:ctraining_start', '--settings', 'settings.ini',
                                 '--eeprom', 'eeprom', '--trace', f'{BASE:06X}-{top:06X}:trace'],
                                cwd=work, capture_output=True, text=True, env={'HOME': tmp, 'PATH': '/usr/bin:/bin'})
        if result.returncode:
            raise SystemExit(result.stderr or f'game exited {result.returncode}')
        data = (work / 'trace').read_bytes()
    finished = [None, None]
    speed = [None, None]
    for frame in range(len(data) // stride):
        row = data[frame * stride:(frame + 1) * stride]
        for side in range(2):
            step = row[g['choosing'][side] - BASE]
            if finished[side] is None and step >= g['finished']:
                finished[side] = frame
                speed[side] = row[g['speed'][side] - BASE]
    print(f'{args.game}: done at frames {finished}, speeds {speed} (0 Normal, 2 Turbo)')
    if None in finished or speed[1] != 2:
        raise SystemExit('FAIL: player 1\'s controls did not choose player 2\'s speed')
    print('PASS')


if __name__ == '__main__':
    main()
