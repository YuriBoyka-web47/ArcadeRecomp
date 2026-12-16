// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Which region's set a game reads when several are there (machine/romset.h: SetsThere, LoadRomSet's `wanted`), on
// made-up sets: tools/check_rom_sets.sh makes them and runs this with their folder.
#include "romset.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace cps2recomp;

namespace {
int failures = 0;

// The sets' names joined, and the first letter of the program read
std::string There(const std::string &path, const RomList &list) {
    std::string text;
    for (const std::string &set : SetsThere(path, list)) {
        text += (text.empty() ? "" : " ") + set;
    }
    return text;
}
std::string Read(const std::string &path, const RomList &list, const char *wanted) {
    RomSet set;
    std::string error;
    if (!LoadRomSet(path, list, set, error, wanted)) {
        return "error: " + error;
    }
    return set.set + ":" + static_cast<char>(set.program[1]);
}
void Same(const char *what, const std::string &got, const std::string &expected) {
    if (got != expected) {
        printf("FAILED: %s: \"%s\", not \"%s\"\n", what, got.c_str(), expected.c_str());
        failures++;
    }
}
} // namespace

int main(int argc, char **argv) {
    if (argc != 5) {
        return 2;
    }
    // (argv: the folder, then the CRC32s of the three programs' first files; the shared one has none to check)
    const std::string in = argv[1];
    const std::string own = std::string("own.03:") + argv[2] + " both.04";
    const std::string others = std::string("gamej | Game (Japan 1) | japan.03:") + argv[3] + " both.04 |  || gamea | Game (Asia 1) | asia.03:" +
                               argv[4] + " both.04 | ";
    const RomList list = ParseRomList(own.c_str(), "", "", "", "", "game", "", "cps1-classic", "", others.c_str());

    // One zip with every region's files (a merged collection)
    Same("merged: there", There(in + "/merged/game.zip", list), "game gamej gamea");
    Same("merged: none wanted", Read(in + "/merged/game.zip", list, ""), "game:E");
    Same("merged: Japan", Read(in + "/merged/game.zip", list, "gamej"), "gamej:J");
    Same("merged: Asia", Read(in + "/merged/game.zip", list, "gamea"), "gamea:A");
    // A zip a region
    Same("split: there", There(in + "/split/game.zip", list), "game gamej");
    Same("split: Japan's chosen", Read(in + "/split/gamej.zip", list, ""), "gamej:J");
    Same("split: Japan's chosen, the game's own wanted", Read(in + "/split/gamej.zip", list, "game"), "game:E");
    Same("split: Japan wanted", Read(in + "/split/game.zip", list, "gamej"), "gamej:J");
    Same("split: Asia wanted and not there", Read(in + "/split/game.zip", list, "gamea"), "game:E");
    // A folder a region, side by side
    Same("folders: there", There(in + "/folders/game", list), "game gamej");
    Same("folders: none wanted", Read(in + "/folders/game", list, ""), "game:E");
    Same("folders: Japan wanted", Read(in + "/folders/game", list, "gamej"), "gamej:J");
    Same("folders: Japan's chosen, the game's own wanted", Read(in + "/folders/gamej/", list, "game"), "game:E");
    // Only one
    Same("one: there", There(in + "/one/gamej.zip", list), "gamej");
    Same("one: none wanted", Read(in + "/one/gamej.zip", list, ""), "gamej:J");
    Same("one: a name it doesn't know", Read(in + "/one/gamej.zip", list, "other"), "gamej:J");
    Same("a folder's file by another name", Read(in + "/renamed/gamej", list, ""), "gamej:J");
    Same("nothing there", There(in + "/none.zip", list), "");

    // A region with graphics of its own, its program on byte-wide chips and its graphics on eight of them
    {
        const std::string wide = "own.03 both.04";
        const std::string graphics = "g0 g1 g2 g3";
        const RomList own8 = ParseRomList(wide.c_str(), graphics.c_str(), "", "", "", "game", "", "cps1-classic", "",
                                          "gamej | Game (Japan 1) | even.03+odd.03 both.04 | | j0+j1+j2+j3+j4+j5+j6+j7");
        auto first = [&](const std::string &path, const char *wanted) {
            RomSet set;
            std::string error;
            if (!LoadRomSet(path, own8, set, error, wanted)) {
                return "error: " + error;
            }
            return set.set + ":" + std::string(set.program.begin(), set.program.begin() + 4) + ":" +
                   std::string(set.graphics.begin(), set.graphics.begin() + 8);
        };
        Same("graphics: there", There(in + "/graphics/game", own8), "game gamej");
        Same("graphics: the game's own", first(in + "/graphics/game", ""), "game:EEEE:00112233");
        Same("graphics: Japan wanted", first(in + "/graphics/game", "gamej"), "gamej:xyxy:abcdefgh");
        Same("graphics: Japan's chosen", first(in + "/graphics/gamej", ""), "gamej:xyxy:abcdefgh");
        Same("graphics: Japan's without one of them", There(in + "/lacking/gamej", own8), "");
    }
    return failures ? 1 : 0;
}
