// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Games on discs (ArcadeRecomp): which machine a disc image is for.
//
// A disc says it itself, in the first sectors of a data track: Sega's machines by their name, a PlayStation by the name
// of its file system and by what its SYSTEM.CNF starts, a PC Engine CD by its system's name, a PSP or a Neo Geo CD by
// what lies in its first folder. So a file is known by its contents, whatever it is called. The image may be a .cue with
// its tracks, a .gdi with its tracks, a .chd, a .cdi, an .iso, or one track alone (.bin .img). The player's files are
// read, never changed.
//
// A disc that lies packed in a ZIP is read there: its beginning is unpacked into memory, only as far as it is asked for.
#include <functional>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ag::discs {
struct Disc {
    std::string machine;   // "ps1", "ps2", "saturn", "segacd", "pcecd", "dc"; "": none of these, or not an image that can be read
    std::string name;      // what the disc calls itself, where it does: "PANZER DRAGOON"
    uint32_t mark = 0;     // a checksum of its first pages: two discs in files of the same name are not the same game
    // a disc of none of those machines, known by what is on it: "neocd" (a Neo Geo CD: the launcher's Neo Geo part plays
    // it), "psp", "gc", "wii", "ps3", "xbox", "3do", "cdi", "film" (a DVD with a film), "pc" (a disc for a Windows PC)
    std::string other;
};
Disc read(const std::string &file);
// the same of the first bytes of an image, as a program that unpacks gave them (the start of an .iso, .bin, .img or .cso)
Disc read(const uint8_t *start, size_t bytes);
inline std::string machine(const std::string &file) { return read(file).machine; }
// what the disc is, in words for the player: "a PSP game"; "" when it is not known
std::string called(const Disc &d);
// true: this file is a track of an image whose list (.cue .gdi .ccd) lies beside it: the list is the game, not this
bool part(const std::string &file);
// the image and the tracks that its list names, those of them that are there (an image without a list: itself)
std::vector<std::string> files_of(const std::string &image);
// by its ending: an image that is a game by itself (.cue .gdi .ccd .iso .cso .chd .cdi); a track of one (.bin .img .raw
// .sub, and music: .wav .flac .ogg .mp3)
bool image_name(const std::string &file);
bool track_name(const std::string &file);

// A disc that lies packed in a ZIP. It is found and read there: nothing is unpacked to do that.
struct Packed {
    std::string image;                 // the file in the ZIP that is the game: its list, or its one file; "": no disc in the ZIP
    std::vector<std::string> files;    // it and its tracks, as the ZIP names them
    std::vector<unsigned> at;          // where each of them is in the ZIP
    uint64_t bytes = 0;                // of them all, unpacked
    Disc disc;                         // what its start says; nothing where that cannot be read before unpacking (.chd .cdi)
};
Packed in_zip(const std::string &zip);
// unpacks those files into the folder `to`, without the folders they have in the ZIP. false: not all of it could be
// unpacked, or stop() said so; what was made is removed again
bool unpack(const std::string &zip, const Packed &p, const std::string &to, const std::function<bool()> &stop);
}
