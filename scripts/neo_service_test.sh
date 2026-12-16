#!/bin/bash
# Two hidden copies of a Neo Geo game meet through the MATCH SERVICE (a short code, as a cps2recomp game): the service
# here is cps2recomp's own test copy of it on this PC only (online/dev-service.mjs, needs Node).  MSYS2 UCRT64 shell.
#   scripts/neo_service_test.sh kof97        NODE=/path/to/node  FRAMES=900  SVCPORT=8787
BASE=D:/Dev/Projects/ArcadeRecomp
SET=${1:-kof97}; FRAMES=${FRAMES:-900}; SVCPORT=${SVCPORT:-8787}
NODE=${NODE:-"/c/Program Files/nodejs/node.exe"}
EXE=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/cmake/neogeo-launcher.exe
T=$BASE/work/online_service; mkdir -p "$T"; rm -f "$T"/*
( cd /d/Dev/Projects/ArcadeRecomp/cps2recomp/online && PORT=$SVCPORT exec "$NODE" dev-service.mjs ) > "$T/service.log" 2>&1 &
SVC=$!
trap 'kill $SVC 2>/dev/null' EXIT
sleep 2
URL=http://127.0.0.1:$SVCPORT
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless $FRAMES --host 7970 --net-service $URL --net-forward off \
    --net-auto 11 --net-hash "$T/host.hash" 2> "$T/host.log" &
H=$!
CODE=
for i in $(seq 1 40); do
    CODE=$(sed -n "s/.*the match's code is \([A-Z0-9-]*\).*/\1/p" "$T/host.log" | head -1)
    [ -n "$CODE" ] && break; sleep 0.5
done
[ -z "$CODE" ] && { echo "FAILED: the host was given no code"; sed 's/[0-9]*\.[0-9]*\.\([0-9]*\.[0-9]*:\)/x.x.\1/g' "$T/host.log" | tail -5; kill $H; exit 1; }
echo "the host's game shows: MATCH CODE $CODE"
echo "the service says about it: $(curl -s $URL/v1/code/$(echo $CODE | tr -d -))"
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless $FRAMES --join $CODE --net-service $URL --net-forward off \
    --net-auto 12 --net-hash "$T/join.hash" 2> "$T/join.log" &
J=$!
wait $H; HR=$?; wait $J; JR=$?
echo "host exit $HR, join exit $JR"
grep -h "match is on\|came apart" "$T/host.log" "$T/join.log"
N=$(wc -l < "$T/host.hash"); M=$(wc -l < "$T/join.hash"); K=$((N < M ? N : M))
[ "$K" -gt 100 ] && cmp -s <(head -n $K "$T/host.hash") <(head -n $K "$T/join.hash") && echo "PASSED: the same game on all $K confirmed frames" || { echo "FAILED"; exit 1; }
# a wrong code is refused with a reason
"$EXE" D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so --headless 60 --join ZZZ-ZZZ --net-service $URL --net-forward off 2>&1 | grep "online:" | tail -1
