#!/usr/bin/env bash
# Developer build only. Run with bash from the Version 3 Source checkout. Builds the games of pilot_titles.txt.
#   bash scripts/pilot_04a1.sh [--repack Pilot-04A1-XXXXXX] ["/absolute/dino.zip"] ["/absolute/ffight.zip"]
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
# The reviewed games: "<id> <interface version>" a line
titles=$(sed -nE 's/^([a-z0-9]+) *\|[^|]*\|[^|]*\| *([0-9]+) *\|.*/\1 \2/p' scripts/pilot_titles.txt)
[[ -n $titles ]] || die "No games in scripts/pilot_titles.txt."
prior=
if [[ ${1:-} == --repack ]]; then
    [[ ${2:-} =~ ^Pilot-04A1-[[:alnum:]]{6}$ ]] || die "Use --repack Pilot-04A1-XXXXXX (folder name only)."
    prior="$project/$2"
    shift 2
    # Only reuse the compiled outputs of this workspace's previous pilot.
    # Never reuse its dependencies, game folders, logs, or settings.
    launcher="$prior/arcade-launcher.exe"
    modules="$prior/runtime"
    [[ ! -L $prior && ! -L $modules && ! -L $launcher ]] || die "Cannot reuse a linked pilot path."
    [[ -f $launcher ]] || die "Missing compiled files in $prior"
    while read -r id version; do
        file="$modules/ag-$id-v$version.dll"
        [[ ! -L $file ]] || die "Cannot reuse a linked pilot path: $file"
        [[ -f $file ]] || die "Missing compiled files in $prior: ${file##*/}. Make a new pilot."
    done <<< "$titles"
    # What those files were built from goes with them. Pilots made before
    # this record existed can still be repacked, but not staged for a tester.
    record="$prior/build.txt"
    deps="$prior/source-deps"
    [[ ! -L "$record" && ! -L "$deps" ]] || die "Cannot reuse a linked pilot path."
    echo "Repackaging: $prior"
fi
zips=() # "<id> <ZIP>": each named after its set
for arg in "$@"; do
    id=${arg##*/}; id=${id,,}; id=${id%.zip}
    [[ $arg == /* && ${arg,,} == */"$id".zip && $'\n'"$titles" == *$'\n'"$id "* ]] ||
        die "Supply absolute UCRT64 paths to the games' ZIPs: $(sed 's/ .*/.zip/' <<< "$titles" | xargs)."
    zips+=("$id $(cygpath -am "$arg")")
done
if [[ -z $prior ]]; then
    for tool in cmake ninja gcc g++ pkg-config; do
        command -v "$tool" >/dev/null || die "Missing developer tool: $tool"
    done
    pkg-config --exists sdl2 || die "SDL2 development files missing."
    [[ -f "$bin/zlib1.dll" ]] || die "Install mingw-w64-ucrt-x86_64-zlib in UCRT64."
    work=$(mktemp -d "$project/Build-04A1-XXXXXX")
    echo "Build: $work"
    opts=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DAG_CPS_PILOT=ON)
    cmake -S cps2recomp -B "$work/module" "${opts[@]}" "-DGAMES=$(cut -d" " -f1 <<< "$titles" | paste -sd";")" -DRECOMP_ARCHIVE_RAR=OFF
    cmake --build "$work/module" --target $(cut -d" " -f1 <<< "$titles") --parallel 4
    cmake -S neogeo-launcher -B "$work/ui" "${opts[@]}" -DNGL_REFERENCE_CPUS=OFF
    cmake --build "$work/ui" --target neogeo-launcher --parallel 4
    # The exact source, for stage_pilot.sh. Changed build inputs are said so.
    record="$work/build.txt"
    state=clean
    [[ -z $(git status --porcelain -- cps2recomp neogeo-launcher scripts/pilot_catalog.py scripts/pilot_titles.txt) ]] || state=changed
    printf '%s\n' "commit=$(git rev-parse HEAD)" "source=$state" "compiler=$(gcc -dumpfullversion)" > "$record"
    # Versions of the MSYS2 packages whose DLLs are staged (for the notices)
    pacman -Q 2>/dev/null | sed -nE 's/^mingw-w64-ucrt-x86_64-(SDL2|sdl2-compat|sdl3|zlib|libiconv|libgcc|libstdc\+\+|libwinpthread) /\1=/p' >> "$record" || true
    # The two libraries CMake downloads and links in: their source archives.
    deps="$work/source-deps"
    mkdir "$deps"
    cp "$work"/module/_deps/faac-subbuild/faac-populate-prefix/src/faac-2.2.tar.gz "$deps/"
    cp "$work"/module/_deps/switchres-subbuild/switchres-populate-prefix/src/v2.2.2.tar.gz "$deps/switchres-2.2.2.tar.gz"
    launcher="$work/ui/neogeo-launcher.exe"
    modules="$work/module"
fi

stage=$(mktemp -d "$project/Pilot-04A1-XXXXXX")
echo "Test folder: $stage"
mkdir "$stage/runtime" "$stage/games"
cp "$launcher" "$stage/arcade-launcher.exe"
built=()
while read -r id version; do
    cp "$modules/ag-$id-v$version.dll" "$stage/runtime/"
    built+=("$stage/runtime/ag-$id-v$version.dll")
done <<< "$titles"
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
bundle_imports "$stage/runtime" "${built[@]}"
cd "$stage"
# Keep the developer's PATH out of both tests. Capture GUI subprocess output
# and require the explicit marker, not just a shell prompt or zero exit.
run() { PATH="$system:$windows" ./arcade-launcher.exe --ag-cps "$@"; }
while read -r id version; do
    run check "$id" < /dev/null 2>&1 | tee "check-$id.log" || die "Runtime check failed. See $stage/check-$id.log"
    grep -Fq "Arcade Games: interpreter module loaded ($id v$version)" "check-$id.log" ||
        die "No module startup confirmation. See $stage/check-$id.log"
    echo "PASS: $id module loaded without an external game program."
done <<< "$titles"
for pair in ${zips[@]+"${zips[@]}"}; do
    id=${pair%% *}
    run test "$id" "${pair#* }" 2>&1 | tee "smoke-$id.log" || die "ZIP or interpreter test failed. See $stage/smoke-$id.log"
    grep -Eq '^600 frames in .*\(cpu: interp\)' "smoke-$id.log" || die "600 interpreter frames not confirmed."
    echo "PASS: $id, 600 offline interpreter frames."
done
echo "Open $stage/arcade-launcher.exe and use + Add games to select your ZIPs."
echo "This isolated pilot is not a release package. For a second PC: scripts/stage_pilot.sh ${stage##*/}"
