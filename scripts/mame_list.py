#!/usr/bin/env python3
"""MAME's own list of games, made short for the launcher (neogeo-launcher/src/ag_engines.cpp).

    mame.exe -listxml | python3 mame_list.py arcade-games.tsv

One line for each arcade game: set, title, year, maker, players, state, the set whose files it also uses, the checksums of
its own files and of those, and 1 when MAME can save the game where it is."""
import html, re, sys

def attribute(line, name):
    m = re.search(rf' {name}="([^"]*)"', line)
    return m[1] if m else ""

def between(line):
    a, b = line.find(">"), line.rfind("</")
    return html.unescape(line[a + 1:b]).replace("\t", " ") if 0 <= a < b else ""

def games(lines):
    take = coins = False
    for line in lines:
        tag = line.lstrip()
        if tag.startswith("<machine "):
            take = (attribute(line, "isdevice") != "yes" and attribute(line, "isbios") != "yes"
                    and attribute(line, "runnable") != "no" and attribute(line, "ismechanical") != "yes")
            name, also, coins, own, others = attribute(line, "name"), attribute(line, "romof"), False, [], []
            title = year = maker = players = state = keeps = ""
        elif not take: continue
        elif tag.startswith("<description>"): title = between(line)
        elif tag.startswith("<year>"): year = between(line)
        elif tag.startswith("<manufacturer>"): maker = between(line)
        elif tag.startswith("<rom "):
            crc = attribute(line, "crc")
            if crc and attribute(line, "status") != "nodump" and attribute(line, "optional") != "yes" and not attribute(line, "bios"):
                (others if attribute(line, "merge") else own).append(crc)
        elif tag.startswith("<input "): players, coins = attribute(line, "players"), attribute(line, "coins") != ""
        elif tag.startswith("<driver "): state, keeps = attribute(line, "status"), "1" if attribute(line, "savestate") == "supported" else "0"
        elif tag.startswith("</machine>"):
            # one with no files of its own is a board without a game, or the same game in another cabinet
            if coins and own: yield "\t".join((name, title, year, maker, players, state, also, ",".join(own), ",".join(others), keeps))
            take = False

if __name__ == "__main__":
    made = list(games(open(0, encoding="utf-8", newline="")))
    if len(made) < 1000: sys.exit("That is not MAME's list of games.")
    with open(sys.argv[1], "w", encoding="utf-8", newline="\n") as f: f.write("\n".join(made) + "\n")
    print(len(made), "games")
