#!/bin/bash
# Rebuilds the Neo Geo Launcher after a source change (MSYS2 UCRT64 shell).
cd /d/Dev/Projects/ArcadeRecomp/neogeo-launcher || exit 1
cmake --build build/cmake > /d/Dev/Projects/ArcadeRecomp/logs/neo_rebuild.log 2>&1; rc=$?
echo "rebuild exit $rc"
[ $rc = 0 ] || grep -E "error" -A3 /d/Dev/Projects/ArcadeRecomp/logs/neo_rebuild.log | head -30
exit $rc
