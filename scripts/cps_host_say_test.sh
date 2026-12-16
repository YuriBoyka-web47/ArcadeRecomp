#!/bin/bash
# CPS games (Cadillacs and Dinosaurs here), the host's say: the host turns the first player away, lets the second in,
# and later removes them. Then ONLY FRIENDS: a stranger is turned away, a name of the list comes in, and each is on
# the other's list afterwards. Nobody is at the keyboard: ARCADERECOMP_NET_TEST_ANSWERS answers (port/host_say.cpp).
# Copies of the game on this PC, hidden, joined by address.   MSYS2 UCRT64 shell.   scripts/cps_host_say_test.sh
BASE=/d/Dev/Projects/ArcadeRecomp
cd $BASE/cps2recomp || exit 1
EXE=build/dino/dino.exe; ROM=rom/dino
T=$BASE/work/cps_host_say; mkdir -p "$T"; rm -f "$T"/*
side() { # NAME then the game's arguments
    local n=$1; shift
    "$EXE" --rom $ROM --headless --settings "$T/$n.ini" --eeprom "$T/$n.eeprom" --net-service off --net-forward off "$@" 2> "$T/$n.log" &
}
said() { for _ in $(seq 150); do grep -q "$2" "$1" 2>/dev/null && return 0; sleep 0.1; done; return 1; }
fail=0
trap 'kill $(jobs -p) 2>/dev/null' EXIT

# ---- 1. asked about each: no, then yes, then removed
ARCADERECOMP_NET_DOOR=ask ARCADERECOMP_NET_TEST_ANSWERS=n,y ARCADERECOMP_NET_TEST_ANSWER_MS=1000 ARCADERECOMP_NET_TEST_KICK_AT=400 \
    side host1 --frames 1500 --host 7861 --auto 11:0:1 --net-name Host#HH11
said "$T/host1.log" '^online: Waiting for' || { echo "FAILED: the host is not waiting"; tail -3 "$T/host1.log"; exit 1; }
side join1a --frames 1500 --join 127.0.0.1:7861 --auto 12:0:1 --net-name Stranger#ZZ99; J=$!
wait $J
grep -q "The host did not let you in" "$T/join1a.log" && echo "asked: the first player was turned away" || { echo "FAILED: the first player was not turned away"; fail=1; }
side join1b --frames 1500 --join 127.0.0.1:7861 --auto 12:0:1 --net-name Friend#AB12; J=$!
wait $J; wait
grep -q "the match is on" "$T/join1b.log" && echo "asked: the second player was let in" || { echo "FAILED: the second player was not let in"; fail=1; }
grep -q "The host removed you from the match" "$T/join1b.log" && echo "the host removed the player" || { echo "FAILED: the player was not told about being removed"; fail=1; }
grep -q "You removed the other player" "$T/host1.log" && echo "the host's side says so too" || { echo "FAILED: the host's side did not end with the removal"; fail=1; }

# ---- 2. only friends
printf 'Friend#AB12\n' > "$T/host2_people.txt"
ARCADERECOMP_NET_DOOR=only ARCADERECOMP_NET_KNOWN="$T/host2_people.txt" \
    side host2 --frames 500 --host 7862 --auto 11:0:1 --net-name Host#HH11
said "$T/host2.log" '^online: Waiting for' || { echo "FAILED: the second host is not waiting"; exit 1; }
side join2a --frames 500 --join 127.0.0.1:7862 --auto 12:0:1 --net-name Stranger#ZZ99; J=$!
wait $J
grep -q "only for people the host has played with" "$T/join2a.log" && echo "only friends: the stranger was turned away" || { echo "FAILED: the stranger was not turned away"; fail=1; }
ARCADERECOMP_NET_KNOWN="$T/join2_people.txt" side join2b --frames 500 --join 127.0.0.1:7862 --auto 12:0:1 --net-name friend#ab12; J=$!
wait $J; wait
grep -q "the match is on" "$T/join2b.log" && echo "only friends: the friend came straight in" || { echo "FAILED: the friend was not let in"; fail=1; }
grep -qi "^Host#HH11" "$T/join2_people.txt" 2>/dev/null && echo "the friend's list now has the host" || { echo "FAILED: the host is not on the friend's list"; fail=1; }
[ $fail = 0 ] && echo "PASSED: CPS host's say (turned away, let in, removed, only friends)" || { echo "--- logs"; grep -h "^online:" "$T"/*.log | grep -v "frame \|delay \|STUN\|socket" | cut -c1-140 | tail -30; }
