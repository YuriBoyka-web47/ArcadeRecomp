// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: "Straight to the title" (the Game page), as in the other games. When the board starts (switched
// on, or reset from the menu), everything before the title is run unseen and unheard, as fast as it goes: the board's
// start, "PRESENTED BY CAPCOM" and the story. Nothing of the game is changed, only not shown.
//
// The show's step (armwar.h, kShowStep) is 0 through the board's start (to about frame 370), 2 for Capcom's notice, 4
// the story (to about frame 3930), then 6 the title, drawn as it begins. With credits in (free play puts them in) the
// title asking for Start comes sooner: the step past the board's start and credits there. A step past the title ends
// the skipping too.
#include "armwar.h"
#include "beat.h"

namespace cps2recomp {

namespace {
    using namespace armwar;

    constexpr int kSkipMost = 6000;   // frames after which the skipping is given up
    constexpr int kTitleDrawn = 20;   // frames of the title's step before it is all there
    bool g_skipping = false, g_fast = false;
    int g_frames = 0, g_titleFrames = 0;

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
        g_skipping = false;
        Fast(false);
        return;
    }
    if (machine.frame <= 1 && !g_skipping) {
        g_skipping = FeatureOn("skip_intro");
        g_frames = g_titleFrames = 0;
    }
    if (g_skipping) {
        const uint16_t step = Ram16(kShowStep);
        g_titleFrames = step == kShowTitle ? g_titleFrames + 1 : 0;
        const bool title = g_titleFrames >= kTitleDrawn || (step > kShowTitle && step < kShowEnd) ||
                           (Ram8(kCredits) != 0 && step >= kShowStory);
        if (title || ++g_frames > kSkipMost) {
            g_skipping = false;
        }
    }
    Fast(g_skipping);
}

void RegisterTitle() {
    TheGame().features.push_back({"skip_intro", "Game", "Straight to the title",
                                  "Goes straight to the title when the game starts or resets.", 0});
}

} // namespace cps2recomp
