#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
#
# Early frame's frames run again (port/early_frame.h, Port::EarlyAmend) come out as if it had all come together:
# made-up play is run straight, and again with --early-test, where what is pressed together (buttons, or a button and a
# direction) is first run with a part of it and then again with all. Every frame's state hash must be the same; with rewind, the practice point's and the
# match replays' keeping on too.
#
#   GAME=<id> check_early.sh [FRAMES]   (make GAME=<id> check-early: from the repository's top, after `make`)
set -eu
GAME=${GAME:?which game: GAME=<id>}
ROM=${ROM:-rom/$GAME}
frames=${1:-6000}
work=work/$GAME/check
mkdir -p "$work"
: > "$work/early-settings.ini"
players=$(python3 tools/gamecfg.py players "$GAME")
players=${players:-2}
run() { # name, then the program's arguments
    name=$1; shift
    rm -f "$work/early-eeprom.bin"
    "build/$GAME/$GAME" --rom "$ROM" --headless --frames "$frames" --auto "11:0:$players" --settings "$work/early-settings.ini" \
        --eeprom "$work/early-eeprom.bin" --hash-log "$work/$name.txt" "$@" 2> "$work/$name.err" || {
        echo "FAILED: the $name run stopped"; cat "$work/$name.err"; exit 1; }
}
status=0
compare() { # what, straight, run again
    again=$(sed -n 's/^early frame: \([0-9]*\) frames run again.*/\1/p' "$work/$3.err")
    if [ "${again:-0}" -eq 0 ]; then
        echo "FAILED: $1: no frame was run again"; status=1
    elif cmp -s "$work/$2.txt" "$work/$3.txt"; then
        echo "ok: $1: the same over $frames frames ($again run again)"
    else
        echo "FAILED: $1: first difference at frame $(diff "$work/$2.txt" "$work/$3.txt" | grep '^<' | head -1 | cut -d' ' -f2)"
        status=1
    fi
}
run early-straight
run early-again --early-test
compare "presses a moment apart" early-straight early-again
run early-kept-again --early-test --features rewind,run_ahead=1
compare "... with rewind and run-ahead" early-straight early-kept-again
exit $status
