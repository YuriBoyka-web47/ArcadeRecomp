#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# What an option that shows the picture sooner must keep (docs/LATENCY.md), checked headless on the game's
# movies/corners.txt in training:
#   1. the game itself the same: work RAM and object RAM byte for byte the same as without it, at three frames;
#   2. the picture the board's next one: for each frame of a stretch of the fight (FROM to FROM+COUNT), how many
#      pixels with the option on are apart from the board's picture of the next frame, and of the same frame
#      (tools/latency/frames.py sooner). What stays apart is what the game puts straight into the board's video memory
#      or palette (shown when the board shows it, so not a frame sooner);
#   3. the frames in all of the fight that are the board's next picture exactly (the picture's hash).
#
# IGNORE: the work RAM the option is meant to change (hex ranges, FROM-TO,...), left out of 1: One frame less's
# kept values are Super Turbo's FF805C-FF807D,FF8FF6-FF8FF7; Hyper Fighting's FF805C-FF8071; Vampire Savior's
# FF8040-FF8057; World Warrior's FF8060-FF8075; Hyper Street Fighter II's FF8054-FF806D; Super's FF805C-FF807D,FF8EF6-FF8EF7
# (each game's early_picture.cpp, docs/LATENCY.md).
#
#   [FEATURE=one_frame_less] [IGNORE=...] [FROM=3000] [COUNT=40] tools/latency/check_sooner.sh GAME
set -eu
GAME=${1:?which game: check_sooner.sh GAME}
FEATURE=${FEATURE:-one_frame_less}
BIN=${BIN:-build/$GAME/$GAME}
ROM=${ROM:-rom/$GAME}
FROM=${FROM:-3000}
COUNT=${COUNT:-40}
work=work/$GAME/latency
mkdir -p "$work"
stamp=$(date +%Y%m%d-%H%M%S)
movie=${MOVIE:-games/$GAME/movies/corners.txt} # (MOVIE: another game's, for a set with none of its own)
end=$((FROM + COUNT + 2))
for run in off on; do
    features=
    [ $run = on ] && features="--features $FEATURE"
    mkdir -p "$work/sooner-$stamp-$run"
    : > "$work/sooner.ini"
    "$BIN" --rom "$ROM" --headless --frames "$end" --movie "$movie" --keys 5:ctraining_start $features \
        --settings "$work/sooner.ini" --eeprom "$work/sooner-$stamp-$run.eep" \
        --dump-ram "1500:$work/sooner-$stamp-$run-1500.ram" --dump-ram "2000:$work/sooner-$stamp-$run-2000.ram" \
        --dump-ram "$FROM:$work/sooner-$stamp-$run-$FROM.ram" \
        --hash-picture --hash-log "$work/sooner-$stamp-$run.hashes" \
        --shot-every "1:$work/sooner-$stamp-$run/s_" --shots-from "$FROM" > "$work/sooner-$run.log" 2>&1
done
echo "$GAME, $FEATURE:"
python3 - "$work/sooner-$stamp" "$FROM" "${IGNORE:-}" <<'EOF'
import sys
prefix, last = sys.argv[1], sys.argv[2]
ignored = set()
for part in filter(None, sys.argv[3].split(',')):
    a, b = (part.split('-') + [part])[:2]
    ignored.update(range(int(a, 16) - 0xFF0000, int(b, 16) - 0xFF0000 + 1))
ok = True
for frame in ('1500', '2000', last):
    for part, name in (('', 'work RAM'), ('.objects', 'object RAM')):
        a = open(f'{prefix}-off-{frame}.ram{part}', 'rb').read()
        b = open(f'{prefix}-on-{frame}.ram{part}', 'rb').read()
        apart = [i for i in range(min(len(a), len(b))) if a[i] != b[i] and (part or i not in ignored)]
        if apart:
            ok = False
            print(f'  frame {frame}: {name}: {len(apart)} bytes apart (from {apart[0]:#06x})')
print(('  1. the game: the same' + (f' (but the {len(ignored)} bytes of IGNORE)' if ignored else '')) if ok else '  1. the game: NOT the same (above)')
def hashes(path):
    out = {}
    for line in open(path):
        f = line.split()
        if len(f) >= 2 and f[0].isdigit():
            out[int(f[0])] = f[1]
    return out
off, on = hashes(f'{prefix}-off.hashes'), hashes(f'{prefix}-on.hashes')
changing = exact = 0
for n in sorted(on):
    if n + 1 in off and n in off and n >= 1500 and off[n + 1] != off[n]:
        changing += 1
        exact += on[n] == off[n + 1]
print(f'  3. of the {changing} frames from 1500 on that the board changes the picture in, {exact} '
      f'({100 * exact / max(changing, 1):.0f}%) are its next picture exactly')
EOF
echo "  2. frame by frame from $FROM:"
python3 tools/latency/frames.py sooner "$work/sooner-$stamp-off" "$work/sooner-$stamp-on" "$FROM" $((FROM + COUNT)) | sed 's/^/     /'
