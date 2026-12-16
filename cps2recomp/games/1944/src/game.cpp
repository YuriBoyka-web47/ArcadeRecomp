// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1944: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title, the cheats,
// start at stage, and the modes (modes.cpp).
#include "loopmaster.h"
#include "shmup.h"
#include "state.h"

namespace cps2recomp {

void RegisterBoard(); // board.cpp
void BoardFrame(Machine &machine);
void BoardState(Archive &ar);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
bool CheatsWork();
bool InGame();
bool PlayerIn(int n);
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace loopmaster;

    // Everything that changes while the game runs is kept with the state (online play runs frames again from it)
    struct Memory {
        bool skipping = false, fast = false, wasTest = false;
        int32_t frames = 0;
    } g_mem;

    // "Straight to the title": the board's start, its warning, the logos and the story run unseen, until the title or a game.
    // The show's step (byte, 92215B): 00 the start, 08 the warning and logos, 10 the story and then the title (from frame 855
    // of a cold start to 2552: the title is the last of it, its logo building up from about 1450 frames in), 18 the
    // demonstrations; with a credit in the game goes to step 38 at once, the title with Press Start.
    constexpr int32_t kTitleAfter = 1450;

    void TitleFrame(Machine &machine) {
        // (a mode of the menu started: its start is its own, and so is running unseen)
        if (ChoicesLeftOut()) {
            g_mem.skipping = false;
        } else {
            if (machine.frame <= 1 && !g_mem.skipping) {
                g_mem.skipping = FeatureOn("skip_intro");
                g_mem.frames = 0;
            }
            const uint8_t step = Ram8(kStep);
            if (step == kStepShow) {
                g_mem.frames++;
            }
            if (g_mem.skipping && (step == kStepTitle || g_mem.frames > kTitleAfter || step > kStepTitle || InGame())) {
                g_mem.skipping = false;
            }
        }
        if (g_mem.skipping != g_mem.fast) {
            g_mem.fast = g_mem.skipping;
            SetFastForward(g_mem.fast);
        }
    }

    // Free play is the game's own: the coin mode 0x12, which it tests each frame (loopmaster.h). It is put in the variable
    // while the game runs; the test menu copies the variable as it opens (and saves what it is left with), so the board's
    // own goes back as the menu is seen, and the choice is made again when it is left. Where the menu's Free play is the
    // board's (game.cfg's board_free_play: the settings memory holds the coin mode), the test menu shows the menu's choice
    // instead, and off puts the board's default back (the record's copy in RAM is the one the board started with).
    void FreePlay(Machine &machine) {
        const bool test = machine.testSwitch || Ram8(kTestMenu) != 0;
        uint8_t own = Ram8(kSettings);
        if (BoardKeepsFreePlay() && own == kCoinModeFreePlay) {
            own = 0;
        }
        if (test) {
            if (!g_mem.wasTest) {
                const uint8_t shown = BoardKeepsFreePlay() && FeatureOn("free_play") ? kCoinModeFreePlay : own;
                if (Ram8(kCoinMode) != shown) {
                    SetRam8(kCoinMode, shown);
                }
            }
        } else if (FeatureOn("free_play") && !ChoicesLeftOut()) {
            SetRam8(kCoinMode, kCoinModeFreePlay);
        } else if (Ram8(kCoinMode) == kCoinModeFreePlay && own != kCoinModeFreePlay) {
            SetRam8(kCoinMode, own);
        }
        g_mem.wasTest = test;
    }

    // 00481C: a game begins (the stage it starts at is about to be read from the stage word, 0 unless the board's stage
    // select left one there): a later stage is put in
    bool GameBegins(M68K &) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages) {
            SetRam16(kStage, static_cast<uint16_t>(stage));
        }
        return false;
    }

    void Cheats() {
        if (!InGame()) {
            return;
        }
        for (int n = 0; n < kPlayers; n++) {
            if (FeatureOn("infinite_bombs") && PlayerIn(n)) {
                const uint16_t stock = static_cast<uint16_t>(Ram8(kSetBombs) + 1);
                if (Ram16(Player(n) + kPlayerBombs) < stock) {
                    SetRam16(Player(n) + kPlayerBombs, stock);
                }
            }
        }
    }

    void Frame(Machine &machine) {
        BoardFrame(machine);
        ModesFrame(machine);
        FreePlay(machine);
        if (CheatsWork()) {
            Cheats(); // (free play and the cheats are not the board's own game)
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x31393434); // 1944
        ar.Pod(g_mem);
        BoardState(ar);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"infinite_bombs", "Cheats", "Infinite bombs", "A plane that uses a bomb always has them back."});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "The planes are never hit."});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8", "Stage 9", "Stage 10",
                              "Stage 11", "Stage 12", "Stage 13", "Stage 14", "Stage 15", "Stage 16"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(HookAt(kGameBegins), "GameBegins", GameBegins);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
