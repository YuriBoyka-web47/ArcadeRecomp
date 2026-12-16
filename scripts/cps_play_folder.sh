#!/bin/bash
# Rebuilds the CPS game program (dino) after a source change and puts it where the launcher looks for CPS games:
# <folder>/cps/<set>.exe with the files it needs beside it, cps/roms/<set>.zip, cps/titles.tsv.
# MSYS2 UCRT64 shell.   scripts/cps_play_folder.sh [folder, default play]
# The program holds the game's translated code and the ROM set is the player's own: this folder is never shared.
set -u
BASE=/d/Dev/Projects/ArcadeRecomp
OUT=$BASE/${1:-play}/cps
cd $BASE/cps2recomp || exit 1
make GAME=dino > $BASE/logs/cps2_rebuild.log 2>&1; rc=$?
echo "rebuild exit $rc"
[ $rc = 0 ] || { grep -E "error" -A3 $BASE/logs/cps2_rebuild.log | head -20; exit 1; }
mkdir -p "$OUT/roms"
cp build/dino/dino.exe "$OUT/"
for d in libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll SDL3.dll zlib1.dll; do cp /ucrt64/bin/$d "$OUT/" || echo "missing $d"; done
# (any other DLL the program asks for that is not Windows' own)
for d in $(objdump -p build/dino/dino.exe | sed -n 's/.*DLL Name: //p'); do
    [ -f "/ucrt64/bin/$d" ] && [ ! -f "$OUT/$d" ] && cp "/ucrt64/bin/$d" "$OUT/" && echo "also copied $d"
done
cp rom/dino/dino.zip "$OUT/roms/"
# titles: "<set> TAB <name>" from each game's game.cfg (names only)
: > "$OUT/titles.tsv"
for cfg in games/*/game.cfg; do
    id=$(sed -n 's/^id *= *//p' "$cfg" | head -1); name=$(sed -n 's/^name *= *//p' "$cfg" | head -1)
    [ -n "$id" ] && [ -n "$name" ] && printf '%s\t%s\n' "$id" "$name" >> "$OUT/titles.tsv"
done
cp "$OUT/titles.tsv" $BASE/share_files/cps_titles.tsv
ls -la "$OUT" | sed 's/^/  /'
echo "titles: $(wc -l < "$OUT/titles.tsv")"
