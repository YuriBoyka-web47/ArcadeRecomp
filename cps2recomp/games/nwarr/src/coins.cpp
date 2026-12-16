// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Night Warriors: free play (an optional feature: the launcher's Features page and the in-game menu switch it).
#include "alternative.h"
#include "nwarr.h"

namespace cps2recomp {

// The sets whose test menu has free play (game.cfg's board_free_play, nwarr.h) get the game's own: the feature sets the
// flag the board's start sets for it, and Start lets a player in without a coin. Off, the operator's own free play stays,
// unless the menu's Free play is the board's: then it was switched off here.
// The other sets have none (their coin modes are 1 coin for 1-9 credits, 2-9 coins a credit, and 2 coins to start with
// 1 to continue, eighteen in all): the game is kept in credits, as a coin put in would: it goes to the title and waits
// for Start, and Start lets a player in. Two, so that a second player can always join. (Not in attract mode, whose show
// runs with no coin in.) As Street Fighter Alpha's was.
void CoinsFrame(Machine &) {
    static bool forced = false; // free play is on because of the feature, not the operator's settings
    if (FeatureOn("free_play")) {
        if (BoardKeepsFreePlay()) {
            if (!Ram8(nwarr::kFreePlay)) {
                SetRam8(nwarr::kFreePlay, 1);
                forced = true;
            }
        } else if (!modes::AttractMode() && Ram8(nwarr::kCredits) < 2) {
            SetRam8(nwarr::kCredits, 2);
        }
    } else if (forced || (BoardKeepsFreePlay() && Ram8(nwarr::kFreePlay))) {
        SetRam8(nwarr::kFreePlay, !BoardKeepsFreePlay() && Ram8(nwarr::kCoinMode) == nwarr::kCoinFreePlay);
        forced = false;
    }
}

void RegisterCoins() {
    TheGame().features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
}

} // namespace cps2recomp
