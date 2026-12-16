#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Writes docs/VERSIONS.md: every ROM set the games play (their own, the other regions' of the same release, and the
# community's patches), as games/<id>/game.cfg and games/<id>/patched/*.cfg list them. Needs no ROM set and no build.
#   tools/versions.py            write docs/VERSIONS.md
#   tools/versions.py --check    only say whether docs/VERSIONS.md is as the games list them (exit 1 if not; CI)
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "VERSIONS.md")

HEAD = """# Regions and patches

Every ROM set CPS-2 Recomp plays: %(sets)d of Capcom's, %(community)d community game%(plural)s, %(patches)d patched ones, and %(mods)d mods. No game files and no patches are
included.

<!-- Made by tools/versions.py from games/*/game.cfg and games/*/patched/*.cfg: change those, not this. -->

- [Regions](#regions)
- [Patches](#patches)
- [Mods with a program of their own](#mods-with-a-program-of-their-own)

**Having several.** Keep the sets side by side in one folder, each as a .zip, .7z or .rar with its set's name (`mvscj.zip`)
or a folder of its files, and choose that folder in the launcher's settings. A game with more than one region there
has a **Region** list on its page. Another release with a program of its own, and each patched set, is in the game's
**Version** list.

**Checking them.** [`dat/cps2recomp.dat`](../dat/cps2recomp.dat) is these sets for a ROM manager (clrmamepro, ROMVault):
every file each game reads, with its size, CRC32 and SHA-1, and each clone with its parent, so split, merged and
non-merged sets all check.

**Revisions.** A set works only if it is in these tables: the date matters as much as the region. A port is made from
one release's program, and another date's has its code in other places. The launcher checks every file and says what
is different.
"""

REGIONS = """
## Regions

The first set in each row is the one the port is made from. The others in the row are the same release for other
regions: they run on the same program, and play as the board plays in that region.
"""

PATCHES = """
## Patches

Steve Gordon (strygo) made most of these, at [arcadepatches.com](https://arcadepatches.com/). The Patch column links
to each patch's page. Get the kit or the patch files from that page, and make the set from your own ROM set as the
patch's readme says. Then show the launcher the zip it makes, with the original
game's zip beside it. Only the version in the table works: an earlier or later one has other files.
"""

MODS = """
## Mods with a program of their own

Community editions of *Hyper Fighting*, each a ROM set of its own, under that game's row in the launcher.
"""


def read(path):
    """A .cfg's keys (each a list: a key may be there more than once), and its opening comment as one line"""
    keys, comment = {}, []
    with open(path, encoding="utf-8") as file:
        for line in file:
            line = line.strip()
            if line.startswith("#"):
                if not keys and "SPDX" not in line and "Copyright" not in line:
                    comment.append(line.lstrip("# "))
            elif "=" in line:
                key, value = line.split("=", 1)
                keys.setdefault(key.strip(), []).append(value.strip())
    return keys, " ".join(" ".join(comment).split())


def one(keys, key):
    return (keys.get(key) or [""])[0]


def region(rom_name):
    """What a set's MAME name has in brackets: "Japan 980123" """
    found = re.findall(r"\(([^()]*)\)", rom_name)
    return found[-1].replace("Euro ", "Europe ") if found else "Original"


def about(path, comment):
    """A patched set's description and what it is made from, out of its file's opening comment"""
    text = re.search(r"by [^:]+: (.*?)\. (?:A patch|The player makes)", comment)
    source = re.search(r"their own (.*?)(?:,? whose | \(Street|;|\. )", comment)
    if not text or not source:
        sys.exit("versions.py: %s: its opening comment does not say what it is and what it is made from" % path)
    what = text.group(1)
    # (one set of a pair is described by the other: "vsavs01.cfg's game in Japanese")
    what = re.sub(r"^(\w+)\.cfg's game", r"`\1`", what)
    made = re.sub(r"\b(?!and\b|disc\b)([a-z][a-z0-9]{3,})\b", r"`\1`", re.sub(r" sets?\b", "", source.group(1).rstrip(",")))
    return what[0].upper() + what[1:], made


def table(heads, rows):
    return "\n".join(["| " + " | ".join(heads) + " |", "|" + " --- |" * len(heads)] + ["| " + " | ".join(row) + " |" for row in rows]) + "\n"


def page():
    games = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "games", "*", "game.cfg"))):
        games[os.path.basename(os.path.dirname(path))] = read(path)[0]

    def series(game):
        return one(games[game], "series") or "Other games"

    # (a Japanese version with a program of its own comes straight after the game it is a version of)
    def order(game):
        base = one(games[game], "version_of") or game
        name = series(base)
        return (name == "Other games", name, one(games[base], "name"), base != game)

    regions, patches, mods, sets, community = {}, {}, [], set(), set()
    for game in sorted(games, key=order):
        keys = games[game]
        group = series(one(keys, "version_of") or game)
        link = "[%s](../games/%s/README.md)" % (one(keys, "name"), game)
        if one(keys, "mod_of"):
            mods.append([link, "`%s`" % one(keys, "rom_set")])
            continue
        own = "`%s` (%s)" % (one(keys, "rom_set"), region(one(keys, "rom_name")))
        if one(keys, "extra_set"):
            own += ", with `%s`" % one(keys, "extra_set").split()[0]
        others = [[part.strip() for part in other.split("|")] for other in keys.get("other_set", [])]
        # (a community game, Arcade Atavism's Final Fight remake, is not one of Capcom's sets)
        (community if one(keys, "mod_author") else sets).update([one(keys, "rom_set")] + [o[0] for o in others])
        regions.setdefault(group, []).append([link, own, ", ".join("`%s` (%s)" % (o[0], region(o[1])) for o in others) or "–"])
        for path in sorted(glob.glob(os.path.join(ROOT, "games", game, "patched", "*.cfg"))):
            patch, comment = read(path)
            what, made = about(path, comment)
            version = re.search(r"\b(?:rc|v)\d+\b", one(patch, "rom_name"))
            patches.setdefault(group, []).append(["[%s](%s)" % (one(patch, "name"), one(patch, "mod_url")), "`%s`" % one(patch, "rom_set"),
                                                  version.group(0) if version else "–", what, made])
    count = {"sets": len(sets), "community": len(community), "plural": "" if len(community) == 1 else "s", "mods": len(mods), "patches": sum(len(rows) for rows in patches.values())}
    text = HEAD % count + REGIONS
    for group, rows in regions.items():
        text += "\n### %s\n\n" % group + table(["Game", "Made from", "Also plays"], rows)
    text += PATCHES
    for group, rows in patches.items():
        text += "\n### %s\n\n" % ("Other patches" if group == "Other games" else group + " patches") + table(["Patch", "Set", "Version", "What it is", "Made from your own"], rows)
    return text + MODS + "\n" + table(["Mod", "Set"], mods)


def main():
    text = page()
    if "--check" in sys.argv[1:]:
        try:
            with open(OUT, encoding="utf-8") as file:
                same = file.read() == text
        except OSError:
            same = False
        if not same:
            sys.exit("versions.py: docs/VERSIONS.md is not as the games list their sets: run tools/versions.py")
        print("versions.py: docs/VERSIONS.md is as the games list their sets")
        return
    with open(OUT, "w", encoding="utf-8") as file:
        file.write(text)
    print("versions.py: wrote docs/VERSIONS.md")


main()
