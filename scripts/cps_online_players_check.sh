#!/bin/bash
# The games for three or four (runtime/online_players.h) that cannot be built here without their ROM sets: their
# changed files put through the compiler (no program made), and their choice of the board's Players, for an online
# match of 2, 3 and 4, checked against what it must be. MSYS2 UCRT64 shell, after a build of dino.
cd /d/Dev/Projects/ArcadeRecomp/cps2recomp || exit 1
CMD=$(ninja -C build/dino -t commands 2>/dev/null | grep -- 'games/dino/src/game.cpp' | grep -- ' -c ' | head -1)
CMD=${CMD//\\//} # (Windows paths)
[ -n "$CMD" ] || { echo "FAILED: no compile command (build dino first)"; exit 1; }
fail=0
for g in avsp armwar captcomm slammast ffightae dinoj:dino mbombrd:slammast; do
    set=${g%%:*}; src=${g##*:}; file=game.cpp; [ $src = dino ] && file=board.cpp
    c=${CMD//games\/dino\/src\/game.cpp/games/$src/src/$file}
    c=$(sed -E "s#games/dino/src( |\")#games/$src/src\1#g; s#games/dino( |\")#games/$set\1#g; s# -o [^ ]+# -fsyntax-only#; s# -MF [^ ]+##; s# -MT [^ ]+##; s# -MD##; s# -fmodules-ts##; s# -fmodule-mapper=[^ ]+##; s# -fdeps-format=[^ ]+##; s# -Winvalid-pch##; s# -include [^ ]*pch[^ ]*##" <<< "$c")
    if (cd build/dino && eval "$c") > /tmp/opc.log 2>&1; then echo "PASSED: $set compiles"; else echo "FAILED: $set"; head -5 /tmp/opc.log | cut -c1-220; fail=1; fi
done
for g in avsp armwar; do
    { echo '#include <cstdio>'; echo 'static int g_c, g_o; static int FeatureValue(const char *) { return g_c; } static int OnlinePlayers() { return g_o; }'
      sed -n '/^    int PlayersChoice() {/,/^    }/p' games/$g/src/game.cpp
      echo 'int main() { for (g_o = 2; g_o <= 4; g_o++) { for (g_c = 0; g_c <= MOST; g_c++) printf("%d", PlayersChoice()); printf(" "); } }'; } > /tmp/opc.cpp
    [ $g = avsp ] && { most=5; want="012345 212245 545545 "; } || { most=6; want="0123456 4343456 6565656 "; }
    g++ -DMOST=$most /tmp/opc.cpp -o /tmp/opc.exe && got=$(/tmp/opc.exe)" "; got=${got%% }; got="${got% } "
    [ "$got" = "$want" ] && echo "PASSED: $g's Players for 2, 3, 4 online: $got" || { echo "FAILED: $g: $got, not $want"; fail=1; }
done
exit $fail
