// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1941: Counter Attack: what the game's own sources add to the port (see PROGRESS.md): free play, straight to the title,
// the cheats and the modes (modes.cpp).
#include "counter.h"
#include "shmup.h"
#include "state.h"

#include <algorithm>

namespace cps2recomp {

void RegisterMusic(Game &g);
void RegisterModes();
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);

namespace {
    using namespace counter;

    constexpr uint32_t kBootFrames = 120; // (the board's start, which works out the switches)

    // "Straight to the title": the board's start and its warning run unseen. (Kept with the state, as everything that
    // changes while the game runs: online play runs frames again from it.)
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
            // (the layer control is 0 in the board's memory test, 0x12 in its high byte in the warning, and something else from the title on)
            const uint16_t layers = Ram16(kLayerControl);
            const bool there = !shmup::Starting() && machine.frame > kBootFrames && layers != 0 && (layers >> 8) != 0x12;
            if (g_title.skipping && (there || ++g_title.frames > 3000)) {
                g_title.skipping = false;
            }
        }
        if (g_title.skipping != g_title.fast) {
            g_title.fast = g_title.skipping;
            SetFastForward(g_title.fast);
        }
    }

    // The cheats work in the board's own game and in training mode; the other modes leave them out (their scores are kept)
    bool CheatsWork() {
        return !ChoicesLeftOut() || shmup::Practice();
    }

    const char *const kInvincible[kPlayers2] = {"invincible", "invincible_2"};

    // A ship is out of harm: the cheat, or a mode running the game unseen
    bool Invincible(int n) {
        return (FeatureOn(kInvincible[n]) && CheatsWork()) || shmup::Protected();
    }

    // 00BD9C and 00CFB8: a ship was hit (its hit byte just cleared): with invincibility it goes on unhurt, past the loss
    // of vitality (the shot or the enemy is spent as the game had it)
    bool Ship1Hit(M68K &c) {
        if (Invincible(0)) {
            c.pc = kShip1Safe;
            return true;
        }
        return false;
    }
    bool Ship2Hit(M68K &c) {
        if (Invincible(1)) {
            c.pc = kShip2Safe;
            return true;
        }
        return false;
    }

    // 00C2EA and 00D874: a Mega Crush takes a bar of vitality: not with the free Mega Crush (it goes off all the same)
    bool Crush1Taken(M68K &c) {
        if (FeatureOn("free_mega_crush") && CheatsWork()) {
            c.pc = kCrush1Taken + 4;
            return true;
        }
        return false;
    }
    bool Crush2Taken(M68K &c) {
        if (FeatureOn("free_mega_crush") && CheatsWork()) {
            c.pc = kCrush2Taken + 4;
            return true;
        }
        return false;
    }

    // 008E8A: a game has just been set to begin (the first stage's place and mission, or the free play's stage select): the
    // stage wanted is put over them, its place and the mission that goes with it (the missions are not in the stages' order)
    bool StageSet(M68K &) {
        const int stage = shmup::WantedStage() >= 0 ? shmup::WantedStage() : ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (Ram8(kGameOn) != 0 && stage > 0 && stage < kStages) {
            SetRam8(kStagePlace, static_cast<uint8_t>(stage));
            SetRam8(kMission, kMissionOf[stage]);
        }
        return false;
    }

    void BeforeFrame(Machine &machine) {
        ModesBeforeFrame(machine);
        if (machine.testSwitch || ChoicesLeftOut()) {
            return;
        }
        // Free play: the board's own (the switch, which the board works out as it starts and Start then reads)
        if (FeatureOn("free_play")) {
            machine.dip[2] &= ~0x04;
        }
        // (the board works out its free play from the switch only as it starts: put in what the switch now says, so a
        // choice made later counts at once)
        if (machine.frame > kBootFrames) {
            SetRam8(kFreePlay, (machine.dip[2] & 0x04) ? 0 : 1);
        }
    }

    void Cheats() {
        if (Ram8(kGameOn) == 0) {
            return;
        }
        for (int n = 0; n < kPlayers2; n++) {
            if (FeatureOn("full_vitality") && Ram8(Vitality(n)) != 0x7F && Ram8(Vitality(n)) < Ram8(VitalityMost(n))) {
                SetRam8(Vitality(n), Ram8(VitalityMost(n)));
            }
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);
        if (CheatsWork()) {
            Cheats();
        }
        TitleFrame(machine);
    }

    void State(Archive &ar) {
        ModesState(ar);
        ar.Mark(0x31393431); // 1941
        ar.Pod(g_title);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    game.vertical = true; // (the monitor stood on end: the port shows the picture upright)
    RegisterMusic(game);
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the board's own free play).", kFeatureEnhanced});
    game.features.push_back({"skip_intro", "Game", "Straight to the title",
                             "Goes straight to the title when the game starts or resets.",
                             0});
    game.features.push_back({"full_vitality", "Cheats", "Full vitality", "A ship's vitality bars are always full."});
    game.features.push_back({"free_mega_crush", "Cheats", "Free Mega Crush", "A Mega Crush costs no vitality."});
    game.features.push_back({"invincible", "Cheats", "Invincibility", "Player 1's plane is never hit."});
    game.features.push_back({"invincible_2", "Cheats", "Invincibility, player 2", "Player 2's plane is never hit."});
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Sea Base", "Fortified Zone", "The Atlantic", "The City", "Air Battle", "The Final Battle"}});
    RegisterModes(); // (after the cheats: the hit boxes come after them on the Cheats page)
    AddHook(HookAt(kStageSet), "StageSet", StageSet);
    AddHook(HookAt(kShip1Hit), "Ship1Hit", Ship1Hit);
    AddHook(HookAt(kShip2Hit), "Ship2Hit", Ship2Hit);
    AddHook(HookAt(kCrush1Taken), "Crush1Taken", Crush1Taken);
    AddHook(HookAt(kCrush2Taken), "Crush2Taken", Crush2Taken);
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = State;
}

} // namespace cps2recomp
