// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Saturday Night Slam Masters: the game's addresses in 68000 RAM and ROM, as the translator's listing
// (work/slammast/program.lst), memory traces and write watches found them. Muscle Bomber Duo (games/mbombrd) builds these
// sources too, and has its own list of where they are in it (places.h). A5 is FF8000. The program is a set of tasks,
// each waiting for its frames (000B30).
#pragma once

#include "places.h"

#include <cstdint>

namespace cps2recomp::slammast {

// The game's flow
constexpr uint32_t kStep = At(0xFFCB40);      // word: the main task's step (its table at 0016A0): 0 the attract show
constexpr uint32_t kPlayersIn = At(0xFFA0C4); // byte: who plays: bit 1 player 1, bit 2 player 2, bits 3 and 4 players 3 and 4
constexpr uint16_t kStepMatch = 13;       // (001B22) the wrestling itself: the clock runs
constexpr uint32_t kTitleBegins = At(0x010F38); // the attract show puts up the title

// The board's settings: read from its settings memory (three bytes), then worked out (00155E)
constexpr uint32_t kSettingsC = At(0xFF8D6D);  // byte: bit 2 free play, 5 demo sound, 6 continue
constexpr uint32_t kFreePlay = At(0xFFA2A5);   // byte: 1 = free play (002D68 gives everyone "press start")
constexpr uint32_t kCredits = At(0xFFCB58);    // four bytes: the coin slots' credits

// The match's clock (01C4D6): minutes, tens, seconds, and the frames left of this second (from 31 hex)
constexpr uint32_t kClock = At(0xFFA0C8);
constexpr uint32_t kClockFrames = At(0xFFA0CB);
constexpr uint8_t kSecond = 0x31;

// The four wrestlers' records
constexpr int kWrestlers = 4;
constexpr uint32_t kWrestlerSize = 0x200;
constexpr uint32_t Wrestler(int n) { return At(0xFF90DA) + static_cast<uint32_t>(n) * kWrestlerSize; }
constexpr uint32_t kHealth = 0x7C;         // word: full is FF (001A6E); nothing left: he can be pinned
constexpr uint32_t kBar = 0x7E;            // word: the bar as shown, which follows it
constexpr uint16_t kFullHealth = 0xFF;

// Where damage comes off a wrestler's health: sub.w d0,0x7C(a6), but for the second, whose record is in A0
constexpr uint32_t kDamage1 = At(0x04B9AA);
constexpr uint32_t kDamage2 = At(0x04DB00);
constexpr uint32_t kDamage3 = At(0x04E868);

} // namespace cps2recomp::slammast
