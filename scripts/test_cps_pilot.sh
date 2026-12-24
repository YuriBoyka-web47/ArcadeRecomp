#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mz=neogeo-launcher/third_party/libchdr/deps/miniz-3.1.2
python3 -B scripts/pilot_catalog.py cps2recomp/dat/cps2recomp.dat "$tmp/ag_dino.inc"
(cd cps2recomp && python3 -B tools/gamecfg.py --header "$tmp/game_info.h" dino)
grep -q '^#define GAME_ID "dino"' "$tmp/game_info.h"
gcc -O1 -c "$mz/miniz.c" -o "$tmp/miniz.o"
g++ -O1 -std=c++17 -Wall -Wextra -Ineogeo-launcher/src -isystem "$mz" -I"$tmp" \
    scripts/test_cps_pilot.cpp "$tmp/miniz.o" -o "$tmp/check"
"$tmp/check" "$tmp/pilot test"
