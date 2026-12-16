#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# That an option which shows the picture sooner can be each player's own online (docs/LATENCY.md): two headless runs
# of the game's movies/corners.txt in training, one without the option and one with it, must have the same state hash
# at every frame, as online play compares it (--hash-no-picture --hash-no-sound; the work RAM and the registers the game
# marks as only the picture's left out: Game::pictureOnlyRam, pictureOnlyRegisters). A frame apart means the option
# changes something the two machines compare, and a match with it on one side only would stop on a desync.
#
#   [FEATURE=one_frame_less] [FRAMES=6000] [MOVIE=...] tools/latency/check_own.sh GAME
set -eu
GAME=${1:?which game: check_own.sh GAME}
FEATURE=${FEATURE:-one_frame_less}
BIN=${BIN:-build/$GAME/$GAME}
ROM=${ROM:-rom/$GAME}
FRAMES=${FRAMES:-6000}
work=work/$GAME/latency
mkdir -p "$work"
movie=${MOVIE:-games/$GAME/movies/corners.txt} # (MOVIE: another game's, for a set with none of its own)
for run in off on; do
    features=
    [ $run = on ] && features="--features $FEATURE"
    : > "$work/own-$run.ini"
    rm -f "$work/own-$run.eep"
    "$BIN" --rom "$ROM" --headless --frames "$FRAMES" --movie "$movie" --keys 5:ctraining_start $features \
        --settings "$work/own-$run.ini" --eeprom "$work/own-$run.eep" \
        --hash-no-picture --hash-no-sound --hash-log "$work/own-$run.hashes" > "$work/own-$run.log" 2>&1
done
python3 - "$work/own-off.hashes" "$work/own-on.hashes" "$GAME" "$FEATURE" <<'EOF'
import sys
def hashes(path):
    out = {}
    for line in open(path):
        f = line.split()
        if len(f) >= 2 and f[0].isdigit():
            out[int(f[0])] = f[1]
    return out
off, on = hashes(sys.argv[1]), hashes(sys.argv[2])
frames = sorted(set(off) & set(on))
apart = [n for n in frames if off[n] != on[n]]
if not frames:
    print(f'{sys.argv[3]}, {sys.argv[4]}: no frames hashed'); sys.exit(1)
if apart:
    print(f'{sys.argv[3]}, {sys.argv[4]}: {len(apart)} of {len(frames)} frames apart, the first at {apart[0]}: NOT its own')
    sys.exit(1)
print(f'{sys.argv[3]}, {sys.argv[4]}: all {len(frames)} frames the same')
EOF
