#!/bin/bash
# The launcher's own save states (to a file) after our changes: save at frame 700, load in a new run, and both
# runs must be the same from there on (per-frame hashes and sound). MSYS2 UCRT64 shell.
#   scripts/neo_state_file_check.sh kof97
set -u
SET=${1:?set name}
BASE=D:/Dev/Projects/ArcadeRecomp
EXE=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/${BUILD:-cmake}/neogeo-launcher.exe
LIB=$BASE/${LIBDIR:-work/$SET}/game.so
T=$BASE/work/statecheck_$SET
mkdir -p "$T"; rm -f "$T"/*
NGL_RANDOM_INPUT=1 NGL_STATE_SAVE="$T/check.state@700" NGL_HASHLOG="$T/a.hash" "$EXE" "D:/Neo/$SET.zip" --headless 1500 --wav "$T/a.wav" --no-card --recomp "$LIB" 2> "$T/a.log" || { echo "run A failed"; tail -3 "$T/a.log"; exit 1; }
[ -f "$T/check.state" ] || { echo "no state written"; exit 1; }
NGL_RANDOM_INPUT=1 NGL_STATE_LOAD="$T/check.state" NGL_HASHLOG="$T/b.hash" "$EXE" "D:/Neo/$SET.zip" --headless 800 --wav "$T/b.wav" --no-card --recomp "$LIB" 2> "$T/b.log" || { echo "run B failed"; tail -3 "$T/b.log"; exit 1; }
bad=$(grep -Fxvf "$T/a.hash" "$T/b.hash" | wc -l)
n=$(($(stat -c %s "$T/b.wav") - 44))
if cmp -s <(tail -c "$n" "$T/a.wav") <(tail -c "$n" "$T/b.wav"); then snd="same"; else snd="DIFFERS"; fi
echo "$SET: state file $(($(stat -c %s "$T/check.state") / 1024)) KiB; $(wc -l < "$T/b.hash") frames after the load, $bad differ; sound $snd"
rm -f "$T"/*.wav
[ "$bad" = 0 ] && [ "$snd" = same ] && echo "PASSED: save state file, $SET" || { echo "FAILED: save state file, $SET"; exit 1; }
