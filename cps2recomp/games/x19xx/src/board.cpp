// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 19XX: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen, and a
// choice is what the test menu would have set. The game copies the settings record into the variables (x19xx.h) as it
// starts (0139A8, returning to 001526) and then works the ships, the bombs, the difficulty's tables and the extra
// ships' scores out of them once (0016A8, at 00152C): the choices are put in the variables between the two. The
// continue and the demo sound are read where they are used, so they are put in before every frame as well. The board's
// own go back in while the test switch is held, so that the test menu (which edits the variables and saves them) shows
// and saves the board's own; the start after it takes the choices again.
#include "x19xx.h"
#include "state.h"

#include <iterator>

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp
bool AttractModeOn();
bool ScoreModeOn();

namespace {
    using namespace x19xx;

    constexpr const char *kPage = "Board";
    struct Field {
        const char *name;
        uint32_t variable;
        const uint8_t *values; // (the value of each choice after "As the board is set")
        bool derived;          // (worked out once at the start: 0016A8)
    };
    constexpr uint8_t kDifficulty[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kShipStock[] = {0, 1, 2, 3}; // (2 to 5 ships)
    constexpr uint8_t kBombStock[] = {0, 1, 2, 3};
    constexpr uint8_t kExtend[] = {0, 1, 2, 3};
    constexpr uint8_t kContinue[] = {0, 1};   // (off, on)
    constexpr uint8_t kDemoSound[] = {0, 1};
    constexpr Field kFields[] = {
        {"board_difficulty", kSetDifficulty, kDifficulty, true}, {"board_ships", kSetShips, kShipStock, true},
        {"board_bombs", kSetBombs, kBombStock, true},           {"board_extend", kSetExtend, kExtend, true},
        {"board_continue", kSetContinue, kContinue, false},     {"board_demo_sound", kSetDemoSound, kDemoSound, false},
    };

    // The value each variable is to have now (-1: the board's own, left alone)
    int Wanted(const Field &field) {
        // (attract mode with its sound, a score mode with no continue)
        if (field.variable == kSetDemoSound && AttractModeOn()) {
            return 1;
        }
        if (field.variable == kSetContinue && ScoreModeOn()) {
            return 0;
        }
        const int choice = FeatureValue(field.name);
        if (choice <= 0) {
            return -1;
        }
        return field.values[choice - 1];
    }

    // The board's own values of what was chosen, to put back for its test menu. (Kept with the game's state: they say
    // what the variables in RAM hold, so a state loaded or run-ahead's frame taken back must bring them back with the
    // RAM.)
    uint8_t g_board[std::size(kFields)];
    bool g_chosen = false; // the choices are in the variables
    bool g_inTest = false;

    void PutChoices(bool derivedToo) {
        for (size_t n = 0; n < std::size(kFields); n++) {
            const Field &field = kFields[n];
            if (field.derived && !derivedToo) {
                continue;
            }
            const int value = Wanted(field);
            if (value < 0) {
                continue;
            }
            if (!g_chosen) {
                g_board[n] = Ram8(field.variable);
            }
            SetRam8(field.variable, static_cast<uint8_t>(value));
        }
    }

    // 001526: the board's settings have been copied to the variables, and the game is about to work with them
    bool SettingsRead(M68K &) {
        g_chosen = false;
        for (size_t n = 0; n < std::size(kFields); n++) {
            g_board[n] = Ram8(kFields[n].variable);
        }
        PutChoices(true);
        g_chosen = true;
        return false; // (and on with the game's own code)
    }
} // namespace

void BoardFrame(Machine &machine) {
    const bool test = machine.testSwitch;
    if (test && !g_inTest && g_chosen) {
        // (the board's own back in the variables for the test menu)
        for (size_t n = 0; n < std::size(kFields); n++) {
            SetRam8(kFields[n].variable, g_board[n]);
        }
        g_chosen = false;
    }
    if (!test) {
        if (!g_chosen && g_inTest) {
            // (the test menu has been left: the game starts again, and 001526 takes the choices)
        }
        // (the two the game reads where it uses them)
        for (size_t n = 0; n < std::size(kFields); n++) {
            const Field &field = kFields[n];
            if (!field.derived) {
                const int value = Wanted(field);
                if (value >= 0) {
                    SetRam8(field.variable, static_cast<uint8_t>(value));
                }
            }
        }
    }
    g_inTest = test;
}

void BoardState(Archive &ar) {
    ar.Mark(0x424F4152); // BOAR
    ar.Bytes(g_board, sizeof g_board);
    ar.Pod(g_chosen);
    ar.Pod(g_inTest);
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set unless "
                                     "chosen here. Taken when the game starts or is reset."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8. A new board: 4.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_ships", kPage, "Ships", "Ships for each credit (the test menu's number of players). A new board: 3.", 0,
                             {kAsSet, "2", "3", "4", "5"}});
    game.features.push_back({"board_bombs", kPage, "Bombs", "Bombs each ship starts with (the test menu's bomb stocks). A new board: 3.", 0,
                             {kAsSet, "0", "1", "2", "3"}});
    game.features.push_back({"board_extend", kPage, "Extra ships",
                             "The levels that give an extra ship (the test menu's extend). A new board: the first at level 10, the second at 25.",
                             0, {kAsSet, "None", "Level 15 only", "Levels 15 and 25", "Levels 10 and 25"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound.", 0, {kAsSet, "Off", "On"}});
    // (the collection's other games have rows of these names with other meanings)
    OwnFeatures({"board_difficulty", "board_ships", "board_bombs", "board_extend", "board_demo_sound"});
    AddHook(HookAt(kSettingsRead), "SettingsRead", SettingsRead);
}

} // namespace cps2recomp
