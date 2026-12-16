#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
"""Do a fighter's moves come out with Early frame on as they do on the board?

Super Turbo's common inputs, at the times fingers make them (the buttons of a press, or a button and its direction, a few
milliseconds apart), begun at 12 places in the board's frame. tools/check_early_frame.cpp says what each of the game's
frames reads: on the board, with Early frame as it is (port/early_frame.h), and as it was before ("first": each frame what
was held as it started; "buttons": and the buttons after it, not the directions). Each is played in the game, from a
fight's start, and the game's own memory says what came of it: the move, by the player's state and the animation it goes
through, whether the other is thrown, and how many hits land (not their damage, which has a random part that goes by the
frame). At every place Early frame must give the board's move, and no frame later. The rules before are played too, to
show that the moves here do catch what they broke: each must give another move than the board's somewhere.

  python3 tools/check_early_moves.py [--all]     (make GAME=ssf2t check-early-moves; ROM=your set; --all: every result)
"""
import os
import subprocess
import sys

GAME = "ssf2t"
PROGRAM = os.environ.get("PROGRAM", f"build/{GAME}/{GAME}")
ROM = os.environ.get("ROM", f"rom/{GAME}")
WORK = f"work/{GAME}/check/early-moves"
MODELS = ("board", "now", "buttons", "first")
PLACES = 12
FRAME = 1000 / 59.637405

R, L, D, U = 1, 2, 4, 8
LP, MP, HP, LK, MK, HK = 0x10, 0x20, 0x40, 0x80, 0x100, 0x200
DR, DL = D | R, D | L

# a frame of the fight both stand free in, and the players' records (games/ssf2t/src/ssf2t.h: +03 state, +1A the animation
# frame, +2A health, +63 a throw going on)
FIGHT = 2100
RECORD, SIZE = 0xFF844E, 0x800
SPECIAL, NORMAL = 0x0C, 0x0A
CHOOSE = {
    "Ryu": [(1300, 0x10, 0x10), (1306, 0, 0)],
    "Zangief": [(1260, D, 0), (1263, 0, 0), (1280, R, 0), (1283, 0, 0), (1290, R, 0), (1293, 0, 0), (1320, 0x10, 0x10), (1326, 0, 0)],
}
NUMBER = {"Ryu": 0, "Zangief": 6}


def fireball(at, button, apart, first=D):
    """down, down-forward, forward and a punch `apart` ms after the forward (before it: negative)"""
    end = at + 100
    steps = [(at, D), (at + 50, DR)]
    if apart < 0:
        steps += [(end + apart, DR | button), (end, R | button)]
    else:
        steps += [(end, R), (end + apart, R | button)]
    return steps + [(end + 60, 0)]


# name, who, whether they walk up to the other first, the presses (ms, held)
MOVES = [
    ("lariat, 3P 3 ms apart", "Zangief", False, [(0, LP), (3, LP | MP), (6, LP | MP | HP), (70, 0)]),
    ("lariat, 3P 1 ms apart", "Zangief", False, [(0, HP), (1, MP | HP), (2, LP | MP | HP), (70, 0)]),
    ("quick lariat, 3K 3 ms apart", "Zangief", False, [(0, LK), (3, LK | MK), (6, LK | MK | HK), (70, 0)]),
    ("fireball, punch 4 ms before forward", "Ryu", False, fireball(0, HP, -4)),
    ("fireball, punch 4 ms after forward", "Ryu", False, fireball(0, HP, 4)),
    ("dragon punch, punch 4 ms before the corner", "Ryu", False,
     [(0, R), (50, D), (96, D | HP), (100, DR | HP), (170, 0)]),
    ("hurricane kick, kick 4 ms before back", "Ryu", False,
     [(0, D), (50, DL), (96, DL | HK), (100, L | HK), (170, 0)]),
    ("throw, punch 4 ms before forward", "Ryu", True, [(0, HP), (4, R | HP), (70, 0)]),
    ("low kick, kick 4 ms before down", "Ryu", True, [(0, MK), (4, D | MK), (70, 0)]),
    ("low kick into fireball", "Ryu", True,
     [(0, D), (4, D | MK), (60, D), (120, DR), (166, DR | HP), (170, R | HP), (240, 0)]),
    ("two low punches linked", "Ryu", True, [(0, D), (4, D | LP), (50, D), (256, D | LP), (306, 0)]),
]


def sequences(asked):
    """(model, place, presses) -> the controls of each frame where they change, [(frame, held)]"""
    lines = "".join(f"{m} {p:.3f} " + " ".join(f"{t}:{h:x}" for t, h in presses) + "\n" for m, p, presses in asked)
    out = subprocess.run(["build/checks/early-frame", "--sequences"], input=lines, capture_output=True, text=True, check=True).stdout
    return [tuple((int(a), int(b, 16)) for a, b in (x.split(":") for x in line.split())) for line in out.splitlines()]


def play(name, frames, movie, *more):
    with open(f"{WORK}/{name}.mov", "w") as f:
        f.write("# cps2recomp input movie: frame player1 player2 (pressed bits, hex)\n")
        f.writelines("%d %04x %04x\n" % change for change in movie)
    trace = f"{WORK}/{name}.trace"
    if os.path.exists(trace):
        os.remove(trace)
    command = [PROGRAM, "--rom", ROM, "--headless", "--frames", str(frames), "--settings", f"{WORK}/settings.ini",
               "--eeprom", f"{WORK}/eeprom.bin", "--features", "free_play,infinite_time,fixed_damage", "--movie", f"{WORK}/{name}.mov",
               "--trace", f"{RECORD:X}-{RECORD + SIZE - 1:X}:{trace}", *more]
    run = subprocess.run(command, capture_output=True, text=True)
    if run.returncode:
        sys.exit(f"FAILED: the {name} run stopped\n{run.stderr[-600:]}")
    with open(trace, "rb") as f:
        data = f.read()
    return [data[n:n + SIZE] for n in range(0, len(data), SIZE)]


def word(record, at):
    return int.from_bytes(record[at:at + 2], "big", signed=True)


def main():
    os.makedirs(WORK, exist_ok=True)
    open(f"{WORK}/settings.ini", "w").close()
    start = [(0, 0, 0), (1000, 0x400, 0), (1006, 0, 0), (1100, 0, 0x400), (1106, 0, 0)]
    for who, choose in CHOOSE.items():
        for near in (False, True):
            walk = [(FIGHT - 150, R, 0), (FIGHT - 30, 0, 0)] if near else []
            place = f"{WORK}/{who}-{int(near)}.state"
            record = play("start", FIGHT, start + choose + walk, "--state-save", f"{FIGHT}:{place}")[-1]
            if record[0x391] != NUMBER[who] or record[2] != 2 or record[3] != 0:
                sys.exit(f"FAILED: {who} is not standing in a fight (character {record[0x391]}, state {record[2]}/{record[3]})")

    places = [n * FRAME / PLACES + 0.1 for n in range(PLACES)]
    asked = [(model, place, presses) for _, _, _, presses in MOVES for model in MODELS for place in places]
    frames = iter(sequences(asked))
    played = {}

    def result(who, near, sequence):
        key = (who, near, sequence)
        if key not in played:
            movie = [(0, 0, 0)] + [(frame, held, 0) for frame, held in sequence]
            records = play("move", 130, movie, "--state-load", f"0:{WORK}/{who}-{int(near)}.state")
            attack = [n for n, r in enumerate(records) if r[3] in (NORMAL, SPECIAL)]
            # (the move: its kind and each animation frame it goes through)
            shown = []
            for n in attack:
                if not shown or shown[-1] != (records[n][3], records[n][0x1A:0x1E]):
                    shown.append((records[n][3], records[n][0x1A:0x1E]))
            thrown = any(r[0x463] == 0xFF for r in records)
            health = [0x90] + [word(r, 0x42A) for r in records]
            hits = sum(b < a for a, b in zip(health, health[1:]))
            kind = "special" if any(state == SPECIAL for state, _ in shown) else "normal" if shown else "nothing"
            move = (("throw" if thrown else kind), hits, tuple(shown))
            played[key] = (move, attack[0] if attack else 999)
        return played[key]

    failed, broken = False, dict.fromkeys(MODELS[2:], 0)
    print(f"of {PLACES} places in the frame: the move meant, and another than the board's / a frame or more later than it")
    for name, who, near, _ in MOVES:
        results = {model: [result(who, near, next(frames)) for _ in places] for model in MODELS}
        moves = [move for move, _ in results["board"]]
        meant = max(set(moves), key=moves.count)
        came = {model: sum(move == meant for move, _ in results[model]) for model in MODELS}
        other = {model: sum(a[0] != b[0] for a, b in zip(results[model], results["board"])) for model in MODELS}
        late = {model: sum(a[1] > b[1] for a, b in zip(results[model], results["board"])) for model in MODELS}
        # (a press in the moment the last look comes after the board's read may be taken with it: the move meant, then)
        ok = came["now"] >= came["board"] and not late["now"] and not any(
            a[0] != b[0] and a[0] != meant for a, b in zip(results["now"], results["board"]))
        failed |= not ok
        for model in broken:
            broken[model] += came[model] < came["board"]
        print(f"{'ok' if ok else 'FAILED'}: {name} ({meant[0]}, {meant[1]} hit{'' if meant[1] == 1 else 's'}): board {came['board']}; " +
              "; ".join(f"{said} {came[m]} ({other[m]}/{late[m]})" for m, said in
                        (("now", "Early frame"), ("buttons", "buttons only"), ("first", "first"))))
        if "--all" in sys.argv:
            for model in MODELS:
                print(f"    {model:8}", *(f"{move[0]}:{move[1]}@{at}{'' if move == meant else '*'}" for move, at in results[model]))
    for model, moves in broken.items():
        print(f"{'ok' if moves else 'FAILED'}: the rule before ({model}) loses {moves} of these {len(MOVES)} moves at some place")
        failed |= not moves
    sys.exit(failed)


if __name__ == "__main__":
    main()
