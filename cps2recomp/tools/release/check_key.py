#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
#
# A game's checks' inputs, as one hash (tools/release/checks.sh): a check that passed with the same hash passes again,
# so the release's checks skip it. What goes in:
#   - every file the game's program was compiled from, as the compiler saw them (ninja's record of each object's
#     sources and headers: the shared code, other games' headers it includes, its translated code), and the commands
#     that compiled and linked them (build.ninja, without the version and commit, which only online play's hello says)
#   - the game's folder (game.cfg, movies, entries), its found code (work/<id>/entries.txt*), the tools the checks
#     run (tools/, the translator among them), its ROM set, and the compiler's version
# Prints nothing (and so nothing is skipped) when the build's record is missing or a file in it cannot be read.
#
#   python3 tools/release/check_key.py <id>     (from the repository's top, after `make GAME=<id>`)
import hashlib
import os
import re
import subprocess
import sys


def main() -> int:
    game = sys.argv[1]
    build = f"build/{game}"
    digest = hashlib.sha256()
    # (names as from the repository's top, so that another tree of it, the next release's, has the same key)
    root = os.getcwd() + os.sep

    def add_file(path: str) -> None:
        digest.update(os.path.relpath(path).encode() if path.startswith(root) else path.encode())
        digest.update(b"\0")
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                digest.update(chunk)
        digest.update(b"\0")

    try:
        deps = subprocess.run(["ninja", "-C", build, "-t", "deps"], capture_output=True, text=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return 0
    files = set()
    for line in deps.splitlines():
        # (an object's line is "<object>: #deps N, deps mtime ... (VALID)"; its inputs follow, indented)
        if line.startswith((" ", "\t")) and line.strip():
            path = line.strip()
            files.add(path if os.path.isabs(path) else os.path.abspath(os.path.join(build, path)))
        elif line and "(STALE)" in line:
            return 0  # (built from something since changed: not a record of this tree)
    if not files:
        return 0
    try:
        with open(os.path.join(build, "build.ninja"), encoding="utf-8", errors="replace") as f:
            commands = f.read()
        commands = re.sub(r'RECOMP_(VERSION|COMMIT)=\\?"[^"\\]*\\?"', "", commands).replace(root, "").replace(root[:-1], ".")
        digest.update(commands.encode())
        # (and the libraries it links, SDL's among them: their files, as named in the commands)
        for path in sorted(set(re.findall(r'(/[^\s"$]+\.(?:a|dylib|so|tbd))\b', commands))):
            if os.path.isfile(path):
                files.add(path)
        for path in sorted(files):
            add_file(path)
        tracked = subprocess.run(["git", "ls-files", "-z", "--", f"games/{game}", "tools"], capture_output=True,
                                 check=True).stdout.decode().split("\0")
        for path in sorted(p for p in tracked if p):
            if os.path.isfile(path):
                add_file(path)
        for root in (f"work/{game}", f"rom/{game}"):
            if not os.path.isdir(root):
                continue
            for folder, _, names in sorted(os.walk(root, followlinks=True)):
                if root.startswith("work/") and folder != root:
                    continue  # (work/<id>/: only the found code, the rest is made from it)
                for name in sorted(names):
                    if root.startswith("rom/") or name.startswith("entries.txt"):
                        add_file(os.path.join(folder, name))
        compiler = subprocess.run(["c++", "--version"], capture_output=True, text=True).stdout
        digest.update(compiler.encode())
    except (OSError, subprocess.CalledProcessError):
        return 0
    print(digest.hexdigest())
    return 0


if __name__ == "__main__":
    sys.exit(main())
