// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: "Straight to the title" (the Game page), as in the other games. When the board starts (switched on,
// or reset from the menu), everything before the title is run unseen and unheard, as fast as it goes: the memory test,
// the notice and the story. Nothing of the game is changed, only not shown. With free play on, the board asks for Start
// as its show begins: that is far enough.
#include "beat.h"
#include "captcomm.h"
#include "machine.h"
#include "state.h"

namespace cps2recomp {

namespace {
    using namespace captcomm;

    constexpr int kSkipMost = 3000; // frames after which the skipping is given up (the title: about 1,130)
    bool g_skipping = false, g_fast = false;
    int32_t g_frames = 0;

    void Fast(bool on) {
        if (on != g_fast) {
            g_fast = on;
            SetFastForward(on);
        }
    }
} // namespace

void TitleFrame(Machine &machine) {
    // (a mode of the menu started: its start is its own, and so is running unseen)
    if (beat::AttractMode() || beat::ScoreAttack() || beat::Viewing()) {
        g_skipping = g_fast = false;
        return;
    }
    if (machine.frame <= 1 && !g_skipping) {
        g_skipping = FeatureOn("skip_intro");
        g_frames = 0;
    }
    if (g_skipping) {
        const uint16_t show = Ram16(kShow);
        const bool title = (show == kShowTitle && Ram16(kShowStep) >= kTitleStep) || show > kShowTitle ||
                           (show != 0 && Ram32(kCredits) != 0) || Ram16(kStep) != 0;
        if (title || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    Fast(g_skipping);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title",
                                  "Goes straight to the title when the game starts or resets.",
                                  0});
}

} // namespace cps2recomp
