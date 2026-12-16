#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# The window probe (docs/LATENCY.md): a game's press-to-screen time on this Mac, in milliseconds, for each set of
# features given (the same game, the same fight, one after the other). macOS only; it opens the game's window and
# presses keys in it for a minute or two a set, so the screen is taken over meanwhile.
#
#   [BOX_ONLY=1] [PRESSES=120] [STAGE=1] [STATE_FRAME=2050] [BIN=build/<id>/<id>] [ROM=rom/<id>] \
#       tools/latency/probe.sh GAME "" one_frame_less ...      ("": the game's own defaults)
#
# 1. A fight is made headless: the game's movies/corners.txt with training_start (both fighters standing apart),
#    saved at STATE_FRAME. STAGE: the Stage feature's choice for it (a stage with little moving behind the fighters).
# 2. A light punch in that fight is shot frame by frame, and tools/latency/frames.py finds a box the punch changes
#    and nothing else does.
# 3. For each set of features the game is opened in a window on that fight, tools/latency/probe.swift presses A
#    (light punch on the port's keyboard) PRESSES times at random moments, and times each press to the first frame
#    on screen in which the box has changed. The times go to work/<id>/latency/<set>.csv, and a line each to the
#    summary at the end.
set -eu
GAME=${1:?which game: probe.sh GAME FEATURES...}
shift
[ $# -gt 0 ] || set -- "" one_frame_less
BIN=${BIN:-build/$GAME/$GAME}
ROM=${ROM:-rom/$GAME}
PRESSES=${PRESSES:-120}
STATE_FRAME=${STATE_FRAME:-2050}
work=work/$GAME/latency
mkdir -p "$work"
stamp=$(date +%Y%m%d-%H%M%S)
movie=${MOVIE:-games/$GAME/movies/corners.txt} # (MOVIE: another game's, for a set with none of its own)
[ -x "$BIN" ] || { echo "no program at $BIN: make GAME=$GAME first (or BIN=...)" >&2; exit 1; }
[ -f "$movie" ] || { echo "no $movie: a movie that starts training (training_start) is needed" >&2; exit 1; }

# (every run on its own settings and its own new EEPROM: a run's saved settings never reach the next)
fresh() {
    : > "$work/$1.ini"
    echo "--settings $work/$1.ini --eeprom $work/$1-$stamp.eep"
}

# 1. the fight
stage=${STAGE:+--features stage=$STAGE}
"$BIN" --rom "$ROM" --headless --frames $((STATE_FRAME + 1)) --movie "$movie" --keys 5:ctraining_start $stage \
    $(fresh state) --state-save "$STATE_FRAME:$work/fight.state" > "$work/state.log" 2>&1
[ -f "$work/fight.state" ] || { echo "the fight was not saved: $work/state.log" >&2; exit 1; }

# 2. the box: the punch pressed at frame 100 of the fight, held 4 frames
printf '# cps2recomp input movie\n0 0000 0000\n100 0010 0000\n104 0000 0000\n' > "$work/punch.txt"
mkdir -p "$work/shots-$stamp"
"$BIN" --rom "$ROM" --headless --frames 130 --state-load "1:$work/fight.state" --movie "$work/punch.txt" $(fresh shots) \
    --shot-every "1:$work/shots-$stamp/s_" > "$work/shots.log" 2>&1
found=$(python3 tools/latency/frames.py box "$work/shots-$stamp" 100) || exit 1
box=${found% *}
echo "box $box (the punch first shows in it at frame ${found#* } of the fight, the press at 100)"
[ "${BOX_ONLY:-}" = 1 ] && exit 0 # (BOX_ONLY=1: steps 1 and 2 alone, headless: to see that a box is found)

# 3. the probe
probe=$work/probe
if [ ! -x "$probe" ] || [ tools/latency/probe.swift -nt "$probe" ]; then
    swiftc -O tools/latency/probe.swift -o "$probe"
fi
summary=$work/summary-$stamp.txt
: > "$summary"
for features in "$@"; do
    name=${features:-defaults}
    name=$(echo "$name" | tr ',=' '+-')
    "$BIN" --rom "$ROM" --window --mute --state-load "1:$work/fight.state" ${features:+--features "$features"} \
        $(fresh "window-$name") > "$work/window-$name.log" 2>&1 &
    pid=$!
    sleep 4
    line=$("$probe" "$pid" "$PRESSES" "$box" "$work/$name.csv" "$work/$name-shot.png" | tail -1) || true
    kill "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
    echo "$GAME ${features:-(defaults)}: $line" | tee -a "$summary"
    sleep 2
done
echo "summary: $summary; each press: $work/<set>.csv; the box as captured: $work/<set>-shot.png"
