#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
#
# Run-ahead (port/main.cpp, Port::RunAhead; port/auto_ahead.h) only changes what is shown: the game runs exactly as
# without it. Made-up play is recorded as a movie and run straight; then again with run-ahead on, and every frame's
# state hash must be the same as the straight run's:
#   1. 3 frames, whatever the game's own lag (the cap runs fewer once the input lag search has found it);
#   2. Auto, its level forced through every change (CPS2RECOMP_AHEAD_FORCE_CYCLE: 0, 3, 1, 0, 2, 3, 1, 2, every 7
#      frames), so every frame of every level is run;
#   3. Auto as it chooses, which in a headless run is by the time the frames take.
# A difference is something run-ahead leaves changed that the state does not hold. The fight's search for the game's own
# lag is in these runs too (a fighting game: the cap), and its found number is printed.
#
#   GAME=<id> check_run_ahead.sh [FRAMES]   (make GAME=<id> check-run-ahead: from the repository's top, after `make`)
set -eu
GAME=${GAME:?which game: GAME=<id>}
ROM=${ROM:-rom/$GAME}
frames=${1:-6000}
work=work/$GAME/check
mkdir -p "$work"
: > "$work/ahead-settings.ini"
players=$(python3 tools/gamecfg.py players "$GAME")
players=${players:-2}
run() { # name, then the program's arguments
    name=$1; shift
    rm -f "$work/ahead-eeprom.bin"
    "build/$GAME/$GAME" --rom "$ROM" --headless --frames "$frames" --settings "$work/ahead-settings.ini" \
        --eeprom "$work/ahead-eeprom.bin" --hash-log "$work/$name.txt" "$@" 2> "$work/$name.err" || {
        echo "FAILED: the $name run stopped"; cat "$work/$name.err"; exit 1; }
}
status=0
same() { # what, run
    if cmp -s "$work/ahead-straight.txt" "$work/$2.txt"; then
        echo "ok: $1: every frame's state the same over $frames frames"
    else
        echo "FAILED: $1: first difference at frame $(diff "$work/ahead-straight.txt" "$work/$2.txt" | grep '^<' | head -1 | cut -d' ' -f2)"
        status=1
    fi
}
movie="$work/ahead-movie.txt"
run ahead-record --auto "11:0:$players" --record "$movie"
run ahead-straight --movie "$movie"
run ahead-three --movie "$movie" --features run_ahead=3,input_lag
same "run-ahead 3 frames" ahead-three
(CPS2RECOMP_AHEAD_FORCE_CYCLE=7 CPS2RECOMP_AHEAD_LOG=1; export CPS2RECOMP_AHEAD_FORCE_CYCLE CPS2RECOMP_AHEAD_LOG
 run ahead-cycle --movie "$movie" --features run_ahead=auto,input_lag)
same "Auto through every level" ahead-cycle
run ahead-auto --movie "$movie" --features run_ahead=auto
same "Auto as it chooses" ahead-auto
grep -h "input lag:\|run-ahead auto:" "$work"/ahead-three.err "$work"/ahead-cycle.err 2>/dev/null | sort -u | head -8 || true
exit $status
