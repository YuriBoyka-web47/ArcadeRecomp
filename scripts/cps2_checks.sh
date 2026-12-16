#!/bin/bash
set -u
LOG=/d/Dev/Projects/ArcadeRecomp/logs
command -v cmp >/dev/null || { pacman -S --noconfirm --needed diffutils > "$LOG/diffutils_pacman.log" 2>&1; echo "diffutils install exit $?"; }
cd /d/Dev/Projects/ArcadeRecomp/cps2recomp || exit 1
echo "== check-rollback ==  $(date +%T)"
make GAME=dino check-rollback > "$LOG/cps2_check_rollback.log" 2>&1; echo "exit $?"
grep -E "^ok|FAILED|cost:" "$LOG/cps2_check_rollback.log"
echo "== check-online ==  $(date +%T)"
make GAME=dino check-online > "$LOG/cps2_check_online.log" 2>&1; echo "exit $?"
grep -E "^ok|FAILED|^host:|^join:" "$LOG/cps2_check_online.log"
echo "== done ==  $(date +%T)"
