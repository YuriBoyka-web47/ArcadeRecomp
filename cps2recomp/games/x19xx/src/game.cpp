// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 19XX: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, the cheats,
// start at stage, and the modes (modes.cpp).
#include "shmup.h"
#include "state.h"
#include "x19xx.h"

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
bool PlayingNow();
bool DemoNow();

namespace {
    using namespace x19xx;

    // "Straight to the title": the board's start, its warning, the rankings and the logos run unseen, until the show
    // begins (or a game). (Kept with the state, as everything that changes while the game runs: online play runs frames
    // again from it.)
    struct Title {
        bool skipping = false, fast = false;
        int32_t frames = 0;
    } g_title;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_title.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_title.skipping) {
                g_title.skipping = FeatureOn("skip_intro");
                g_title.frames = 0;
            }
            // (the board's start is over when the music asked for is no longer the first's, 0D)
            const bool there = Ram8(kMusic) != 0 && Ram8(kMusic) != kMusicBoot;
            if (g_title.skipping && (there || ++g_title.frames > 6000)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // Free play is the board's own: the coin mode (kCoinMode) says it, and the game's flag follows it as the settings
    // routine has it. Where the menu's Free play is the board's (game.cfg's board_free_play: the settings memory holds
    // the coin mode, and the test menu shows it), the coin mode variable follows the menu's choice outside the test menu,
    // which copies it as it opens and saves what it is left with; off, the flag is cleared as well, as the board's
    // start would not have set it.
    void FreePlay(bool test) {
        const bool on = FeatureOn("free_play") && !ChoicesLeftOut();
        if (BoardKeepsFreePlay() && !test) {
            if (FeatureOn("free_play")) {
                SetRam8(kCoinMode, kCoinModeFreePlay);
            } else if (Ram8(kCoinMode) == kCoinModeFreePlay) {
                SetRam8(kCoinMode, 0);
            }
        }
        if (on) {
            SetRam8(kFreePlay, 1);
            return;
        }
        const uint8_t own = !BoardKeepsFreePlay() && Ram8(kCoinMode) == kCoinModeFreePlay ? 1 : 0;
        if ((Ram8(kFreePlay) != 0) != (own != 0)) {
            SetRam8(kFreePlay, own);
        }
    }

    // The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
    bool CheatsWork() {
        return !ChoicesLeftOut() || shmup::Practice();
    }

    bool PlayerIn(int n) {
        return (Ram8(kPlayersIn) >> n) & 1;
    }

    const char *const kInvincible[kPlayers] = {"invincible", "invincible_2"};

    // A ship is out of harm: the cheat, or a mode running the game unseen
    bool Invincible(int n) {
        return (FeatureOn(kInvincible[n]) && CheatsWork()) || shmup::Protected();
    }

    // 007B82: a ship (A6) is about to be blown up if what hit it set its hit word: with invincibility it goes on as if
    // missed (what hit it is spent as the game had it)
    bool ShipHit(M68K &c) {
        for (int n = 0; n < kPlayers; n++) {
            if (c.a[6] == Player(n) && Invincible(n)) {
                SetRam16(Player(n) + kHit, 0);
                break;
            }
        }
        return false;
    }

    // 007FC4: a bomb is taken: not with infinite bombs (the bomb goes off all the same)
    bool BombTaken(M68K &c) {
        if (FeatureOn("infinite_bombs") && CheatsWork()) {
            c.pc = kBombTaken + 4;
            return true;
        }
        return false;
    }

    // 082DC0: a game's start has set the stage from the board's table (0, the first); the stage chosen goes in instead
    bool GameBegins(M68K &) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam8(kStage, static_cast<uint8_t>(stage));
        }
        return false;
    }

    void Cheats() {
        if (!PlayingNow()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t ships = Player(n) + kShips;
            if (FeatureOn("infinite_ships") && PlayerIn(n) && Ram8(ships) < 2) {
                SetRam8(ships, 2);
            }
        }
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        FreePlay(machine.testSwitch);
        if (CheatsWork()) {
            Cheats(); // (free play and the cheats are not the board's own game)
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x31393858); // 19X
        ar.Pod(g_title);
        BoardState(ar);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    game.vertical = true; // (the monitor stood on end: the port shows the picture upright)
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "When the game starts, and when it is reset, goes straight to the show: the board's start, its warning, "
                             "the rankings and the logos are run unseen.",
                             0});
    game.features.push_back({"infinite_ships", "Cheats", "Infinite ships", "A player who loses a ship always has another."});
    game.features.push_back({"infinite_bombs", "Cheats", "Infinite bombs", "A bomb goes off without being used up."});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Player 1 is never hit."});
    game.features.push_back({"invincible_2", "Cheats", "Invincibility, player 2", "Player 2 is never hit."});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(HookAt(kGameBegun), "GameBegins", GameBegins);
    AddHook(HookAt(kShipHit), "ShipHit", ShipHit);
    AddHook(HookAt(kBombTaken), "BombTaken", BombTaken);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
