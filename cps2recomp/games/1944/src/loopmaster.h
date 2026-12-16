// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1944: The Loop Master (1944u, USA 000620): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game is Eighting/Raizing's. Its variables live in the video memory's upper half
// (920000-92FFFF), past the scroll screens and object tables, and in work RAM; the toolkit's Ram8 and the like reach
// both by their 68000 address. The picture is horizontal (ROT0).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::loopmaster {

// --- coins and the board's settings ---

// The credits (word a player, 921D50 and 921D70: the coin routine at 001300 adds to them, a free play sets both to FFFF
// each frame, 003A5C). Found from dumps after 1 and 2 coins.
constexpr uint32_t kCredits = 0x921D50;
// The coin mode (byte): the settings routine (0527DA) copies the settings record's first byte (92CF56) here; 0x12, the
// last of the test menu's, is the game's own free play (003A50 tests it each frame: the credits go to FFFF and the screens
// say FREE PLAY; 052832 also sets the flag at 92CF39, which only the coin counters' code looks at).
constexpr uint32_t kCoinMode = 0x92CF43, kSettings = 0x92CF56, kFreePlayFlag = 0x92CF39;
constexpr uint8_t kCoinModeFreePlay = 0x12;
// The test menu is on (byte, 92CF12: FF while it is up, as 001306 and 003A8E test the word; found from dumps in and out of
// the menu). The menu works on a copy of the settings (92D158 on: 056D9A copies the variables in as it opens, 056D1C
// copies them back when it is left).
constexpr uint32_t kTestMenu = 0x92CF12;
// The settings' variables (bytes), copied from the record by 0527DA (at 052854 on) as the board starts and as the test
// menu is left. The record: +00 coin mode, +01 continue (0 on, 1 off) -> 92D0B5, +02 monitor -> B6, +03 demo sound
// (0 off, 1 on) -> B3, +04 sound mode -> B4, +05 chute type -> B7, +10 difficulty (0-7, shown 1-8; 3) -> B2, +11 player
// vitality (0-3, high to low; 1) -> B8, +12 bomber stock (0-4, shown 1-5; 2) -> B9, +13 endless play (0 one round, 1)
// -> BA, +14 stage select (0 off, 1 on) -> BB, +15 invincible (0 off, 1 on) -> BC. Found by stepping each option of the
// test menu's Configuration pages with Right and reading its copy, and by what the code does with each.
constexpr uint32_t kSetContinue = 0x92D0B5, kSetDemoSound = 0x92D0B3, kSetDifficulty = 0x92D0B2, kSetVitality = 0x92D0B8,
                   kSetBombs = 0x92D0B9, kSetEndless = 0x92D0BA, kSetStageSelect = 0x92D0BB, kSetInvincible = 0x92D0BC;
// The settings routine's end, where the boot goes on (000726 calls 052782, which ends in it)
constexpr uint32_t kSettingsRead = 0x00072C;

// --- what the game is doing ---

// The show's and the game's step (byte, 92215B, the low byte of the word at 92215A, whose high bits are flags): 00 the
// board's start, 08 the warning and the logos, 10 the story and then the title (frame 855 to 2552 from a cold start),
// 18 and on the demonstrations, 38 the title with a credit in (Press Start), 28 a game. Found from dumps through the show
// and a game, and the compare with 38 at 003E3C.
constexpr uint32_t kStep = 0x92215B;
constexpr uint8_t kStepShow = 0x10, kStepGame = 0x28, kStepTitle = 0x38;
// The players out and the demonstration (word, 922158): bit 15 a demonstration is played (006AE4 then reads its controls
// from a script), bit 14 player 1 is out, bit 13 player 2 is out. E000 in the show, 6000 as a game's first stage comes,
// then 2000 with player 1 in. Found from dumps through the show and a game.
constexpr uint32_t kOut = 0x922158;
constexpr uint16_t kDemo = 0x8000, kOut1 = 0x4000, kOut2 = 0x2000;
// The stage (word, 9221A8: 0 the first of sixteen; 00A2BA counts it on at a stage's end and 00A2D2 puts it back to 0 after
// the sixteenth, counting a loop at 9221A6) and the game's start: 00481C reads it as the choice of stage is over (the
// stage select board setting lets the player begin at stage 1, 6 or 11: it holds that stage there)
constexpr uint32_t kStage = 0x9221A8, kLoop = 0x9221A6, kGameBegins = 0x00481C;
constexpr int kStages = 16;

// --- the players ---

constexpr int kPlayers = 2;
// The players' records (0x100 bytes, 9223D8 and 9224D8: the task at 00B3FE runs each). In each: +00 word 1 while the
// player is in, +04 the ship's place across (word, 16.16 with +06; 0x12 to 0x16E, the picture's column), +0A up from the
// picture's foot (word, 0x0C to 0xC5), +2C bombs (word; from the bomber stock at a game's start), +60 to +6E the points a
// pick-up is tested against. Found from dumps with the ship moved by made-up controls.
constexpr uint32_t kPlayer1 = 0x9223D8, kPlayerSize = 0x100;
inline uint32_t Player(int n) {
    return kPlayer1 + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kPlayerIn = 0x00, kPlayerX = 0x04, kPlayerY = 0x0A, kPlayerBombs = 0x2C;
constexpr int kMostBombs = 5;
// The scores (BCD long, 921D88 and 921D8C: eight digits, the panel shows them with a 0 after; 9222BE keeps a copy of the
// first). Found by searching dumps for the number the panel showed.
constexpr uint32_t kScore1 = 0x921D88, kScore2 = 0x921D8C;
// The stage's events (byte, 922670): bit 7 a boss is on the field, from its coming to the stage's end, with bit 0 for the
// middle boss (0x81) and not for the stage's own (0x80, then 0xE0 and 0xF0 as it begins to fight, 0x90 when it is beaten);
// back to 0 as the next stage begins. Found by logging it through the first three stages.
constexpr uint32_t kEvents = 0x922670;
constexpr uint8_t kEventBoss = 0x80, kEventMiddle = 0x01;

// Collision (modes.cpp draws it). Every object has its place (words at +4 across, +A up from the bottom: the picture's row is
// 224 minus it) and, for being hit, extents (+16 right, +18 left, +1A up, +1C down). The plane is a point (his place; objects
// 92267E and 92277E, 0x100 apart; bit 15 of the first word set, bit 11 clear) tested against the box of each enemy shot and
// enemy (the routines at 904A, 90F8 and 92CE, the object is a6). The enemies and the bosses' parts (records of 0x80 bytes
// from 925000) call the routines at 939E, 942A, 95FA, 9644, 98E0 and 9B4A, which test their box (a6) against the plane's
// shots; the plane's shots are tested at 96F2 (lists from the table at 121994). Found by reading those routines and putting
// the boxes over the picture on the first stages and the bosses. The boxes come from hooks that only look.
// The object list is made from this frame's places: listLag 0.

// The scroll screens that are the stage: 2 and 3 (scroll screen 1 is the panel)
constexpr unsigned kStageLayers = 0xC;

} // namespace cps2recomp::loopmaster
