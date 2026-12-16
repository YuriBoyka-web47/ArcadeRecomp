// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Final Fight Anniversary Edition: game-side features (free play, straight to the title, start stage, the Board page,
// cheats, custom soundtrack, and beat-'em-up modes). Final Fight's (games/ffight/src/game.cpp) for AE's board: a
// CPS-2, three players, the settings from its EEPROM instead of DIP switches.
//
// The Board page: AE's settings screen (the test menu's) keeps Final Fight's switches in its EEPROM, and 0E0000 puts
// them into the bytes the program reads its switches from (ffightae.h, kSwitchesA-C: each bit set when its switch is
// on). The choices here go into those bytes as 000D46 starts to work the game's settings out of them (as the board
// starts, and after the test menu), so the game takes them as from its settings screen; the EEPROM is not changed.
// The values are the switches' own, as MAME's ffight lists them.
#include "beat.h"
#include "ffightae.h"
#include "game.h"
#include "online_players.h"
#include "lift.h"
#include "machine.h"
#include "state.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace cps2recomp {

void RegisterMusic(Game &g);
bool ChoicesLeftOut();
void ModesBeforeFrame(Machine &machine);
void ModesFrame(Machine &machine);
void ModesState(Archive &ar);
void RegisterModes();
bool ViewerGameBegins();

namespace {
    using namespace ffightae;

    bool g_titleReached = false;
    constexpr uint32_t kBootFrames = 120; // (the board's start, which works out the settings)
    constexpr const char *kBoardPage = "Board";
    constexpr const char *kAsSet = "As the board is set";

    // Progression pairs matching 0x54FC (stage, progression, bonus flag)
    struct StartChoice {
        uint8_t stage;
        uint8_t progression;
        uint8_t bonus;
    };
    // (start_stage's choices: the first is the board's own start, Stage 1)
    constexpr StartChoice kStartChoices[] = {
        {0, 0, 0}, // Stage 1: Slum
        {1, 1, 0}, // Stage 2: Subway
        {2, 3, 0}, // Stage 3: West Side
        {3, 4, 0}, // Stage 4: Industrial Area
        {4, 6, 0}, // Stage 5: Bay Area
        {5, 7, 0}, // Stage 6: Up Town
        {6, 2, 1}, // Bonus 1: Car
        {7, 5, 1}, // Bonus 2: Glass
    };

    // A Board page choice: the switches' byte, the field's first bit and width, and each choice's switch value
    struct Switch {
        const char *name;
        uint32_t at;
        int shift;
        int bits;
        std::vector<uint8_t> values;
    };
    const Switch kSwitches[] = {
        {"board_difficulty1", kSwitchesB, 0, 3, {7, 6, 5, 4, 3, 2, 1, 0}},
        {"board_difficulty2", kSwitchesB, 3, 2, {3, 2, 1, 0}},
        {"board_lives", kSwitchesC, 0, 2, {0, 3, 2, 1}},
        {"board_bonus", kSwitchesB, 5, 2, {3, 2, 1, 0}},
        {"board_continue", kSwitchesC, 6, 1, {1, 0}},
        {"board_demo_sound", kSwitchesC, 5, 1, {1, 0}},
        {"board_two_coins", kSwitchesA, 6, 1, {1, 0}},
    };

    void SwitchesIn() {
        for (const Switch &s : kSwitches) {
            const int choice = FeatureValue(s.name);
            if (choice <= 0 || choice > static_cast<int>(s.values.size())) {
                continue;
            }
            const uint8_t mask = static_cast<uint8_t>(((1 << s.bits) - 1) << s.shift);
            const uint8_t bits = static_cast<uint8_t>((~s.values[choice - 1] << s.shift) & mask);
            SetRam8(s.at, static_cast<uint8_t>((Ram8(s.at) & ~mask) | bits));
        }
    }

    // 000D46: the game's settings worked out from the switches' bytes
    bool OnSettings(M68K &) {
        SwitchesIn();
        return false;
    }

    bool OnBootWarning(M68K &c) {
        if (!ChoicesLeftOut() && FeatureOn("skip_intro")) {
            Return(c);
            return true;
        }
        return false;
    }

    bool OnGameBegins(M68K &) {
        if (beat::Viewing()) {
            return ViewerGameBegins();
        }
        if (ChoicesLeftOut()) {
            return false;
        }
        const int choice = FeatureValue("start_stage");
        if (choice > 0 && choice < static_cast<int>(std::size(kStartChoices))) {
            const StartChoice &s = kStartChoices[choice];
            SetRam8(kStage, s.stage);
            SetRam8(kArea, 0);
            SetRam8(kProgression, s.progression);
            SetRam8(kBonusFlag, s.bonus);
        }
        return false;
    }

    void BeforeFrame(Machine &machine) {
        // The board's second input port has a six-button game's kicks on player 3's lines (machine.cpp,
        // Machine::Input): player 1's kicks would read as player 3's stick, player 2's as its buttons and coin. The
        // game has two buttons: kicks are nothing.
        for (uint16_t &held : machine.players) {
            held = static_cast<uint16_t>(held & ~(kKick1 | kKick2 | kKick3));
        }

        ModesBeforeFrame(machine);

        if (machine.testSwitch || ChoicesLeftOut() || machine.frame <= kBootFrames) {
            return;
        }

        // Free play: the game's own (A5+7E, which 000E0A sets from kSwitchesC's bit 2 as the board starts), put in
        // or taken back as that bit says, every frame, so a choice made later counts at once
        SetRam8(kFreePlay, (FeatureOn("free_play") || (Ram8(kSwitchesC) & 0x04)) ? 1 : 0);
        // (the demonstrations' sound is read from its switch every frame, 000E42: a choice counts at once)
        SwitchesIn();

        const uint16_t step = Ram16(kStep);
        if (step == 6 || step == 0xE) {
            if (FeatureOn("infinite_health")) {
                for (int p = 0; p < kPlayers; p++) {
                    const uint32_t base = Player(p);
                    if (Ram8(base + kInPlay)) {
                        const uint16_t maxHp = Ram16(base + kMaxHealth);
                        if (maxHp > 0) {
                            SetRam16(base + kHealth, maxHp);
                            SetRam16(base + kRedHealth, maxHp);
                        }
                    }
                }
            }

            if (FeatureOn("infinite_lives")) {
                const uint8_t minLives = std::max<uint8_t>(Ram8(kInitialLives), 1);
                for (int p = 0; p < kPlayers; p++) {
                    const uint32_t base = Player(p);
                    if (Ram8(base + kInPlay) && Ram8(base + kLives) < minLives) {
                        SetRam8(base + kLives, minLives);
                    }
                }
            }

            if (FeatureOn("infinite_time")) {
                SetRam16(kClockTicks, 0);
            }
        }
    }

    void Frame(Machine &machine) {
        ModesFrame(machine);

        if (machine.frame <= 1) {
            g_titleReached = false; // (the board started again: its story is skipped again too)
        }
        if (!g_titleReached && Ram16(kStep) == 0) {
            const uint16_t show = Ram16(kShow);
            if (show == kShowTitle) {
                g_titleReached = true;
            } else if (!ChoicesLeftOut() && FeatureOn("skip_intro") && show == kShowStory1) {
                SetRam16(kShow, kShowTitle);
                SetRam16(kShowSub, 0);
                g_titleReached = true;
            }
        }
    }

    void State(Archive &ar) {
        ar.Pod(g_titleReached);
        ModesState(ar);
    }

    void RegisterBoard(Game &g) {
        g.pages.push_back({kBoardPage, "",
                           "The board's own settings, as AE's settings screen (the test menu's) keeps them: each as the board is "
                           "set unless chosen here. Taken when the board starts and after the test menu; the settings screen's "
                           "own record is not changed. AE's other settings (friendly fire, palettes, enemies' names and health, "
                           "the sound) are on its settings screen."});
        g.features.push_back({"board_difficulty1", kBoardPage, "Difficulty 1",
                              "How hard enemies fight. A new board: 3 (normal). Takes effect after Reset.", 0,
                              {kAsSet, "0 (easiest)", "1", "2", "3 (normal)", "4", "5", "6", "7 (hardest)"}});
        g.features.push_back({"board_difficulty2", kBoardPage, "Difficulty 2",
                              "Enemy aggression and spawns. A new board: normal. Takes effect after Reset.", 0,
                              {kAsSet, "Easy", "Normal", "Hard", "Hardest"}});
        g.features.push_back({"board_lives", kBoardPage, "Lives", "Lives each credit starts with. A new board: 2. Takes effect after Reset.",
                              0, {kAsSet, "1", "2", "3", "4"}});
        g.features.push_back({"board_bonus", kBoardPage, "Bonus life",
                              "Score needed for an extra life. A new board: 100,000. Takes effect after Reset.", 0,
                              {kAsSet, "100,000", "200,000", "100,000 & every 200,000", "None"}});
        g.features.push_back({"board_continue", kBoardPage, "Continue",
                              "Whether a lost game can be continued. A new board: yes. Takes effect after Reset.", 0,
                              {kAsSet, "No", "Yes"}});
        g.features.push_back({"board_demo_sound", kBoardPage, "Demo sound",
                              "Whether the attract mode plays sound. A new board: on. Applies at once.", 0, {kAsSet, "Off", "On"}});
        g.features.push_back({"board_two_coins", kBoardPage, "2 coins to start",
                              "Two credits to start a game, one to continue. A new board: off. Takes effect after Reset.", 0,
                              {kAsSet, "Off", "On"}});
        AddHook(kSettingsDecoded, "OnSettings", OnSettings);
    }
} // namespace

void RegisterGame() {
    Game &g = TheGame();
    RegisterMusic(g);
    RegisterBoard(g);

    g.features.push_back({"free_play", "Game", "Free play", "Start works without a coin (the game's own free play).", kFeatureEnhanced});
    OfferOnlinePlayers("Game", 3);
    g.features.push_back({"skip_intro", "Game", "Straight to the title",
                          "Goes straight to the title when the game starts or resets."});
    g.features.push_back({"start_stage", "Game", "Start at stage", "A new game starts at the beginning of the stage chosen.", 0,
                          {"Stage 1: Slum", "Stage 2: Subway", "Stage 3: West Side", "Stage 4: Industrial Area",
                           "Stage 5: Bay Area", "Stage 6: Up Town", "Bonus 1: Car", "Bonus 2: Glass"}});
    g.features.push_back({"infinite_health", "Cheats", "Infinite health", "No player's health goes down."});
    g.features.push_back({"infinite_lives", "Cheats", "Infinite lives", "A player who goes down always has another life."});
    g.features.push_back({"infinite_time", "Cheats", "Infinite time", "The stage's clock stands still."});

    AddHook(kBootWarning, "OnBootWarning", OnBootWarning);
    AddHook(kGameBegins, "OnGameBegins", OnGameBegins);
    RegisterModes();

    g.beforeFrame = BeforeFrame;
    g.frame = Frame;
    g.state = State;
    OwnFeatures({"start_stage"});
}

} // namespace cps2recomp
