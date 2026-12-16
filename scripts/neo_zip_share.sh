#!/bin/bash
# Zips share/ArcadeRecomp-Online (NAME=... for another name) for passing on. Left out on purpose: user/ (settings, saves and the game
# code translated on this PC), Python's caches, the .bat files' remembered game and address, logs.
# Stops if anything that looks like a game, a BIOS or translated game code would go in.   MSYS2 UCRT64 shell.
set -eu
BASE=/d/Dev/Projects/ArcadeRecomp
SHARE=${SHARE:-$BASE/share}
cd "$SHARE"
NAME=${NAME:-ArcadeLauncher}
OUT="$SHARE/${ZIP:-$NAME-$(date +%Y-%m-%d)}.zip"
rm -f "$OUT"
python - "$OUT" "$NAME" <<'EOF'
import os, sys, zipfile
top = sys.argv[2]
skip_dirs = {'user', '__pycache__'}
skip_files = {'last_game.txt', 'last_address.txt', 'online_log.txt'}
bad_ext = ('.so', '.neo', '.chd', '.rom', '.bin', '.sav', '.state', '.cue', '.iso')
n = 0
with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for root, dirs, files in os.walk(top):
        dirs[:] = sorted(d for d in dirs if d not in skip_dirs)
        for f in sorted(files):
            if f in skip_files or f.endswith('.pyc'): continue
            p = os.path.join(root, f)
            low = f.lower()
            in_cps = os.path.normpath(root).split(os.sep)[1:2] == ['cps']
            if in_cps and f not in ('titles.tsv', 'README-CPS.txt'):   # (a CPS game program holds the game's code)
                sys.exit('STOPPED: only the names and the read-me go in the cps folder, not: ' + p)
            if low.endswith(bad_ext) or (low.endswith('.zip') and 'source' not in low):
                sys.exit('STOPPED: this must not be passed on: ' + p)
            z.write(p); n += 1
print(n, 'files')
EOF
ls -l "$OUT" | awk '{printf "%.1f MB  %s\n", $5/1048576, $9}'
sha256sum "$OUT" | cut -c1-64
