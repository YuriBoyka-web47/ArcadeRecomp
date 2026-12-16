#!/bin/bash
# Translates a Neo Geo set with gcc instead of TinyCC, into work/<set>_gcc (MSYS2 UCRT64 shell).
#   scripts/neo_translate_gcc.sh kof97          NGL_CC_OPT=-O2 scripts/neo_translate_gcc.sh kof97
set -u
SET=${1:?set name}
BASE=/d/Dev/Projects/ArcadeRecomp
cd "$BASE/neogeo-launcher" || exit 1
echo "== $SET with gcc ${NGL_CC_OPT:--O1} ==  $(date +%T)"
NGL_CC=gcc python tools/recomp_ngcd.py "D:/Neo/$SET.zip" --work "D:/Dev/Projects/ArcadeRecomp/work/${SET}_gcc" > "$BASE/logs/neo_translate_${SET}_gcc.log" 2>&1; rc=$?
echo "exit $rc  $(date +%T)"
grep -E "Done|rror|crashed" "$BASE/logs/neo_translate_${SET}_gcc.log" | head -8
ls -la "$BASE/work/${SET}_gcc/game.so" 2>/dev/null
exit $rc
