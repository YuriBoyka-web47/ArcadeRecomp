// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: the game's own features (free play, a stage to start at, the cheats), and what it has of the
// toolkit's (title.cpp, modes.cpp).
#include "beat.h"
#include "captcomm.h"
#include "game.h"
#include "lift.h"
#include "machine.h"
#include "online_players.h"
#include "state.h"

#include <algorithm>
#include <cstdint>

namespace cps2recomp {

bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterModes();
void TitleFrame(Machine &machine);
void RegisterTitle();
void RegisterMusic(Game &g);
void RegisterSelect();
void RegisterWide();
void ViewerGameBegins(M68K &c);
void WideFrame(Machine &machine);

namespace {
    using namespace captcomm;

    constexpr uint32_t kBootFrames = 120; // (the board's start, which works out the switches)
    constexpr int kStages = 9;

    // A game is set up (not a demonstration): begun at the stage chosen
    bool OnGameBegins(M68K &c) {
        if (Ram8(kRealGame) != 0 && beat::StageViewer()) {
            ViewerGameBegins(c);
            return false;
        }
        if (Ram8(kRealGame) == 0 || ChoicesLeftOut()) {
            return false;
        }
        const int stage = FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam8(kStage, static_cast<uint8_t>(stage));
            c.d[0] = static_cast<uint32_t>(stage);
        }
        return false;
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        WideFrame(machine);
        if (machine.testSwitch || ChoicesLeftOut()) {
            return;
        }
        if (FeatureOn("free_play")) {
            machine.dip[2] &= ~0x04;
        }
        // (the board works out its free play from the switch only as it starts: put in what the switch now says, so a
        // choice made later counts at once)
        if (machine.frame > kBootFrames) {
            SetRam8(kFreePlay, (machine.dip[2] & 0x04) ? 0 : 1);
        }
        if (Ram8(kRealGame) == 0 || Ram16(kStep) < 2) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t player = Player(n);
            if (Ram8(player + kInPlay) == 0 || Ram16(player + kState) != 2) {
                continue;
            }
            if (FeatureOn("infinite_health")) {
                SetRam16(player + kHealth, kFullHealth);
            }
            if (FeatureOn("infinite_lives")) {
                const uint8_t least = std::max<uint8_t>(Ram8(kFirstLives), 2);
                if (Ram8(player + kLives) < least) {
                    SetRam8(player + kLives, least);
                }
            }
        }
        if (FeatureOn("infinite_time")) {
            SetRam16(kClockFrames, 0x3C);
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        TitleFrame(machine);
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    OfferOnlinePlayers("Game", 4, " With three or four, the Board page's Cabinet is set for four.");
    RegisterTitle();
    g.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                          {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8", "Stage 9"}});
    RegisterSelect();
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});

    AddHook(kGameBegins, "OnGameBegins", OnGameBegins);
    RegisterModes();
    RegisterWide();
    RegisterMusic(g);

    g.beforeFrame = BeforeFrame;
    g.frame = Frame;
    g.state = [](Archive &ar) { ModesState(ar); };
    OwnFeatures({"start_stage"});
}

} // namespace cps2recomp
