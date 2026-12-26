// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// What a machine needs besides the game (ArcadeRecomp): its BIOS, its system card.
//
// None of them is in the package: they are their makers'. The player adds theirs like a game: the file itself or a ZIP
// with it, under any name. It is known by its size and its contents. The launcher keeps a copy of it under the name the
// engine looks for, in one folder that every engine is shown as its "system" folder. The player's file is read, never
// changed. A game of a machine that lacks such a file says which one, and plays as soon as it is there.
#include <cstdint>
#include <string>
#include <vector>

namespace ag::bios {
struct File {
    const char *machine;   // "coleco": of ag_machines.h or ag_engines.h
    const char *name;      // as the engine looks for it, below the folder
    uint32_t size, crc;    // (several lines with one name: any of them will do)
    bool needed;           // false: its games start without it
    const char *what;      // "ColecoVision BIOS"
};
extern const std::vector<File> all;
std::string folder();      // where the copies are
// true: this file is one of them (or a ZIP of nothing else), and it is kept now. what: "ColecoVision BIOS"
bool take(const std::string &file, uint64_t size, std::string *what = nullptr);
// what a game of this machine still waits for: "ColecoVision BIOS (colecovision.rom)"; "": nothing
std::string lack(const std::string &machine);
// the same for a game in the list: its "needs" is set, or taken away, where the machine has such a file; else left alone
void mark(const std::string &machine, std::string &need);
}
