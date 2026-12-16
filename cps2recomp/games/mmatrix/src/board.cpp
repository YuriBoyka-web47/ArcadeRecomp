// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TimeLincoln. Part of cps2recomp.
//
// Mars Matrix: the board's settings (the Board page), as in the other games: each "As the board is set" unless chosen,
// and a choice is what the test menu would have set. The game reads the difficulty and the ships from copies of the
// settings record made as the board starts (mmatrix.h): a choice is put in them before every frame. The test menu shows
// and edits the record itself, which the choices never touch, so it shows and saves the board's own. The continue is read
// from the record where a game is lost: the choice is answered there (162772).
#include "mmatrix.h"
#include "state.h"

namespace cps2recomp {

bool ChoicesLeftOut(); // modes.cpp
bool ScoreModeOn();

namespace {
    using namespace mmatrix;

    constexpr const char *kPage = "Board";

    // 162772: the continue just read (D0, 0 off): the choice's, or none in a score mode
    bool ContinueRead(M68K &c) {
        const int choice = ScoreModeOn() ? 1 : FeatureValue("board_continue");
        if (choice > 0) {
            c.d[0] = (c.d[0] & 0xFFFF0000u) | (choice == 1 ? 0u : 1u);
        }
        return false;
    }
} // namespace

void BoardFrame(Machine &) {
    const int difficulty = FeatureValue("board_difficulty"), ships = FeatureValue("board_ships");
    if (difficulty > 0) {
        SetRam8(kSetDifficulty, static_cast<uint8_t>(difficulty - 1));
    }
    if (ships > 0) {
        SetRam8(kSetShips, static_cast<uint8_t>(ships)); // (the first choice, "1", is a ship)
    }
}

void BoardState(Archive &) {}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is set unless "
                                     "chosen here."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is, 1 to 8. A new board: 3.", 0,
                             {kAsSet, "1, easiest", "2", "3", "4", "5", "6", "7", "8, hardest"}});
    game.features.push_back({"board_ships", kPage, "Ships", "Ships for each credit (the test menu's number of ships). A new board: 3.", 0,
                             {kAsSet, "1", "2", "3", "4", "5", "6"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
    AddHook(HookAt(kContinueRead), "ContinueRead", ContinueRead);
    // (the collection's other games have rows of these names with other meanings)
    OwnFeatures({"board_difficulty", "board_ships"});
}

} // namespace cps2recomp
