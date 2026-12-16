#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy
#
# Makes small made-up ROM sets of three regions, zipped together, apart and as folders, and checks which one is read
# (tools/check_rom_sets.cpp). Run from anywhere.
set -eu
cd "$(dirname "$0")/.."
out=build/check-rom-sets
rm -rf $out
mkdir -p $out/sets $out/lzma
python3 - $out/sets > $out/crcs <<'PY'
import os, sys, zipfile, zlib
root = sys.argv[1]
files = {"own.03": b"E" * 64, "japan.03": b"J" * 64, "asia.03": b"A" * 64, "both.04": b"b" * 64}
def zipped(name, *inside):
    os.makedirs(os.path.dirname(f"{root}/{name}"), exist_ok=True)
    with zipfile.ZipFile(f"{root}/{name}", "w", zipfile.ZIP_DEFLATED) as z:
        for one in inside:
            z.writestr(one, files[one])
def folder(name, *inside):
    os.makedirs(f"{root}/{name}")
    for one in inside:
        open(f"{root}/{name}/{one}", "wb").write(files[one])
zipped("merged/game.zip", *files)
for n in range(4):
    files["g%d" % n] = b"%d" % n * 32
for n in range(8):
    files["j%d" % n] = b"abcdefgh"[n:n + 1] * 16
files["even.03"], files["odd.03"] = b"x" * 32, b"y" * 32
japan = ["even.03", "odd.03", "both.04"] + ["j%d" % n for n in range(8)]
folder("graphics/game", "own.03", "both.04", "g0", "g1", "g2", "g3")
folder("graphics/gamej", *japan)
folder("lacking/gamej", *japan[:-1])
folder("renamed/gamej", "japan.03", "both.04")
os.rename(f"{root}/renamed/gamej/japan.03", f"{root}/renamed/gamej/another.name")
zipped("split/game.zip", "own.03", "both.04")
zipped("split/gamej.zip", "japan.03")
folder("folders/game", "own.03", "both.04")
folder("folders/gamej", "japan.03", "both.04")
zipped("one/gamej.zip", "japan.03", "both.04")
print(*(f"{zlib.crc32(files[f]):08x}" for f in ("own.03", "japan.03", "asia.03")))
PY
for f in recomp-common/lzma/*.c; do
    "${CC:-cc}" -O1 -DZ7_PPMD_SUPPORT -DZ7_EXTRACT_ONLY -c "$f" -o "$out/lzma/$(basename "$f" .c).o"
done
"${CXX:-c++}" -std=c++20 -Wall -Wextra -I machine -I recomp-common tools/check_rom_sets.cpp machine/romset.cpp machine/cps2crypt.cpp \
    machine/kabuki.cpp recomp-common/archive.cpp $out/lzma/*.o -lz -o $out/check
# shellcheck disable=SC2046
$out/check $out/sets $(cat $out/crcs)
echo "ok: the region's set chosen is the one read"
