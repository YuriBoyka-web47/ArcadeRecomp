// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Ring of Destruction: Slammasters II: the game's addresses in 68000 RAM and ROM, as the translator's listing
// (work/ringdest/program.lst), memory dumps and write watches found them. A5 is FF8000. Its program is not the first two Slam
// Masters games': a one-on-one fight, of rounds, with tasks of its own.
#pragma once

#include <cstdint>

namespace cps2recomp::ringdest {

// The game's flow
constexpr uint32_t kPlayersIn = 0xFF7323;    // byte: who plays: bit 0 player 1, bit 1 player 2 (003476, 003480)
constexpr uint32_t kCredits = 0xFF726E;      // byte: 0-9 (0023E2 adds, 003472 takes one)
constexpr uint32_t kTitleBegins = 0x09DBC4;  // the opening's wrestlers are gone, and the title's words start to slide in

// The board's free play: the coin mode 11 hex (00256A) sets the flag, and no credit is asked for or taken
constexpr uint32_t kCoinMode = 0xFF7372;     // byte: the coin mode, from the settings memory (00253E)
constexpr uint32_t kFreePlay = 0xFF7266;     // byte: 1 = free play (00257E)
constexpr uint8_t kCoinModeFree = 0x11;

// The round's clock (0A1AB2): the byte FF72CA in decimal, and FF72CB the frames left of this count
constexpr uint32_t kClockFrames = 0xFF72CB;
constexpr uint32_t kClockTicks = 0x0A1AC4;   // subq.b #1,-0xD35(a5)

// The two wrestlers' records
constexpr uint32_t kPlayer1 = 0xFF8000;
constexpr uint32_t kPlayer2 = 0xFF8400;
constexpr uint32_t kHealth = 0x2C;           // word: full is 116 hex (028E08); below 0: knocked out
// (+2E is the bar as shown, which follows it: 0A10F0)

// Where damage comes off a wrestler's health: sub.w d0,0x2C(a6), but for the last, whose record is in A4. (02787E, which
// counts what is left of it into the score once a round is won, is not damage.)
constexpr uint32_t kDamage1 = 0x00B9B4;
constexpr uint32_t kDamage2 = 0x02BFE8;
constexpr uint32_t kDamage3 = 0x02DA06;
constexpr uint32_t kDamage4 = 0x02DA74;
constexpr uint32_t kDamage5 = 0x02DAC6;
constexpr uint32_t kDamage6 = 0x02EFF8;

} // namespace cps2recomp::ringdest
