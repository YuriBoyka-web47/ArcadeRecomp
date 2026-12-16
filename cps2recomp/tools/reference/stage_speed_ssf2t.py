#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Super Street Fighter II Turbo's speed at Turbo 2 on each of its stages, against a real board (docs/ARCADE_ACCURACY.md).
# Needs the game built and its ROM set:
#   tools/reference/stage_speed_ssf2t.py [--program build/ssf2t/ssf2t] [--rom rom/ssf2t] [--seeds N] [--table]
#
# With Turbo on, each time the game's scheduler has gone round in spare time as many times as the speed's threshold says
# (112 at Turbo 2: the table at 0E992C, kept at FF8CD2), it runs another game frame before the next vertical blank, a
# turbo frame, which costs the threshold and about two passes more. So how many turbo frames a frame has is the game's
# speed. Coin-Op Collection measured the passes on a 93646A-7 / 93646B-6 board (published 2026-12-05, their "SSF2XJ
# Stage Speed Test": Super Street Fighter II X, Japan 940311): the game's own fight, Ryu against Ken, both holding up,
# 600 frames on each stage. Their test ROM was not out when this was written; this plays the same fight on the game as
# it is and counts the game's frames (FF801D goes up by one for each, two in a frame with a turbo frame, none in a
# frame of slowdown), and gives the
# board's passes as turbo frames at 114 passes each. That is not their fight to the frame (their test ROM's own work, where
# in the fight their 600 frames start), and it puts 2.0.0's timing about 5 points further from the board than they
# measured. So --baseline BUILD plays the same fights on a build with 2.0.0's timing (main before 2026-12-07) and gives
# each stage as published for 2.0.0 times this build's change from it: the measure to go by. The random number their
# runs start from is not known: --seeds N plays each stage from N of them and gives the mean.
import argparse, os, statistics, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

STAGES = ['Ryu', 'E. Honda', 'Blanka', 'Guile', 'Ken', 'Chun-Li', 'Zangief', 'Dhalsim', 'M. Bison', 'Sagat', 'Balrog',
          'Vega', 'Cammy', 'T. Hawk', 'Fei Long', 'Dee Jay']
# The board's idle passes a frame at Turbo 2 (the mean of 600 frames), and v2.0.0's, in percent of the board's
BOARD = [25.71, 28.97, 27.82, 31.25, 27.00, 31.41, 36.17, 36.31, 35.63, 35.53, 26.76, 35.03, 30.88, 27.06, 29.37, 27.26]
V200 = [5.5422, 5.1838, 6.0684, 4.5433, 4.6854, 3.9153, 3.2896, 3.9844, 3.7749, 3.0631, 6.3395, 4.6192, 5.8135, 5.4577,
        5.0985, 4.7817]
PASSES = 114  # (a turbo frame's: the threshold and about two)
MOVIE = '''0 0000 0000
1000 0400 0000
1006 0000 0000
1100 0000 0400
1106 0000 0000
1300 0010 0010
1306 0000 0000
1700 0008 0008
2900 0008 0008
'''
FRAMES, FROM = 600, 60


def run(args, stage, seed, folder):
    movie = os.path.join(folder, 'up.txt')
    log = os.path.join(folder, 'ram-%d-%d.bin' % (stage, seed))
    poke = '1500:FF8C4E=00,FF8C4F=%02X' % stage
    if seed:
        poke += ',FF82D0=%02X,FF82D1=%02X' % ((seed * 0x3D) & 0xFF, (seed * 0x95 + 1) & 0xFF)
    command = [args.program, '--rom', args.rom, '--headless', '--frames', '2900', '--movie', movie, '--features',
               'free_play,board_speed=2', '--ram-log', log, '--settings', os.path.join(folder, 'none.ini')]
    subprocess.run(command, env=dict(os.environ, CPS2RECOMP_POKE=poke), check=True, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    data = open(log, 'rb').read()
    os.remove(log)
    at = lambda frame, address: data[frame * 0x10000 + (address & 0xFFFF)]
    count = len(data) // 0x10000
    if at(count - 1, 0xFF8C4F) != stage:
        sys.exit('stage %d was not the one fought on' % stage)
    begun = next(f for f in range(1500, count) if at(f, 0xFF8009) == 10)
    first = begun + FROM
    if first + FRAMES + 1 > count:
        sys.exit('the fight on stage %d began too late (%d)' % (stage, begun))
    # (the game's frames in each frame less the one every frame has: a frame of the board's slowdown has none, and the
    # next one or more)
    return [((at(f + 1, 0xFF801D) - at(f, 0xFF801D)) & 0xFF) - 1 for f in range(first, first + FRAMES)]


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--program', default='build/ssf2t/ssf2t')
    p.add_argument('--rom', default='rom/ssf2t')
    p.add_argument('--seeds', type=int, default=1)
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--baseline', default=None)
    p.add_argument('--table', action='store_true')
    args = p.parse_args()
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(args.jobs) as pool:
        open(os.path.join(folder, 'up.txt'), 'w').write(MOVIE)
        open(os.path.join(folder, 'none.ini'), 'w').write('')
        jobs = {(s, n): pool.submit(run, args, s, n, folder) for s in range(16) for n in range(args.seeds)}
        means = {k: statistics.mean(v.result()) for k, v in jobs.items()}
        if args.baseline:
            base = argparse.Namespace(**{**vars(args), 'program': args.baseline})
            jobs = {(s, n): pool.submit(run, base, s, n, folder) for s in range(16) for n in range(args.seeds)}
            before = {k: statistics.mean(v.result()) for k, v in jobs.items()}
    if args.table:
        print('| Stage | Board | Port | Port against the board | Change from 2.0.0\'s timing | So against the board | v2.0.0, as published |'
              '\n| --- | ---: | ---: | ---: | ---: | ---: | ---: |')
    else:
        print('%-9s %7s %7s %8s %8s %8s %9s  %s' % ('stage', 'board', 'port', '%', 'change', 'so %', 'v2.0.0 %', 'seeds'))
    offs, sos = [], []
    for s, name in enumerate(STAGES):
        runs = [means[s, n] * PASSES for n in range(args.seeds)]
        mean = statistics.mean(runs)
        off = (mean / BOARD[s] - 1) * 100
        offs.append(off)
        change = so = float('nan')
        if args.baseline:
            change = (statistics.mean(means[s, n] for n in range(args.seeds)) /
                      statistics.mean(before[s, n] for n in range(args.seeds)) - 1) * 100
            so = ((1 + V200[s] / 100) * (1 + change / 100) - 1) * 100
            sos.append(so)
        form = ('| %s | %.2f | %.2f | %+.2f%% | %+.2f%% | %+.2f%% | %+.2f%% |' if args.table else
                '%-9s %7.2f %7.2f %+8.2f %+8.2f %+8.2f %+9.2f')
        print(form % (name, BOARD[s], mean, off, change, so, V200[s]) + ('' if args.table else '  %.2f-%.2f' % (min(runs), max(runs))))
    print('\nturbo frames, as passes a frame: %+.2f%% of the board on average, %.2f%% from it, %.2f%% at worst; %d of 16 within 1%%'
          % (statistics.mean(offs), statistics.mean(map(abs, offs)), max(map(abs, offs)), sum(abs(o) <= 1 for o in offs)))
    if sos:
        print('from 2.0.0 as published: %+.2f%% of the board on average, %.2f%% from it, %.2f%% at worst; %d of 16 within 1%%'
              % (statistics.mean(sos), statistics.mean(map(abs, sos)), max(map(abs, sos)), sum(abs(o) <= 1 for o in sos)))
    print('(v2.0.0, as published: %+.2f%% on average)' % statistics.mean(V200))


main()
