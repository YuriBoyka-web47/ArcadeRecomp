#!/bin/bash
# Cadillacs and Dinosaurs, three people with a MATCH CODE: the host gets a code from the match service (the test copy on
# this PC), set for three as Arcade Launcher sets it (--features online_players=1), with the room's rule "ask me each
# time" (the test lets both in); two more copies join with the code. All must be in one match with the same game.
# MSYS2 UCRT64 shell.   scripts/cps_service_players_test.sh [FRAMES]
BASE=/d/Dev/Projects/ArcadeRecomp
cd $BASE/cps2recomp || exit 1
EXE=build/dino/dino.exe; ROM=rom/dino; FRAMES=${1:-1500}; SVCPORT=${SVCPORT:-8791}
NODE=${NODE:-"/c/Program Files/nodejs/node.exe"}
T=$BASE/work/cps_service3; mkdir -p "$T"; rm -f "$T"/*
( cd online && PORT=$SVCPORT exec "$NODE" dev-service.mjs ) > "$T/service.log" 2>&1 &
trap 'kill $(jobs -p) 2>/dev/null' EXIT
sleep 2
URL=http://127.0.0.1:$SVCPORT
side() { local n=$1; shift
    "$EXE" --rom $ROM --headless --frames $FRAMES --settings "$T/$n.ini" --eeprom "$T/$n.eeprom" --hash-log "$T/$n.txt" \
        --net-service $URL --net-relay off --net-forward off "$@" 2> "$T/$n.log" &
}
ARCADERECOMP_NET_DOOR=ask ARCADERECOMP_NET_TEST_ANSWERS=y,y ARCADERECOMP_NET_TEST_ANSWER_MS=800 ARCADERECOMP_NET_KNOWN="$T/host_people.txt" \
    side host --host 7881 --auto 11:0:1 --features online_players=1 --net-name Host#HH11
CODE=
for _ in $(seq 60); do CODE=$(sed -n "s/.*the match's code is \([A-Z0-9-]*\).*/\1/p" "$T/host.log" | head -1); [ -n "$CODE" ] && break; sleep 0.5; done
[ -z "$CODE" ] && { echo "FAILED: the host was given no code"; grep -h "^online:" "$T/host.log" | tail -4 | cut -c1-140; exit 1; }
echo "the host waits for two more players with code $CODE"
side join2 --join $CODE --auto 12:0:1 --net-name Ali#7K2Q
for _ in $(seq 150); do grep -q "let in Ali#7K2Q" "$T/host.log" && break; sleep 0.1; done
grep -q "the match is on" "$T/host.log" && { echo "FAILED: the match began with two of three players"; exit 1; }
side join3 --join $CODE --auto 13:0:1 --net-name Sara#M4RT
wait $(jobs -p | tail -n +2)
fail=0
for n in host join2 join3; do
    grep -h "the match is on" "$T/$n.log" | head -1 | cut -c1-100
    grep -q "the match is on" "$T/$n.log" || { echo "FAILED: no match for $n"; fail=1; }
done
lines=$FRAMES
for n in host join2 join3; do had=$(wc -l < "$T/$n.txt" | tr -d ' '); [ "$had" -lt "$lines" ] && lines=$had; done
[ "$lines" -lt $((FRAMES / 2)) ] && { echo "FAILED: only $lines frames had every player's controls"; fail=1; }
for n in join2 join3; do cmp -s <(head -n $lines "$T/host.txt") <(head -n $lines "$T/$n.txt") || { echo "FAILED: $n's game differs from the host's"; fail=1; }; done
grep -c "#" "$T/host_people.txt" 2>/dev/null | sed 's/^/people on the host'"'"'s list afterwards: /'
[ $fail = 0 ] && echo "PASSED: three players with one match code, asked about each, the same game on $lines frames" || { grep -h "^online:" "$T"/host.log "$T"/join3.log | grep -v "frame \|delay \|RTT" | tail -14 | cut -c1-150; }
