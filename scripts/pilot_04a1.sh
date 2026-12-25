#!/usr/bin/env bash
# Developer build only. Run with bash from the Version 3 Source checkout.
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
[[ ${MSYSTEM:-} == UCRT64 ]] || die "Use MSYS2 UCRT64."
cd -P "$(dirname "$0")/.."
[[ ${PWD,,} == */"version 3/source" ]] || die "Run only in version 3/Source."
for tool in git objdump cygpath; do
    command -v "$tool" >/dev/null || die "Missing developer tool: $tool"
done
[[ $(git branch --show-current) == yuri/alpha-4 ]] || die "Expected yuri/alpha-4."
project=$(cd -P .. && pwd)
bin=/ucrt64/bin
windows=$(cygpath -u "${SYSTEMROOT:-C:/Windows}")
system="$windows/System32"
[[ -s "$bin/SDL2.dll" && -s "$bin/SDL3.dll" ]] || die "Missing UCRT64 SDL2.dll or SDL3.dll."
prior=
if [[ ${1:-} == --repack ]]; then
    [[ ${2:-} =~ ^Pilot-04A1-[[:alnum:]]{6}$ ]] || die "Use --repack Pilot-04A1-XXXXXX (folder name only)."
    prior="$project/$2"
    shift 2
    # Only reuse the two compiled outputs of this workspace's previous pilot.
    # Never reuse its dependencies, game folders, logs, or settings.
    launcher="$prior/arcade-launcher.exe"
    module="$prior/runtime/ag-dino-v1.dll"
    for file in "$prior" "$prior/runtime" "$launcher" "$module"; do
        [[ ! -L "$file" ]] || die "Cannot reuse a linked pilot path: $file"
    done
    [[ -f "$launcher" && -f "$module" ]] || die "Missing compiled files in $prior"
    # What those two files were built from goes with them. Pilots made before
    # this record existed can still be repacked, but not staged for a tester.
    record="$prior/build.txt"
    deps="$prior/source-deps"
    [[ ! -L "$record" && ! -L "$deps" ]] || die "Cannot reuse a linked pilot path."
    echo "Repackaging: $prior"
fi
zip=
if (( $# )); then
    [[ $# == 1 && $1 == /* && ${1,,} == */dino.zip ]] || die "Supply an absolute UCRT64 path to dino.zip."
    zip=$(cygpath -am "$1")
fi
if [[ -z $prior ]]; then
    for tool in cmake ninja gcc g++ pkg-config; do
        command -v "$tool" >/dev/null || die "Missing developer tool: $tool"
    done
    pkg-config --exists sdl2 || die "SDL2 development files missing."
    [[ -f "$bin/zlib1.dll" ]] || die "Install mingw-w64-ucrt-x86_64-zlib in UCRT64."
    work=$(mktemp -d "$project/Build-04A1-XXXXXX")
    echo "Build: $work"
    opts=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DAG_CPS_PILOT=ON)
    cmake -S cps2recomp -B "$work/module" "${opts[@]}" -DGAMES=dino -DRECOMP_ARCHIVE_RAR=OFF
    cmake --build "$work/module" --target dino --parallel 4
    cmake -S neogeo-launcher -B "$work/ui" "${opts[@]}" -DNGL_REFERENCE_CPUS=OFF
    cmake --build "$work/ui" --target neogeo-launcher --parallel 4
    # The exact source, for stage_pilot.sh. Changed build inputs are said so.
    record="$work/build.txt"
    state=clean
    [[ -z $(git status --porcelain -- cps2recomp neogeo-launcher scripts/pilot_catalog.py) ]] || state=changed
    printf '%s\n' "commit=$(git rev-parse HEAD)" "source=$state" "compiler=$(gcc -dumpfullversion)" > "$record"
    # Versions of the MSYS2 packages whose DLLs are staged (for the notices)
    pacman -Q 2>/dev/null | sed -nE 's/^mingw-w64-ucrt-x86_64-(SDL2|sdl2-compat|sdl3|zlib|libiconv|libgcc|libstdc\+\+|libwinpthread) /\1=/p' >> "$record" || true
    # The two libraries CMake downloads and links in: their source archives.
    deps="$work/source-deps"
    mkdir "$deps"
    cp "$work"/module/_deps/faac-subbuild/faac-populate-prefix/src/faac-2.2.tar.gz "$deps/"
    cp "$work"/module/_deps/switchres-subbuild/switchres-populate-prefix/src/v2.2.2.tar.gz "$deps/switchres-2.2.2.tar.gz"
    launcher="$work/ui/neogeo-launcher.exe"
    module="$work/module/ag-dino-v1.dll"
fi

stage=$(mktemp -d "$project/Pilot-04A1-XXXXXX")
echo "Test folder: $stage"
mkdir "$stage/runtime" "$stage/games"
cp "$launcher" "$stage/arcade-launcher.exe"
cp "$module" "$stage/runtime/"
cp -r neogeo-launcher/third_party/fonts "$stage/"
if [[ -f $record && -d $deps ]]; then
    cp "$record" "$stage/build.txt"
    cp -r "$deps" "$stage/source-deps"
fi

# sdl2-compat loads SDL3 dynamically during process startup, before the
# worker can set up the module. Its dependencies need to resolve there too.
cp "$bin/SDL2.dll" "$bin/SDL3.dll" "$stage/"
# Resolve PE imports separately in the two load locations. The worker uses
# LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32.
bundle_imports() {
    local dest=$1
    shift
    local -a queue=("$@")
    local i source imports dll
    for ((i=0; i<${#queue[@]}; ++i)); do
        source=${queue[i]}
        imports=$(LC_ALL=C objdump -p "$source" | awk '/DLL Name:/{sub(/\r$/, "", $3); print $3}') ||
            die "Cannot inspect $source"
        while IFS= read -r dll; do
            [[ -n $dll ]] || continue
            [[ ${dll,,} =~ ^[a-z0-9_+.-]+\.dll$ ]] || die "Invalid import in $source: $dll"
            case ${dll,,} in api-ms-win-*|ext-ms-win-*) continue;; esac
            [[ ! -s "$dest/$dll" ]] || continue
            # Only source runtime libraries from UCRT64. Do not search PATH,
            # the old pilot, the working launcher or a player's ZIP folder.
            if [[ ! -s "$bin/$dll" ]]; then
                [[ -f "$system/$dll" ]] && continue
                die "${source##*/} requires $dll (not in UCRT64 or System32)."
            fi
            echo "${source##*/} -> $dll"
            cp "$bin/$dll" "$dest/"
            queue+=("$dest/$dll")
        done <<< "$imports"
    done
}
bundle_imports "$stage" "$stage/arcade-launcher.exe" "$stage/SDL2.dll" "$stage/SDL3.dll"
bundle_imports "$stage/runtime" "$stage/runtime/ag-dino-v1.dll"
cd "$stage"
# Keep the developer's PATH out of both tests. Capture GUI subprocess output
# and require the explicit marker, not just a shell prompt or zero exit.
run() { PATH="$system:$windows" ./arcade-launcher.exe --ag-cps "$@"; }
run check 2>&1 | tee check.log || die "Runtime check failed. See $stage/check.log"
grep -Fq 'Arcade Games: interpreter module loaded (dino v1)' check.log ||
    die "No module startup confirmation. See $stage/check.log"
echo "PASS: module loaded without an external game program."
if [[ -n $zip ]]; then
    run test "$zip" 2>&1 | tee smoke.log || die "ZIP or interpreter test failed. See $stage/smoke.log"
    grep -Eq '^600 frames in .*\(cpu: interp\)' smoke.log || die "600 interpreter frames not confirmed."
    echo "PASS: 600 offline interpreter frames."
fi
echo "Open $stage/arcade-launcher.exe and use + Add games to select your ZIP."
echo "This isolated pilot is not a release package. For a second PC: scripts/stage_pilot.sh ${stage##*/}"
