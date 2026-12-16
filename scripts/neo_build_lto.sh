#!/bin/bash
# A second build of the Neo Geo Launcher with link-time optimisation, in build/lto (MSYS2 UCRT64 shell).
cd /d/Dev/Projects/ArcadeRecomp/neogeo-launcher || exit 1
L=/d/Dev/Projects/ArcadeRecomp/logs/neo_build_lto.log
cmake -S . -B build/lto -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON > "$L" 2>&1 || { echo "configure failed"; tail -20 "$L"; exit 1; }
cmake --build build/lto --target neogeo-launcher >> "$L" 2>&1; rc=$?
echo "lto build exit $rc"
[ $rc = 0 ] || grep -E "error" -A3 "$L" | head -30
cp -f /ucrt64/bin/SDL2.dll build/lto/ 2>/dev/null
ls -la build/lto/neogeo-launcher.exe 2>/dev/null
exit $rc
