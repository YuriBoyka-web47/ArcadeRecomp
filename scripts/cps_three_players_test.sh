#!/bin/bash
# Cadillacs and Dinosaurs, three (or PLAYERS=4: four) people online, one at each machine: copies of the game on this PC,
# hidden, the host with Online players set for as many, each with made-up play. The match must begin only when all
# have joined, and every machine must have the same game on every frame that had everyone's controls (--hash-log).
# MSYS2 UCRT64 shell.   [PLAYERS=4] scripts/cps_three_players_test.sh [FRAMES]
BASE=/d/Dev/Projects/ArcadeRecomp
cd $BASE/cps2recomp || exit 1
EXE=build/dino/dino.exe; ROM=rom/dino
PLAYERS=${PLAYERS:-3}; FRAMES=${1:-1800}; PORT=$((7870 + PLAYERS))
T=$BASE/work/cps_players$PLAYERS; mkdir -p "$T"; rm -f "$T"/*
side() { local n=$1; shift
    "$EXE" --rom $ROM --headless --frames $FRAMES --settings "$T/$n.ini" --eeprom "$T/$n.eeprom" --hash-log "$T/$n.txt" \
        --net-service off --net-forward off --net-fake 40:15:3 "$@" 2> "$T/$n.log" &
}
said() { for _ in $(seq 150); do grep -q "$2" "$1" 2>/dev/null && return 0; sleep 0.1; done; return 1; }
trap 'kill $(jobs -p) 2>/dev/null' EXIT
side host --host $PORT --auto 11:0:1 --features online_players=$((PLAYERS - 2)) --net-name "Host P1"
said "$T/host.log" '^online: Waiting for' || { echo "FAILED: the host is not waiting"; tail -3 "$T/host.log"; exit 1; }
names="host"
for n in $(seq 2 $PLAYERS); do
    grep -q "the match is on" "$T/host.log" && { echo "FAILED: the match began with only $((n - 1)) of $PLAYERS players"; exit 1; }
    side join$n --join 127.0.0.1:$PORT --auto $((10 + n)):0:1 --net-name "Player $n"
    names="$names join$n"
    [ $n -lt $PLAYERS ] && { said "$T/host.log" "^online: Player $n is here" || { echo "FAILED: player $n did not arrive"; tail -4 "$T/host.log"; exit 1; }; }
done
wait
fail=0
for n in $names; do
    grep -h "the match is on" "$T/$n.log" | head -1 | cut -c1-110
    grep -q "the match is on" "$T/$n.log" || { echo "FAILED: no match for $n"; fail=1; }
    grep -qi "desync" "$T/$n.log" && { echo "FAILED: $n reports a desync"; fail=1; }
done
lines=$FRAMES
for n in $names; do had=$(wc -l < "$T/$n.txt" | tr -d ' '); [ "$had" -lt "$lines" ] && lines=$had; done
[ "$lines" -lt $((FRAMES / 2)) ] && { echo "FAILED: only $lines frames had every player's controls"; fail=1; }
for n in $names; do
    [ $n = host ] && continue
    cmp -s <(head -n $lines "$T/host.txt") <(head -n $lines "$T/$n.txt") || { echo "FAILED: $n's game differs from the host's"; fail=1; }
done
[ $fail = 0 ] && echo "PASSED: $PLAYERS players, the same game on all $lines frames that had everyone's controls" || { grep -h "^online:" "$T"/host.log | grep -v "frame \|delay " | tail -12 | cut -c1-140; }
