#!/bin/bash
# The host's say: with the match service (the test copy on this PC), the host turns the first player away, lets the
# second in, and later removes them from the match. Nobody is at the keyboard: NGL_NET_TEST_ANSWERS=n,y answers, and
# NGL_NET_TEST_KICK_AT removes (ngl_net.cpp).  MSYS2 UCRT64 shell.   scripts/neo_host_say_test.sh kof97
BASE=D:/Dev/Projects/ArcadeRecomp
SET=${1:-kof97}; SVCPORT=${SVCPORT:-8788}
NODE=${NODE:-"/c/Program Files/nodejs/node.exe"}
EXE=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/cmake/neogeo-launcher.exe
T=$BASE/work/host_say; mkdir -p "$T"; rm -f "$T"/*
( cd /d/Dev/Projects/ArcadeRecomp/cps2recomp/online && PORT=$SVCPORT exec "$NODE" dev-service.mjs ) > "$T/service.log" 2>&1 &
SVC=$!
trap 'kill $SVC $H $J1 $J2 2>/dev/null' EXIT
sleep 2
URL=http://127.0.0.1:$SVCPORT
NGL_NET_TEST_ANSWERS=n,y NGL_NET_TEST_ANSWER_MS=1200 NGL_NET_TEST_KICK_AT=500 \
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless 1200 --host 7972 --net-service $URL --net-forward off --net-ask on \
    --net-auto 11 2> "$T/host.log" &
H=$!
CODE=
for i in $(seq 1 40); do
    CODE=$(sed -n "s/.*the match's code is \([A-Z0-9-]*\).*/\1/p" "$T/host.log" | head -1)
    [ -n "$CODE" ] && break; sleep 0.5
done
[ -z "$CODE" ] && { echo "FAILED: the host was given no code"; exit 1; }
echo "the host waits with code $CODE"
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless 1200 --join $CODE --net-service $URL --net-forward off --net-name Stranger \
    --net-auto 12 2> "$T/join1.log" &
J1=$!
wait $J1
echo "player 1 (Stranger) was told: $(grep -h 'online:' "$T/join1.log" | tail -1 | cut -c1-120)"
sleep 6   # (the host tells the service that the place is free again: asked every 2 seconds)
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless 1200 --join $CODE --net-service $URL --net-forward off --net-name Friend \
    --net-auto 13 2> "$T/join2.log" &
J2=$!
wait $H; wait $J2
echo "--- the host's log"; grep -h "asks to join\|let in\|turned away\|match is on\|removed" "$T/host.log" | cut -c1-120
echo "--- player 2 (Friend)"; grep -h "match is on\|removed\|did not let" "$T/join2.log" | cut -c1-120
OK=1
grep -q "The host did not let you in" "$T/join1.log" || { echo "FAILED: player 1 was not turned away"; OK=0; }
grep -q "match is on" "$T/join1.log" && { echo "FAILED: player 1 got into a match"; OK=0; }
grep -q "match is on" "$T/join2.log" || { echo "FAILED: player 2 was not let in"; OK=0; }
grep -q "The host removed you from the match" "$T/join2.log" || { echo "FAILED: player 2 was not told about being removed"; OK=0; }
grep -q "You removed the other player" "$T/host.log" || { echo "FAILED: the host's side did not end with the removal"; OK=0; }
[ $OK = 1 ] && echo "PASSED: turned away, let in, removed" || exit 1
