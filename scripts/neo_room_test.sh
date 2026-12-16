#!/bin/bash
# The room's rules (who may join): with the match service (the test copy on this PC).
#   1. ONLY FRIENDS: a stranger is turned away without the host being asked; a name of the host's list comes straight in.
#   2. FRIENDS IN, OTHERS ASK: a new player is asked about (the test answers yes) and is on the host's list afterwards,
#      and the host is on theirs.
# MSYS2 UCRT64 shell.   scripts/neo_room_test.sh kof97
BASE=D:/Dev/Projects/ArcadeRecomp
SET=${1:-kof97}; SVCPORT=${SVCPORT:-8790}
NODE=${NODE:-"/c/Program Files/nodejs/node.exe"}
EXE=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/cmake/neogeo-launcher.exe
T=$BASE/work/room; mkdir -p "$T"; rm -f "$T"/*
( cd /d/Dev/Projects/ArcadeRecomp/cps2recomp/online && PORT=$SVCPORT exec "$NODE" dev-service.mjs ) > "$T/service.log" 2>&1 &
SVC=$!
trap 'kill $SVC $H $J1 $J2 2>/dev/null' EXIT
sleep 2
URL=http://127.0.0.1:$SVCPORT
GAME="D:/Neo/$SET.zip --recomp $BASE/work/$SET/game.so"
code_of() { for i in $(seq 1 40); do C=$(sed -n "s/.*the match's code is \([A-Z0-9-]*\).*/\1/p" "$1" | head -1); [ -n "$C" ] && break; sleep 0.5; done; echo "$C"; }
fail=0

# ---- 1. only friends
printf 'Friend#AB12\n' > "$T/host1_people.txt"
"$EXE" $GAME --headless 500 --host 7974 --net-service $URL --net-forward off --net-door only --net-known "$T/host1_people.txt" \
    --net-name Host#HH11 --net-auto 11 2> "$T/host1.log" &
H=$!
CODE=$(code_of "$T/host1.log"); [ -z "$CODE" ] && { echo "FAILED: the host was given no code"; exit 1; }
"$EXE" $GAME --headless 500 --join $CODE --net-service $URL --net-forward off --net-name Stranger#ZZ99 --net-auto 12 2> "$T/join1a.log" &
J1=$!; wait $J1
grep -q "only for people the host has played with" "$T/join1a.log" && echo "only friends: the stranger was turned away" || { echo "FAILED: the stranger was not turned away"; fail=1; }
sleep 5
"$EXE" $GAME --headless 500 --join $CODE --net-service $URL --net-forward off --net-name friend#ab12 --net-known "$T/join1_people.txt" \
    --net-auto 12 2> "$T/join1b.log" &
J2=$!; wait $J2; wait $H
grep -q "match is on" "$T/join1b.log" && grep -q "has played with you before: let in" "$T/host1.log" && echo "only friends: the friend came straight in" || { echo "FAILED: the friend was not let in"; fail=1; }
grep -qi "^Host#HH11" "$T/join1_people.txt" 2>/dev/null && echo "the friend's list now has the host" || { echo "FAILED: the host is not on the friend's list"; fail=1; }

# ---- 2. friends in, others asked about
: > "$T/host2_people.txt"
NGL_NET_TEST_ANSWERS=y NGL_NET_TEST_ANSWER_MS=1000 \
"$EXE" $GAME --headless 500 --host 7975 --net-service $URL --net-forward off --net-door known --net-known "$T/host2_people.txt" \
    --net-name Host#HH11 --net-auto 11 2> "$T/host2.log" &
H=$!
CODE=$(code_of "$T/host2.log"); [ -z "$CODE" ] && { echo "FAILED: the second host was given no code"; exit 1; }
"$EXE" $GAME --headless 500 --join $CODE --net-service $URL --net-forward off --net-name Newbie#Q2W3 --net-auto 12 2> "$T/join2.log" &
J1=$!; wait $J1; wait $H
grep -q "Newbie#Q2W3 asks to join" "$T/host2.log" && grep -q "match is on" "$T/join2.log" && echo "friends in, others ask: the new player was asked about and let in" || { echo "FAILED: the new player was not asked about"; fail=1; }
grep -q "^Newbie#Q2W3" "$T/host2_people.txt" && echo "the host's list now has the new player" || { echo "FAILED: the new player is not on the host's list"; fail=1; }
[ $fail = 0 ] && echo "PASSED: only friends, friends first, lists kept" || { echo "--- logs"; grep -h "online:" "$T"/host1.log "$T"/join1b.log "$T"/host2.log | grep -v "frame \|delay \|STUN\|relay\|socket" | cut -c1-140; }
