#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# The picture work of the latency tools (docs/LATENCY.md), with nothing beyond Python itself: the port's --shot-every
# pictures (port/png_write.h: 8-bit RGB, one IDAT, filter 0 on every row) read and compared.
#
#   frames.py sooner OFF_DIR ON_DIR FROM TO
#       One frame less's check: for each frame N of FROM..TO, how many pixels of the picture with the option on differ
#       from the board's picture of frame N+1 (what it should show) and of frame N (what the board shows then).
#   frames.py box SHOTS_DIR PRESS_FRAME
#       The window probe's target: a box the press changes, keeps changed for three frames, and nothing else changes (the
#       frames before PRESS_FRAME are the fighters standing): printed as fractions of the picture, x0,y0,x1,y1, then the first frame it changes.
import os
import struct
import sys
import zlib


def read_png(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'{path}: not a PNG')
    at, idat, width, height = 8, b'', 0, 0
    while at < len(data):
        size, kind = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        if kind == b'IHDR':
            width, height, depth, colour = struct.unpack('>IIBB', body[:10])
            if depth != 8 or colour != 2 or body[12] != 0:
                raise ValueError(f'{path}: not the port\'s own (8-bit RGB, not interlaced)')
        elif kind == b'IDAT':
            idat += body
        at += 12 + size
    raw = zlib.decompress(idat)
    stride = width * 3 + 1
    rows = []
    for y in range(height):
        row = raw[y * stride:(y + 1) * stride]
        if row[0] != 0:
            raise ValueError(f'{path}: a row filtered ({row[0]}): not the port\'s own')
        rows.append(row[1:])
    return width, height, rows


def shot(folder, frame):
    return os.path.join(folder, f's_{frame:06d}.png')


def differ(a, b, box=None):
    """Pixels apart between two pictures (in box: x0, y0, x1, y1 in pixels)"""
    w, h, ra = a
    _, _, rb = b
    x0, y0, x1, y1 = box or (0, 0, w, h)
    n = 0
    for y in range(y0, y1):
        pa, pb = ra[y], rb[y]
        if pa == pb:
            continue
        for x in range(x0, x1):
            if pa[x * 3:x * 3 + 3] != pb[x * 3:x * 3 + 3]:
                n += 1
    return n


def sooner(off, on, first, last):
    exact = same = 0
    total_next = total_now = 0
    frames = 0
    print('frame  apart from the board\'s N+1  apart from the board\'s N')
    for n in range(first, last + 1):
        if not (os.path.exists(shot(on, n)) and os.path.exists(shot(off, n + 1))):
            continue
        p_on, p_next, p_now = read_png(shot(on, n)), read_png(shot(off, n + 1)), read_png(shot(off, n))
        a, b = differ(p_on, p_next), differ(p_on, p_now)
        frames += 1
        total_next += a
        total_now += b
        exact += a == 0
        same += a != 0 and b == 0
        print(f'{n:6d}  {a:26d}  {b:24d}')
    if frames:
        w, h, _ = p_on
        print(f'{frames} frames: the board\'s next picture exactly in {exact}; the board\'s own picture still in {same}; '
              f'on average {total_next / frames:.0f} of {w * h} pixels apart from the next ({total_now / frames:.0f} from the '
              f'board\'s own)')


def box(folder, press):
    pictures = {}
    for name in sorted(os.listdir(folder)):
        if name.startswith('s_') and name.endswith('.png'):
            pictures[int(name[2:8])] = read_png(os.path.join(folder, name))
    frames = sorted(pictures)
    w, h, _ = pictures[frames[0]]
    cell = 8
    # (every cell anything changes in while the fighters stand: the stage's animations, their breathing)
    busy = set()
    before = [f for f in frames if press - 60 <= f < press] # (a second of them: not the first pictures, still being set up)
    for f, g in zip(before, before[1:]):
        ra, rb = pictures[f][2], pictures[g][2]
        for y in range(h):
            if ra[y] == rb[y]:
                continue
            for x in range(w):
                if ra[y][x * 3:x * 3 + 3] != rb[y][x * 3:x * 3 + 3]:
                    busy.add((x // cell, y // cell))
    reference = pictures[before[-1]]
    after = [f for f in frames if f >= press]

    def changed_cells(f):
        changed = {}
        rr, rf = reference[2], pictures[f][2]
        for y in range(h):
            if rr[y] == rf[y]:
                continue
            for x in range(w):
                c = (x // cell, y // cell)
                if c not in busy and rr[y][x * 3:x * 3 + 3] != rf[y][x * 3:x * 3 + 3]:
                    changed[c] = changed.get(c, 0) + 1
        return changed
    counts = {f: changed_cells(f) for f in after}
    for i, f in enumerate(after[:-2]):
        # (a cell the press has changed and keeps changed for three frames: a move, not a flicker of the stage's)
        # (and a real move: some 40 pixels changed in all, 16 in the cell, not a drip or a spark)
        good = {c: n for c, n in counts[f].items()
                if n >= 16 and all(counts[g].get(c, 0) >= 6 for g in after[i + 1:i + 3])}
        if good and sum(counts[f].values()) >= 40:
            best = max(good, key=lambda c: (good[c], -c[1]))
            x0, y0 = best
            print(f'{x0 * cell / w:.4f},{y0 * cell / h:.4f},{(x0 + 1) * cell / w:.4f},{(y0 + 1) * cell / h:.4f} {f}')
            return 0
    print('no box: nothing the press alone changes (a busier stage? fighters too close?)', file=sys.stderr)
    return 1


if __name__ == '__main__':
    if len(sys.argv) == 6 and sys.argv[1] == 'sooner':
        sooner(sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5]))
    elif len(sys.argv) == 4 and sys.argv[1] == 'box':
        sys.exit(box(sys.argv[2], int(sys.argv[3])))
    else:
        print(__doc__ if __doc__ else 'frames.py sooner OFF ON FROM TO | box SHOTS PRESS', file=sys.stderr)
        sys.exit(2)
