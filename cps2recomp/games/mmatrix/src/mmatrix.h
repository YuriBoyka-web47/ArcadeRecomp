// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TimeLincoln. Part of cps2recomp.
//
// Mars Matrix (mmatrix, USA 000412): names for what is known of the game's memory, with how each was found
// (PROGRESS.md has more). The game is Takumi's, like Giga Wing, but its code is not Giga Wing's: its settings are read
// through small routines (11A31C-11A428, a getter and a setter each), and a game is run by one object, the game's
// manager, always at FF4978 (its address is kept at FF009A), with a block of each player's variables in it.
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::mmatrix {

// --- the board's settings ---

// The settings record the settings memory keeps (FF00AE on), one byte an option of the test menu's Configuration pages
// (found by stepping each with Right and reading the record after each press):
//   +00 coin mode (0 1 coin 1 credit ... 0x12 free play)   +01 chute type   +02 continue (1 on, 0 off; on)
//   +03 monitor (flipped)   +04 demo sound (0 off, 1 on, 2 half; on)   +05 sound mode (1 QSound, 0 mono)
//   +07 difficulty (0-7, shown 1-8; 2)   +08 ships (1-6; 3)
// The test menu edits the record itself (its setters, 11A35A and on); the game reads the coin mode and the continue
// from it where it uses them (11A374, 11A350), and the difficulty and the ships from copies made as the board starts.
constexpr uint32_t kSettings = 0xFF00AE;
constexpr uint32_t kCoinMode = kSettings + 0x00, kSetContinue = kSettings + 0x02;
constexpr uint8_t kCoinModeFreePlay = 0x12;

// Where the game reads the coin mode for itself (the test menu reads it through its own table): 160538, as Start is
// taken (free play when 0x12), and 1606B4, as a coin is counted and the screens say FREE PLAY or CREDIT. Each is the
// instruction after the call, the coin mode in D0.
constexpr uint32_t kCoinModeRead1 = 0x16053E, kCoinModeRead2 = 0x1606BA;
// 162772: the continue read (D0: 0 off) as a game is lost, after the call that reads it
constexpr uint32_t kContinueRead = 0x162772;

// --- the game's manager ---

constexpr uint32_t kManager = 0xFF4978;
// What the manager is doing (word, +1C; it jumps on it): 0 the board's start (the warning), 2 the show (logos, story,
// title, demonstration, ranking) and waiting for Start, 4 a game's start (the lesson), 6 a stage played (and the
// continue), 8 between stages. Found by reading it through the show and a game.
constexpr uint32_t kMode = kManager + 0x1C;
enum : uint16_t {
    kModeBoardStart = 0x00,
    kModeShow = 0x02,
    kModeBegin = 0x04,
    kModePlay = 0x06,
    kModeBetween = 0x08,
};
// Credits (word, FF49A2: a coin adds them at 16080E; found from dumps after 1, 2, 3 coins)
constexpr uint32_t kCredits = kManager + 0x2A;

// --- the players ---

constexpr int kPlayers = 2;
// Each player's variables, 0x26 bytes apart (player 1's at FF49A4, player 2's at FF49CA):
//   +00 word: credits the player has used (1 at Start, one more at each continue)
//   +04 word: ships left (FF49A8: set from the ship stock at Start, 160BD8; one taken at a loss, 160C94; found from the
//       board's ship stock)
//   +06 six BCD bytes: the score (twelve digits, as the panel has them)
//   +10 BCD word: experience (EXP on the panel; the shot's LEVEL follows it)
//   +18 long: the player's ship (an object), 0 while there is none (cleared at a loss, 160C90)
constexpr uint32_t kPlayer1 = kManager + 0x2C, kPlayerSize = 0x26;
inline uint32_t Player(int n) {
    return kPlayer1 + kPlayerSize * static_cast<uint32_t>(n);
}
constexpr uint32_t kPlayerShips = 0x04, kPlayerScore = 0x06, kPlayerExp = 0x10, kPlayerShip = 0x18;
inline uint64_t Score(int n) {
    uint64_t value = 0;
    for (uint32_t k = 0; k < 6; k++) {
        const uint8_t b = Ram8(Player(n) + kPlayerScore + k);
        value = value * 100 + (b >> 4) * 10 + (b & 0xF);
    }
    return value;
}
// The ship the game copies the ship stock into as the board starts (FF499B; Start reads it); the difficulty's copy
// (FF499C). Found by starting the board with other settings and comparing the memory.
constexpr uint32_t kSetShips = 0xFF499B, kSetDifficulty = 0xFF499C;

// --- a ship ---

// The ships are objects (their place found from the player's pointer, +18 above). In each:
//   +12 word across, +16 word up (counted from the picture's foot, as in Giga Wing: the picture's row is 224 less it)
//   +52 word: hit (FFFF; 11E9E2 then blows the ship up and takes a ship from the player, 160C88)
//   +80 word: out of harm while not 0 (a new ship's first moments; 11EDE4 tests nothing then)
// 11EDE4 tests the ship's box, 6 x 8 from 3 left and 4 up of its place, against the enemies' shots (36210), which call
// 11EE2E for a hit; 11EE58 tests an enemy's body (A2) and marks the hit at 11EE76.
constexpr uint32_t kShipX = 0x12, kShipY = 0x16, kShipHitFlag = 0x52;
constexpr int kShipBoxLeft = 3, kShipBoxUp = 4, kShipBoxWidth = 6, kShipBoxHeight = 8;
constexpr uint32_t kShotHit = 0x11EE2E, kBodyHit = 0x11EE76, kBodyHitDone = 0x11EE7C;

// --- the enemies' shots and bodies ---

// The enemies' shots: a ring of objects (each's word +0 the next's place) from the one FF000C points at, back to it.
// Each shot is a point: +8 word across, +C word up. 36210 hits a ship whose box holds the point.
constexpr uint32_t kShots = 0xFF000C, kShotX = 0x08, kShotY = 0x0C;
// The bodies: a grid in the video memory (900000), cleared each frame (31CD4 calls 11983C) and filled as the objects
// run (119898). 900000 holds 16 x 16 words, one for each 32 x 32 square of places (word (y & 1E0) + (x & 1E0) / 16):
// each the first of the square's links (FFFF: none). Each link, at 900202 + its word, is a word giving its box's offset
// from 900202 and a word giving the next link's (negative: the last). A box: +0 long the object, +4 word across, +6 word
// up, +8 width, +A height. 1199FA tests a ship's place against the boxes in its square, and 11EE58 counts a box as a
// body that hits when its object's byte +8 has bits 6 and 1 set. The others are the ships' own and the enemies a
// ship flies through (most of them: 20 the ground's, 60 the others; 10 the ships').
constexpr uint32_t kGrid = 0x900000, kGridLinks = 0x900202;
constexpr int kGridSquares = 256;
constexpr uint32_t kBoxObject = 0x00, kBoxX = 0x04, kBoxY = 0x06, kBoxWidth = 0x08, kBoxHeight = 0x0A;
constexpr uint32_t kObjectFlags = 0x08;
constexpr uint8_t kObjectHurts = 0x42;

// --- the stages ---

// The stage (word, FF0BA2: 0-5). A game's start puts it at 0 (160126 clears it, then 160180 calls 14C464 with D0 = 0,
// which sets it and loads the stage's pictures); 160322 counts it on after a stage, and after the sixth the ending
// comes (1602F6). Found from dumps through stages 1 and 2 and the code that reads it (14D076).
constexpr uint32_t kStage = 0xFF0BA2;
constexpr int kStages = 6;
constexpr uint32_t kFirstStage = 0x160180;

// The boss's clock: the seconds on the panel while a boss is fought (BCD word, +7C of the manager, FF49F4), made by
// 1603EA from the boss's own count each time a boss's code calls it (every frame or two while the boss is fought: found
// by watching the panel's number count down, every 64 frames). The port watches the call (game.cfg's watches).
constexpr uint32_t kBossClockCall = 0x1603EA;
constexpr uint32_t kBossSeconds = kManager + 0x7C;

} // namespace cps2recomp::mmatrix
