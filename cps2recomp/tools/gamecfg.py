#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""Reads games/<id>/game.cfg (key = value lines, # comments).

  gamecfg.py KEY [GAME]            print one value
  gamecfg.py --header OUT [GAME]   write a C header with every value as a GAME_<KEY> string macro
  gamecfg.py --patched-at GAME     the instructions the game's patched sets (games/<id>/patched/*.cfg) change
  gamecfg.py --collection OUT GAME...   write the collection launcher's table of games (launcher/src/games.h)
"""

import os
import sys

# Where games/ is: where this is run from (make runs it from the top, the example from example/), or else this repository
ROOT = os.getcwd() if os.path.isdir("games") else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load(game=None):
    return read(os.path.join(ROOT, "games", game or os.environ.get("GAME", "vampire_savior"), "game.cfg"))


def read(path):
    cfg = {}
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            key, value = key.strip(), value.strip()
            # (a key given again adds to it: other_set, a line a set)
            cfg[key] = cfg[key] + " || " + value if key in cfg else value
    return cfg


def patched(game):
    """The game's patched sets (games/<id>/patched/*.cfg: community patches of its own set, which its program plays
    too, docs/TOOLKIT.md), each with the lists of files it does not change taken from the game's"""
    folder = os.path.join(ROOT, "games", game, "patched")
    cfg = load(game)
    sets = []
    for name in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
        if name.endswith(".cfg"):
            one = read(os.path.join(folder, name))
            own = {key: one.get(key, "") for key in ("graphics", "sound_program", "samples", "board")}
            sets.append((dict(cfg, other_set="", **one), own))
    return sets


def other_sets(game):
    """other_set as the game's program is told it: the other regions' sets, then the patched ones (RomList::Other)"""
    lines = [load(game).get("other_set", "")]
    for one, own in patched(game):
        lines.append(" | ".join([one["rom_set"], one["rom_name"], one["program"], one["key"], own["graphics"], own["sound_program"],
                                 own["samples"]] + ([own["board"]] if own["board"] else [])))
    return " || ".join(line for line in lines if line)


# What the collection's launcher is told of each game (launcher/src/description.cpp, GameInfo), in its order
COLLECTION_KEYS = ["id", "name", "rom_set", "rom_parent", "rom_name", "program", "graphics", "sound_program", "samples", "key", "display",
                   "players", "buttons", "board", "cps_b", "extra_set", "multi", "other_set", "series", "guests",
                   "mod_of", "genre", "released", "exe", "mod_author", "mod_url", "version_of", "cover"]


def quoted(value):
    return '"%s"' % value.replace("\\", "\\\\").replace('"', '\\"')


def write_if_changed(path, content):
    if not os.path.exists(path) or open(path).read() != content:
        os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
        with open(path, "w") as f:
            f.write(content)


def main():
    args = sys.argv[1:]
    if len(args) >= 2 and args[0] == "--collection":
        lines = ["// Generated from games/*/game.cfg by tools/gamecfg.py --collection", "#pragma once", "",
                 "static const GameInfo kGames[] = {"]
        # (in the order of their names, as the player reads them; a series' games together, where its name is)
        def order(g):
            cfg = load(g)
            return (cfg.get("series") or cfg.get("name", g), cfg.get("name", g))
        rows = []
        for game in sorted(args[2:], key=order):
            cfg = load(game)
            cfg.setdefault("id", game)
            rows.append(dict(cfg, exe=game))
            # (its patched sets, each a mod's row with its own settings, played by the game's own program; a version's are in
            # the tile of the game it is a version of, as the version is)
            rows += [dict(one, id=one["rom_set"], exe=game, mod_of=cfg.get("version_of") or game, version_of="", multi="")
                     for one, _ in patched(game)]
        for cfg in rows:
            game = cfg["id"]
            # (a mod's game, or another version's, is one of the collection's, and in the same series: its row is under that game's)
            for key in ("mod_of", "version_of"):
                if cfg.get(key) and (cfg[key] not in args[2:] or load(cfg[key]).get("series") != cfg.get("series")):
                    sys.exit("games/%s/game.cfg: %s = %s is not a game of the collection in its series" % (game, key, cfg[key]))
            if cfg.get("mod_of") and cfg.get("version_of"):
                sys.exit("games/%s/game.cfg: mod_of and version_of: one or the other" % game)
            lines.append("    {" + ", ".join(quoted(cfg.get(key, "")) for key in COLLECTION_KEYS) + "},")
        lines.append("};")
        write_if_changed(args[1], "\n".join(lines) + "\n")
        return
    if len(args) >= 2 and args[0] == "--header":
        cfg = load(args[2] if len(args) > 2 else None)
        others = other_sets(args[2] if len(args) > 2 else os.environ.get("GAME", "vampire_savior"))
        if others:
            cfg["other_set"] = others
        patches = patched(args[2] if len(args) > 2 else os.environ.get("GAME", "vampire_savior"))
        lines = ["// Generated from game.cfg by cps2recomp/tools/gamecfg.py", "#pragma once", ""]
        for key, value in cfg.items():
            lines.append('#define GAME_%s "%s"' % (key.upper(), value.replace("\\", "\\\\").replace('"', '\\"')))
        if patches:
            lines.append("#define GAME_PATCHED_NAMES {" + ", ".join("{%s, %s}" % (quoted(one["rom_set"]), quoted(one["name"]))
                                                                    for one, _ in patches) + "}")
        # (and the side art's keys together, a "key = value" line each: port/side_art.h reads them at run time)
        art = "".join("%s = %s\n" % (key, value) for key, value in cfg.items() if key.startswith("side_art"))
        if art:
            lines.append('#define GAME_SIDE_ART_LINES %s' % quoted(art).replace("\n", "\\n"))
        # (the games whose boards it runs beside its own, runtime/guest.h: each one's set as its own game.cfg has it)
        if cfg.get("guests"):
            entries = []
            for guest in cfg["guests"].split():
                g = load(guest)
                entries.append("{" + ", ".join(quoted(v) for v in (guest, g.get("rom_name", g.get("name", guest)), g.get("rom_set", ""),
                                                                    g.get("program", ""), g.get("graphics", ""), g.get("sound_program", ""),
                                                                    g.get("samples", ""), g.get("key", ""), g.get("rom_parent", ""),
                                                                    g.get("board", ""), g.get("cps_b", ""), g.get("gfx_map", ""),
                                                                    g.get("dip", ""), g.get("cpu_clock", ""))) + "}")
            lines.append("#define GAME_GUEST_TABLE {" + ", ".join(entries) + "}")
            # (each guest's instructions that write the video's registers, for its board's own records: video/lifts.cpp;
            # its palette commit's two moves to the registers watched too, as the guest's board has no rewrites)
            video = []
            for guest in cfg["guests"].split():
                g = load(guest)
                writes = " ".join(g.get("video_writes", "").replace("||", " ").split())
                commit = g.get("video_palette_commit", "").split(":")[0]
                if commit:
                    at = int(commit, 16)
                    writes = (writes + " %06X %06X" % (at, at + 8)).strip()
                video.append("{" + quoted(guest) + ", " + quoted(writes) + "}")
            lines.append("#define GAME_GUEST_VIDEO {" + ", ".join(video) + "}")
        content = "\n".join(lines) + "\n"
        if not os.path.exists(args[1]) or open(args[1]).read() != content:
            os.makedirs(os.path.dirname(args[1]) or ".", exist_ok=True)
            with open(args[1], "w") as f:
                f.write(content)
        return
    if args and args[0] == "--patched-at":
        # (the instructions the game's patched sets change, for the translator: recomp.py --patches)
        for one, _ in patched(args[1]):
            print("\n".join(one.get("patched_at", "").replace("||", " ").split()))
        return
    if not args:
        sys.exit(__doc__)
    print(load(args[1] if len(args) > 1 else None).get(args[0], ""))


if __name__ == "__main__":
    main()
