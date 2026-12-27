// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Adventure games (ArcadeRecomp): ScummVM plays them, as a program of its own that comes with the launcher.
//
// Such a game is a folder of files, or a ZIP of that folder. Which game a folder holds, ScummVM says itself: the launcher
// asks it once for each folder that looks like a game's, and remembers the answer until the folder changes. A list of the
// file names ScummVM knows its games by is beside it (scripts/scummvm_list.py); it only says which folders to ask about.
// A folder that does not look like a game's is never asked about: who has no adventure game never starts ScummVM.
// The player's files are read, never changed: a ZIP is unpacked into the launcher's own data. What ScummVM saves, and the
// folders it makes in a user's profile, are in engines/scummvm-saves as well.
#include <atomic>
#include <string>
#include <vector>

namespace ag::adventures {
struct Game {
    std::string set;       // its name for the launcher and for ScummVM, and of the folder with its saved games
    std::string title;     // its name; with what ScummVM says of the version when the player has two of one game
    std::string name;      // its name alone
    std::string where;     // the folder, or the ZIP, that the player has
};
// The games in these folders, looked through as deep as the launcher does, and among these ZIPs.
// ask: ScummVM may be started for a folder it was not asked about yet (about a second each: never on the window's
// thread). Without it only what is remembered is said. stop: set when the launcher closes.
std::vector<Game> find(const std::vector<std::string> &folders, int deep, const std::vector<std::string> &zips, bool ask,
                       const std::atomic<bool> *stop);
// a folder that looks like a game's: a file of it that the player adds stands for the folder
bool holds(const std::string &folder);
// the words that start a game (ag_engines.h: command); where: as find() said. {}: the game is not known any more
std::vector<std::string> command(const std::string &program, const std::string &set, const std::string &where, bool fullscreen, bool go_on);
// "NAME=value" for the program: a profile of its own, so that it writes nothing into the player's
std::vector<std::string> environment();
bool kept(const std::string &set);   // it has a saved game: Continue goes on from the one it made by itself
}
