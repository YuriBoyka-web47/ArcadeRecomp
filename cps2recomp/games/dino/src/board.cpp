// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Cadillacs and Dinosaurs: the board's settings (the Board page), as in the other games: each "As the board is set"
// unless chosen, and a choice is what the test menu would have set. The game reads its settings from three bytes laid
// out as the older CPS-1 boards' DIP switches (dino.h, kSwitches); the choices are put into them, on the board's own
// (kBoardSwitches), before every frame but while the test menu is shown, which shows and saves the board's own.
#include <algorithm>
#include <vector>

#include "beat.h"
#include "dino.h"

namespace cps2recomp {

namespace {
    using namespace dino;

    constexpr const char *kPage = "Board";
    struct Field {
        const char *name;
        int byte;  // 0-2: A, B, C
        int shift;
        uint8_t mask;
    };
    constexpr Field kFields[] = {
        {"board_difficulty", 1, 0, 0x07},  {"board_difficulty_2", 1, 3, 0x03}, {"board_extend", 1, 5, 0x03},
        {"board_lives", 2, 0, 0x03},       {"board_demo_sound", 2, 5, 0x01},   {"board_continue", 2, 6, 0x01},
    };
} // namespace

bool ChoicesLeftOut(); // modes.cpp
void SetFourPlayers(bool four); // four.cpp

// How many people an online match is for (the Board page's Online players, the host's for every machine): two, three,
// or, where the fourth player is offered, four. Each machine's people play the board's players in the order they came.
static int OnlinePlayers() {
    return std::clamp(FeatureValue("online_players") + 2, 2, family::kFour ? 4 : 3);
}

void BoardFrame(Machine &machine) {
    if (machine.testSwitch) {
        return;
    }
    uint8_t switches[3] = {Ram8(kBoardSwitches), Ram8(kBoardSwitches + 1), Ram8(kBoardSwitches + 2)};
    bool chosen = false;
    // (attract mode with its sound, and score attack with no continue: beat/beat.h)
    if (beat::AttractMode()) {
        switches[2] |= 1 << 5;
        chosen = true;
    } else if (beat::ScoreAttack()) {
        switches[2] &= static_cast<uint8_t>(~(1 << 6));
        chosen = true;
    }
    for (const Field &field : kFields) {
        const int choice = FeatureValue(field.name);
        if (choice > 0) {
            uint8_t &b = switches[field.byte];
            b = static_cast<uint8_t>((b & ~(field.mask << field.shift)) | (((choice - 1) & field.mask) << field.shift));
            chosen = true;
        }
    }
    // How many play, and whether on one coin chute: switches A, bit 3 one chute, bit 4 two players (on one chute: their
    // panels laid out for two). Four is the port's own (four.cpp): three's switches, and a fourth.
    int players = ChoicesLeftOut() ? 0 : FeatureValue("board_player_mode");
    // (Online players of three or four: the board is set for as many, so that everyone who joins has a player. Two on
    // the board becomes three, a chute each, a new board's own; four keeps the chutes chosen)
    if (!ChoicesLeftOut()) {
        const int online = OnlinePlayers();
        if (online >= 4 && players < 4) {
            players = players == 3 ? 4 : 5;
        } else if (online == 3 && players < 2) {
            players = 2;
        }
    }
    SetFourPlayers(family::kFour && players >= 4);
    if (players > 0) {
        static constexpr uint8_t kPlayersSwitches[] = {0, 0x18, 0x00, 0x08, 0x08, 0x00}; // (by choice)
        switches[0] = static_cast<uint8_t>((switches[0] & ~0x18) | kPlayersSwitches[players]);
        chosen = true;
    }
    if (chosen) {
        for (int n = 0; n < 3; n++) {
            SetRam8(kSwitches + static_cast<uint32_t>(n), switches[n]);
        }
    }
}

void RegisterBoard() {
    Game &game = TheGame();
    game.pages.push_back({kPage, "", "The board's own settings, as its test menu has them (System Configuration): each as the board is set "
                                     "unless chosen here."});
    constexpr const char *kAsSet = "As the board is set";
    std::vector<const char *> players = {kAsSet, "Two, one chute", "Three, a chute each", "Three, one chute"};
    if (family::kFour) {
        players.insert(players.end(), {"Four, one chute", "Four, a chute each"}); // (as AvsP's)
    }
    game.features.push_back({"board_player_mode", kPage, "Players",
                             family::kFour ? "How many can play at once, and whether they share one coin chute or have one each. A new "
                                             "board: three, a chute each. Four is the port's own: the game was made for three."
                                           : "How many can play at once, and whether they share one coin chute or have one each. A new "
                                             "board: three, a chute each.",
                             0, players});
    std::vector<const char *> online = {"Two", "Three"};
    if (family::kFour) {
        online.push_back("Four");
    }
    game.features.push_back({"online_players", kPage, "Online players",
                             "How many people an online match you host is for, one at each machine (or two at one, with the "
                             "Online page's People at this machine). The match begins when all of them have joined. With three "
                             "or four, Players above is set for as many.",
                             kFeatureMatch, online});
    game.matchPlayers = OnlinePlayers;
    game.features.push_back({"board_difficulty", kPage, "Difficulty", "How hard the game is. A new board: level 3, normal.", 0,
                             {kAsSet, "Level 0, extra easy", "Level 1, very easy", "Level 2, easy", "Level 3, normal", "Level 4, hard",
                              "Level 5, very hard", "Level 6, extra hard", "Level 7, hardest"}});
    game.features.push_back({"board_difficulty_2", kPage, "Difficulty 2", "The test menu's second difficulty. A new board: level 1, normal.", 0,
                             {kAsSet, "Level 0, easy", "Level 1, normal", "Level 2, hard", "Level 3, very hard"}});
    game.features.push_back({"board_extend", kPage, "Extend", "The scores that give a life. A new board: 500,000, then every 1,000,000.", 0,
                             {kAsSet, "None", "300,000, then every 700,000", "500,000, then every 1,000,000", "Only at 1,000,000"}});
    game.features.push_back({"board_lives", kPage, "Lives", "Lives for each credit (the test menu's number of players). A new board: 2.", 0,
                             {kAsSet, "1", "2", "3", "4"}});
    game.features.push_back({"board_continue", kPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kPage, "Demo sound", "Whether the attract mode plays sound.", 0, {kAsSet, "Off", "On"}});
}

} // namespace cps2recomp
