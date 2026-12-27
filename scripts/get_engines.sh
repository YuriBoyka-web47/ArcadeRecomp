#!/usr/bin/env bash
# The programs that play games of other machines, unchanged from their makers, into neogeo-launcher/engines/ of this
# checkout: MAME (other arcade games), Dolphin (Wii and GameCube), RMG (Nintendo 64), melonDS (Nintendo DS), Flycast
# (Dreamcast), PCSX2 (PlayStation 2), ScummVM (adventure games) and openMSX (MSX). They go into the package, so that a
# player fetches nothing; they are never in Git. Only the builder runs this, once. MSYS2 UCRT64.
# What is fetched is kept in deps/ beside Source, and used only when its SHA-256 is the one written here.
# Dolphin and PCSX2 need Microsoft's C++ runtime, which not every PC has: its files are put beside them, from the
# redistributable folder of the Visual Studio on this PC (REDIST=/absolute/folder names another one).
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
cd -P "$(dirname "$0")/.."
[[ ${MSYSTEM:-} == UCRT64 ]] || die "Use MSYS2 UCRT64."
to="$PWD/neogeo-launcher/engines"; deps="$(cd -P .. && pwd)/deps"
[[ ! -e $to ]] || { echo "Already there: $to"; exit 0; }
system="$(cygpath -u "${SYSTEMROOT:-C:/Windows}")/System32"; tar="$system/tar.exe"
mkdir -p "$deps"
fetch() {   # name, address, SHA-256
    [[ -s $deps/$1 ]] || { curl -fL --proto =https --proto-redir =https --retry 2 -sS -o "$deps/$1.part" "$2"; mv "$deps/$1.part" "$deps/$1"; }
    echo "$3 *$deps/$1" | sha256sum -c --quiet || die "$deps/$1 is not the file its makers published."
}
fetch mame0289b_x64.exe https://github.com/mamedev/mame/releases/download/mame0289/mame0289b_x64.exe a1aa7912168c9d1b05e611906bc21b8b9be3935822aead36d12a1da363150b7d &
one=$!
fetch dolphin-2612-x64.7z https://dl.dolphin-emu.org/releases/2612/dolphin-2612-x64.7z fc5a702ef369a822cd29c61e114ee36499ad747fe7acdc439bc2a907e890f5ad
fetch RMG-Portable-Windows64-v0.9.1.zip https://github.com/Rosalie241/RMG/releases/download/v0.9.1/RMG-Portable-Windows64-v0.9.1.zip 5c81292e5c17ed40381cbe1aea1b6fd61d7ef6be4307857f6135cbd3bacd297d
fetch melonDS-1.1-windows-x86_64.zip https://github.com/melonDS-emu/melonDS/releases/download/1.1/melonDS-1.1-windows-x86_64.zip 9f3f8a244103be20b5b657af5b0ed1b2a66bb20a7181476a6d294c9a53d4f8c8
fetch flycast-win64-2.7.zip https://github.com/flyinghead/flycast/releases/download/v2.7/flycast-win64-2.7.zip 7edf489ba6b3053703a18ce8233767eb71a2d89e4bda0421b312c2167a739161
fetch pcsx2-v2.8.2-windows-x64-Qt.7z https://github.com/PCSX2/pcsx2/releases/download/v2.8.2/pcsx2-v2.8.2-windows-x64-Qt.7z 7dfc829ca1994cc1045ac49f05e39b6cf968b72e6a374c40e05c2a2b4ac200b4
fetch scummvm-2026.4.0-win32-x86_64.zip https://downloads.scummvm.org/frs/scummvm/2026.4.0/scummvm-2026.4.0-win32-x86_64.zip fb60cfc0828ed86ef24a60c04b9390676493ab85892d81c56d1de90367d56736
fetch openmsx-22.0-windows-vc-x64-bin.zip https://github.com/openMSX/openMSX/releases/download/RELEASE_22_0/openmsx-22.0-windows-vc-x64-bin.zip 7168fe87d868915e49cca006a9e6132198cedf393be973b58d53fe0df286f7c9
wait $one || die "MAME is not there."
work=$(mktemp -d "$PWD/neogeo-launcher/engines.XXXXXX"); trap 'rm -rf -- "$work"' EXIT
mkdir "$work/mame" "$work/out" "$work/n64" "$work/nds" "$work/dc" "$work/ps2" "$work/msx"

# MAME, without what only its developers use
leave=(); for no in mame.sym castool.exe chdman.exe floptool.exe imgtool.exe jedutil.exe ldresample.exe ldverify.exe nltool.exe nlwav.exe romcmp.exe unidasm.exe docs hash roms; do leave+=(--exclude "$no"); done
"$tar" -xf "$(cygpath -w "$deps/mame0289b_x64.exe")" -C "$(cygpath -w "$work/mame")" "${leave[@]}"
"$work/mame/mame.exe" -listxml | python3 -I scripts/mame_list.py "$work/mame/arcade-games.tsv"

# Dolphin, without its updater (the launcher's package brings a new one) and its tool for the command line
"$tar" -xf "$(cygpath -w "$deps/dolphin-2612-x64.7z")" -C "$(cygpath -w "$work/out")"
rm "$work/out/Dolphin-x64/Updater.exe" "$work/out/Dolphin-x64/DolphinTool.exe"
mv "$work/out/Dolphin-x64" "$work/dolphin"; rmdir "$work/out"

# RMG, without the picture part whose licence allows no commercial use (it has three others) and without voice control
"$tar" -xf "$(cygpath -w "$deps/RMG-Portable-Windows64-v0.9.1.zip")" -C "$(cygpath -w "$work/n64")"
rm "$work/n64/Plugin/GFX/mupen64plus-video-angrylion-plus.dll" "$work/n64/Data/vosk-model-small-en-us-0.15.zip"
[[ -e $work/n64/portable.txt ]]
"$tar" -xf "$(cygpath -w "$deps/melonDS-1.1-windows-x86_64.zip")" -C "$(cygpath -w "$work/nds")"
cp LICENSE "$work/n64/COPYING-GPL-3.0.txt"; cp LICENSE "$work/nds/COPYING-GPL-3.0.txt"

# Flycast: one program. PCSX2, without its updater (the launcher's package brings a new one)
"$tar" -xf "$(cygpath -w "$deps/flycast-win64-2.7.zip")" -C "$(cygpath -w "$work/dc")"
[[ -s $work/dc/flycast.exe ]] || die "No flycast.exe in what Flycast's makers published."
"$tar" -xf "$(cygpath -w "$deps/pcsx2-v2.8.2-windows-x64-Qt.7z")" -C "$(cygpath -w "$work/ps2")"
rm "$work/ps2/updater.exe"
# openMSX, with C-BIOS: the free system program its MSX starts with
"$tar" -xf "$(cygpath -w "$deps/openmsx-22.0-windows-vc-x64-bin.zip")" -C "$(cygpath -w "$work/msx")"
# Flycast's makers publish it without the text of its licence, the GPL of version 2: openMSX brings that same text
grep -q 'Version 2, June 1991' "$work/msx/doc/GPL.txt" || die "openMSX's doc/GPL.txt is not the GPL of version 2."
cp "$work/msx/doc/GPL.txt" "$work/dc/COPYING-GPL-2.0.txt"
# ScummVM
mkdir "$work/out"
"$tar" -xf "$(cygpath -w "$deps/scummvm-2026.4.0-win32-x86_64.zip")" -C "$(cygpath -w "$work/out")"
mv "$work/out/scummvm-2026.4.0-win32-x86_64" "$work/scummvm"; rmdir "$work/out"
# Which files make which adventure: the launcher reads that from a list made of ScummVM's own two lists. Its settings
# stay out of the builder's profile here. This build can end such an answer with Windows' error 0xC0000374 and lose it:
# that depends on the list of search folders (PATH) it is started with, and a short one fails on most PCs. So it gets
# one that holds nothing but Windows, in a few lengths, until it answers.
home="$work/scummvm-home"; mkdir "$home"; w=$(cygpath -w "$home")
answer() {   # what is asked, the file for the answer
    local n long
    for n in 1300 700 2100 3000 300; do
        long=$system; while ((${#long} < n)); do long+=":$system"; done
        if PATH="$long" USERPROFILE="$w" APPDATA="$w" LOCALAPPDATA="$w" "$work/scummvm/scummvm.exe" -c "$w\\scummvm.ini" "--logfile=$w\\scummvm.log" "$1" > "$2" 2> /dev/null; then return 0; fi
    done
    die "ScummVM does not answer $1."
}
answer --dump-all-detection-entries "$home/games.txt"
answer --list-engines "$home/engines.txt"
python3 -I scripts/scummvm_list.py "$home/games.txt" "$home/engines.txt" "$work/scummvm/adventure-files.tsv"
(($(wc -l < "$work/scummvm/adventure-files.tsv") > 10000)) || die "ScummVM's list of adventures is too short."
rm -r "$home"

redist=${REDIST:-}
if [[ -z $redist ]]; then
    for d in "$(cygpath -u "${PROGRAMFILES:-C:/Program Files}")/Microsoft Visual Studio"/*/*/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT; do [[ -s $d/vcruntime140.dll && ( -z $redist || $d/msvcp140.dll -nt $redist/msvcp140.dll ) ]] && redist=$d; done
fi
[[ -n $redist ]] || die "No redistributable folder of Visual Studio (VC/Redist/MSVC/<version>/x64/Microsoft.VC*.CRT)."
# every library one of them loads must be a part of Windows itself, or beside it
for d in mame dolphin n64 nds dc ps2 scummvm msx; do
    while read -r dll; do
        case $dll in
            ''|api-ms-*|ext-ms-*) ;;
            msvcp140*|vcruntime140*|concrt140*) [[ -s $work/$d/$dll ]] || cp "$redist/$dll" "$work/$d/";;
            *) [[ -n $(find "$work/$d" -maxdepth 1 -iname "$dll") || -f $system/$dll ]] || die "$d needs $dll";;
        esac
    done < <(find "$work/$d" \( -name '*.exe' -o -name '*.dll' \) -print0 | xargs -0 -n1 -P4 bash -c 'names=$(objdump -p "$0" | awk "/DLL Name:/{sub(/\r\$/, \"\", \$3); print tolower(\$3)}"); printf "%s\n" "$names"' | sort -u)
done
mv "$work" "$to"; trap - EXIT
du -sh "$to"/*
