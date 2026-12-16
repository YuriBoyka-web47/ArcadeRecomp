// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1941: Counter Attack (1941u, USA 900227): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game is Capcom's, on the CPS-1: its variables are at A5 = FF8000 (822), mostly below it
// (A5-72xx on up to A5-70xx), and it runs 16 tasks (0x20 bytes each from FF0000, the kernel at 0822). The picture is
// a vertical monitor's on its side: the ship's x runs along the board's raster lines (224 of them).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::counter {

constexpr uint32_t kVars = 0xFF8000; // A5

// Credits (word, up to 9): a coin adds them at 0069EC (and 006968), Start takes one (found from dumps after a coin)
constexpr uint32_t kCredits = kVars - 0x72A8;
// The board's free play (byte, A5-7282): the switch bank C's bit 2, worked out once as the board starts (003A64; 003A6E
// stores it); Start then takes no credit (0069CE). The switches are read into A5-7295 (A), -7296 (B), -7293 (C) by 000644.
constexpr uint32_t kFreePlay = kVars - 0x7282;
// The raster interrupt's layer control (word, A5-728E): 0x12.. while the warning shows, 0x36.. at the title (a mode's
// picture), used only to tell the board's start from the title (title.cpp)
constexpr uint32_t kLayerControl = kVars - 0x728E;
// A game is on (byte at FF0D82: set as Start is taken, 0 again after the game over)
constexpr uint32_t kGameOn = 0xFF0D82;

// The ships: objects of 0x80 bytes at FF141C (player 1) and FF149C (player 2) (the AI of the enemies picks one by these
// two addresses, 019D6A): +00 in use (bit 7: shown), +10 across the picture (word, 0x20-0xE0: the ship's task keeps
// it there, 00C45A), +14 up the picture (word)
constexpr uint32_t kShip1 = 0xFF141C, kShipSize = 0x80;
constexpr uint32_t Ship(int n) { return kShip1 + static_cast<uint32_t>(n) * kShipSize; }
constexpr int kPlayers2 = 2;
// The picture's row a ship's x of 0 would be at (x runs 0x20 to 0xE0, the picture's rows 0 to 223)
constexpr int kPictureAcross = 16;

// Vitality (bytes): the most (A5-725C player 1, -725A player 2: the board's bars, 3 or 4 from switch B's bit 7 at
// 008542/008576) and what is left (A5-725B, -7259: 7F as a game begins, then the most; one taken at a hit, 00BDA4 and
// 00CFC0, and one for a Mega Crush, 00C2EA and 00D874: below 0 the ship is lost)
constexpr uint32_t kVitality = kVars - 0x725B, kVitalityMost = kVars - 0x725C;
constexpr uint32_t Vitality(int n) { return kVitality + 2 * static_cast<uint32_t>(n); }
constexpr uint32_t VitalityMost(int n) { return kVitalityMost + 2 * static_cast<uint32_t>(n); }

// The phase (byte, FF0D13): 2 a mission's card, 4 the stage being played, 6 its end (the stage-clear screen); found from a
// ladder run's changes (the card 320 frames, the stage some 17,000)
constexpr uint32_t kPhase = 0xFF0D13;
constexpr uint8_t kPhasePlay = 4;
// The stage: its place in the order (byte, A5-7204: 0 to 5, one more at each stage's end, 008458) and its mission (byte,
// A5-7253): the order is the missions [1, 2, 0, 3, 4, 5] (the table at 00847A gives the next, 008EDE the one a start
// at a place takes). 008E56 puts both as a game begins, and with free play the switch's stage select over them
constexpr uint32_t kStagePlace = kVars - 0x7204, kMission = kVars - 0x7253;
constexpr uint8_t kMissionOf[6] = {1, 2, 0, 3, 4, 5};
constexpr int kStages = 6;
// The scores (BCD longs: FF0DB6 player 1, FF0DBA player 2) and the difficulty's rank that rises as time passes (byte)
constexpr uint32_t kScore1 = kVars - 0x724A, kRank = 0xFF0E9E;
// The sound commands: 0054E6 hands the next of a queue (at A5-6F64, read place A5-72D4, write place A5-72D6) to the Z80
// (a word, the low byte the song or effect), when A5-72DD's bit 0 is set
constexpr uint32_t kSoundOut = 0x0054E6;
// Where a game's stage is set as it begins (008E8A: after the board's own put it, and the free play's stage select)
constexpr uint32_t kStageSet = 0x008E8A;
// The collision tests, each taking an object (A0: its box from +10 +14 and half sizes +24 +26, put by the scroll for the
// ones kept to the ground) against others by the box test at 001DB0: an enemy against the player's shots (001C9C, 001BB6),
// an object (an enemy's shot, or its body) against the two ships (001A9A, 001B50; 001D2E is never called)
constexpr uint32_t kEnemyTest = 0x001C9C, kEnemyTest2 = 0x001BB6, kShipTest = 0x001A9A, kShipTest2 = 0x001B50;

// 68000 code hooks
// 00BD9C and 00CFB8: a ship (A0) was hit this frame (its +07 byte, just cleared); the board's own test of the switches'
// invincibility is the next instruction, which skips the loss of vitality when the flag it reads is set
constexpr uint32_t kShip1Hit = 0x00BD9C, kShip2Hit = 0x00CFB8;
constexpr uint32_t kShip1Safe = 0x00BE14, kShip2Safe = 0x00D036;
// 00C2EA and 00D874: a Mega Crush takes a bar of vitality (the Mega Crush itself goes off all the same)
constexpr uint32_t kCrush1Taken = 0x00C2EA, kCrush2Taken = 0x00D874;

} // namespace cps2recomp::counter
