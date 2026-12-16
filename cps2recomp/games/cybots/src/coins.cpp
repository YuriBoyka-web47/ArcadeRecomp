// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Cyberbots: free play (an optional feature: the launcher's Features page and the in-game menu switch it).
#include "cybots.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace cybots;

    bool forced = false; // free play is on because of the feature, not the operator's settings
} // namespace

// The game has free play of its own: one of the operator's coin modes (cybots.h). The feature leaves the operator's
// settings alone and sets what the game sets for that mode; from then on Start lets a player in without a coin and
// the screen says "FREE PLAY" where it would count credits. As Pocket Fighter's.
void CoinsFrame(Machine &) {
    if (FeatureOn("free_play")) {
        if (!Ram8(kFreePlay)) {
            SetRam8(kFreePlay, 1);
            SetRam16(kCoinsPerCredit1, 0x0101);
            SetRam16(kCoinsPerCredit2, 0x0101);
            forced = true;
        }
    } else if (forced || (BoardKeepsFreePlay() && Ram8(kFreePlay))) {
        // Switched off: Start needs a coin again (the coin words are put right by the game at its next reset). The
        // operator's own free play stays, unless the menu's Free play is the board's (game.cfg's board_free_play): then it
        // was switched off here
        SetRam8(kFreePlay, !BoardKeepsFreePlay() && Ram8(kCoinMode) == kCoinFreePlay);
        forced = false;
    }
}

// (online play and save states: whether free play was put on by the feature is part of the game's state)
void CoinsState(Archive &ar) {
    ar.Mark(0x434F494E); // COIN
    ar.Pod(forced);
}

void RegisterCoins() {
    TheGame().features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
}

} // namespace cps2recomp
