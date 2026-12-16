// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Saturday Night Slam Masters: what the game's own sources add to the port (see PROGRESS.md): free play, straight to
// the title, and the cheats.
#include "game.h"
#include "lift.h"
#include "machine.h"
#include "online_players.h"
#include "slammast.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace slammast;

    constexpr uint32_t kBootFrames = 200; // (the settings are worked out by frame 130)
    constexpr int kSkipMost = 3000;       // frames after which the skipping is given up (the title: about 740)

    // "Straight to the title" (kept with the state, as everything that changes while the game runs: online play runs
    // frames again from it)
    struct Title {
        bool skipping = false, fast = false, reached = false;
        int32_t frames = 0;
    } g_title;

    void TitleFrame(Machine &machine) {
        if (machine.frame <= 1 && !g_title.skipping) {
            g_title.skipping = FeatureOn("skip_intro");
            g_title.reached = false;
            g_title.frames = 0;
        }
        if (g_title.skipping && (g_title.reached || Ram8(kPlayersIn) || Ram16(kStep) || ++g_title.frames > kSkipMost)) {
            g_title.skipping = false;
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    void FreePlay(const Machine &machine) {
        if (machine.frame < kBootFrames || machine.testSwitch) {
            return;
        }
        // (the board's own: its settings' third byte says free play, as the test menu's coin choice FREE PLAY leaves it, and
        // the board's start works kFreePlay out from that. Where the menu's Free play is that setting (game.cfg's
        // board_free_play) it is the menu's alone: the byte in memory may still say free play from before the menu's choice,
        // until the board is reset)
        const uint8_t own = BoardKeepsFreePlay() ? 0 : (Ram8(kSettingsC) >> 2) & 1;
        const uint8_t want = FeatureOn("free_play") ? 1 : own;
        if (Ram8(kFreePlay) != want) {
            SetRam8(kFreePlay, want);
        }
    }

    void SetLow16(uint32_t &reg, uint32_t value) {
        reg = (reg & 0xFFFF0000) | (value & 0xFFFF);
    }

    // Damage is about to come off a wrestler's health: D0, and his record
    bool Damage(M68K &c, uint32_t record) {
        if (Ram16(kStep) != kStepMatch) {
            return false; // (the attract show's match is the board's own)
        }
        for (int n = 0; n < kWrestlers; n++) {
            if ((record & 0xFFFFFF) != Wrestler(n)) {
                continue;
            }
            const bool played = (Ram8(kPlayersIn) >> (n + 1)) & 1;
            if (played && FeatureOn("infinite_health")) {
                SetLow16(c.d[0], 0);
            } else if (!played && FeatureOn("one_hit")) {
                SetLow16(c.d[0], Ram16(Wrestler(n) + kHealth));
            }
        }
        return false;
    }

    void BeforeFrame(Machine &machine) {
        FreePlay(machine);
        if (FeatureOn("infinite_time") && Ram16(kStep) == kStepMatch) {
            SetRam8(kClockFrames, kSecond); // (the second never ends, so the clock stands still)
        }
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    OfferOnlinePlayers("Game", 4);
    g.features.push_back({"skip_intro", "Game", "Straight to the title",
                          "Goes straight to the title when the game starts or resets.",
                          0});
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"one_hit", "Cheats", "Worn out in one hit",
                          "One hit takes all the health of a wrestler the computer plays: he can be pinned at once."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The match's clock stands still."});

    AddHook(kTitleBegins, "TitleBegins", [](M68K &) {
        g_title.reached = true;
        return false;
    });
    AddHook(kDamage1, "Damage1", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage2, "Damage2", [](M68K &c) { return Damage(c, c.a[0]); });
    AddHook(kDamage3, "Damage3", [](M68K &c) { return Damage(c, c.a[6]); });

    g.beforeFrame = BeforeFrame;
    g.frame = TitleFrame;
    g.state = [](Archive &ar) {
        ar.Mark(0x534C414D); // SLAM
        ar.Pod(g_title);
    };
}

} // namespace cps2recomp
