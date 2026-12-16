#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""What a community patch changes in a game's set, as games/<id>/patched/<set>.cfg has it.

  patched_set.py GAME STOCK PATCHED    STOCK and PATCHED: folders of the set's files before and after the patch
  patched_set.py GAME STOCK PATCHED GAME.bin PATCHED.bin    ... of a set with another key (a patch of another region's)

Prints the lists of files that differ (with their checksums) and patched_at: the instructions of the game's translated
code (work/GAME/program.lst: build the game first) the patch changes, which the port leaves to the interpreter with that
set. On stderr, every stretch of the program that differs: in the code, in what was blank (new code or data), or in the
rest (data, or code the translation has not reached). Addresses and sizes only.

A patch of another region's set has that board's key, so its files differ from the game's everywhere. Its files may have
names of their own too: they are then matched by their place in the list. GAME.bin and PATCHED.bin are the two programs as
the port writes them (--rom SET --dump-program FILE, with FILE.data beside it): first run this without them for the
lists, put those in games/<id>/patched/<set>.cfg and build. A word then counts as changed where both what the 68000 runs
and what it reads as data are different.
"""

import bisect
import os
import re
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gamecfg  # noqa: E402


def crc(data):
    return "%08x" % (zlib.crc32(data) & 0xFFFFFFFF)


def main():
    if len(sys.argv) not in (4, 6):
        sys.exit(__doc__)
    game, stock, patched = sys.argv[1:4]
    dumps = sys.argv[4:]
    cfg = gamecfg.load(game)

    def theirs(name):
        """The patched set's file in that one's place: the same name, or the one with its extension (sfze.03d: sfzj.03c)"""
        if os.path.exists(os.path.join(patched, name)):
            return name
        kind = os.path.splitext(name)[1]
        files = [(f, os.path.splitext(f)[1]) for f in sorted(os.listdir(patched))]
        found = [f for f, ext in files if ext == kind]
        place = re.compile(r"[.-](q?\d\d)[a-z]?$")  # (a letter after the number is the region's or the revision's)
        at = place.search(name)
        if not found and at:
            found = [f for f, _ in files if (m := place.search(f)) and m.group(1) == at.group(1)]
        if len(found) != 1:
            sys.exit("%s: which file is %s there? (%s)" % (patched, name, ", ".join(found) or "none"))
        return found[0]

    def both(name):
        return [open(os.path.join(stock, name), "rb").read(), open(os.path.join(patched, theirs(name)), "rb").read()]

    other_key = False

    for key in ("program", "graphics", "sound_program", "samples", "key"):
        items = cfg.get(key, "").split()
        words, differs = [], False
        for item in items:
            match = re.fullmatch(r"([^:+]+):([0-9a-fA-F]{8})(/be)?", item)
            if not match:
                words.append(item)  # (@base, or joined files: as they are)
                continue
            name, want, order = match.groups()
            a, b = both(name)
            if crc(a) != want.lower():
                sys.exit("%s/%s is not the game's own file (%s, not %s)" % (stock, name, crc(a), want))
            differs = differs or a != b
            words.append("%s:%s%s" % (theirs(name), crc(b), order or ""))
        other_key = other_key or (differs and key == "key")
        if differs:
            print("%s = %s" % (key, " ".join(words)))

    # Where the program differs: a patch changes a word on the chips where it changes one the 68000 sees
    if other_key and not dumps:
        sys.exit("the key differs (another region's set): now with both programs as the port writes them, for patched_at")
    changed, base, blank = [], 0, set()
    if dumps:
        (a, a_data), (b, b_data) = [[open(name + end, "rb").read() for end in ("", ".data")] for name in dumps]
        for at in range(0, min(len(a), len(b)), 2):
            if a[at:at + 2] != b[at:at + 2] and a_data[at:at + 2] != b_data[at:at + 2]:
                changed.append(at)
                if a_data[at:at + 2] in (b"\xFF\xFF", b"\0\0"):
                    blank.add(at)
    for item in [] if dumps else cfg["program"].split():
        a, b = both(item.split(":")[0])
        for at in range(0, len(a), 2):
            if a[at:at + 2] != b[at:at + 2]:
                changed.append(base + at)
                if a[at:at + 2] in (b"\xFF\xFF", b"\0\0"):
                    blank.add(base + at)
        base += len(a)
    listing = os.path.join("work", game, "program.lst")
    starts, length = [], {}
    for line in open(listing, errors="replace"):
        match = re.match(r"[ >]([0-9A-F]{6})  ", line)
        if match:
            starts.append(int(match.group(1), 16))
    starts = sorted(set(starts))
    program = open(os.path.join("work", game, "program.bin"), "rb").read()
    import m68k
    for at in starts:
        length[at] = m68k.decode(program, at).length
    inside, runs = set(), []
    for word in changed:
        n = bisect.bisect_right(starts, word) - 1
        owner = starts[n] if n >= 0 and word < starts[n] + length[starts[n]] else None
        if owner is not None:
            inside.add(owner)
        kind = "code" if owner is not None else "blank" if word in blank else "rest"
        if runs and runs[-1][2] == kind and word - runs[-1][1] <= 16:
            runs[-1][1] = word
        else:
            runs.append([word, word, kind])
    for first, last, kind in runs:
        print("%06X-%06X %6d %s" % (first, last + 1, last + 2 - first, kind), file=sys.stderr)
    print("patched_at = " + " ".join("%06X" % at for at in sorted(inside)))


if __name__ == "__main__":
    main()
