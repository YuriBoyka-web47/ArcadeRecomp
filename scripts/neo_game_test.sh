#!/bin/bash
# Neo Geo set -> native code -> plain run against rollback run. Run in an MSYS2 UCRT64 shell:
#   scripts/neo_game_test.sh kof97pls            (the set is D:/Neo/<set>.zip, only ever read)
#   FRAMES=6000 SEEDS="1 2" scripts/neo_game_test.sh kof97
#   LIBDIR=work/kof97_gcc scripts/neo_game_test.sh kof97     (another build of the game code)
#   NGL_ROLLBACK_FULL=1 / NGL_ROLLBACK_DRAW=1 / NGL_PROFILE=1 are passed on to the program.
# Passes when the per-frame game state (RAM, video RAM, sound CPU RAM), the sound and the pictures are the same
# in both runs, and the memory the small rollback state leaves out never changed.
set -u
SET=${1:?set name, e.g. kof97}
BASE=/d/Dev/Projects/ArcadeRecomp
ROOT=$BASE/neogeo-launcher
GAME=D:/Neo/$SET.zip
WORK=D:/Dev/Projects/ArcadeRecomp/${LIBDIR:-work/$SET}
OUT=D:/Dev/Projects/ArcadeRecomp/work/rbtest_$SET
LOG=$BASE/logs
FRAMES=${FRAMES:-6000}
EXE=$ROOT/build/${BUILD:-cmake}/neogeo-launcher.exe     # BUILD=lto: the build made by neo_build_lto.sh
SHOTAT=""; for F in 1500 3000 4500 $((FRAMES - 100)); do [ "$F" -lt "$FRAMES" ] && [ "$F" -gt 0 ] && SHOTAT="$SHOTAT $F"; done
mkdir -p "$OUT" "$LOG"
cd "$ROOT" || exit 1
[ -f "$GAME" ] || { echo "no $GAME"; exit 1; }
echo "== $SET (${LIBDIR:-work/$SET}) =="; "$EXE" "$GAME" --print-id > /dev/null 2>&1 || { "$EXE" "$GAME" --print-id; echo "the launcher does not accept this set"; exit 1; }
if [ ! -f "$WORK/game.so" ]; then
  echo "== translate ==  $(date +%T)"
  python tools/recomp_ngcd.py "$GAME" --work "$WORK" > "$LOG/neo_translate_$SET.log" 2>&1; rc=$?
  echo "exit $rc  $(date +%T)"; grep -E "routines|Done|rror" "$LOG/neo_translate_$SET.log" | head -12
  [ $rc = 0 ] || exit 1
fi
LIB=$WORK/game.so
fail=0
for SEED in ${SEEDS:-1 2}; do
  SA=""; SB=""
  for F in $SHOTAT; do SA="$SA --shot $F:$OUT/a${SEED}_$F.ppm"; SB="$SB --shot $F:$OUT/b${SEED}_$F.ppm"; done
  NGL_RANDOM_INPUT=$SEED NGL_HASHLOG="$OUT/a$SEED.hash" "$EXE" "$GAME" --headless "$FRAMES" --wav "$OUT/a$SEED.wav" --no-card --recomp "$LIB" $SA 2> "$OUT/a$SEED.log" || { echo "seed $SEED: plain run failed"; tail -5 "$OUT/a$SEED.log"; fail=1; continue; }
  NGL_RANDOM_INPUT=$SEED NGL_ROLLBACK_TEST=$((SEED + 40)) NGL_HASHLOG="$OUT/b$SEED.hash" "$EXE" "$GAME" --headless "$FRAMES" --wav "$OUT/b$SEED.wav" --no-card --recomp "$LIB" $SB 2> "$OUT/b$SEED.log" || { echo "seed $SEED: rollback run failed"; tail -5 "$OUT/b$SEED.log"; fail=1; continue; }
  grep -E "rollback test|profile:" "$OUT/b$SEED.log"
  grep -E "profile:" "$OUT/a$SEED.log" | sed 's/^/plain run /'
  ok=1
  cmp -s "$OUT/a$SEED.hash" "$OUT/b$SEED.hash" || { echo "seed $SEED: GAME STATE DIFFERS:"; diff "$OUT/a$SEED.hash" "$OUT/b$SEED.hash" | head -4; ok=0; }
  cmp -s "$OUT/a$SEED.wav" "$OUT/b$SEED.wav" || { echo "seed $SEED: SOUND DIFFERS"; ok=0; }
  pics=0
  for F in $SHOTAT; do
    if cmp -s "$OUT/a${SEED}_$F.ppm" "$OUT/b${SEED}_$F.ppm"; then pics=$((pics + 1)); else echo "seed $SEED: PICTURE DIFFERS at frame $F"; ok=0; fi
    python tools/ppm2png.py "$OUT/b${SEED}_$F.ppm" "$OUT/s${SEED}_$F.png" >/dev/null 2>&1
    rm -f "$OUT/a${SEED}_$F.ppm" "$OUT/b${SEED}_$F.ppm"
  done
  [ $ok = 1 ] && echo "seed $SEED: same game state on all $(wc -l < "$OUT/a$SEED.hash") frames, same sound, same picture at $pics of $(echo $SHOTAT | wc -w) frames" || fail=1
  cp "$OUT/a$SEED.hash" "$OUT/last_plain_$SEED.hash"
  rm -f "$OUT/a$SEED.wav" "$OUT/b$SEED.wav"
done
[ $fail = 0 ] && echo "PASSED: $SET" || echo "FAILED: $SET"
exit $fail
