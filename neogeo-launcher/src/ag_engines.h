// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Games of other machines (ArcadeRecomp): this launcher lists and starts them, another free program plays them.
//
//   MAME      arcade games of other boards, and Neo Geo and Capcom sets the launcher has no part of its own for
//   Dolphin   Wii and GameCube discs
//   RMG       Nintendo 64
//   melonDS   Nintendo DS
//   Flycast   Dreamcast
//   PCSX2     PlayStation 2
//   ScummVM   adventure games, each a folder of files (ag_adventures.h)
//   and the engines of ag_machines.h, each a library in "cores": PlayStation, and the consoles with cartridges
//
// All come with the launcher (scripts/get_engines.sh, build_ps1.sh, build_cores.sh). The player
// fetches nothing. What they save goes to user/data/neogeo-launcher/engines. A game is known by its contents; the
// player's files are read, never changed.
#include <string>
#include <vector>

namespace ag::engines {
struct Engine { const char *id, *name, *program; };   // program: inside its folder
extern const std::vector<Engine> all;
const Engine *find(const std::string &id);
std::string folder(const Engine &e);
bool installed(const Engine &e);
bool ready(const std::string &id);            // also of a machine: "ps1", "nes"
std::string name(const std::string &id);

struct Match {
    std::string engine, set, title, year, maker;
    std::string need;      // a file that is missing ("neogeo.zip"); "": complete
    std::string cover;     // the name of its picture in the collection of covers of its machine
    int players = 0;
    bool weak = false;     // the engine itself says it does not play well yet
    bool named = false;    // a cartridge: the ending of its file says so (a ZIP that holds a .nes is no arcade set)
};
// a ZIP by the checksums in it. Needs MAME's own list, made short, which is beside it. false: not a game it knows
bool arcade(const std::string &zip, Match &m);
// a disc image by its header (.iso .gcm .rvz .wia .wbfs .ciso), or a .dol program: Wii or GameCube
bool nintendo_disc(const std::string &file, Match &m);
// a PlayStation disc (.cue .bin .iso .chd .pbp)
bool playstation_disc(const std::string &file, Match &m);
// a Nintendo 64 (.z64 .n64 .v64) or Nintendo DS (.nds) game by its header, also when it is the only one in a ZIP
bool cartridge(const std::string &file, Match &m);
bool disc(const std::string &file, Match &m);   // one of these three, for a file with such a name
// a cartridge of a console of ag_machines.h, alone or in a ZIP. added: the player chose this file, so a good guess is enough
bool console(const std::string &file, Match &m, bool added);

// the words that start the game; "" in front when the engine is not there
std::vector<std::string> command(const std::string &engine, const std::string &set, const std::string &file, bool fullscreen, bool go_on);
// "NAME=value" words for the program's own environment; {}: the launcher's. For a program that would write into the
// player's profile otherwise (plat_spawn_env)
std::vector<std::string> environment(const std::string &engine);
bool kept(const std::string &engine, const std::string &set);   // it can go on where it was closed
bool can_save(const std::string &engine, const std::string &set);   // F5 and F9 work in it
std::string save_keys(const std::string &engine, const std::string &set);   // for the game's page
std::string log(const std::string &engine);
// what a game that ended by itself said, in plain words ("" = nothing useful)
std::string why(const std::string &engine, const std::string &log);
// the newest picture the engine took of the game, "" = none
std::string picture(const std::string &engine, const std::string &set);
}
