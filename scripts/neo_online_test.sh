#!/bin/bash
# Online play, Neo Geo: two copies of the game on this PC play each other over a made-bad connection (each packet
# late, some lost), each with its own made-up controls. Then:
#   1. every frame both sides confirmed must have the same hash on both;
#   2. the match's controls played straight through offline, with no network and no rollback, must give those
#      same hashes (so going back and running again changed nothing).
# MSYS2 UCRT64 shell.   scripts/neo_online_test.sh kof97
#   FRAMES=3000  FAKE=60:20:5 (ms late : give or take : lost in a hundred)  DELAY_HOST=1 DELAY_JOIN=2
#   LIBDIR=work/kof97_gcc  LIBDIR2=work/kof97 (the joining side's game code: another build of it)  PORT=7950
set -u
SET=${1:?set name}
FRAMES=${FRAMES:-3000}
FAKE=${FAKE:-60:20:5}
PORT=${PORT:-7950}
BASE=D:/Dev/Projects/ArcadeRecomp
EXE=/d/Dev/Projects/ArcadeRecomp/neogeo-launcher/build/${BUILD:-cmake}/neogeo-launcher.exe
LIB1=$BASE/${LIBDIR:-work/$SET}/game.so
LIB2=$BASE/${LIBDIR2:-${LIBDIR:-work/$SET}}/game.so
ROM2=D:/Neo/${SET2:-$SET}.zip
T=$BASE/work/online_$SET
mkdir -p "$T"; rm -f "$T"/*
echo "== $SET online: $FRAMES frames, packets $FAKE (late:jitter:lost%), delay host ${DELAY_HOST:-1} / join ${DELAY_JOIN:-2} =="
HOSTX=(); JOINX=("127.0.0.1:$PORT")
# PEERS=1: as the launcher's connection codes start the two sides (each told where the other sends from, the
# joining side started FIRST and from a fixed port, and trying until the host is there)
if [ "${PEERS:-0}" = 1 ]; then HOSTX=(--net-peer "127.0.0.1:$((PORT + 1))"); JOINX=(code --net-peer "127.0.0.1:$PORT" --net-local "$((PORT + 1))"); fi
"$EXE" "D:/Neo/$SET.zip" --recomp "$LIB1" --headless "$FRAMES" --host "$PORT" "${HOSTX[@]}" --net-delay "${DELAY_HOST:-1}" --net-name Host \
    --net-fake "$FAKE" --net-auto 11 --net-hash "$T/host.hash" --net-pads "$T/host.pads" 2> "$T/host.log" &
H=$!
sleep 1
"$EXE" "$ROM2" --recomp "$LIB2" --headless "$FRAMES" --join "${JOINX[@]}" --net-delay "${DELAY_JOIN:-2}" --net-name Guest \
    --net-fake "$FAKE" --net-auto 12 --net-hash "$T/join.hash" 2> "$T/join.log" &
J=$!
wait $H; HR=$?
wait $J; JR=$?
grep -h 'online:' "$T/host.log" | grep -E 'signature|match is on|frame [0-9]+, ping|frames run|came apart|desync' | sed 's/^/  host: /' | tail -6
grep -h 'online:' "$T/join.log" | grep -E 'match is on|frame [0-9]+, ping|frames run|came apart|desync' | sed 's/^/  join: /' | tail -5
[ "${EXPECT_REFUSED:-0}" = 1 ] && { grep -hiE 'different|not the same|other player|refus' "$T/join.log" "$T/host.log" | head -3; [ $JR != 0 ] && echo "PASSED: the two sides refused to play (as they should)" || echo "FAILED: they played"; exit 0; }
[ $HR = 0 ] && [ $JR = 0 ] || { echo "FAILED: a side ended with an error (host $HR, join $JR)"; tail -3 "$T/host.log" "$T/join.log"; exit 1; }
NH=$(wc -l < "$T/host.hash"); NJ=$(wc -l < "$T/join.hash"); N=$((NH < NJ ? NH : NJ))
[ "$N" -ge $((FRAMES * 9 / 10)) ] || { echo "FAILED: only $N of $FRAMES frames were confirmed by both sides"; exit 1; }
if cmp -s <(head -n "$N" "$T/host.hash") <(head -n "$N" "$T/join.hash"); then
    echo "  both sides: the same game on all $N confirmed frames"
else
    echo "FAILED: the two sides differ; first lines that differ:"; diff <(head -n "$N" "$T/host.hash") <(head -n "$N" "$T/join.hash") | head -4; exit 1
fi
"$EXE" "D:/Neo/$SET.zip" --recomp "$LIB1" --headless "$N" --net-replay "$T/host.pads" --net-hash "$T/replay.hash" 2> "$T/replay.log" || { echo "FAILED: the replay did not run"; tail -3 "$T/replay.log"; exit 1; }
NR=$(wc -l < "$T/replay.hash"); M=$((NR < N ? NR : N))
if [ "$M" -ge $((FRAMES * 9 / 10)) ] && cmp -s <(head -n "$M" "$T/host.hash") <(head -n "$M" "$T/replay.hash"); then
    echo "  played again offline with no rollback: the same game on all $M frames"
    echo "PASSED: $SET online"
else
    echo "FAILED: the offline replay differs from the match ($M frames compared)"; diff <(head -n "$M" "$T/host.hash") <(head -n "$M" "$T/replay.hash") | head -4; exit 1
fi
