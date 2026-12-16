#!/bin/bash
# Adding games as a player does (files or folders dropped on the launcher): each case in an empty place of its own,
# the list found printed, the home screen saved as home.png. No mouse or keyboard of the PC is used.
#   bash scripts/launcher_add_test.sh <name> "<file>|<file>..." [<name> "<files>"...]      (Git Bash)
base=/d/Dev/Projects/ArcadeRecomp
while [ $# -ge 2 ]; do
    name=$1; files=$2; shift 2
    t=$base/work/add_test/$name; rm -rf "$t"; mkdir -p "$t/user/config/neogeo-launcher"
    cp $base/neogeo-launcher/build/cmake/neogeo-launcher.exe $base/play/SDL2.dll "$t/"; cp -r $base/play/fonts "$t/"
    printf 'covers=0\nauto_check_updates=0\nfind_games=0\n' > "$t/user/config/neogeo-launcher/launcher.ini"
    (cd "$t" && NGL_GUI_TEST_LIST=list.txt NGL_GUI_TEST_ADD_FILES="$files@800" NGL_GUI_NO_MOUSE=1 NGL_NO_COVERS=1 NGL_GUI_SIZE=1280x760 NGL_GUI_SHOT=home.bmp@${SHOT:-5000} timeout 60 ./neogeo-launcher.exe)
    echo "=== $name"; cat "$t/list.txt" 2>/dev/null || echo "NO LIST"; grep rom_ "$t/user/config/neogeo-launcher/launcher.ini"
    powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$i=[System.Drawing.Image]::FromFile('$(cygpath -w "$t/home.bmp")'); \$i.Save('$(cygpath -w "$t/home.png")',[System.Drawing.Imaging.ImageFormat]::Png); \$i.Dispose()"
done
