#!/usr/bin/env bash
# The engines of the older consoles (neogeo-launcher/src/ag_machines.cpp): libretro cores, each built from the commit
# written here, into neogeo-launcher/cores/ of this checkout: the libraries, their licences and their source, never in Git.
# What a machine's maker wrote (a BIOS) and what may not be sold is taken out of them first: scripts/cores/ has what
# takes its place, and docs/ENGINES.md says why. Only the builder runs this, once. MSYS2 UCRT64 with cmake, ninja and
# python3. What is fetched is kept in deps/ beside Source. About twenty minutes.
#   bash scripts/build_cores.sh              all of them
#   bash scripts/build_cores.sh mgba stella  only these, again, into the folder that is there
# JOBS=1 leaves more of the PC free. Three are built at a time, each with JOBS programs (4).
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
cd -P "$(dirname "$0")/.."
[[ ${MSYSTEM:-} == UCRT64 ]] || die "Use MSYS2 UCRT64."
here=$PWD; to="$here/neogeo-launcher/cores"; deps="$(cd -P .. && pwd)/deps"; jobs=${JOBS:-4}
system="$(cygpath -u "${SYSTEMROOT:-C:/Windows}")/System32"
for tool in git make cmake ninja gcc g++ python3 objdump strip xz; do command -v "$tool" >/dev/null || die "Missing developer tool: $tool"; done

# name | address | commit | what is taken of it (^: not this: other systems, and what is not built here) | its licences
engines="
mesen|https://github.com/libretro/Mesen.git|db07fcfce64cb09e95b4c61bff39d94c457eeddb|. :^.github|LICENSE
bsnes|https://github.com/libretro/bsnes-libretro.git|f9344df74b3a6de49996cd4841038443ef595502|. :^.github :^.assets :^shaders :^bsnes/Database/Cheat* :^bsnes/gb/.github :^bsnes/gb/iOS :^bsnes/gb/Cocoa :^bsnes/gb/QuickLook :^bsnes/gb/HexFiend :^bsnes/gb/AppleCommon :^bsnes/gb/JoyKit :^bsnes/gb/OpenDialog :^bsnes/gb/SDL :^bsnes/gb/Windows :^bsnes/gb/XdgThumbnailer :^bsnes/gb/FreeDesktop :^bsnes/gb/Shaders :^bsnes/gb/Tester :^bsnes/gb/Misc|LICENSE.txt GPLv3.txt CREDITS.md libco/LICENSE bsnes/gb/LICENSE
mgba|https://github.com/libretro/mgba.git|0756cfb071bf1031b60777cfa02efa360a015c32|. :^.github :^cinema :^res :^src/platform/qt :^src/platform/3ds :^src/platform/psp2 :^src/platform/switch :^src/platform/wii :^src/platform/sdl :^src/platform/python :^src/platform/example :^src/third-party/sqlite3 :^src/third-party/libpng :^src/third-party/zlib :^src/third-party/lzma :^src/third-party/discord-rpc|LICENSE src/third-party/inih/LICENSE.txt
blastem|https://github.com/libretro/blastem.git|efdf9c9018ad8cba7700cd19b9b706da12aa9f0a|. :^.github :^android|COPYING libchdr/LICENSE.txt lzma/LICENSE.txt zlib/LICENSE
gearsystem|https://github.com/drhelius/Gearsystem.git|113f02eb79834a746df4c036dac1b60d92e4c30b|src platforms/libretro platforms/shared/makefiles platforms/shared/dependencies/miniz LICENSE|LICENSE src/audio/COPYING.LESSER
beetle-ngp|https://github.com/libretro/beetle-ngp-libretro.git|a50d5ac288a81f2104ddf43195a4efdd15c72227|. :^.github|COPYING
beetle-wswan|https://github.com/libretro/beetle-wswan-libretro.git|77d26500ac23f7d30ecfd4014a9ce2bdcbe67963|. :^.github|COPYING
beetle-pce|https://github.com/libretro/beetle-pce-libretro.git|b20b1feb727b5d04ccd34bfee6026d14d416239f|. :^.github|COPYING
stella|https://github.com/stella-emu/stella.git|ae8b78a0934e0876c9226567f73e2316b037a418|. :^.github :^test :^docs :^debian :^src/os/macos :^src/os/windows :^src/os/unix :^src/tools :^src/lib/libpng :^src/lib/sqlite|License.txt Copyright.txt src/lib/dr_libs/LICENSE src/lib/httplib/LICENSE src/lib/json/LICENSE.MIT
prosystem|https://github.com/libretro/prosystem-libretro.git|8a88014287c7a01cd568067e5a557d0a2b2a051f|. :^.github|License.txt bupboop/License.txt
beetle-vb|https://github.com/libretro/beetle-vb-libretro.git|3d8052cfee21bf3987545edc684c37f150155d4f|. :^.github :^tests|COPYING
handy|https://github.com/libretro/libretro-handy.git|bc55d462f0b2d6b073ea93dc552ebd73cec60fd1|. :^.github|lynx/license.txt
gearcoleco|https://github.com/drhelius/Gearcoleco.git|b67899a61853a2c2eae04223e24b966ae075c5b4|src platforms/libretro platforms/shared/makefiles platforms/shared/dependencies/miniz LICENSE|LICENSE src/audio/COPYING.LESSER
vecx|https://github.com/libretro/libretro-vecx.git|12140f798801cff7e4d132b4eb6f0483538ed243|. :^.github :^bios :^rom.dat :^hw :^tests :^tools|LICENSE.md
gw|https://github.com/libretro/gw-libretro.git|864cffd1a73acfecc79c9e9daec9f45d71b44efd|. :^.github :^tests|LICENSE gwlua/LICENSE gwrom/LICENSE retroluxury/LICENSE bzip2/LICENSE lua/src/lua.h
pokemini|https://github.com/libretro/PokeMini.git|132111b76343559860532a1ccc094f93f1ed5650|. :^.github|LICENSE
virtualjaguar|https://github.com/libretro/virtualjaguar-libretro.git|fe9b5a01ab8db0dcd18839565bc4d5136a92cf68|libretro.c libretro_core_options.h libretro_core_options_intl.h Makefile Makefile.common link.T exports.list src libretro-common deps LICENSE README.md|LICENSE src/bios/budboot/LICENSE deps/libchdr/LICENSE.txt deps/libchdr/deps/lzma-25.01/LICENSE
yabause|https://github.com/libretro/yabause.git|80f30ebb54f5799b5eab577cef4fffb94c9f5ece|README.md yabause :^yabause/src/android :^yabause/src/cocoa :^yabause/src/dreamcast :^yabause/src/gtk :^yabause/src/qt :^yabause/src/runner :^yabause/src/gllibs :^yabause/src/play :^yabause/l10n|yabause/COPYING yabause/AUTHORS yabause/src/musashi/readme.txt yabause/src/libchdr/LICENSE.txt yabause/src/libchdr/deps/flac-1.3.3/COPYING.Xiph yabause/src/libchdr/deps/lzma-19.00/LICENSE yabause/src/libchdr/deps/zlib-1.2.11/README
clownmdemu|https://github.com/Clownacy/clownmdemu-libretro.git|a4e557c73258e890fd94542d88c6249d8d98ed75|.|LICENCE.txt common/LICENCE.txt common/core/LICENCE.txt common/core/libraries/clown68000/LICENCE.txt common/core/libraries/clownz80/LICENCE.txt common/core/libraries/clowncommon/licence.txt common/clowncd/LICENCE.txt common/clowncd/libraries/clownresampler/LICENCE.txt common/clowncd/libraries/chd/libchdr/LICENSE.txt mcd-boot-rom-source/LICENSE
dosbox-pure|https://codeberg.org/schelling/dosbox-pure.git|9f829672c0260b2cf0171a2fd2a297ae85a7dc51|. :^.github :^images :^jni|LICENSE DOSBOX-AUTHORS DOSBOX-THANKS
"
# what an engine has built in and keeps the source of somewhere else: name | address | commit | its folder in the source
extras="
clownmdemu|https://github.com/Clownacy/clownmdemu-mcd-boot.git|ebdf03cda77383bda3d1c9e4d69f89a1d19d7233|mcd-boot-rom-source
"
line() { grep "^$1|" <<< "$engines"; }
make_it() { local v=$1; shift; nice -n 10 make platform=win CC="gcc -static" CXX="g++ -static" GIT_VERSION="-$v" -j"$jobs" "$@"; }
apply() { git -c core.autocrlf=false -c core.safecrlf=false apply -p1 "$1"; }   # (a change of ours to their files, exactly as it is written)

one() {   # builds the engine of this name in $work/name, and puts it, its licences and its source into $work/out
    local name=$1 address commit parts licences short src tree x
    IFS='|' read -r _ address commit parts licences <<< "$(line "$name")"
    short=${commit:0:8}; src="$deps/$name"; tree="$work/$name/$name-$short"
    if [[ ! -d $src ]]; then git clone -q -c core.autocrlf=false "$address" "$src.part"; mv "$src.part" "$src"; fi
    git -C "$src" cat-file -e "$commit^{commit}" 2>/dev/null || git -C "$src" fetch -q origin "$commit"
    mkdir "$work/$name"
    git -C "$src" archive --prefix="$name-$short/" "$commit" -- $parts | tar x -C "$work/$name"
    if git -C "$src" ls-tree -r "$commit" | grep -q '^160000 '; then
        # it has parts that are repositories of their own: each one at the commit that this one names
        git -C "$src" -c advice.detachedHead=false checkout -q --detach "$commit"
        git -C "$src" submodule -q update --init --recursive
        git -C "$src" submodule -q foreach --recursive "git -c core.autocrlf=false archive --prefix=$name-$short/\$displaypath/ \$sha1 | tar x -C $work/$name"
    fi
    while IFS='|' read -r _ address commit parts; do
        [[ -n $address ]] || continue
        x="$deps/$(basename "$address" .git)"
        if [[ ! -d $x ]]; then git clone -q -c core.autocrlf=false "$address" "$x.part"; mv "$x.part" "$x"; fi
        git -C "$x" cat-file -e "$commit^{commit}" 2>/dev/null || git -C "$x" fetch -q origin "$commit"
        git -C "$x" archive --prefix="$name-$short/$parts/" "$commit" | tar x -C "$work/$name"
    done < <(grep "^$name|" <<< "$extras" || true)
    IFS='|' read -r _ address commit parts licences <<< "$(line "$name")"
    if [[ $name == clownmdemu ]]; then
        # Its Sega CD starts with a small program of the engine's own makers, not with Sega's: it is built in as numbers
        # (common/core/source/mega-cd-boot-rom.c), and the program it was made from is mcd-boot-rom-source here.
        # (22 MB of sounds for trying out a part that turns one sound speed into another: not for the engine)
        rm -r -- "$tree/common/clowncd/libraries/clownresampler/tests" "$tree/common/clowncd/libraries/clownresampler/examples"
    fi
    if [[ $name == gearsystem ]]; then
        # The extra sound chip of the Japanese Master System is code of Genesis Plus GX, which may not be sold or used
        # commercially. The launcher's licence allows that to everybody, so a silent chip takes its place.
        rm -- "$tree/src/audio/emu2413/"*
        cp scripts/cores/gearsystem/emu2413.* "$tree/src/audio/emu2413/"
    fi
    if [[ $name == beetle-vb ]]; then
        # Its floating-point part (SoftFloat 2b) may only be used by those who promise its author to stand in for all
        # damage: not a rule we can pass on. Mednafen itself has replaced it since: that newer part is put in here.
        # (scripts/cores/beetle-vb/compare.cpp: the same answers and flags as before.)
        rm -r -- "$tree/mednafen/hw_cpu/v810/fpu-new"
        cp scripts/cores/beetle-vb/v810_fp_ops.* "$tree/mednafen/hw_cpu/v810/"
        (cd "$tree" && apply "$here/scripts/cores/beetle-vb/fp.patch")
    fi
    if [[ $name == handy ]]; then
        # The file that opens the locked start of a game came without any licence. Ours does the same.
        cp scripts/cores/handy/lynxdec.cpp "$tree/lynx/lynxdec.cpp"
    fi
    if [[ $name == vecx ]]; then
        # The Vectrex's system program is its maker's: free to copy, not to sell. It is not built in (and not in the
        # source that goes into the package): the engine reads the player's file. And a saved game was written 8
        # bytes past its end on Windows, and did not come back exactly: its size is counted right, and what was
        # missing in it is there.
        mkdir "$tree/bios"; cp scripts/cores/vecx/system.h "$tree/bios/"
        (cd "$tree" && apply "$here/scripts/cores/vecx/changes.patch")
    fi
    if [[ $name == virtualjaguar ]]; then
        # Atari's four boot ROMs are not free software: empty ones take their place. Cartridges start without them.
        cp scripts/cores/virtualjaguar/*.c "$tree/src/bios/"
        # (its build asks Git which version it is: here that is the commit written above)
        printf '#ifndef VJAG_VERSION_H\n#define VJAG_VERSION_H\n#define CORE_BASE_VERSION "%s"\n#define GIT_VERSION " %s"\n#define CORE_VERSION CORE_BASE_VERSION GIT_VERSION\n#endif\n' \
            "$(sed -nE 's/^CORE_BASE_VERSION[[:space:]]*:?=[[:space:]]*//p' "$tree/Makefile" | head -1)" "$short" > "$tree/src/core/version.h"
    fi
    tar c --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$(git -C "$src" show -s --format=%ct "$commit")" -C "$work/$name" "$name-$short" | xz -9e > "$work/out/source/$name-$short.tar.xz"
    mkdir "$work/out/licenses/$name"
    for x in $licences; do cp "$tree/$x" "$work/out/licenses/$name/${x//\//-}"; done
    cd "$tree"
    case $name in
        mesen) cd Libretro; make_it "$short";;
        stella) cd src/os/libretro; make_it "$short";;
        gearsystem|gearcoleco) cd platforms/libretro; make_it "$short";;
        vecx) make_it "$short" HAS_GPU=0;;       # (it draws itself: the launcher's player takes plain pictures)
        yabause) cd yabause/src/libretro; make_it "$short";;
        virtualjaguar) make_it "$short" GC_STYLE=none;;   # (as it is set, 23 MB of empty memory are written into the library)
        dosbox-pure) nice -n 10 make platform=windows CXX="g++ -static" -j"$jobs";;   # (its build knows MSYS2 by that word)
        blastem)
            # (its own settings link on one processor: ten minutes)
            nice -n 10 make libblastem.dll OS=Windows CC=gcc CPU=x86_64 LIBRETRO=1 PYTHON=python3 OPT="-O2 -flto=$jobs" -j"$jobs"
            mv libblastem.dll blastem_libretro.dll;;
        mgba)
            local off=()
            for x in BUILD_{QT,SDL,UPDATER,GL,GLES2,GLES3} ENABLE_{DEBUGGERS,SCRIPTING} USE_{EPOXY,LUA,FFMPEG,DISCORD_RPC,SQLITE3,ZLIB,PNG,MINIZIP,LIBZIP,LZMA,ELF,FREETYPE,JSON_C}; do off+=("-D$x=OFF"); done
            mkdir "$work/$name/made"; cd "$work/$name/made"
            cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_LIBRETRO=ON -DSKIP_LIBRARY=ON "${off[@]}" "$tree"
            nice -n 10 ninja -j"$jobs" mgba_libretro;;
        *) make_it "$short";;
    esac
    local dll missing
    dll=$(ls ./*_libretro.dll); [[ -s $dll ]]
    strip -o "$work/out/${dll##*/}" "$dll"; echo "${dll##*/}" > "$work/$name.dll"
    # it must load on a PC that has nothing of ours: only with what Windows has
    while read -r missing; do
        case ${missing,,} in ''|api-ms-win-*) ;; *) [[ -f $system/$missing ]] || { echo "${dll##*/} needs $missing"; return 1; };; esac
    done < <(objdump -p "$work/out/${dll##*/}" | awk '/DLL Name:/{sub(/\r$/, "", $3); print $3}')
}

names=("$@")
if ((!$#)); then
    [[ ! -e $to ]] || { echo "Already there: $to"; exit 0; }
    mapfile -t names < <(sed -nE 's/^([a-z-]+)\|.*/\1/p' <<< "$engines")
fi
for n in "${names[@]}"; do line "$n" > /dev/null || die "No such engine: $n"; done
mkdir -p "$deps"
work=$(mktemp -d); trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/out/source" "$work/out/licenses" "$work/log"
# the slow ones first, three at a time
mapfile -t names < <(printf '%s\n' "${names[@]}" | awk '{print ($1 == "blastem" ? 0 : $1 == "stella" ? 1 : $1 == "mgba" ? 2 : 3), $1}' | sort -n | cut -d' ' -f2)
built=() failed=()
finish() {   # waits for the next one
    local done name
    if wait -n -p done; then name=${who[$done]}; built+=("$name"); echo "built: $name ($((SECONDS / 60)) min)"
    else name=${who[$done]}; failed+=("$name"); echo "FAILED: $name"; grep -iE 'error|undefined|needs|No rule|cannot' "$work/log/$name" | head -8; fi
    unset "who[$done]"
}
declare -A who=()
for n in "${names[@]}"; do
    while ((${#who[@]} >= 3)); do finish; done
    ( set -e; one "$n" ) > "$work/log/$n" 2>&1 &
    who[$!]=$n
done
while ((${#who[@]})); do finish; done
((${#built[@]})) || die "None was built."
# nothing of the builder in them
for private in "$(cygpath -am "$HOME")" "$HOME/" "$(cygpath -am ..)" "$(cd .. && pwd)"; do
    if hit=$(cd "$work/out" && grep -rlaiF -- "$private" . || grep -rlaiF -- "${private//\//\\}" .); then die "A private path is in: $hit"; fi
done
mkdir -p "$to/source" "$to/licenses"
for n in "${built[@]}"; do
    rm -rf -- "${to:?}/licenses/$n"; rm -f -- "${to:?}/source/$n"-*.tar.xz
    cp -r "$work/out/licenses/$n" "$to/licenses/"; cp "$work/out/source/$n"-*.tar.xz "$to/source/"; cp "$work/out/$(<"$work/$n.dll")" "$to/"
done
du -sh "$to" "$to"/*
((!${#failed[@]})) || die "The others are in place. Not built: ${failed[*]}. Again, only them: bash scripts/build_cores.sh ${failed[*]}"
