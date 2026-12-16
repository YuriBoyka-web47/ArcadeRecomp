#!/bin/bash
# TinyCC for the Neo Geo Launcher's translator, built from source at the commit the project pins
# (tools/build_windows.sh: TCC_COMMIT=79ba9908), into neogeo-launcher/tcc/.
set -u
ROOT=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher
DEPS=/d/Dev/Projects/ArcadeRecomp/deps
LOG=/d/Dev/Projects/ArcadeRecomp/logs
mkdir -p "$DEPS" "$LOG"
[ -d "$DEPS/tinycc" ] || git clone -q https://repo.or.cz/tinycc.git "$DEPS/tinycc" || exit 1
cd "$DEPS/tinycc" || exit 1
git checkout -q 79ba9908 || exit 1
git clean -qfdx
echo "== configure =="
./configure --prefix=/ --config-predefs=no --config-bcheck=no --config-backtrace=no > "$LOG/tcc_configure.log" 2>&1; echo "exit $?"
echo "== make =="
make -j8 > "$LOG/tcc_make.log" 2>&1; echo "exit $?"
tail -5 "$LOG/tcc_make.log"
rm -rf "$DEPS/tcc-stage"
make install DESTDIR="$DEPS/tcc-stage" > "$LOG/tcc_install.log" 2>&1; echo "install exit $?"
find "$DEPS/tcc-stage" -maxdepth 2 | head -40
if [ -f "$DEPS/tcc-stage/tcc.exe" ]; then
  rm -rf "$ROOT/tcc" && mkdir -p "$ROOT/tcc"
  cp "$DEPS/tcc-stage/tcc.exe" "$DEPS/tcc-stage/libtcc.dll" "$ROOT/tcc/" 2>/dev/null
  cp -r "$DEPS/tcc-stage/include" "$DEPS/tcc-stage/lib" "$ROOT/tcc/"
  "$ROOT/tcc/tcc.exe" -v
fi
