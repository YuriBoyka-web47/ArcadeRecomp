// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: what the game's own sources add to the port: the board's settings (four players too: four.cpp),
// free play, a stage to start at, cheats, straight to the title (title.cpp) and the menu's alternative modes
// (modes.cpp: attract mode, score attack). In those modes the player's own choices are left out (ChoicesLeftOut): the
// board as it is set, no free play, no cheats, the first stage.
//
// The board's settings: the settings memory's record (A5-3980, as the test menu's System and Game configuration pages
// have them, factory values from 0EBFEE) is copied by 0EA802 into the game's: +0 coin (A5+E4), +1 continue (D3: 0 off,
// 1 on), +2 monitor (D1), +3 demo sound (D5: 0 off, 1 on), +4 sound mode (E5), +5 difficulty (E7: 0 easiest to 7
// hardest), +6 chuter mode (E6), +7 extend (E8), +8 lives (E9: a start and continue pair, table 001402), +9 language
// (EE). 0012BE (called at 000EE8, the board's start) then works out the rest from them: the coins (E4: 0x11 is free
// play, D4), the difficulty's table (DA), the lives (D8, D9), the extend (DC, E0), the player count and chutes from
// the chuter mode (D6, D7: table 0013EC). The Board page's choices go into those bytes before 0012BE (000EE8), so the
// game takes them as from the board; the settings memory, and what the test menu shows and saves, are not changed.
//
// The chuter mode (the test menu's 7, 0-6): two or three players, one to three coin chutes, and the credits one count
// for all ("single") or one each ("multi", 2 and 6: 00118E). The player count A5+D6 (0 two, 1 three, 2 four: the start
// of a game at 0018A0 goes by it, 0018B6, 00198A, 001AA0) is never 2 from it; four players is 2 put in after 0012BE
// (000EEC), with the chuter mode of three on one chute (3) or three with a chute each (6).
#include "armwar.h"
#include "online_players.h"

#include <iterator>

namespace cps2recomp {

void RegisterFour(); // four.cpp
void RegisterMusic(); // music.cpp
void RegisterModes(); // modes.cpp
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterTitle(); // title.cpp
void TitleFrame(Machine &machine);
bool ViewerPart(uint8_t &stage, uint8_t &part); // viewer.cpp
void ViewerFrame(Machine &machine);

namespace {
    using namespace armwar;

    constexpr const char *kBoardPage = "Board";
    constexpr uint32_t kSetDifficulty = kVars + 0xE7, kSetExtend = kVars + 0xE8, kSetLives = kVars + 0xE9;

    // The Players choices (after "As the board is set"): the chuter mode, and four or not
    struct PlayerMode {
        uint8_t chuterMode;
        bool four;
    };
    constexpr PlayerMode kPlayerModes[] = {{0, false}, {2, false}, {3, false}, {6, false}, {3, true}, {6, true}};

    struct Setting {
        const char *name;
        uint32_t variable;
    };
    // (each choice after "As the board is set" is the test menu's value in order: 0, 1, 2...)
    constexpr Setting kSettings[] = {
        {"board_difficulty", kSetDifficulty}, {"board_extend", kSetExtend},         {"board_lives", kSetLives},
        {"board_continue", kSetContinue},     {"board_demo_sound", kSetDemoSound},
    };

    // The Players choice, with an online match of three or four set for as many, so that everyone who joins has a player
    // (one chute kept if chosen; else a chute each)
    int PlayersChoice() {
        const int choice = FeatureValue("board_player_mode");
        const int online = OnlinePlayers();
        if (online >= 4 && choice < 5) {
            return choice == 1 || choice == 3 ? 5 : 6;
        }
        return online == 3 && choice < 3 ? (choice == 1 ? 3 : 4) : choice;
    }

    // 000EE8 (0012BE next): the choices into the board's settings
    bool SettingsIn(M68K &) {
        if (ChoicesLeftOut()) {
            return false;
        }
        for (const Setting &setting : kSettings) {
            const int choice = FeatureValue(setting.name);
            if (choice > 0) {
                SetRam8(setting.variable, static_cast<uint8_t>(choice - 1));
            }
        }
        const int mode = PlayersChoice();
        if (mode > 0 && mode <= static_cast<int>(std::size(kPlayerModes))) {
            SetRam8(kCabinet, kPlayerModes[mode - 1].chuterMode);
        }
        return false;
    }

    // 000EEC (0012BE returned): four players. The four players' start screen (00F85A) goes by A5+D7, which nothing
    // else reads: 0 the players' four panels, each with its own credits; else the title and one count of credits. The
    // table at 0013EC gives it 0 for one chute (3) and 2 for three with a count each (6), the other way round for four:
    // put as the credits are.
    bool SettingsOut(M68K &) {
        if (ChoicesLeftOut()) {
            return false;
        }
        const int mode = PlayersChoice();
        if (mode > 0 && mode <= static_cast<int>(std::size(kPlayerModes)) && kPlayerModes[mode - 1].four) {
            SetRam8(kPlayerCount, 2);
            SetRam8(kVars + 0xD7, kPlayerModes[mode - 1].chuterMode == 6 ? 0 : 1);
        }
        return false;
    }

    // A new game's start, after its opening (019706: 0196FE has put the stage, A5+1D0, and its part, 1D1, to 0; once a
    // game, the stages after it are counted on at 0374FE): the stage chosen, of the seven (0-6; 7, begun so, goes on to
    // the ending in seconds)
    bool GameBegins(M68K &) {
        uint8_t viewedStage = 0, viewedPart = 0;
        if (ViewerPart(viewedStage, viewedPart)) {
            SetRam8(kStage, viewedStage);
            SetRam8(kStage + 1, viewedPart);
            return false;
        }
        const int stage = ChoicesLeftOut() ? 0 : FeatureValue("start_stage");
        if (stage > 0 && stage < kStages - 1 && Ram8(kVars + 0x1DA) != 0) { // (A5+1DA: a game is on)
            SetRam8(kStage, static_cast<uint8_t>(stage));
            SetRam8(kStage + 1, 0);
        }
        return false;
    }

    // The board's second input port has a six-button game's kicks on the lines of players 3 and 4 (machine.cpp,
    // Machine::Input): player 1's kicks would read as player 3's stick, player 2's as its buttons and coin. A kick
    // held (a pad's fourth to sixth button) gave player 3 up and down at once, which runs the game off the end of
    // its table of directions (0200EE: 11 entries) to an odd address. The game has three buttons: kicks are nothing.
    void BeforeFrame(Machine &machine) {
        for (uint16_t &held : machine.players) {
            held = static_cast<uint16_t>(held & ~(kKick1 | kKick2 | kKick3));
        }
        ModesBeforeFrame(machine);
    }

    // The cheats: health and lives kept up for those in, the stage's clock stopped
    void Cheats() {
        for (int n = 0; n < kPlayers; n++) {
            const uint32_t p = Player(n);
            if ((Ram8(p + kInPlay) & 1) == 0) {
                continue;
            }
            const int16_t health = static_cast<int16_t>(Ram16(p + kHealth)), most = static_cast<int16_t>(Ram16(p + kHealthMost));
            if (FeatureOn("infinite_health") && health > 0 && health < most) {
                SetRam16(p + kHealth, static_cast<uint16_t>(most));
            }
            if (FeatureOn("infinite_lives") && Ram8(p + kLives) < 2) {
                SetRam8(p + kLives, 2);
            }
        }
        if (FeatureOn("infinite_time")) {
            SetRam8(kClockFrames, 0); // (the frame count never reaches 0x3C, so the clock stands still: 00B176)
        }
    }

    // Free play, as the other games have it: the credits kept up, so that Start always works (the game's own free play,
    // A5+D4, still shows "INSERT COIN" in the empty players' panels and never leaves the attract show for its title):
    // with one count for all (the chuter modes but 2 and 6, 001164: A5+5E), as many as can play; with a count each, two
    // each (A5+5E on), as Cadillacs and Dinosaurs has it
    void Frame(Machine &machine) {
        ModesFrame(machine);
        ViewerFrame(machine);
        TitleFrame(machine);
        if (ChoicesLeftOut()) {
            return; // (free play and the cheats are not the board's own game)
        }
        Cheats();
        if (!FeatureOn("free_play")) {
            return;
        }
        const int players = Ram8(kPlayerCount) + 2;
        const uint8_t mode = Ram8(kCabinet);
        const bool each = mode == 2 || mode == 6;
        for (int n = 0; n < (each ? players : 1); n++) {
            const uint8_t least = static_cast<uint8_t>(each ? 2 : players);
            if (Ram8(kCredits + n) < least) {
                SetRam8(kCredits + n, least);
            }
        }
    }
} // namespace

void RegisterGame() {
    Game &game = TheGame();
    RegisterMusic();
    RegisterTitle();
    RegisterModes();
    game.pages.push_back({kBoardPage, "", "The board's own settings, as its test menu has them (System and Game configuration): each as "
                                          "the board is set unless chosen here. Taken when the game starts or is reset."});
    constexpr const char *kAsSet = "As the board is set";
    game.features.push_back({"board_player_mode", kBoardPage, "Players",
                             "How many can play at once, and whether they share one coin chute and its credits or have one each. A "
                             "new board is set for three, a chute each. Four is the program's own fourth player, which none of the "
                             "board's settings switches on.",
                             0,
                             {kAsSet, "Two, one chute", "Two, a chute each", "Three, one chute", "Three, a chute each", "Four, one chute",
                              "Four, a chute each"}});
    OfferOnlinePlayers(kBoardPage, 4, " With three or four, Players above is set for as many.");
    game.features.push_back({"board_difficulty", kBoardPage, "Difficulty", "How hard the game is. A new board: 3 (medium).", 0,
                             {kAsSet, "0 (easiest)", "1 (very easy)", "2 (easy)", "3 (medium)", "4 (medium hard)", "5 (hard)",
                              "6 (very hard)", "7 (hardest)"}});
    game.features.push_back({"board_extend", kBoardPage, "Extend", "The scores that give a life. A new board: none.", 0,
                             {kAsSet, "Only at 100,000", "Only at 800,000", "Only at 1,600,000", "100,000, then every 800,000",
                              "100,000, then every 1,600,000", "800,000, then every 800,000", "800,000, then every 1,600,000", "None"}});
    game.features.push_back({"board_lives", kBoardPage, "Lives", "Lives at the start and after a continue. A new board: 2 and 2.", 0,
                             {kAsSet, "1, continue 1", "2, continue 2", "3, continue 3", "5, continue 5", "1, continue 2",
                              "2, continue 3", "3, continue 4", "5, continue 6"}});
    game.features.push_back({"board_continue", kBoardPage, "Continue", "Whether a game over can be continued. A new board: on.", 0,
                             {kAsSet, "Off", "On"}});
    game.features.push_back({"board_demo_sound", kBoardPage, "Demo sound", "Whether the attract mode plays sound. A new board: off.",
                             0, {kAsSet, "Off", "On"}});
    game.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the credits kept up). Off: the board starts with none."});
    AddHook(0x000EE8, "SettingsIn", SettingsIn);
    AddHook(0x000EEC, "SettingsOut", SettingsOut);
    game.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                             {"Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7"}});
    game.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    game.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    game.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});
    AddHook(0x019706, "GameBegins", GameBegins);
    OwnFeatures({"start_stage"});
    RegisterFour();
    game.beforeFrame = BeforeFrame;
    game.frame = Frame;
    game.state = ModesState;
}

} // namespace cps2recomp
