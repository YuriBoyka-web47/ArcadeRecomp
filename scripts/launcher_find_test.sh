#!/bin/bash
# Scan an explicitly configured folder, without pressing any buttons: a friend's PC made up as folders under work\place\<case>
# (a ZIP in Downloads, a .7z, a ZIP in a ZIP, an unpacked folder, names in Urdu, CPS program and ROM set apart).
# Run it through work\bin\hidden_run.exe: nothing comes up on the screen.
base=/d/Dev/Projects/ArcadeRecomp; W=D:/Dev/Projects/ArcadeRecomp/work/place; cps="${CPS_FOLDER:-$HOME/Downloads/CPS2Recomp/CPS2Recomp}"
rm -rf $base/work/place; mkdir -p $base/work/place/{zip,seven,zipzip,loose/kof97,urdu/گیمز,cps/a/b,cps/roms,other}; cd $base/work/place
cp /d/Neo/kof97.zip "zip/kof97 (World).zip"
/c/Windows/System32/tar.exe --format 7zip -cf seven/pack.7z -C D:/Neo kof97.zip
/c/Windows/System32/tar.exe -a -cf zipzip/download.zip -C D:/Neo kof97.zip
/c/Windows/System32/tar.exe -xf D:/Neo/kof97.zip -C loose/kof97
cp /d/Neo/kof97.zip urdu/گیمز/کنگ.zip
cp "$cps/dino.exe" cps/a/b/; cp "$cps/Games/dino.zip" cps/roms/whatever.zip
echo junk > other/a.zip; echo hi > other/b.7z; mkdir other/x; echo t > other/x/report-c1.bin
for c in ${1:-zip seven zipzip loose urdu cps other}; do
    t=$base/work/find_test; rm -rf "$t"; mkdir -p "$t/user/config/neogeo-launcher"
    cp $base/neogeo-launcher/build/cmake/neogeo-launcher.exe $base/play/SDL2.dll "$t/"; cp -r $base/play/fonts "$t/"
    printf 'covers=0\nauto_check_updates=0\nrom_dir=%s\n' "$W/$c" > "$t/user/config/neogeo-launcher/launcher.ini"
    (cd "$t" && NGL_GUI_TEST_LIST=list.txt NGL_GUI_NO_MOUSE=1 NGL_NO_COVERS=1 NGL_GUI_SHOT=home.bmp@9000 timeout 60 ./neogeo-launcher.exe)
    echo "=== $c"; grep -v "^note" "$t/list.txt"; find "$t/user/cache" -name "*.zip" -o -name in | sed "s#$t/##"; ls $t/user/crash.txt 2>/dev/null; grep "id of\|unpacked" $t/user/cache/neogeo-launcher/launcher.log 2>/dev/null; cat $t/user/cache/neogeo-launcher/library_ids.tsv 2>/dev/null | cut -f2
done
