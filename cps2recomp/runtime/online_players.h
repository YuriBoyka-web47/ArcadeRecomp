// SPDX-License-Identifier: GPL-3.0-only
// ArcadeRecomp addition: online matches of three or four in the games that seat as many at one board.
//
// A game that offers it calls OfferOnlinePlayers as it registers: a row "Online players" on one of its pages (the
// host's choice, sent to every machine), and Game::matchPlayers, which the online code waits for. A game whose board
// has to be set for as many asks OnlinePlayers() where it puts its board's settings in.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "game.h"

namespace cps2recomp {

inline int g_onlinePlayersMost = 2; // (as the game offered it)

// How many people an online match is for, one at each machine (or two at one): 2 to the most the game seats
inline int OnlinePlayers() {
    return g_onlinePlayersMost > 2 ? std::clamp(FeatureValue("online_players") + 2, 2, g_onlinePlayersMost) : 2;
}

inline void OfferOnlinePlayers(const char *page, int most, const char *more = "") {
    static std::string description; // (the feature keeps a pointer)
    g_onlinePlayersMost = std::clamp(most, 2, 4);
    if (g_onlinePlayersMost < 3) {
        return;
    }
    description = std::string("How many people an online match you host is for, one at each machine (or two at one, with the "
                              "Online page's People at this machine). The match begins when all of them have joined.") + more;
    std::vector<const char *> choices = {"Two", "Three"};
    if (g_onlinePlayersMost == 4) {
        choices.push_back("Four");
    }
    TheGame().features.push_back({"online_players", page, "Online players", description.c_str(), kFeatureMatch, choices});
    TheGame().matchPlayers = OnlinePlayers;
}

} // namespace cps2recomp
