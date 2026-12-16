#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Hyper Fighting's speed on each of its stages, against a real board (docs/ARCADE_ACCURACY.md). Needs the game built and
# its ROM set: tools/reference/stage_speed.py [--program build/sf2hf/sf2hf] [--rom rom/sf2hf] [--features A,B] [--table]
#
# Hyper Fighting does an extra tick of the game for every 117 times its frame task comes round in spare time (02E37C's
# call; the count is at FF02BE, 0 to 116), so how often it comes round in a frame is the game's speed. Coin-Op
# Collection measured it on a CPS1 89626A-4 DASH board (published 2026-12-02, their "SF2HF Stage Speed Test", build
# 0.0.2): the game's own fight, Ryu against Ken, both holding up, 600 frames from 60 frames into the fight on each
# stage. Their test ROM was not out when this was written; this plays the same fight on the game as it is. The random
# number their runs start from is not known: --seeds N plays each stage from N of them and gives the mean.
import argparse, os, statistics, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

STAGES = ['Ryu', 'E. Honda', 'Blanka', 'Guile', 'Ken', 'Chun-Li', 'Zangief', 'Dhalsim', 'M. Bison', 'Sagat', 'Balrog', 'Vega']
BOARD = [28.39, 26.50, 26.57, 29.07, 26.34, 27.53, 31.77, 32.08, 31.81, 31.50, 27.03, 31.02]
MAME = [73.0539, 77.9245, 77.3429, 72.6522, 78.7016, 75.8809, 67.6739, 67.8304, 66.6771, 67.7460, 77.4695, 68.8588]
# (what they measured of cps2recomp v2.0.0, in percent of the board's)
V200 = [-3.0997, -3.3585, -3.7636, -2.2360, -2.6955, -3.0149, -2.6125, -2.5249, -3.2694, -2.8254, -3.4406, -2.8046]
MOVIE = '''0 0000 0000
1000 0400 0000
1006 0000 0000
1100 0000 0400
1106 0000 0000
1300 0010 0010
1306 0000 0000
1700 0008 0008
2700 0008 0008
'''
PERIOD, FRAMES, FROM = 117, 600, 60


def run(args, stage, seed, folder):
    movie = os.path.join(folder, 'up.txt')
    log = os.path.join(folder, 'ram-%d-%d.bin' % (stage, seed))
    # (the stage chosen at 1,360 and set up at about 1,535: changed between; the random number with it)
    poke = '1500:FF89BE=00,FF89BF=%02X' % stage
    if seed:
        poke += ',FF82C0=%02X,FF82C1=%02X' % ((seed * 0x3D) & 0xFF, (seed * 0x95 + 1) & 0xFF)
    command = [args.program, '--rom', args.rom, '--headless', '--frames', '2700', '--movie', movie, '--features',
               'free_play' + (',' + args.features if args.features else ''), '--ram-log', log, '--settings', os.path.join(folder, 'none.ini')]
    subprocess.run(command, env=dict(os.environ, CPS2RECOMP_POKE=poke, CPS2RECOMP_SPEND=str(args.spend)), check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    data = open(log, 'rb').read()
    os.remove(log)
    at = lambda frame, address: data[frame * 0x10000 + (address & 0xFFFF)]
    count = len(data) // 0x10000
    if at(count - 1, 0xFF89BF) != stage:
        sys.exit('stage %d was not the one fought on' % stage)
    begun = next(f for f in range(1500, count) if at(f, 0xFF8009) == 10)
    first = begun + FROM
    return [(at(f + 1, 0xFF02BE) - at(f, 0xFF02BE)) % PERIOD for f in range(first, first + FRAMES)]


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--program', default='build/sf2hf/sf2hf')
    p.add_argument('--rom', default='rom/sf2hf')
    p.add_argument('--features', default='')
    p.add_argument('--seeds', type=int, default=1)
    p.add_argument('--spend', type=int, default=0)
    p.add_argument('--against', choices=['board', 'v2.0.0', 'mame'], default='board')
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--table', action='store_true')
    args = p.parse_args()
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(args.jobs) as pool:
        open(os.path.join(folder, 'up.txt'), 'w').write(MOVIE)
        jobs = {(s, n): pool.submit(run, args, s, n, folder) for s in range(12) for n in range(args.seeds)}
        means = {k: statistics.mean(v.result()) for k, v in jobs.items()}
    if args.against != 'board':
        BOARD[:] = [b * (1 + o / 100) for b, o in zip(BOARD, MAME if args.against == 'mame' else V200)]
    if args.table:
        print('| Stage | Board | Port | Port against the board | Game speed | v2.0.0, as published |\n| --- | ---: | ---: | ---: | ---: | ---: |')
    else:
        print('%-9s %7s %7s %8s %8s %9s  %s' % ('stage', 'board', 'port', '%', 'speed %', 'v2.0.0 %', 'seeds'))
    offs, speeds = [], []
    for s, name in enumerate(STAGES):
        runs = [means[s, n] for n in range(args.seeds)]
        mean = statistics.mean(runs)
        off = (mean / BOARD[s] - 1) * 100
        # (the game's ticks a frame: the one every frame has, and one for each 117)
        speed = ((1 + mean / PERIOD) / (1 + BOARD[s] / PERIOD) - 1) * 100
        offs.append(off)
        speeds.append(speed)
        form = '| %s | %.2f | %.2f | %+.2f%% | %+.2f%% | %+.2f%% |' if args.table else '%-9s %7.2f %7.2f %+8.2f %+8.2f %+9.2f'
        print(form % (name, BOARD[s], mean, off, speed, V200[s]) + ('' if args.table else '  %.2f-%.2f' % (min(runs), max(runs))))
    print('\npasses a frame: %+.2f%% of the board on average, %.2f%% from it, %.2f%% at worst; %d of 12 within 1%%' %
          (statistics.mean(offs), statistics.mean(map(abs, offs)), max(map(abs, offs)), sum(abs(o) <= 1 for o in offs)))
    print('game speed: %+.2f%% of the board on average, %.2f%% at worst' % (statistics.mean(speeds), max(map(abs, speeds))))


main()
