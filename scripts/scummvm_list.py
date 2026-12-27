#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The file names ScummVM knows its games by, made short: one line for each group of files that marks a game.

    scummvm_list.py <the games> <the engines> <the list to write>

    <the games>    what "scummvm --dump-all-detection-entries" printed
    <the engines>  what "scummvm --list-engines" printed

The launcher (ag_adventures.cpp) uses the list only to see which folders are worth asking ScummVM about. ScummVM itself
says which game a folder holds, so a line too many costs a second, and a line too few means that this game is found only
when the player adds its own folder.

A line: name TAB size, once for each file of the group. The size is -1 where ScummVM does not say it. Names are in small
letters (a to z only), with "/" for a folder. Games of engines that are not in this build are left out, and so are
files of old Macs that have their contents in a second part: Windows does not keep that part.
"""
import re
import sys

SMALL = {ord(c): ord(c) + 32 for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"}


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    games = open(sys.argv[1], encoding="utf-8", errors="replace").read()
    built = set()
    for line in open(sys.argv[2], encoding="utf-8", errors="replace").read().splitlines():
        word = line.split()
        # (the lines of the table: an engine's name and what it is called; warnings and the heading are not)
        if len(word) >= 2 and re.fullmatch(r"[a-z0-9_]+", word[0]) and not line.startswith(("WARNING", "Creating", "Using")):
            built.add(word[0])
    if len(built) < 20:
        sys.exit("scummvm_list.py: the list of engines was not understood (%d names)" % len(built))
    part = re.compile(r'rom \( name "((?:[^"\\]|\\.)*)" size (-?\d+) ')
    lines, entries, left_out = set(), 0, 0
    for block in re.findall(r"^game \((.*?)^\)", games, re.S | re.M):
        engine = re.search(r'engine "([^"]*)"', block)
        if not engine or engine.group(1) not in built:
            left_out += 1
            continue
        group, seen = [], set()
        for name, size in part.findall(block):
            name = name.replace("\\\\", "/").replace("\\", "/").translate(SMALL).strip("/")
            if not name or any(c in name for c in '*?"\t\r\n') or name in seen:
                continue
            seen.add(name)
            group.append((name, int(size)))
        if not group:
            continue
        entries += 1
        lines.add("\t".join("%s\t%d" % p for p in group))
    if entries < 5000:
        sys.exit("scummvm_list.py: only %d games understood: has the form of ScummVM's list changed?" % entries)
    with open(sys.argv[3], "w", encoding="utf-8", newline="\n") as out:
        out.write("# The files ScummVM knows its games by (scripts/scummvm_list.py). name TAB size, for each file of a group.\n")
        for line in sorted(lines):
            out.write(line + "\n")
    print("scummvm_list.py: %d groups of files from %d games of %d engines (%d games of engines that are not in this build left out)"
          % (len(lines), entries, len(built), left_out))


if __name__ == "__main__":
    main()
