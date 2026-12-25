// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Games of other machines (ArcadeRecomp): this launcher lists and starts them, another free program plays them.
//
//   MAME      arcade games of other boards, and Neo Geo and Capcom sets the launcher has no part of its own for
//   Dolphin   Wii and GameCube discs
//
// The programs are not part of this launcher. The player asks for one, it is fetched from its makers' own address, and
// it is used only when its SHA-256 is the one written here. It lives in user/data/neogeo-launcher/engines, and so does
// everything it saves. A game is known by its contents; the player's files are read, never changed.
#include <functional>
#include <string>
#include <vector>

namespace ag::engines {
struct Engine {
    const char *id, *name, *version, *plays, *url, *sha256, *program;   // program: inside its folder
    int megabytes;                                                      // of the download
};
extern const std::vector<Engine> all;
const Engine *find(const std::string &id);
std::string folder(const Engine &e);          // where it is unpacked
std::string saves(const Engine &e);           // its settings, saved games and pictures
bool installed(const Engine &e);
bool ready(const std::string &id);            // "ps1" too: that one is in the launcher's own folder
std::string name(const std::string &id);
bool remove(const Engine &e);                 // its saved games stay

// One at a time, on its own thread. progress(): what it does now, "" when nothing runs
bool get(const Engine &e);
std::string progress();
bool finished(std::string &error, std::string &id);   // true once after each: error "" = it is there
void stop();                                          // the launcher closes

struct Match {
    std::string engine, set, title, year, maker;
    std::string need;      // a file that is missing ("neogeo.zip"); "": complete
    int players = 0;
    bool weak = false;     // the engine itself says it does not play well yet
};
// a ZIP by the checksums in it. Needs MAME's own list, which is made when MAME is fetched. false: not a game it knows
bool arcade(const std::string &zip, Match &m);
// a disc image by its header (.iso .gcm .rvz .wia .wbfs .ciso): Wii or GameCube
bool nintendo_disc(const std::string &file, Match &m);
// a PlayStation disc (.cue .bin .iso .chd .pbp)
bool playstation_disc(const std::string &file, Match &m);
bool disc(const std::string &file, Match &m);   // one of the two, for a file with such a name

// the words that start the game; "" in front when the engine is not there
std::vector<std::string> command(const std::string &engine, const std::string &set, const std::string &file, bool fullscreen, bool go_on);
bool kept(const std::string &engine, const std::string &set);   // it can go on where it was closed
bool can_save(const std::string &engine, const std::string &set);   // F5 and F9 work in it
std::string log(const std::string &engine);
// what a game that ended by itself said, in plain words ("" = nothing useful)
std::string why(const std::string &engine, const std::string &log);
// the newest picture the engine took of the game, "" = none
std::string picture(const std::string &engine, const std::string &set);
}
