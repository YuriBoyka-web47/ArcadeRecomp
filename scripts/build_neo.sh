#!/bin/bash
# Builds the Neo Geo Launcher natively in MSYS2 UCRT64 (the project's own Windows build is a Linux cross build).
set -u
LOG=/d/Dev/Projects/ArcadeRecomp/logs
mkdir -p "$LOG"
if ! pkg-config --exists sdl2; then
  echo "== installing SDL2 into MSYS2 =="
  pacman -S --noconfirm --needed mingw-w64-ucrt-x86_64-SDL2 > "$LOG/neo_pacman.log" 2>&1; echo "exit $?"
fi
pkg-config --modversion sdl2
cd /d/Dev/Projects/ArcadeRecomp/neogeo-launcher || exit 1
echo "== configure ==  $(date +%T)"
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release > "$LOG/neo_configure.log" 2>&1; echo "exit $?"
tail -5 "$LOG/neo_configure.log"
echo "== build ==  $(date +%T)"
cmake --build build/cmake > "$LOG/neo_build.log" 2>&1; echo "exit $?"
tail -25 "$LOG/neo_build.log"
echo "== done ==  $(date +%T)"
ls -la build/cmake/*.exe 2>/dev/null
