#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# The game's own lag, in frames, for each set of features given (docs/LATENCY.md): the port's lag search
# (Port::LagMeasure, the Input lag readout's) run headless in a training fight, for three presses: a light punch, down
# (a crouch) and right (a walk). The search runs the game a few frames ahead with the press and without, from the same
# state, and counts the frames until the pictures differ; it tries five times and prints each.
#
#   [FRAMES=6000] tools/latency/lag_search.sh GAME "" one_frame_less ...      ("": the game's own defaults)
set -eu
GAME=${1:?which game: lag_search.sh GAME FEATURES...}
shift
[ $# -gt 0 ] || set -- "" one_frame_less
BIN=${BIN:-build/$GAME/$GAME}
ROM=${ROM:-rom/$GAME}
work=work/$GAME/latency
mkdir -p "$work"
stamp=$(date +%Y%m%d-%H%M%S)
movie=${MOVIE:-games/$GAME/movies/corners.txt} # (MOVIE: another game's, for a set with none of its own)
echo "$GAME: frames from a press to the first picture that shows it (five tries each)"
for features in "$@"; do
    for press in 10:punch 08:down 01:right; do
        : > "$work/search.ini"
        tries=$(CPS2RECOMP_LAG_PRESS=${press%:*} "$BIN" --rom "$ROM" --headless --frames "${FRAMES:-6000}" --movie "$movie" \
            --keys 5:ctraining_start --features "input_lag${features:+,$features}" --settings "$work/search.ini" \
            --eeprom "$work/search-$stamp-${press%:*}-$$.eep" 2>&1 |
            sed -n 's/.*shows a press \([0-9]*\) frames on.*/\1/p' | tr '\n' ' ')
        printf '  %-24s %-6s %s\n' "${features:-(defaults)}" "${press#*:}" "$tries"
    done
done
