#!/bin/bash
# Compile port/netplay.cpp alone against the stand-in headers (a quick check, before the real build).
N=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/src/net
M=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/third_party/libchdr/deps/miniz-3.1.2
OUT=/d/Dev/Projects/ArcadeRecomp/logs/neo_net_try.log
g++ -std=gnu++20 -O1 -c "$N/port/netplay.cpp" -I"$N/shim" -I"$M" -I"$(dirname "$(find /d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/cmake -name miniz_export.h | head -1)")" \
    -o /d/Dev/Projects/ArcadeRecomp/logs/netplay_try.o > "$OUT" 2>&1
echo "exit $?"
grep -c 'error' "$OUT"
grep 'error' "$OUT" | sed 's/.*netplay.cpp/netplay.cpp/' | head -40
