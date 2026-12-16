// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1944: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a
// choice is what the test menu would have set. The game plays by the variables the settings record is copied into
// (loopmaster.h), reading each where it uses them: a choice is put in them before every frame, and the board's own as the
// test menu opens, so that the test menu (which copies them as it opens) shows and saves the board's own. Invincibility
// is one of them: the cheat and the modes that run the game unseen set it too.
#include "loopmaster.h"
#include "state.h"

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp
bool AttractModeOn();
bool ScoreModeOn();
bool InvincibleForced();

namespace {
    using namespace loopmaster;

    constexpr const char *kPage = "Board";
    struct Field {
        const char *name;
        uint32_t variable;
        uint32_t record;          // (its byte in the settings record)
        const uint8_t *values;    // (the value of each choice after "As the board is set")
    };
    constexpr uint8_t kDifficulty[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kVitality[] = {0, 1, 2, 3};
    constexpr uint8_t kBombStock[] = {0, 1, 2, 3, 4};    // (1 to 5 bombs)
    constexpr uint8_t kEndless[] = {0, 1};
    constexpr uint8_t kStageSelect[] = {0, 1};
    constexpr uint8_t kInvincible[] = {0, 1};
    constexpr uint8_t kContinue[] = {1, 0};              // (off, on)
    constexpr uint8_t kDemoSound[] = {0, 1};
    constexpr Field kFields[] = {
        {"board_difficulty", kSetDifficulty, 0x10, kDifficulty}, {"board_vitality", kSetVitality, 0x11, kVitality},
        {"board_bombs", kSetBombs, 0x12, kBombStock},           {"board_endless", kSetEndless, 0x13, kEndless},
        {"board_stage_select", kSetStageSelect, 0x14, kStageSelect}, {"board_invincible", kSetInvincible, 0x15, kInvincible},
        {"board_continue", kSetContinue, 0x01, kContinue},      {"board_demo_sound", kSetDemoSound, 0x03, kDemoSound},
    };

    // The value each variable is to have now (-1: the board's own, left alone)
    int Wanted(const Field &field) {
        // (attract mode with its sound, a score mode with no continue)
        if (field.variable == kSetDemoSound && AttractModeOn()) {
            return 1;
        }
        if (field.variable == kSetContinue && ScoreModeOn()) {
            return 1;
        }
        const int choice = FeatureValue(field.name);
        if (choice <= 0) {
            return -1;
        }
        return field.values[choice - 1];
    }

    // The test menu takes its copies of the variables as it opens: as the switch is seen, the board's own go back in them
    // once, and the menu is left alone until it is left (the board then starts again, and its start clears the flag the
    // menu sets). (Kept with the state.)
    struct Memory {
        bool inTest = false, forced = false;
    } g_mem;
} // namespace

void BoardFrame(Machine &machine) {
    const bool test = machine.testSwitch || Ram8(kTestMenu) != 0;
    for (const Field &field : kFields) {
        const bool invincible = field.variable == kSetInvincible;
        const bool forcing = invincible && InvincibleForced();
        int value = forcing ? 1 : Wanted(field);
        if (invincible && !test) {
            // (a cheat or a mode that held it on lets go: the board's own goes back)
            if (value < 0 && g_mem.forced) {
                value = Ram8(kSettings + field.record);
            }
            g_mem.forced = forcing;
        }
        if (value < 0) {
            continue;
        }
        if (test) {
            if (!g_mem.inTest) {
                SetRam8(field.variable, Ram8(kSettings + field.record));
            }
            continue;
        }
        SetRam8(field.variable, static_cast<uint8_t>(value));
    }
    g_mem.inTest = test;
}

void BoardState(Archive &ar) {
    ar.Pod(g_mem);
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set unless "
                                     "chosen here."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8 (the test menu's enemy level). A new board: 4.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_vitality", kPage, "Player vitality",
                             "How much the plane can take (the test menu's player vitality, high to low). A new board: 2.", 0,
                             {kAsSet, "1, high", "2", "3", "4, low"}});
    game.features.push_back({"board_bombs", kPage, "Bombs", "Bombs each credit starts with (the test menu's bomber stock). A new board: 3.", 0,
                             {kAsSet, "1", "2", "3", "4", "5"}});
    game.features.push_back({"board_endless", kPage, "Endless play", "Whether the game is one round of the sixteen stages or goes on round after round "
                                                                      "(the test menu's endless play). A new board: one round.",
                             0, {kAsSet, "1 round", "Endless"}});
    game.features.push_back({"board_stage_select", kPage, "Stage select", "Whether a new game begins at the stage selection menu: stage 1, 6 or 11 "
                                                                           "(the test menu's stage select). A new board: off.",
                             0, {kAsSet, "Off", "On"}});
    game.features.push_back({"board_invincible", kPage, "Invincible", "Whether the plane is never hit (the test menu's invincible). A new board: off.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound.", 0, {kAsSet, "Off", "On"}});
    // (the collection's other games have rows of these names with other meanings)
    OwnFeatures({"board_difficulty", "board_bombs", "board_demo_sound"});
}

} // namespace cps2recomp
