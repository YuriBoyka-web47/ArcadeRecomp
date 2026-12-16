#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# Writes dat/cps2recomp.dat: a ROM manager's list (Logiqx XML, as clrmamepro and ROMVault read it) of every ROM set the
# games play and of each file in it the port reads, with its size, CRC32 and SHA-1. games/<id>/game.cfg and
# games/<id>/patched/*.cfg give the sets and their files' names and CRCs; the sizes and SHA-1s come from the list as it
# is (a file it has already), else from MAME's own list (`mame -listxml`), else from the files themselves in a folder of
# ROM sets. A clone names its parent (cloneof, romof), and a file it shares with the parent names the parent's file
# (merge), as MAME's list does, so split, merged and non-merged sets all check.
#   tools/romdat.py [--roms FOLDER]   write dat/cps2recomp.dat (FOLDER: where the patched sets are, ../cps2-roms)
#   tools/romdat.py --check           only say whether it is as the games list their sets, needing no MAME and no set (CI)
import glob
import hashlib
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
import zipfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
os.chdir(ROOT)
import gamecfg  # noqa: E402

OUT = os.path.join(ROOT, "dat", "cps2recomp.dat")
HOME = "https://github.com/tmcleroy/cps2recomp"


def files(text):
    """game.cfg's "name:crc name:crc+name:crc @base ..." as (name, crc) pairs, the joined ones apart"""
    out = []
    for word in text.split():
        if word.startswith("@"):
            continue
        for part in word.split("+"):
            name, _, crc = part.partition(":")
            out.append((name, crc.split("/")[0].lower().zfill(8)))
    return out


def sets():
    """Every set the games play: name -> {description, parent, mod_author, files: [(name, crc)]}"""
    found = {}

    def add(name, description, parent, listed, author=""):
        one = found.setdefault(name, {"description": description, "parent": parent, "author": author, "files": []})
        for name_, crc in listed:
            same = [f for f in one["files"] if f[0] == name_]
            if same and same[0][1] != crc:
                sys.exit("romdat.py: set %s has two files %s, CRCs %s and %s" % (name, name_, same[0][1], crc))
            if not same:
                one["files"].append((name_, crc))

    for path in sorted(glob.glob(os.path.join(ROOT, "games", "*", "game.cfg"))):
        game = os.path.basename(os.path.dirname(path))
        cfg = gamecfg.load(game)
        own = {key: cfg.get(key, "") for key in ("program", "graphics", "sound_program", "samples", "key")}
        add(cfg["rom_set"], cfg.get("rom_name", cfg.get("name", "")), cfg.get("rom_parent", ""),
            files(" ".join(own.values())))
        if cfg.get("extra_set"):
            add(cfg["extra_set"].split()[0], cfg.get("extra_name", ""), "",
                files(" ".join(cfg.get("extra_" + key, "") for key in ("program", "graphics", "sound_program", "samples", "key"))))
        for line in cfg.get("other_set", "").split(" || "):
            parts = [part.strip() for part in line.split("|")]
            if len(parts) < 4 or not parts[0]:
                continue
            graphics = parts[4] if len(parts) > 4 and parts[4] else own["graphics"]
            add(parts[0], parts[1], cfg["rom_set"] if not cfg.get("rom_parent") else cfg["rom_parent"],
                files(" ".join([parts[2], graphics, own["sound_program"], own["samples"], parts[3]])))
        for patch, its in gamecfg.patched(game):
            add(patch["rom_set"], patch.get("rom_name", patch.get("name", "")), patch.get("rom_parent") or cfg["rom_set"],
                files(" ".join([patch["program"], its["graphics"] or own["graphics"], its["sound_program"] or own["sound_program"],
                                its["samples"] or own["samples"], patch.get("key", own["key"])])),
                patch.get("mod_author", ""))
    return found


def mame(names):
    """MAME's list of these sets (and their parents): name -> {cloneof, description, year, manufacturer, roms: {crc: attrs}}"""
    out = {}
    try:
        # (only the names MAME has: it stops at one it does not)
        have = {line.split()[0] for line in subprocess.run(["mame", "-listfull"], capture_output=True, text=True).stdout.splitlines()[1:]
                if line.strip()}
        names = sorted(name for name in names if name in have)
        text = subprocess.run(["mame", "-listxml"] + names, capture_output=True, text=True).stdout if names else ""
    except OSError:
        return out
    if "<machine" not in text:
        return out
    for machine in ET.fromstring(text).iter("machine"):
        if machine.get("isdevice") == "yes":
            continue
        out[machine.get("name")] = {
            "cloneof": machine.get("cloneof", ""),
            "description": machine.findtext("description", ""),
            "year": machine.findtext("year", ""),
            "manufacturer": machine.findtext("manufacturer", ""),
            "roms": [dict(rom.attrib) for rom in machine.iter("rom") if rom.get("crc")],
        }
    return out


def scan(folder, wanted):
    """The size and SHA-1 of each file with a CRC wanted, from the zips and folders of ROM sets under the folder"""
    out = {}

    def take(data):
        crc = "%08x" % zlib.crc32(data)
        if crc in wanted and crc not in out:
            out[crc] = (str(len(data)), hashlib.sha1(data).hexdigest())

    for top, dirs, names in os.walk(folder):
        dirs[:] = [d for d in dirs if not d.startswith(".")]
        for name in names:
            path = os.path.join(top, name)
            if name.endswith(".zip"):
                try:
                    with zipfile.ZipFile(path) as z:
                        for info in z.infolist():
                            if "%08x" % info.CRC in wanted and "%08x" % info.CRC not in out:
                                take(z.read(info))
                except (zipfile.BadZipFile, OSError):
                    pass
            elif os.path.getsize(path) <= 64 << 20 and not name.endswith((".7z", ".chd", ".txt", ".md")):
                with open(path, "rb") as f:
                    take(f.read())
    return out


def known():
    """The list as it is, as mame() gives MAME's: what a set has already (its parent, description, year and maker, and its
    files' sizes and SHA-1s), for the sets MAME is not asked of"""
    out = {}
    if os.path.exists(OUT):
        for game in ET.parse(OUT).getroot().iter("game"):
            out[game.get("name")] = {
                "cloneof": game.get("cloneof", ""),
                "description": game.findtext("description", ""),
                "year": game.findtext("year", ""),
                "manufacturer": game.findtext("manufacturer", ""),
                "roms": [dict(rom.attrib) for rom in game.iter("rom")],
            }
    return out


def esc(text):
    return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace('"', "&quot;")


def build(check, roms):
    found = sets()
    listed = {} if check else mame(set(found) | {s["parent"] for s in found.values() if s["parent"]})
    # (and the parents MAME names that game.cfg does not)
    more = {m["cloneof"] for m in listed.values() if m["cloneof"] and m["cloneof"] not in listed}
    if more:
        listed.update(mame(more))
    # (the sets MAME did not give, as the list has them from before)
    for name, machine in known().items():
        listed.setdefault(name, machine)
    hashes = {}
    # (the parents the list names that the games do not play: their files that the clones share, as MAME has them)
    parents = {}
    for name, one in found.items():
        parent = listed.get(name, {}).get("cloneof") or one["parent"]
        if parent == name:
            parent = ""
        one["parent"] = parent
        if parent and parent not in found:
            parents.setdefault(parent, [])
    for name, one in found.items():
        for attrs in listed.get(name, {}).get("roms", []):
            hashes.setdefault(attrs["crc"], (attrs.get("size"), attrs.get("sha1")))
    for parent in parents:
        machine = listed.get(parent)
        if not machine:
            sys.exit("romdat.py: %s, a parent set, is not in MAME's list or the list as it is: run with MAME" % parent)
        shared = {crc for name, one in found.items() if one["parent"] == parent for _, crc in one["files"]}
        found[parent] = {"description": machine["description"], "parent": "", "author": "",
                         "files": [(attrs["name"], attrs["crc"]) for attrs in machine["roms"] if attrs["crc"] in shared]}
        for attrs in machine["roms"]:
            hashes.setdefault(attrs["crc"], (attrs.get("size"), attrs.get("sha1")))
    # (a file is named as MAME names it in that set, where game.cfg's name is another: the port finds a file by its CRC,
    # and a ROM manager should not rename a set's files that MAME reads)
    # (several files of a set may have one CRC: a name of the CRC's not taken already)
    # (not a patched set's, which MAME does not have: its config names its files as its release does, and the list as it
    # is would keep the names of an earlier release)
    for name, one in found.items():
        if one["author"]:
            continue
        named = {}
        for attrs in listed.get(name, {}).get("roms", []):
            named.setdefault(attrs["crc"], []).append(attrs["name"])
        cfg_names = {file for file, _ in one["files"]}
        taken, files_ = set(), []
        for file, crc in one["files"]:
            if file not in named.get(crc, [file]):
                file = next((other for other in named[crc] if other not in taken and other not in cfg_names), file)
            taken.add(file)
            files_.append((file, crc))
        one["files"] = files_
    missing = {crc for one in found.values() for _, crc in one["files"] if crc not in hashes}
    if missing and not check:
        for crc, value in scan(roms, missing).items():
            hashes[crc] = value
        missing -= set(hashes)
    if missing:
        sets_ = sorted({name for name, one in found.items() for _, crc in one["files"] if crc in missing})
        sys.exit("romdat.py: no size or SHA-1 for %d files (sets %s): run tools/romdat.py with MAME, and the patched sets in "
                 "--roms FOLDER" % (len(missing), ", ".join(sets_)))

    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<!DOCTYPE datafile PUBLIC "-//Logiqx//DTD ROM Management Datafile//EN" "http://www.logiqx.com/Dats/datafile.dtd">',
             "<!-- Made by tools/romdat.py from games/*/game.cfg and games/*/patched/*.cfg: change those, not this. -->",
             "<datafile>", "\t<header>", "\t\t<name>CPS-2 Recomp</name>",
             "\t\t<description>CPS-2 Recomp: the ROM sets its games play, and the files it reads of each</description>",
             "\t\t<author>tmcleroy</author>",
             "\t\t<homepage>%s</homepage>" % HOME, "\t\t<url>%s</url>" % HOME, "\t</header>"]
    for name in sorted(found):
        one = found[name]
        machine = listed.get(name, {})
        parent = one["parent"]
        head = '\t<game name="%s"' % esc(name)
        if parent:
            head += ' cloneof="%s" romof="%s"' % (esc(parent), esc(parent))
        lines.append(head + ">")
        # (a patched set's from its config, as its release names it)
        description = one["description"] if one["author"] else machine.get("description") or one["description"]
        lines.append("\t\t<description>%s</description>" % esc(description))
        year = machine.get("year", "")
        maker = machine.get("manufacturer") or one["author"]
        if year:
            lines.append("\t\t<year>%s</year>" % esc(year))
        if maker:
            lines.append("\t\t<manufacturer>%s</manufacturer>" % esc(maker))
        # (a file the parent has too, by its CRC: named as the parent's is, merge)
        theirs = found.get(parent, {}).get("files", []) if parent else []
        for file, crc in one["files"]:
            size, sha1 = hashes[crc]
            rom = '\t\t<rom name="%s"' % esc(file)
            same = [f for f, c in theirs if c == crc]
            if same:
                rom += ' merge="%s"' % esc(file if file in same else same[0])
            lines.append(rom + ' size="%s" crc="%s" sha1="%s"/>' % (size, crc, sha1))
        lines.append("\t</game>")
    lines.append("</datafile>")
    return "\n".join(lines) + "\n", len(found)


def main():
    args = sys.argv[1:]
    check = "--check" in args
    roms = os.path.join(ROOT, "..", "cps2-roms")
    if "--roms" in args:
        roms = args[args.index("--roms") + 1]
    text, count = build(check, roms)
    if check:
        try:
            with open(OUT, encoding="utf-8") as f:
                same = f.read() == text
        except OSError:
            same = False
        if not same:
            sys.exit("romdat.py: dat/cps2recomp.dat is not as the games list their sets: run tools/romdat.py")
        print("romdat.py: dat/cps2recomp.dat is as the games list their sets")
        return
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(text)
    print("romdat.py: wrote dat/cps2recomp.dat, %d sets" % count)


main()
