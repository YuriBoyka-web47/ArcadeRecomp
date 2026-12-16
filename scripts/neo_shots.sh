#!/bin/bash
set -u
ROOT=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher
OUT=D:/Dev/Projects/ArcadeRecomp/work/rbtest
LIB=D:/Dev/Projects/ArcadeRecomp/work/kof97/game.so
cd "$ROOT" || exit 1
ARGS=""
for F in 600 1500 3000 4500 5900; do ARGS="$ARGS --shot $F:$OUT/s1_$F.ppm"; done
NGL_RANDOM_INPUT=1 NGL_ROLLBACK_TEST=41 build/cmake/neogeo-launcher.exe D:/Neo/kof97.zip --headless 6000 --no-card --recomp "$LIB" $ARGS 2> "$OUT/shots.log"; echo "exit $?"
for F in 600 1500 3000 4500 5900; do python tools/ppm2png.py "$OUT/s1_$F.ppm" "$OUT/s1_$F.png" 2>&1 | head -2; done
ls -la "$OUT"/*.png 2>/dev/null
