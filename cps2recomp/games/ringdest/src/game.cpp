// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ring of Destruction: Slammasters II: what the game's own sources add to the port (see PROGRESS.md): free play, straight
// to the title, the cheats, and where its music is for a custom soundtrack.
#include "game.h"
#include "lift.h"
#include "machine.h"
#include "ringdest.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace ringdest;

    constexpr uint32_t kBootFrames = 200; // (the settings are read by then)
    constexpr int kSkipMost = 4000;       // frames after which the skipping is given up (the title: about 1,480)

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
        if (g_title.skipping && (g_title.reached || Ram8(kPlayersIn) || Ram8(kCredits) || ++g_title.frames > kSkipMost)) {
            g_title.skipping = false;
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    void FreePlay(Machine &machine) {
        if (machine.frame < kBootFrames || machine.testSwitch) {
            return;
        }
        const uint8_t want = FeatureOn("free_play") || Ram8(kCoinMode) == kCoinModeFree ? 1 : 0;
        if (Ram8(kFreePlay) != want) {
            SetRam8(kFreePlay, want);
        }
    }

    // Damage (D0) is about to come off the health of the wrestler whose record this is
    bool Damage(M68K &c, uint32_t record) {
        if (!Ram8(kPlayersIn)) {
            return false; // (the attract show's fight is the board's own)
        }
        record &= 0xFFFFFF;
        uint32_t damage = c.d[0] & 0xFFFF;
        if (record == kPlayer1 && FeatureOn("no_damage")) {
            damage = 0;
        } else if (record == kPlayer2 && FeatureOn("no_damage_2")) {
            damage = 0;
        } else if (record == kPlayer2 && damage && FeatureOn("one_hit")) {
            damage = (Ram16(record + kHealth) + 1) & 0xFFFF; // (nothing left is not yet a knockout: below it is)
        }
        c.d[0] = (c.d[0] & 0xFFFF0000) | damage;
        return false;
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    g.features.push_back({"skip_intro", "Game", "Straight to the title",
                          "Goes straight to the title when the game starts or resets.",
                          0});
    g.features.push_back({"no_damage", "Cheats", "No damage", "Player 1's health does not go down."});
    g.features.push_back({"no_damage_2", "Cheats", "No damage, player 2", "Player 2's health does not go down (the opponent's, in a one-player game)."});
    g.features.push_back({"one_hit", "Cheats", "One-hit knockouts", "Player 2 (the opponent, in a one-player game) goes down with the first hit."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The round's clock stands still."});

    AddHook(kTitleBegins, "TitleBegins", [](M68K &) {
        g_title.reached = true;
        return false;
    });
    AddHook(kDamage1, "Damage1", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage2, "Damage2", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage3, "Damage3", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage4, "Damage4", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage5, "Damage5", [](M68K &c) { return Damage(c, c.a[6]); });
    AddHook(kDamage6, "Damage6", [](M68K &c) { return Damage(c, c.a[4]); });
    AddHook(kClockTicks, "ClockTicks", [](M68K &) {
        if (Ram8(kPlayersIn) && FeatureOn("infinite_time")) {
            SetRam8(kClockFrames, static_cast<uint8_t>(Ram8(kClockFrames) + 1)); // (given back before it is taken)
        }
        return false;
    });

    // The sound program (driver 1.05A) keeps a table of its songs as the Alpha games' does
    g.songTable = 0x9006;
    g.songCount = 0x400;

    g.beforeFrame = FreePlay;
    g.frame = TitleFrame;
    g.state = [](Archive &ar) {
        ar.Mark(0x52494E47); // RING
        ar.Pod(g_title);
    };
}

} // namespace cps2recomp
