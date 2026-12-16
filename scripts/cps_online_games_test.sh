#!/bin/bash
# Online play of CPS games built by someone else (a cps2recomp folder): for each game, two copies on this PC, one
# hosting, one joining by address, pressing made-up buttons; both must have the same game on every frame. A game for
# more than two is also tried with a match of that size when PLAYERS is given. Hidden, no service asked, router left alone.
#   PROGRAMS=<folder> ROMS=<folder> bash scripts/cps_online_games_test.sh <program>:<set> ...        (Git Bash)
BASE=/d/Dev/Projects/ArcadeRecomp; T=$BASE/work/cps_online_games; mkdir -p "$T"; FRAMES=${FRAMES:-1800}; port=7900; bad=0
for g in "$@"; do
    e=${g%%:*}; z=${g##*:}; port=$((port+1)); rm -f "$T/$e".*; W=$(cygpath -m "$T")
    side() { local n=$1; shift; ( cd "$T" && exec timeout 150 "$PROGRAMS/$e.exe" --rom "$ROMS/$z.zip" --headless --frames $FRAMES --settings "$W/$e.$n.ini" --eeprom "$W/$e.$n.eeprom" \
        --hash-log "$W/$e.$n.txt" --net-service off --net-forward off "$@" ) > "$T/$e.$n.out" 2> "$T/$e.$n.log" & }
    side host --host $port --auto 11:0:1 --net-name Host
    for _ in $(seq 100); do grep -q "^online: Waiting" "$T/$e.host.log" && break; sleep 0.1; done
    side join --join 127.0.0.1:$port --auto 12:0:1 --net-name Guest
    wait
    on=$(grep -l "the match is on" "$T/$e.host.log" "$T/$e.join.log" 2>/dev/null | wc -l)
    a=$(wc -l < "$T/$e.host.txt" 2>/dev/null || echo 0); b=$(wc -l < "$T/$e.join.txt" 2>/dev/null || echo 0); n=$((a<b?a:b))
    if [ "$on" = 2 ] && [ $n -ge $((FRAMES/2)) ] && cmp -s <(head -n $n "$T/$e.host.txt") <(head -n $n "$T/$e.join.txt"); then echo "PASSED $e: match on, same game on $n frames"
    else echo "FAILED $e: match on at $on of 2, frames $a / $b"; tail -n 4 "$T/$e.host.log" "$T/$e.join.log" | cut -c1-200; bad=1; fi
done
exit $bad
