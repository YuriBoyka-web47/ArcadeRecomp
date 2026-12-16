// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 19XX: The War Against Destiny (19xxu, USA 951207): names for what is known of the game's memory, with how each was
// found (PROGRESS.md has more). The game is Capcom's own. Its base register A5 is FF8000 (set at 001516), its
// variables nearly all below it; work RAM is also where its objects live: tasks of fixed sizes, each with a state word
// (+0C) the task's routine jumps on, the place at +20 (across) and +24 (up) as 16.16 numbers, and the hit boxes' tables
// (+3A, +3C: offsets into the program, from 200000 where the program's last ROM, 19x.07, is). The picture is vertical
// (ROT270): the board draws it lying on its side.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::x19xx {

constexpr uint32_t kVars = 0xFF8000; // A5
constexpr uint32_t At(int32_t offset) {
    return kVars + static_cast<uint32_t>(offset);
}

// --- coins and the board's settings ---

// Credits (word, up to 9): a coin adds at 00532C (found from dumps after 1, 2, 3 coins); Start takes one
constexpr uint32_t kCredits = At(-0x32EC);
// The game's own free play (byte): 013B3E sets it as the settings routine (0139A8) reads a coin mode of 0x24, the
// last of the test menu's (found by choosing it and starting again); Start then takes no credit and the screens say
// FREE PLAY. The coin mode is copied to At(-0x329F) at 013B0C.
constexpr uint32_t kFreePlay = At(-0x32B4), kCoinMode = At(-0x329F);
constexpr uint8_t kCoinModeFreePlay = 0x24;

// The board's settings: the record the settings memory keeps (A5-7DD2, FF022E), copied into the variables below by
// the routine at 0139A8, which the boot calls at 001520 (and returns to 001526). Found by stepping each option of the
// test menu's Configuration pages with Right (pictures for the names) and reading the variables, and then from the
// routine's code (013A90-013B7A):
//   System: +1F coin mode (0-0x24 in steps of 2; 0x24 free play)   +23 continue (0 off, 1 on; on) -> A5-32AA
//           +21 monitor (0 normal, 1 flipped) -> A5-32AF           +22 demo sound (0 off, 1 on; on) -> A5-32AB
//           +24 sound mode (0 mono, 1 stereo; stereo) -> A5-3299   +25, +26 chuter mode -> A5-3291, A5-3290
//   Game:   +1A ships (0-3: 2 to 5 ships; 1, three) -> A5-329C (read from the variable below, FF4D64)
//           +20 difficulty (0-7, shown 1-8; 3, shown 4) -> A5-329B +1B bombs (0-3; 3) -> A5-328F
//           +1C extend (0 none, 1 first at level 15 only, 2 first at 15 and second at 25, 3 first at 10 and second
//               at 25; 3) -> A5-329D
// The test menu edits the variables themselves.
constexpr uint32_t kSettings = At(-0x7DD2);
constexpr uint32_t kSetContinue = At(-0x32AA), kSetDemoSound = At(-0x32AB), kSetDifficulty = At(-0x329B),
                   kSetShips = At(-0x329C), kSetBombs = At(-0x328F), kSetExtend = At(-0x329D);
// The settings routine's end, where the boot goes on (001520 calls 0139A8)
constexpr uint32_t kSettingsRead = 0x001526;


// --- what the game is doing ---

// The last music asked for (byte, A5-32BF, the low half of the word at A5-32C0 that the sound requests are made in:
// 00DAA4 and the like write it): 0D the board's start (the warning, the rankings, the logos), 08 the show, 09 the
// choice of machine, 0A the briefing, 01-08 the stages' music, 11-19 the bosses', 0B a stage
// cleared, 0C a game over. Found with CPS2RECOMP_SOUNDTRACK_LOG through a game and its stages (music.cpp).
constexpr uint32_t kMusic = At(-0x32BF);
constexpr uint8_t kMusicBoot = 0x0D, kMusicChoose = 0x09, kMusicBriefing = 0x0A, kMusicFirstBoss = 0x11, kMusicLastBoss = 0x19;
// What the game is doing (word, A5-3332: the routine of a table at 005DE2 jumps on it, 4 a step): 0C a stage is set up
// (005ECC, 0x0C also as the choice of machine is over), 18 a stage played (005EF6 sets it), 1C a stage cleared. Found
// from dumps through two stages.
constexpr uint32_t kScene = At(-0x3332);
constexpr uint16_t kScenePlay = 0x18;
// A demonstration of play is on (byte, A5-32C5: 1 through the show's demonstrations, 0 in a game; found from dumps of the
// show and of a game)
constexpr uint32_t kDemo = At(-0x32C5);
// Who plays (byte, A5-32B3): bit 0 player 1, bit 1 player 2, set as Start takes each (082E1E tests it; the
// demonstrations set them too)
constexpr uint32_t kPlayersIn = At(-0x32B3);
// The stage (byte, A5-322C: 0 the first of eight; 093358 counts it on at a stage's end, and it is tested all through the
// game as "the stage"; found from dumps through three stages)
constexpr uint32_t kStage = At(-0x322C);
constexpr int kStages = 8;
// 082DC0: the end of 082D3C, which a game's start calls (005E8E): it has just put the stage (from a table of 082D2C: 0,
// the first) where the game begins; the stage a mode or "Start at stage" wants goes in over it
constexpr uint32_t kGameBegun = 0x082DC0;

// --- the players ---

constexpr int kPlayers = 2;
// The players' records (tasks, 0x100 bytes from FF8244, 082DC2 starts them: A5+244 and A5+344). In each:
//   +00 byte: 1 playing, 2 blown up, 3 coming back (a ship's start; no hit counts: 007726)
//   +20 word: across (16.16 number's high word)   +24 word: up    (the ship's place; see kAcross and kUp)
//   +3A word: its hit box table's offset in the program from 200000 (four words: left, width, low, height)
//   +40 word: -1 when something hit the ship (E5FE and the like), tested at 007B82: then 0089A2 blows it up
//   +A8 byte: ships left besides the one in play (from the setting at a game's start, 082E2E; 008A7E takes one as the
//       next comes, and a game over when it goes below 0)
//   +C1 byte: bombs (from the setting at each ship's start, 007712; 007FC4 takes one as a bomb is let go)
//   +C2 long: the score, BCD (found from a run: it matched the panel)
constexpr uint32_t kPlayer1 = 0xFF8244, kPlayerSize = 0x100;
inline uint32_t Player(int n) {
    return kPlayer1 + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kKind = 0x00, kAcross = 0x20, kUp = 0x24, kBoxTable = 0x3A, kHit = 0x40, kShips = 0xA8, kBombs = 0xC1,
                   kScore = 0xC2;
constexpr uint8_t kKindPlaying = 1, kKindBlown = 2, kKindComing = 3;
constexpr int kMostBombs = 3; // (the test menu's most)
// 007B82: `tst.w 0x40(a6)` / `bmi $89A2`: a ship (A6) hit is blown up there; with a 0 in the word it goes on
constexpr uint32_t kShipHit = 0x007B82;
// 007FC4: `subq.b #1,0xC1(a6)`: a bomb is let go (A6 the ship)
constexpr uint32_t kBombTaken = 0x007FC4;

} // namespace cps2recomp::x19xx
