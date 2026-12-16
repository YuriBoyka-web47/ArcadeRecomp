// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Alien vs. Predator: what the game's own sources add to the port (see PROGRESS.md): free play, the board's
// settings, cheats, and where a game starts.
#include "avsp.h"
#include "online_players.h"
#include "state.h"
#include "settings.h"

#include <iterator>

namespace cps2recomp {

void RegisterTitle(); // title.cpp
void TitleFrame(Machine &machine);
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
int ViewerScene(); // viewer.cpp
int ViewerCharacter();
void ViewerFrame(Machine &machine);
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterFour(); // four.cpp
bool FourPlayers();
void FourVideo(Machine &machine);
void SetFourPlayers(bool four);
void FourState(Archive &ar); // four.cpp
bool FeaturesPure();

// Whether settings.ini's preset was Pure when the game started (no file: Pure): the board exactly. Read once, as the board
// starts: a switch changed in the menu later makes the file's preset "custom".
bool FeaturesPure() {
    static int pure = -1;
    if (pure < 0) {
        recomp::Ini settings(SettingsPath());
        if (!SettingsPath().empty()) {
            settings.load();
        }
        pure = recomp::Preset(settings) == "pure" ? 1 : 0;
    }
    return pure == 1;
}

namespace {
    using namespace avsp;

    // --- The board's settings (the Board page), as in the other games: each "As the board is set" unless chosen,
    // and a choice is what the test menu would have set. They go into the variables 003C5E fills, when it has
    // filled them; the board's settings memory is not changed, nor what the test menu shows and saves.
    constexpr const char *kBoardPage = "Board";
    struct Setting {
        const char *name;
        uint32_t variable;
        const uint8_t *values; // the variable's value for each choice after "As the board is set"
    };
    // Three on one chute, three with a chute each, two; four on one chute, four with a chute each: the board's own
    // modes 0-2, and four.cpp's (its test menu shows them too): 3 four with a chute each, 4 four on one
    constexpr uint8_t kPlayerModes[] = {1, 0, 2, 4, 3};
    constexpr uint8_t kFourChutes = 3, kFourOneChute = 4;
    constexpr uint8_t kDifficulties[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kExtends[] = {0, 1, 2, 3, 4, 5, 6, 7};
    constexpr uint8_t kLiveses[] = {4, 5, 6, 7, 0, 1, 2, 3};
    constexpr uint8_t kOffOn[] = {0, 1};
    constexpr Setting kSettings[] = {
        {"board_player_mode", kSetPlayerMode, kPlayerModes}, {"board_difficulty", kSetDifficulty, kDifficulties},
        {"board_extend", kSetExtend, kExtends},              {"board_lives", kSetLives, kLiveses},
        {"board_continue", kSetContinue, kOffOn},            {"board_demo_sound", kSetDemoSound, kOffOn},
    };
    uint8_t g_board[std::size(kSettings)], g_boardThree[2]; // (the board's own, to put back for its test menu)
    bool g_chosen = false;

    // The Players choice, with an online match of three or four set for as many, so that everyone who joins has a player
    // (one chute kept if chosen; else a chute each)
    int PlayersChoice() {
        const int choice = FeatureValue("board_player_mode");
        const int online = OnlinePlayers();
        if (online >= 4 && choice < 4) {
            return choice == 1 ? 4 : 5;
        }
        return online == 3 && (choice == 0 || choice == 3) ? 2 : choice;
    }
    void PutChoices() {
        g_chosen = false;
        for (size_t n = 0; n < std::size(kSettings); n++) {
            g_board[n] = Ram8(kSettings[n].variable);
        }
        g_boardThree[0] = Ram8(kOneChute);
        g_boardThree[1] = Ram8(kTwoPlayers);
        for (const Setting &setting : kSettings) {
            const int choice = setting.variable == kSetPlayerMode ? PlayersChoice() : FeatureValue(setting.name);
            if (choice > 0) {
                SetRam8(setting.variable, setting.values[choice - 1]);
                g_chosen = true;
            }
        }
        // (as 003C5E works them out from the player mode, 003D3C-003D5A: the factory's 2 is two players on one chute;
        // and four.cpp's 3 and 4, which 003C5E would take for two)
        // (a four kept in the settings memory by the test menu (Enhanced's) is the board's two in Pure, which has only
        // three modes; one the Board page chooses is four in either)
        const uint8_t mode = Ram8(kSetPlayerMode);
        const bool four = (mode == kFourChutes || mode == kFourOneChute) && (PlayersChoice() > 0 || !FeaturesPure());
        SetFourPlayers(four);
        if (mode > 2 && !four) { // (Pure with a four kept: the board's own, which 003C5E has made of it)
            return;
        }
        SetRam8(kOneChute, mode == 1 || mode == 2 || mode == kFourOneChute ? 1 : 0);
        SetRam8(kTwoPlayers, mode == 2 ? 1 : 0);
    }
    bool SettingsRead(M68K &) {
        PutChoices();
        return false;
    }

    void RegisterBoard() {
        Game &game = TheGame();
        game.pages.push_back({kBoardPage, "", "The board's own settings, as its test menu has them (Configuration): each as the board is "
                                              "set unless chosen here. Taken when the game starts or is reset."});
        constexpr const char *kAsSet = "As the board is set";
        // (Enhanced chooses the first after "As the board is set": three players, so that a third can join)
        game.features.push_back({"board_player_mode", kBoardPage, "Players",
                                 "How many can play at once, and whether they share one coin chute or have one each. A new board is "
                                 "set for two; Enhanced lets a third join. Four is the port's own: the game was made for three (the "
                                 "board's test menu has the four too).",
                                 kFeatureEnhanced,
                                 {kAsSet, "Three, one chute", "Three, a chute each", "Two", "Four, one chute", "Four, a chute each"}});
        OfferOnlinePlayers(kBoardPage, 4, " With three or four, Players above is set for as many.");
        game.features.push_back({"board_difficulty", kBoardPage, "Difficulty", "How hard the game is: 1 (easy) to 8 (hard). A new board: 4.", 0,
                                 {kAsSet, "1 (easy)", "2", "3", "4", "5", "6", "7", "8 (hard)"}});
        game.features.push_back({"board_extend", kBoardPage, "Extend", "The scores that give a life. A new board: only at 100,000.", 0,
                                 {kAsSet, "None", "Only at 100,000", "Only at 400,000", "Only at 1,000,000", "100,000, then every 400,000",
                                  "400,000, then every 500,000", "800,000, then every 600,000", "1,200,000, then every 1,000,000"}});
        game.features.push_back({"board_lives", kBoardPage, "Lives", "Lives at the start and after a continue. A new board: 1 and 2.", 0,
                                 {kAsSet, "1, continue 2", "2, continue 3", "3, continue 4", "5, continue 6", "1, continue 1", "2, continue 2",
                                  "3, continue 3", "5, continue 5"}});
        game.features.push_back({"board_continue", kBoardPage, "Continue", "Whether a game over can be continued.", 0, {kAsSet, "Off", "On"}});
        game.features.push_back({"board_demo_sound", kBoardPage, "Demo sound", "Whether the attract mode plays sound.", 0, {kAsSet, "Off", "On"}});
        AddHook(0x000D20, "SettingsRead", SettingsRead); // (the board's start)
        AddHook(0x0B3C6A, "SettingsReadAgain", SettingsRead); // (the test menu left)
    }

    // --- Where a game starts: 0082DC has put the players who joined in, and set the scene after round 1's story
    // (008352: its rts)
    bool GameBegins(M68K &) {
        if (ViewerScene() >= 0) {
            SetRam16(kScene, static_cast<uint16_t>(ViewerScene() * 2));
            if (ViewerCharacter() >= 0) {
                SetRam8(Player(0) + kCharacter, static_cast<uint8_t>(ViewerCharacter()));
            }
            return false;
        }
        const int round = ChoicesLeftOut() ? 0 : FeatureValue("start_round");
        if (round > 0 && round < kRounds) {
            SetRam16(kScene, static_cast<uint16_t>(kRoundFirstScene[round] * 2));
        }
        return false;
    }

    // Free play is the board's own: the coin setting 9 (its test menu's last). The settings memory holds it (game.cfg's
    // board_free_play) and the board's start makes of it the flag and the coin words (avsp.h); as the menu's Free play
    // is switched while the game runs, those are put as the start would have put them (the settings memory is the
    // port's), at once, and off puts back a new board's (coin setting 0, one coin a credit). The test menu has its own
    // say meanwhile, and saves what it is left with.
    void FreePlay(Machine &machine) {
        if (machine.testSwitch) {
            return;
        }
        const bool on = FeatureOn("free_play");
        if (on == (Ram8(kSetCoin) == kSetCoinFreePlay) && on == (Ram8(kFreePlay) != 0)) {
            return;
        }
        SetRam8(kSetCoin, on ? kSetCoinFreePlay : 0);
        SetRam8(kFreePlay, on ? 1 : 0);
        for (int n = 0; n < kPlayers; n++) {
            SetRam8(kCoinsPerCredit(n), on ? 0 : 1);
            SetRam8(kCoinsPerCredit(n) + 1, on ? 0 : 1);
        }
        SetRam16(kCoinSettingWord, on ? 0x0009 : 0xFFFF);
        SetRam8(kCoinSettingByte, on ? 0x00 : 0x10);
    }

    // A state loaded (a file, rewind, rollback): four players or not as the state's player mode has it, as the
    // board's start set it from there (PutChoices); a state of four loaded where three were played needs the fourth
    void State(Archive &ar) {
        ModesState(ar);
        FourState(ar);
        if (!ar.Saving()) {
            const uint8_t mode = Ram8(kSetPlayerMode);
            SetFourPlayers(mode == kFourChutes || mode == kFourOneChute);
        }
    }

    void Frame(Machine &machine) {
        FourVideo(machine); // (four players: the "4P" cursor, drawn from the object list the board takes)
        // The test menu shows and saves the variables: the board's own go back while its switch is held, and the
        // choices come back when it is left (0B3C6A)
        if (g_chosen && machine.testSwitch) {
            for (size_t n = 0; n < std::size(kSettings); n++) {
                SetRam8(kSettings[n].variable, g_board[n]);
            }
            SetRam8(kOneChute, g_boardThree[0]);
            SetRam8(kTwoPlayers, g_boardThree[1]);
            g_chosen = false;
        }
        ModesFrame(machine);
        ViewerFrame(machine);
        if (ChoicesLeftOut()) {
            TitleFrame(machine);
            return; // (free play and the cheats are not the board's own game)
        }
        FreePlay(machine);
        for (int n = 0; n < (FourPlayers() ? kPlayers + 1 : kPlayers); n++) {
            const uint32_t p = Player(n);
            if (Ram8(p + kInPlay) != 1) {
                continue;
            }
            const uint8_t health = Ram8(p + kHealth), most = Ram8(p + kHealthMax);
            if (FeatureOn("infinite_health") && health != 0xFF && health != 0 && health < most) {
                SetRam8(p + kHealth, most);
            }
            if (FeatureOn("infinite_lives") && Ram8(p + kLives) < 2) {
                SetRam8(p + kLives, 2);
            }
        }
        if (FeatureOn("infinite_time")) {
            SetRam8(kClockFrames, 0x3C); // (the frame count never runs out, so the clock stands still)
        }
        TitleFrame(machine);
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterBoard();
    RegisterTitle();
    RegisterModes();
    RegisterFour();
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
    game.features.push_back({"start_round", "Game", "Start at round",
                             "A new game starts at the beginning of the round chosen (the board starts at round 1).", 0,
                             {"Round 1", "Round 2", "Round 3", "Round 4", "Round 5", "Round 6", "Round 7"}});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The round's clock stands still."});
    AddHook(0x008352, "GameBegins", GameBegins);
    game.beforeFrame = ModesBeforeFrame;
    game.frame = Frame;
    game.state = State;
    OwnFeatures({"start_round"});
}

} // namespace cps2recomp
