// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Final Fight Anniversary Edition: the game's addresses in 68000 RAM and ROM. AE is Final Fight's World program
// patched in place (its routines jump out to new code from 0x0D0000 on), so its work RAM is Final Fight's
// (games/ffight/src/ffight.h) and the places hooked there are the same instructions: checked against the two
// programs side by side, and by memory dumps of AE as it plays.
#pragma once

#include <cstdint>

namespace cps2recomp::ffightae {

constexpr int kPlayers = 3;

// Game state (A5 = 0xFF8000)
constexpr uint32_t kStep = 0xFF8000;            // word: 0 title/attract, 2 char select, 4 stage setup, 6 play, 8 area clear, A stage clear, C ending, E bonus
constexpr uint32_t kCredits = 0xFF804D;         // byte: low byte of 0x4C(a5) word, 0..9
constexpr uint32_t kFreePlay = 0xFF807E;        // byte: 1 = free play (000E0A, from kSwitchesC bit 2)
constexpr uint32_t kPaid = 0xFF8082;            // byte: 1 = a game paid for is on (001182, as a credit is taken)
constexpr uint32_t kInitialLives = 0xFF8085;    // byte: starting lives (000E0A, from kSwitchesC bits 0-1)
constexpr uint32_t kDemoSoundOff = 0xFF8088;    // byte: 1 = demo sound off (000E42, from kSwitchesC bit 5, every frame)
constexpr uint32_t kContinue = 0xFF8089;        // byte: 1 = a game over can be continued (000E0A, kSwitchesC bit 6)
constexpr uint32_t kClock = 0xFF80AF;           // byte: stage timer (BCD)
constexpr uint32_t kClockTicks = 0xFF80B0;      // word: frames since last clock tick
constexpr uint32_t kStage = 0xFF80BE;           // byte: 0..5 main stages, 6..7 bonus stages
constexpr uint32_t kArea = 0xFF80BF;            // byte: area within stage
constexpr uint32_t kProgression = 0xFF80C1;     // byte: index into 0054FC progression table
constexpr uint32_t kBonusFlag = 0xFF8122;       // byte: 1 on bonus stages

// The board's settings, as Final Fight's program reads its DIP switches: three bytes, each switch's bit set when it is
// on (the inverse of the switches' values, where 1 is off: games/ffight/game.cfg's dip). A CPS-2 has no switches: AE's
// settings screen keeps them in its EEPROM's record, which 0E0000 (once, from the first vertical blank: 0DFFE4) puts
// into these bytes; 000D46 then works the game's settings out of them.
constexpr uint32_t kSwitchesA = 0xFF8065;       // coinage (bits 0-2, 3-5), 2 coins to start (bit 6)
constexpr uint32_t kSwitchesB = 0xFF8064;       // difficulty 1 (bits 0-2), difficulty 2 (3-4), bonus life (5-6)
constexpr uint32_t kSwitchesC = 0xFF8067;       // lives (0-1), free play (2), flip (4), demo sound (5), continue (6)
constexpr uint32_t kSettingsDecoded = 0x000D46; // 000D52, 000DB0, 000E0A: the game's settings from the three bytes

// Scroll & camera
constexpr uint32_t kCameraX = 0xFF8412;         // word: stage camera X
constexpr uint32_t kCameraY = 0xFF8416;         // word: stage camera Y

// Attract mode & screens
constexpr uint32_t kShow = 0xFF1288;            // word (-0x6D78(a5)): attract loop step 0x00..0x14 (table at 0170CC)
constexpr uint32_t kShowSub = 0xFF128A;         // word (-0x6D76(a5)): sub-step within show
constexpr uint32_t kContinueScreen = 0xFFD3A8;  // byte (0x53A8(a5)): 1 on continue / game over
constexpr uint32_t kDemo = 0xFFD6AC;            // byte (0x56AC(a5)): 1 during attract demo

// Players (0xC0 bytes each): Final Fight's two, and AE's third at a place of its own, laid out as theirs (found by its
// score in memory dumps of three players)
constexpr uint32_t kPlayer = 0xFF8568;
constexpr uint32_t kPlayer3 = 0xFFE6E8;
constexpr uint32_t kPlayerSize = 0xC0;
constexpr uint32_t kInPlay = 0x00;              // byte: 1 when active
constexpr uint32_t kX = 0x06;                   // word
constexpr uint32_t kCharacter = 0x14;           // byte: 0 Guy, 1 Cody, 2 Haggar
constexpr uint32_t kHealth = 0x18;              // word: current health
constexpr uint32_t kRedHealth = 0x1A;           // word: trailing red bar health
constexpr uint32_t kMaxHealth = 0x1C;           // word: max health (0x0090)
constexpr uint32_t kLives = 0x80;               // byte: remaining lives
constexpr uint32_t kScore = 0x84;               // long: BCD score

constexpr uint32_t Player(int n) { return n < 2 ? kPlayer + static_cast<uint32_t>(n) * kPlayerSize : kPlayer3; }

// 68000 code hooks
constexpr uint32_t kBootWarning = 0x000E64;     // the region's warning screen
constexpr uint32_t kGameBegins = 0x004C54;      // right after kStage/kArea/kProgression are cleared
constexpr uint32_t kEnemyPool = 0x0057B4;       // enemy object pool update
constexpr uint32_t kItemPool = 0x0059DC;        // item/weapon object pool update

// Attract show indices (0x170CC jump table, steps of 2: AE's is Final Fight's)
enum Show : uint16_t {
    kShowBoot = 0x00,
    kShowStory1 = 0x02,
    kShowStory2 = 0x04,
    kShowStory3 = 0x06,
    kShowProfiles = 0x08,
    kShowTitle = 0x0A,
    kShowDemo1 = 0x0C,
    kShowDemo2 = 0x0E,
    kShowDemo3 = 0x10,
    kShowRanking = 0x12,
    kShowEnd = 0x14,
    kShowLoopEnd = 0x16,
};

} // namespace cps2recomp::ffightae
