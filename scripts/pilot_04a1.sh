#!/usr/bin/env bash
# Developer build only. Run with bash from the Version 3 Source checkout.
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
[[ ${MSYSTEM:-} == UCRT64 ]] || die "Use MSYS2 UCRT64."
cd -P "$(dirname "$0")/.."
[[ ${PWD,,} == */"version 3/source" ]] || die "Run only in version 3/Source."
[[ $(git branch --show-current) == yuri/alpha-4 ]] || die "Expected yuri/alpha-4."
for tool in cmake ninja gcc g++ pkg-config objdump; do
    command -v "$tool" >/dev/null || die "Missing developer tool: $tool"
done
pkg-config --exists sdl2 || die "SDL2 development files missing."
if [[ ! -f /ucrt64/bin/SDL3.dll || ! -f /ucrt64/bin/zlib1.dll ]]; then
    die "Install build prerequisites in UCRT64, then rerun: pacman -S --needed mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-zlib"
fi
# Fresh sibling directories. No reused CMake cache, user data or external game program.
project=$(cd -P .. && pwd)
work=$(mktemp -d "$project/Build-04A1-XXXXXX")
echo "Build: $work"
opts=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DAG_CPS_PILOT=ON)
cmake -S cps2recomp -B "$work/module" "${opts[@]}" -DGAMES=dino -DRECOMP_ARCHIVE_RAR=OFF
cmake --build "$work/module" --target dino --parallel 4
cmake -S neogeo-launcher -B "$work/ui" "${opts[@]}" -DNGL_REFERENCE_CPUS=OFF
cmake --build "$work/ui" --target neogeo-launcher --parallel 4
stage=$(mktemp -d "$project/Pilot-04A1-XXXXXX")
echo "Test folder: $stage"
mkdir "$stage/runtime" "$stage/games"
cp "$work/ui/neogeo-launcher.exe" "$stage/arcade-launcher.exe"
cp "$work/module/ag-dino-v1.dll" "$stage/runtime/"
cp /ucrt64/bin/SDL2.dll "$stage/"
cp -r neogeo-launcher/third_party/fonts "$stage/"
# Copy only the linked UCRT64 runtime libraries from the developer toolchain,
# including their dependencies. Never look for DLLs next to the player's ZIP.
queue=("$stage/runtime/ag-dino-v1.dll")
for ((i=0; i<${#queue[@]}; ++i)); do
    imports=$(objdump -p "${queue[i]}" | awk '/DLL Name:/{print $3}')
    while read -r dll; do
        case ${dll,,} in
            sdl3.dll|zlib1.dll|libstdc++-6.dll|libgcc_s_seh-1.dll|libwinpthread-1.dll)
                [[ -f "$stage/runtime/$dll" ]] && continue
                cp "/ucrt64/bin/$dll" "$stage/runtime/"
                queue+=("$stage/runtime/$dll");;
        esac
    done <<< "$imports"
done
cd "$stage"
# Don't let the developer's PATH hide missing player dependencies.
run() { PATH="/c/Windows/System32:/c/Windows" ./arcade-launcher.exe --ag-cps "$@"; }
run check || die "Runtime load check failed."
echo "PASS: module loaded without an external game program."
if [[ $# -gt 0 ]]; then
    [[ $# == 1 && -f "$1" && ${1,,} == */dino.zip ]] || die "Supply an absolute path to dino.zip."
    # Only read the supplied ZIP. No copying, extracting or modifying it.
    run test "$(cygpath -am "$1")" 2>&1 | tee smoke.log || die "ZIP or interpreter test failed; see $stage/smoke.log"
    grep -Eq '^600 frames in .*cpu: interp' smoke.log || die "600 interpreter frames not confirmed."
    echo "PASS: 600 offline interpreter frames."
fi
echo "Open $stage/arcade-launcher.exe and use + Add games to select your ZIP."
echo "This isolated pilot is not a release package."
