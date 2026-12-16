// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom: free play (an optional feature: the launcher's Features page and the in-game menu
// switch it).
#include "xmcota.h"

namespace cps2recomp {

namespace {
    using namespace xmcota;

    bool forced = false; // free play is on because of the feature, not the operator's settings
} // namespace

// The game has free play of its own: one of the operator's coin modes (xmcota.h). The feature leaves the operator's
// settings alone and sets what the game sets for that mode; from then on Start lets a player in without a coin and
// the title says "FREE PLAY" where it would count credits.
void CoinsFrame(Machine &) {
    if (FeatureOn("free_play")) {
        if (!Ram8(kFreePlay)) {
            SetRam8(kFreePlay, 1);
            forced = true;
        }
    } else if (forced || (BoardKeepsFreePlay() && Ram8(kFreePlay))) {
        // Off: Start needs a coin again (the coin words are put right at the next reset). The operator's own free play
        // stays, unless the menu's Free play is the board's (game.cfg's board_free_play): then it was switched off here
        SetRam8(kFreePlay, !BoardKeepsFreePlay() && Ram8(kCoinMode) == kCoinFreePlay);
        forced = false;
    }
}

void RegisterCoins() {
    TheGame().features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
}

} // namespace cps2recomp
