#!/bin/bash
# Translates the user's own kof97 set with the Neo Geo Launcher's translator. Everything stays on this PC.
set -u
ROOT=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher
WORK=D:/Dev/Projects/ArcadeRecomp/work/kof97
LOG=/d/Dev/Projects/ArcadeRecomp/logs
mkdir -p "$LOG" /d/Dev/Projects/ArcadeRecomp/work
cd "$ROOT" || exit 1
# SDL2.dll beside the exe (the project ships it there)
[ -f build/cmake/SDL2.dll ] || cp /ucrt64/bin/SDL2.dll build/cmake/
echo "== id ==";  build/cmake/neogeo-launcher.exe D:/Neo/kof97.zip --print-id; echo "exit $?"
echo "== translate ==  $(date +%T)"
python tools/recomp_ngcd.py D:/Neo/kof97.zip --work "$WORK" > "$LOG/neo_translate_kof97.log" 2>&1; echo "exit $?"
echo "== done ==  $(date +%T)"
tail -30 "$LOG/neo_translate_kof97.log"
ls -la "$WORK" 2>/dev/null
