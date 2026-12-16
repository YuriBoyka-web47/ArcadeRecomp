#!/bin/bash
# Which CPS games the launcher finds when a folder is chosen: for each folder given, a launcher started for a moment in
# an empty place of its own (no mouse or keyboard of the PC is used), its list printed, its home screen saved.
#   bash scripts/cps_folder_test.sh <folder> [<folder>...]        (Git Bash)
base=/d/Dev/Projects/ArcadeRecomp; n=0
for dir in "$@"; do
    n=$((n+1)); t=$base/work/cps_folders/$n; rm -rf "$t"; mkdir -p "$t/user/config/neogeo-launcher"
    cp $base/neogeo-launcher/build/cmake/neogeo-launcher.exe $base/play/SDL2.dll "$t/"; cp -r $base/play/fonts "$t/"
    printf 'rom_dir=%s\ncovers=0\nauto_check_updates=0\n' "$dir" > "$t/user/config/neogeo-launcher/launcher.ini"
    (cd "$t" && NGL_GUI_TEST_LIST=list.txt NGL_GUI_NO_MOUSE=1 NGL_NO_COVERS=1 NGL_GUI_SIZE=1280x760 NGL_GUI_SHOT=home.bmp@2500 timeout 40 ./neogeo-launcher.exe)
    echo "=== $dir"; cat "$t/list.txt" 2>/dev/null || echo "NO LIST"
done
