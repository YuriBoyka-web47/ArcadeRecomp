#!/usr/bin/env bash
# What a game played from its ZIP must pass before pilot_titles.txt says "yes" to online (plan, 04A.1-H). Hidden, on this PC:
#   1. the same play twice, played again from its recording, a state put back in the middle, and rollback: the same game;
#   2. a match for each number of players it is for, each machine with its own made-up controls, packets 40 ms late (give
#      or take 15) and 3 in 100 lost: the same game on every frame, at every machine.
# MSYS2 UCRT64 or Git Bash with g++.   online_ready_test.sh <unpacked package> <id> <its ZIP> [most players, 2]
set -u
app=$(cygpath -m "${1:?package}"); id=${2:?id}; zip=$(cygpath -m "${3:?ZIP}"); most=${4:-2}; frames=${FRAMES:-3000}; port=${PORT:-7921}
here=$(cd "$(dirname "$0")" && pwd); t=$(cygpath -m "$(mktemp -d)"); bad=0
trap 'kill $(jobs -p) 2>/dev/null; rm -rf -- "${t:?}"' EXIT
g++ -O1 -static "$here/online_ready_test.cpp" -o "$t/run.exe" || exit 2
dll=$(cygpath -w "$(ls "$app/runtime/ag-$id-v"*.dll | head -n 1)"); version=${dll##*-v}; entry=ag_${id}_run_v${version%.dll}
play() { local n=$1; shift; timeout 100 "$t/run.exe" "$dll" "$entry" --rom "$zip" --headless --mute --settings "$t/$n.ini" --eeprom "$t/$n.eeprom" --hash-log "$t/$n.txt" "$@" > /dev/null 2> "$t/$n.log"; }
same() { local n=$1 a=$2 b=$3 what=$4; if [ "$(wc -l < "$t/$b.txt")" -ge "$n" ] && cmp -s <(head -n "$n" "$t/$a.txt") <(head -n "$n" "$t/$b.txt"); then echo "PASSED $id: $what"; else echo "FAILED $id: $what"; tail -n 3 "$t/$b.log"; bad=1; fi; }
play a --frames "$frames" --auto 11:0:2 --record "$t/play.txt" --state-save $((frames/2)):"$t/s.bin" & play b --frames "$frames" --auto 11:0:2 & wait
play m --frames "$frames" --movie "$t/play.txt" & play s --frames "$frames" --movie "$t/play.txt" --state-load $((frames/2)):"$t/s.bin" &
play r --frames "$frames" --auto 11:0:2 --hash-no-picture --rollback-test 5 & play p --frames "$frames" --auto 11:0:2 --hash-no-picture & wait
least=$((frames-5)); same $least a b "the same play twice"; same $least a m "played again from the recording"; same $least a s "a state put back"; same $least p r "rollback"
said() { local end=$((SECONDS+25)); while [ $SECONDS -lt $end ]; do grep -q "$2" "$t/$1.log" 2>/dev/null && return 0; sleep 0.2; done; return 1; }
for players in $(seq 2 "$most"); do
    net=(--frames 1500 --net-service off --net-forward off --net-fake 40:15:3); more=(); [ "$players" -gt 2 ] && more=(--features online_players=$((players-2)))
    play "h$players" "${net[@]}" --host $((port+players)) --auto 11:0:1 --net-name Host "${more[@]}" & said "h$players" '^online: Waiting' || { echo "FAILED $id: no host"; bad=1; continue; }
    for n in $(seq 2 "$players"); do
        grep -q 'the match is on' "$t/h$players.log" && { echo "FAILED $id: the match of $players began without player $n"; bad=1; }
        play "h$players-$n" "${net[@]}" --join 127.0.0.1:$((port+players)) --auto $((10+n)):0:1 --net-name "Player$n" & [ "$n" -lt "$players" ] && said "h$players" "Player$n is here"
    done
    wait; most_same=1400
    for n in $(seq 2 "$players"); do grep -q 'the match is on' "$t/h$players-$n.log" && same $most_same "h$players" "h$players-$n" "a match of $players: player $n has the host's game on $most_same frames" || { echo "FAILED $id: no match of $players for player $n"; bad=1; }; done
done
exit $bad
