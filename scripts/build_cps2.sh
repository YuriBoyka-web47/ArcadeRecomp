#!/bin/bash
# Builds cps2recomp for the dino set in the ArcadeRecomp copy, then runs the two online checks.
set -u
cd /d/Dev/Projects/ArcadeRecomp/cps2recomp || exit 1
mkdir -p rom/dino
[ -f rom/dino/dino.zip ] || cp /d/Dev/Projects/cps2recomp/rom/dino/dino.zip rom/dino/
LOG=/d/Dev/Projects/ArcadeRecomp/logs
mkdir -p "$LOG"
echo "== build 1 ==  $(date +%T)"
make GAME=dino > "$LOG/cps2_build1.log" 2>&1; echo "exit $?"
echo "== build 2 ==  $(date +%T)"
make GAME=dino > "$LOG/cps2_build2.log" 2>&1; echo "exit $?"
echo "== check-rollback ==  $(date +%T)"
make GAME=dino check-rollback > "$LOG/cps2_check_rollback.log" 2>&1; echo "exit $?"
echo "== check-online ==  $(date +%T)"
make GAME=dino check-online > "$LOG/cps2_check_online.log" 2>&1; echo "exit $?"
echo "== done ==  $(date +%T)"
ls -la build/dino 2>/dev/null | head -30
