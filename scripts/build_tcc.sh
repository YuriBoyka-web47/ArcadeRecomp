#!/usr/bin/env bash
# TinyCC for the Neo Geo Launcher's translator, built from source at the commit the project pins (tools/build_windows.sh:
# TCC_COMMIT=79ba9908), into neogeo-launcher/tcc/ of this checkout: the program, its licence and its source, never in Git.
# MSYS2 UCRT64. The source is kept beside Source in deps/tinycc; it is fetched only when it is not there.
set -euo pipefail
cd -P "$(dirname "$0")/.."
to="$PWD/neogeo-launcher/tcc"; deps="$(cd -P .. && pwd)/deps"; commit=79ba9908
[[ ${MSYSTEM:-} == UCRT64 ]] || { echo "Use MSYS2 UCRT64."; exit 1; }
[[ ! -e $to ]] || { echo "Already there: $to"; exit 0; }
mkdir -p "$deps"
[[ -d $deps/tinycc ]] || git clone -q -c core.autocrlf=false https://repo.or.cz/tinycc.git "$deps/tinycc"
work=$(mktemp -d); trap 'rm -rf -- "$work"' EXIT
git -C "$deps/tinycc" archive --format=tar.gz --prefix=tinycc-$commit/ -o "$work/source.tar.gz" $commit
tar xzf "$work/source.tar.gz" -C "$work"
cd "$work/tinycc-$commit"
./configure --prefix=/ --config-predefs=no --config-bcheck=no --config-backtrace=no > "$work/log" 2>&1 && make -j4 >> "$work/log" 2>&1 &&
    make install DESTDIR="$work/made" >> "$work/log" 2>&1 || { tail -20 "$work/log"; exit 1; }
mkdir "$to"
cp "$work/made/tcc.exe" "$work/made/libtcc.dll" "$work/source.tar.gz" COPYING "$to/"
cp -r "$work/made/include" "$work/made/lib" "$to/"
rm -f "$to/lib/"*.o
"$to/tcc.exe" -v
