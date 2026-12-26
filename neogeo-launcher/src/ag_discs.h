// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Games on discs (ArcadeRecomp): which machine a disc image is for.
//
// A disc says it itself, in the first sectors of a data track: Sega's machines by their name, a PlayStation by the name
// of its file system and by what its SYSTEM.CNF starts, a PC Engine CD by its system's name. So a file is known by its
// contents, whatever it is called. The image may be a .cue with its tracks, a .gdi with its tracks, a .chd, a .cdi, an
// .iso, or one track alone (.bin .img). The player's files are read, never changed.
#include <cstdint>
#include <string>

namespace ag::discs {
struct Disc {
    std::string machine;   // "ps1", "ps2", "saturn", "segacd", "pcecd", "dc"; "": none of these, or not an image that can be read
    std::string name;      // what the disc calls itself, where it does: "PANZER DRAGOON"
    uint32_t mark = 0;     // a checksum of its first pages: two discs in files of the same name are not the same game
};
Disc read(const std::string &file);
inline std::string machine(const std::string &file) { return read(file).machine; }
// true: this file is a track of an image whose list (.cue .gdi .ccd) lies beside it: the list is the game, not this
bool part(const std::string &file);
}
