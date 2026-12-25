#!/usr/bin/env bash
# Linux shell regression test with stand-ins for Windows binaries and objdump.
# This tests packaging and result handling only, not Windows or game execution.
set -euo pipefail
cd "$(dirname "$0")"
t=$(mktemp -d)
trap 'rm -rf -- "$t"' EXIT
root="$t/version 3"
src="$root/Source"
old="$root/Pilot-04A1-E68pKN"
mkdir -p "$src/scripts" "$src/neogeo-launcher/third_party/fonts" "$old/runtime" "$t/tools" "$t/windows/System32"
sed 's|^bin=/ucrt64/bin$|bin="$TEST_BIN"|' pilot_04a1.sh > "$src/scripts/pilot.sh"
cp pilot_titles.txt "$src/scripts/"
export TEST_BIN="$t/tools" SYSTEMROOT="$t/windows" MSYSTEM=UCRT64 PATH="$t/tools:$PATH"
for lib in SDL2.dll SDL3.dll libiconv-2.dll libcharset-1.dll libwinpthread-1.dll; do
    echo fixture > "$TEST_BIN/$lib"
done
touch "$SYSTEMROOT/System32/KERNEL32.dll"
for game in dino ffight; do echo "compiled $game" > "$old/runtime/ag-$game-v1.dll"; done
echo stale > "$old/SDL3.dll"
cat > "$old/arcade-launcher.exe" <<'FAKE'
#!/bin/bash
set -eu
[[ $PATH == "$SYSTEMROOT/System32:$SYSTEMROOT" && $1 == --ag-cps ]]
for lib in SDL2.dll SDL3.dll libiconv-2.dll libcharset-1.dll runtime/{ag-dino-v1,ag-ffight-v1,SDL3,libiconv-2,libcharset-1,libwinpthread-1}.dll; do
    [[ -s $lib ]]
done
[[ $(<SDL3.dll) == fixture && ! -e KERNEL32.dll && ! -e libwinpthread-1.dll ]]
if [[ $2 == check ]]; then
    [[ $# == 3 ]]
    [[ ${MODE:-} == silent && $3 == ffight ]] || echo "Arcade Games: interpreter module loaded ($3 v1)" >&2
else
    [[ $2 == test && $4 == "/fixture games/$3.zip" ]]
    echo "${FRAMES:-600} frames in 1.00 s: 600 a second (cpu: interp)" >&2
    exit "${STATUS:-0}"
fi
FAKE
cat > "$TEST_BIN/objdump" <<'FAKE'
#!/bin/bash
echo 'DLL Name: KERNEL32.dll'
echo 'DLL Name: api-ms-win-crt-string-l1-1-0.dll'
case ${2##*/} in
    arcade-launcher.exe) echo 'DLL Name: SDL2.dll';;
    ag-dino-v1.dll) echo 'DLL Name: libwinpthread-1.dll';;
    ag-ffight-v1.dll) printf 'DLL Name: %s\n' libwinpthread-1.dll SDL3.dll;;
    SDL3.dll) printf 'DLL Name: libiconv-2.dll\r\n';;
    libiconv-2.dll) echo 'DLL Name: libcharset-1.dll';;
    libcharset-1.dll) echo 'DLL Name: libiconv-2.dll';;
esac
FAKE
printf '%s\n' '#!/bin/bash' 'echo yuri/alpha-4' > "$TEST_BIN/git"
printf '%s\n' '#!/bin/bash' 'echo "$2"' > "$TEST_BIN/cygpath"
chmod +x "$old/arcade-launcher.exe" "$TEST_BIN/"{cygpath,git,objdump}
base=(bash "$src/scripts/pilot.sh" --repack)
retry=("${base[@]}" "${old##*/}" '/fixture games/dino.zip' '/fixture games/ffight.zip')
"${retry[@]}" > "$t/out"
for game in dino ffight; do
    grep -q "PASS: $game module loaded" "$t/out"
    grep -q "PASS: $game, 600 offline interpreter frames" "$t/out"
done
[[ $(<"$old/SDL3.dll") == stale && -z $(find "$old" -name 'smoke*') ]]
if MODE=silent "${retry[@]}" > "$t/out" 2>&1; then exit 1; fi
grep -q 'No module startup confirmation' "$t/out"
if FRAMES=599 "${retry[@]}" > "$t/out" 2>&1; then exit 1; fi
grep -q '600 interpreter frames not confirmed' "$t/out"
if STATUS=3 "${retry[@]}" > "$t/out" 2>&1; then exit 1; fi
grep -q 'ZIP or interpreter test failed' "$t/out"
if "${base[@]}" '../not-a-pilot' > "$t/out" 2>&1; then exit 1; fi
if "${base[@]}" "${old##*/}" '/fixture games/ffightj.zip' > "$t/out" 2>&1; then exit 1; fi
grep -q 'paths to the games. ZIPs: dino.zip ffight.zip' "$t/out"
mv "$old/runtime/ag-ffight-v1.dll" "$t/"
if "${retry[@]}" > "$t/out" 2>&1; then exit 1; fi
grep -q 'Missing compiled files in .*ag-ffight-v1.dll' "$t/out"
mv "$t/ag-ffight-v1.dll" "$old/runtime/"
rm "$TEST_BIN/libiconv-2.dll"
if "${retry[@]}" > "$t/out" 2>&1; then exit 1; fi
grep -q 'SDL3.dll requires libiconv-2.dll' "$t/out"
echo "PASS: simulated packaging, dependency closure, isolated retry and failure handling"
