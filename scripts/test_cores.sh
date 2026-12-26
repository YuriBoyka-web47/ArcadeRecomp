#!/usr/bin/env bash
# Runs every console game in a folder through its engine, without a window and as fast as it goes, and says for each:
# does it start, does the picture move, is there sound, how fast is it, does a saved game come back exactly, does
# "Continue" go on where it was closed, how much memory; and for online play, how many pictures can be done again in the
# time of one. The pictures it leaves are for looking at. For the speeds use JOBS=1 on a PC that does nothing else.
#   scripts/test_cores.sh <launcher folder> <folder with games> <new folder for the results>
# The games are the tester's own, or the free ones of scripts/get_free_games.sh. Nothing is written beside them, and
# nothing is ever deleted: the folder for the results must not be there yet. A machine that needs its BIOS finds it in
# the folder BIOS=..., under the name its engine looks for (neogeo-launcher/src/ag_bios.cpp): the tester's own file.
# Without BIOS=, the folder "bios" among the games is taken: get_free_games.sh puts a free one for the ColecoVision there.
set -uo pipefail
app=${1-}/arcade-launcher.exe; games=${2-}; out=${3-}; frames=${FRAMES:-1200}
[[ -f $app && -d $games && -n $out ]] || { sed -n 2,9p "$0"; exit 2; }
[[ ! -e $out ]] || { echo "The folder for the results is there already: $out"; exit 2; }
mkdir -p "$out/saves" "$out/system"
bios=${BIOS:-$games/bios}; [[ -d $bios ]] || bios=$out/system
# the start buttons, then some walking about; the Atari 7800 starts by its Reset (Z), and 1 is Pause on the older Sega ones
export KEYS_ALL="100:1 160:A 220:1 280:A 340-460:Right 480:A 500-600:Left 620:S 650:1 700-760:Down 780:A 820-900:Up 910:1 940:A"
export KEYS_7800="60:Z 160:A 280:A 340-460:Right 480:A 500-600:Left 700-760:Down 820-900:Up" KEYS_SEGA="160:A 280:A 340-460:Right 480:A 500-600:Left 620:S 700-760:Down 780:A 820-900:Up 940:A"
one() {
    IFS=$'\t' read -r machine dll set title file <<< "$1"
    [[ $machine != - ]] || { echo "SKIP not a console's game by its file: ${file##*/}" > "$out/x-$RANDOM$RANDOM.txt"; return; }
    local id=$machine-$set keys=$KEYS_ALL save=$out/saves/$machine
    case $machine in a7800) keys=$KEYS_7800;; sms|sg1000) keys=$KEYS_SEGA;; esac
    # (the screen of the Pokemon mini fades slowly, as the real one does: then no two runs give the same pictures. For
    # the comparison it is run with a screen that does not. A game that follows its clock still differs: the clock is the PC's.)
    local set_to=; [[ $machine != pokemini ]] || set_to=pokemini_lcdmode=3shades
    mkdir -p "$save"
    AG_CORE_TEST_SET=$set_to AG_CORE_TEST_KEYS=$keys timeout 120 "$app" --ag-core "$app_dir/cores/$dll" "$file" "$save" "$set" --machine "$machine" --system "$bios" --check "$frames" "$out/$id.bmp" 2>&1 | tr -d '\r' > "$out/$id.log"
    AG_CORE_TEST_SET=$set_to AG_CORE_TEST_KEYS=99999:1 timeout 120 "$app" --ag-core "$app_dir/cores/$dll" "$file" "$save" "$set" --machine "$machine" --system "$bios" --continue --check 1 "$out/again.$id.bmp" 2>&1 | tr -d '\r' > "$out/$id.again.log"
    awk -v id="$machine" -v t="$title" -v again="$(grep -m1 ^continue: "$out/$id.again.log")" '
        /^picture:/ { p = $2 "x" $4; shape = $6 + 0; fps = $7; n = $10 } /^speed:/ { v = $2; slow = $6 }
        /^sound:/ { hz = $2; came = $4; loud = $NF } /^state:/ { st = $2; back = $6 } /^again:/ { redo = $2 } /^card:/ { card = $2 } /^memory:/ { mb = $2 } /^kept:/ { kept = $3 }
        END { split(again, c, " "); go = c[2] == "yes," && c[4] == kept ? "yes" : "NO"
              ok = n > 20 && back ~ /^yes/ && go == "yes" && came + 0 > 97 && came + 0 < 103 ? "OK  " : p == "" ? "FAIL" : "LOOK"
              printf("%s %-7s %-20.20s %-8s %-5s %6.2f/s %5s pictures  %6sx speed %5s ms  sound %6s Hz %6s %-6s  state %6s: %-3s  continue: %-3s  again: %3s  card %-6s %3s MB\n", ok, id, t, p, shape, fps, n, v, slow, hz, came, (loud > 50 ? "heard" : "silent"), st, back, go, redo, card, mb) }' "$out/$id.log" > "$out/$id.txt"
}
app_dir=$1; export app app_dir out frames bios; export -f one
find "$games" -type f -not -path "$games/bios/*" -print0 | sort -z | xargs -0 "$app" --ag-core what | tr -d '\r' | tr '\n' '\0' | xargs -0 -P "${JOBS:-4}" -I{} bash -c 'one "$1"' _ {}
cat "$out"/*.txt | sort -k2,2 -k3,3
echo "$(cat "$out"/*.txt | grep -c ^OK) of $(cat "$out"/*.txt | wc -l) run well"
cat "$out"/*.txt | awk '$1 != "SKIP" { all[$2]; if (/ heard /) heard[$2]; if ($1 == "OK") well[$2] }
    END { for (m in all) { if (!(m in well)) printf "no game runs well on: %s\n", m; if (!(m in heard)) printf "no sound was heard on: %s\n", m } }'
