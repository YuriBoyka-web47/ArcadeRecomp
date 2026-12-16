#!/bin/bash
# Rebuilds the Neo Geo Launcher with the rollback test and compares a plain run with a rollback run.
set -u
ROOT=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher
LOG=/d/Dev/Projects/ArcadeRecomp/logs
OUT=/d/Dev/Projects/ArcadeRecomp/work/rbtest
LIB=D:/Dev/Projects/ArcadeRecomp/work/kof97/game.so
GAME=D:/Neo/kof97.zip
FRAMES=${FRAMES:-6000}
mkdir -p "$OUT" "$LOG"
cd "$ROOT" || exit 1
echo "== rebuild =="
cmake --build build/cmake > "$LOG/neo_build2.log" 2>&1; rc=$?; echo "exit $rc"
[ $rc = 0 ] || { grep -E "error|Error" -A3 "$LOG/neo_build2.log" | head -40; exit 1; }
EXE=build/cmake/neogeo-launcher.exe
for SEED in ${SEEDS:-1 2}; do
  echo "== seed $SEED: plain run, $FRAMES frames =="
  t0=$(date +%s.%N)
  NGL_RANDOM_INPUT=$SEED NGL_HASHLOG="$OUT/a$SEED.hash" "$EXE" "$GAME" --headless "$FRAMES" --wav "$OUT/a$SEED.wav" --no-card --recomp "$LIB" 2> "$OUT/a$SEED.log"; echo "exit $?"
  t1=$(date +%s.%N)
  echo "plain run: $(echo "($t1 - $t0) * 1000 / $FRAMES" | bc -l | cut -c1-6) ms per frame (whole program, with start-up)"
  echo "== seed $SEED: rollback run =="
  NGL_RANDOM_INPUT=$SEED NGL_ROLLBACK_TEST=$((SEED + 40)) NGL_HASHLOG="$OUT/b$SEED.hash" "$EXE" "$GAME" --headless "$FRAMES" --wav "$OUT/b$SEED.wav" --no-card --recomp "$LIB" 2> "$OUT/b$SEED.log"; echo "exit $?"
  grep -E "rollback test|recomp|headless|miss|interp" "$OUT/b$SEED.log" | head -12
  echo "hash lines: $(wc -l < "$OUT/a$SEED.hash") / $(wc -l < "$OUT/b$SEED.hash")"
  if cmp -s "$OUT/a$SEED.hash" "$OUT/b$SEED.hash"; then echo "GAME STATE: identical on every frame"; else
    echo "GAME STATE: DIFFERS, first lines:"; diff "$OUT/a$SEED.hash" "$OUT/b$SEED.hash" | head -6; fi
  if cmp -s "$OUT/a$SEED.wav" "$OUT/b$SEED.wav"; then echo "SOUND: identical"; else
    echo "SOUND: DIFFERS  ($(stat -c %s "$OUT/a$SEED.wav") / $(stat -c %s "$OUT/b$SEED.wav") bytes; first difference at byte $(cmp "$OUT/a$SEED.wav" "$OUT/b$SEED.wav" | awk '{print $5}'))"; fi
  echo "distinct game-state hashes in the plain run: $(cut -d' ' -f2 "$OUT/a$SEED.hash" | sort -u | wc -l)"
done
echo "== plain run log (seed 1) =="; tail -8 "$OUT/a1.log"
