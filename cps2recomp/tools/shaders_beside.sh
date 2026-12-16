#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
#
# The Display page's shaders (port/shading.h) beside a game built on Windows: librashader.dll and the presets'
# shaders/ folder, which the program looks for beside itself. The release scripts put them in their packages; a
# build of one game (make GAME=<id>) has them from here, once: from tools/librashader.sh's folder if it has been
# made, else from another game's build folder that has them. Without either the game draws as it always did.
#
#   shaders_beside.sh BUILD_DIR     (build.mk runs it after building; nothing to do off Windows, or when they are there)
build=${1:?usage: shaders_beside.sh BUILD_DIR}
case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN* | Windows*) ;;
    *) exit 0 ;;
esac
[ -f "$build/librashader.dll" ] && [ -d "$build/shaders" ] && exit 0
from=
for candidate in build/deps/librashader-windows-x64 build/*/; do
    candidate=${candidate%/}
    [ "$candidate" = "${build%/}" ] && continue
    if [ -f "$candidate/librashader.dll" ] && [ -d "$candidate/shaders" ]; then
        from=$candidate
        break
    fi
done
if [ -z "$from" ]; then
    echo "note: no shaders beside $build (tools/librashader.sh makes them, or copy librashader.dll and shaders/ there)" >&2
    exit 0
fi
cp "$from/librashader.dll" "$build/" && cp -R "$from/shaders" "$build/" && echo "shaders: copied beside $build from $from"
