// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Alien vs. Predator: a fourth player. The game is made for three: it keeps three player records of 0x100 from FF8380
// and walks them three at a time, and much of its code is written out once for each player. The board reads a fourth
// player's stick, buttons, Start and coin all the same (the program copies them to A5+6A and A5+60 bits 3 and 7), so
// what is missing is all in the program. Chosen as the player mode (A5+1CE, game.cpp): 3 four with a chute each, 4
// four on one chute, from the Board page or the board's own test menu.
//
// - The record after the third, FF8680, is the start of a pool of 24 objects of 0x80 (to FF927F), named only by its
//   base: with four players the pool is at FFF400-FFFFFF instead (never used), FF8680 is the fourth record, and the
//   rest of the old pool is spare RAM for what the fourth needs of its own (kSpare).
// - The loops over the records count four (kLoops); what is done for each of three in turn is done for the fourth
//   (joining, the controls, being drawn, the coins, tables by place, enemies choosing whom to go for...).
// - The panels at the top: the game draws the fourth's past the picture, and the screen shown is a copy with four
//   panels of 12 columns where the game has three of 16 (ShowCopy, PutTogether); the end of a round's results too.
// - The character select, at the start and when joining in play: any character no one has chosen yet can be
//   highlighted, the first to choose one has it.
// - Its own tiles (a "4P" label, the names, "CONTINUE" in 12 columns) are added to the graphics (AddFourTiles).
//
// With three players or two, none of this does anything but the test menu's two more modes: the game runs as the
// board does.
#include "avsp.h"
#include "hook_calls.h"
#include "state.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <vector>

namespace cps2recomp {

bool FeaturesPure(); // game.cpp

namespace {
    using namespace avsp;

    bool g_four = false;
    // The test menu's Players (A5+1CE) for four: a chute each, one chute (game.cpp's kFourChutes, kFourOneChute)
    constexpr uint8_t kModeFourChutes = 3, kModeFourOneChute = 4;

    // Whether an address register holds player N's record: the game has them from lea (00FFxxxx) and from movea.w of
    // its word pointers (FFFFxxxx)
    bool IsRecord(uint32_t a, int n) {
        return (a & 0xFFFFFF) == Player(n);
    }
    // The place (0-3) of the player whose record an address register holds; -1 if none
    int RecordPlace(uint32_t a) {
        for (int p = 0; p < 4; p++) {
            if (IsRecord(a, p)) {
                return p;
            }
        }
        return -1;
    }

    constexpr uint32_t kPool = kVars + 0x7400; // (FFF400: the pool of 24 objects of 0x80, with four players)
    constexpr uint32_t kStarters = kVars + 0x1BF; // (byte: who pressed Start for a new game, a bit each)
    // With four players the pool's old place after the fourth record, FF8780-FF927F, is free: the port keeps there what
    // the fourth player needs that the program has only three of (made from the others' when it is needed)
    constexpr uint32_t kSpare = kVars + 0x800;
    // Everything the port keeps is there (work RAM: in save states, and the same when online play runs frames again)
    constexpr uint32_t kGrab = kSpare + 0x200;      // the grab's pointer, and its distance at +6 (GrabFour)
    constexpr uint32_t kOwn = kSpare + 0x210;       // tables of one entry by place: the fourth's entries (kMoved)
    constexpr uint32_t kTagIndex = kSpare + 0x240;  // the HUD's tag: a word, as A5-6194's (where its queue is up to)
    constexpr uint32_t kTagState = kSpare + 0x250;  // ... 16 bytes as A5-618E's (the tag's state)
    constexpr uint32_t kTagQueue = kSpare + 0x300;  // ... 0x100 as A5-6496's (the enemies it hit, 32 of 8 bytes)
    constexpr uint32_t kHeading = kSpare + 0x400;   // "   4P RESULTS   " (HeadingFour)
    constexpr uint32_t kTitleText = kSpare + 0x420; // the title's "UP TO FOUR PLAYERS" (TitleFour)
    constexpr uint32_t kCalled = kSpare + 0x480;    // a byte for each place a hook calls the game's code from (below)
    constexpr uint32_t kKeptA4 = kSpare + 0x4A0;    // longs: the results' columns' A4 (ColumnFour)
    constexpr uint32_t kHighScore = kSpare + 0x4C0; // the fourth's new high score, a long, and its character, a byte
    constexpr uint32_t kHighChar = kSpare + 0x4C4;  // (HighScoreFour)
    constexpr uint32_t kChute4 = kSpare + 0x4D0;    // the fourth's coin chute's record, with a chute each (ChutesFour)
    constexpr uint32_t kChosen = kSpare + 0x4E0;    // a byte for each player: chosen at the character select
    constexpr uint32_t kModeText = kSpare + 0x500;  // the test menu's words for the four players' modes (ModeWords)
    constexpr uint32_t kTitleSeen = kSpare + 0x520; // frames left in which the title's coin letters were last seen (PutCredits)
    constexpr uint32_t kScriptShared = kSpare + 0x521; // a bit for each player walking the third slot's scene script too (SceneScriptFour)
    // A hook that calls the game's code for the fourth as a bsr would (hook_calls.h's RunAsBsr) keeps in kCalled + n
    // that it has, until the call is back
    enum : uint32_t { kCalledJoin = 0, kCalledForEach = 1, kCalledPanel = 8, kCalledColumn = 16 };
    bool Running(uint32_t n) {
        return Ram8(kCalled + n) != 0;
    }

    // A count of 2 (the third player's) set for a loop over the records: 3 instead. The instruction is moveq (2
    // bytes) or move.w #2 (4): the register, and its flags, as the instruction would leave them with 3.
    struct Loop {
        uint32_t address;
        uint8_t reg, size;
    };
    constexpr Loop kLoops[] = {
        {HookAt(0x004E58), 6, 2}, {HookAt(0x008BD4), 6, 2}, {HookAt(0x00CB1A), 6, 2}, {HookAt(0x00CCF8), 6, 2},
        {HookAt(0x017022), 3, 2}, {HookAt(0x0194EA), 7, 2}, {HookAt(0x01CB26), 7, 2}, {HookAt(0x01CB9E), 6, 2},
        {HookAt(0x01CC3E), 7, 2}, {HookAt(0x01CCA8), 6, 2}, {HookAt(0x01CEAA), 6, 2}, {HookAt(0x020A24), 6, 2},
        {HookAt(0x021F2C), 5, 2}, {HookAt(0x021F52), 6, 2}, {HookAt(0x021F7C), 6, 2}, {HookAt(0x021FB2), 6, 2},
        {HookAt(0x0374C2), 1, 2}, {HookAt(0x03750A), 1, 2}, {HookAt(0x03756A), 2, 2}, {HookAt(0x037728), 6, 2},
        {HookAt(0x03A396), 6, 2}, {HookAt(0x03A4D0), 6, 2}, {HookAt(0x03A5EC), 6, 2}, {HookAt(0x03B4A2), 6, 2},
        {HookAt(0x03BE6A), 6, 2}, {HookAt(0x03BFFC), 6, 2}, {HookAt(0x03C082), 6, 2}, {HookAt(0x03C200), 6, 2},
        {HookAt(0x03C262), 6, 2}, {HookAt(0x03C2A8), 6, 2}, {HookAt(0x03C2D6), 6, 2}, {HookAt(0x03FF04), 4, 2},
        {HookAt(0x04017E), 6, 2}, {HookAt(0x041906), 6, 2}, {HookAt(0x041B2A), 4, 2}, {HookAt(0x041DB8), 6, 2},
        {HookAt(0x04208A), 6, 2}, {HookAt(0x043658), 6, 2}, {HookAt(0x044C3C), 4, 2}, {HookAt(0x044EB6), 6, 2},
        {HookAt(0x0465B2), 6, 2}, {HookAt(0x0468D4), 6, 2}, {HookAt(0x0469A4), 2, 2}, {HookAt(0x048AB2), 6, 2},
        {HookAt(0x048EA4), 6, 2}, {HookAt(0x048F60), 4, 2}, {HookAt(0x049084), 6, 2}, {HookAt(0x04AAA8), 6, 2},
        {HookAt(0x04ACFA), 6, 4}, {HookAt(0x04AEA8), 6, 2}, {HookAt(0x04CC4E), 0, 2}, {HookAt(0x04CF18), 6, 4}, {HookAt(0x04D0B2), 6, 4},
        {HookAt(0x04D292), 6, 4}, {HookAt(0x04D334), 6, 4}, {HookAt(0x04D3B6), 3, 2}, {HookAt(0x053380), 6, 2},
        {HookAt(0x053400), 6, 2}, {HookAt(0x053DD4), 6, 2}, {HookAt(0x0540F2), 6, 2}, {HookAt(0x05414C), 6, 2},
        {HookAt(0x055544), 6, 2}, {HookAt(0x055862), 6, 2}, {HookAt(0x0558BC), 6, 2}, {HookAt(0x056C66), 6, 2},
        {HookAt(0x057536), 1, 2}, {HookAt(0x05757E), 1, 2}, {HookAt(0x0575C0), 1, 2}, {HookAt(0x057696), 6, 2},
        {HookAt(0x0576C0), 6, 2}, {HookAt(0x058C00), 6, 2}, {HookAt(0x05EEE0), 6, 2}, {HookAt(0x05EF4C), 6, 2},
        {HookAt(0x05EFCA), 6, 2}, {HookAt(0x05F344), 1, 2}, {HookAt(0x05F416), 2, 2}, {HookAt(0x05F4A2), 2, 2},
        {HookAt(0x05F4E6), 3, 2}, {HookAt(0x05F5B6), 2, 2}, {HookAt(0x0600C2), 6, 4}, {HookAt(0x060E94), 6, 2},
        {HookAt(0x0612A2), 6, 2}, {HookAt(0x06216A), 6, 2}, {HookAt(0x06233E), 6, 2}, {HookAt(0x062B20), 6, 2},
        {HookAt(0x063AB2), 6, 2}, {HookAt(0x063CD2), 6, 4}, {HookAt(0x063E22), 6, 2}, {HookAt(0x066042), 6, 2},
        {HookAt(0x066262), 6, 4}, {HookAt(0x0663B2), 6, 2}, {HookAt(0x0686AC), 6, 2}, {HookAt(0x0689B2), 2, 2}, {HookAt(0x069D5A), 0, 2},
        {HookAt(0x06A024), 6, 4}, {HookAt(0x06A1BE), 6, 4}, {HookAt(0x06A39E), 6, 4}, {HookAt(0x06A440), 6, 4},
        {HookAt(0x06A4C2), 3, 2}, {HookAt(0x06E460), 6, 2}, {HookAt(0x072B48), 6, 2}, {HookAt(0x072BC8), 6, 2},
        {HookAt(0x07BFFA), 1, 2}, {HookAt(0x080758), 6, 2}, {HookAt(0x084E40), 6, 2}, {HookAt(0x09843E), 6, 2},
        {HookAt(0x09E24E), 6, 2}, {HookAt(0x09E382), 6, 2}, {HookAt(0x09E4A6), 6, 2}, {HookAt(0x0A06A2), 6, 2},
        {HookAt(0x0A10B0), 6, 2}, {HookAt(0x0A4C56), 6, 2}, {HookAt(0x0ACE98), 6, 2}, {HookAt(0x0ACEBC), 6, 2},
        {HookAt(0x0ACEE4), 6, 2}, {HookAt(0x0ACF2C), 6, 2}, {HookAt(0x0ACF50), 6, 2}, {HookAt(0x0ACF78), 6, 2},
        {HookAt(0x0AD0AA), 6, 2}, {HookAt(0x0AD134), 4, 2}, {HookAt(0x0AD15E), 4, 2}, {HookAt(0x0AD216), 6, 2},
        {HookAt(0x0AD2D6), 6, 2}, {HookAt(0x0AD548), 6, 2}, {HookAt(0x0B0C28), 6, 2}, {HookAt(0x0B0C64), 6, 2},
        {HookAt(0x0B1924), 4, 2}, {HookAt(0x0BC8E2), 6, 2},
    };

    bool FourLoop(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const Loop &loop : kLoops) {
            if (loop.address != c.pc) {
                continue;
            }
            if (loop.size == 2) {
                c.d[loop.reg] = 3; // (moveq: the whole register)
                c.flagN = c.flagZ = c.flagV = c.flagC = false;
            } else {
                SetWord(c, loop.reg, 3);
            }
            c.pc += loop.size;
            c.cycles += loop.size == 2 ? 4 : 8;
            return true;
        }
        return false;
    }

    // lea 0x680(a5),aN: the pool's base (017306 and 01B854 into A6, 07C05E into A0)
    bool PoolIn(M68K &c, int reg) {
        if (!g_four) {
            return false;
        }
        c.a[reg] = kPool;
        c.pc += 4;
        c.cycles += 8;
        return true;
    }
    bool PoolSetUp(M68K &c) {
        return PoolIn(c, 6);
    }
    bool PoolRun(M68K &c) {
        return PoolIn(c, 6);
    }
    bool PoolLook(M68K &c) {
        return PoolIn(c, 0);
    }

    // --- Coins. 001214 reads the board's switches into A5+60 (Start buttons in bits 0-3, coins in 4-7; the frames
    // before shifted along to 61-63), and 001526 counts the first three coins only: player 4's (bit 7) is let fall.
    // On one chute every coin pays into the same credits, so player 4's counts as player 1's; with a chute each it is
    // counted in a fourth chute's record (kChute4, below).
    bool CoinFour(M68K &c) { // 0012D2, after the switches are read
        if (g_four && Ram8(kOneChute) != 0) {
            const uint8_t switches = Ram8(kVars + 0x60);
            if (switches & 0x80) {
                SetRam8(kVars + 0x60, static_cast<uint8_t>(switches | 0x10));
            }
        }
        return false;
    }

    // --- A chute each, and four. Each chute has a record of 8 bytes (A5+186, 18E, 196: +1 coins in, +2 coins for
    // a credit, +3 credits for them, +4 a time, +5 the coin switch's last four frames, +6 credits), made by 001526 and
    // counted by 00163A (A6 the record) for each, after which A5+19E on are other things: the fourth's is here, counted
    // by the game's own 00163A after the others' (0015E4).
    bool FourChutes() {
        return g_four && Ram8(kOneChute) == 0 && Ram8(kTwoPlayers) == 0;
    }
    bool ChutesFour(M68K &c) { // 0015E4
        if (!FourChutes()) {
            return false;
        }
        SetRam8(kChute4 + 2, Ram8(kVars + 0x188)); // (as many coins for as many credits as the first's)
        SetRam8(kChute4 + 3, Ram8(kVars + 0x189));
        uint8_t frames = 0;
        for (uint32_t at : {0x63u, 0x62u, 0x61u, 0x60u}) { // (bit 7: the fourth's coin, the oldest first)
            frames = static_cast<uint8_t>((frames << 1) | (Ram8(kVars + at) >> 7));
        }
        SetRam8(kChute4 + 5, frames);
        CallKeeping(c, 0x00163A, [&] { c.a[6] = kChute4; });
        return false;
    }
    bool ServiceCreditFour(M68K &c) { // 001634: the service switch's credit, one each
        if (FourChutes() && Ram8(kChute4 + 6) < 9) {
            SetRam8(kChute4 + 6, static_cast<uint8_t>(Ram8(kChute4 + 6) + 1));
        }
        return false;
    }
    bool AnyCoinFour(M68K &c) { // 00478C: the attract mode leaves for the title on a credit or a coin in any chute
        if (FourChutes() && (Ram8(kChute4 + 6) | Ram8(kChute4 + 1)) != 0) {
            c.flagZ = false;
        }
        return false;
    }
    bool CreditsSumFour(M68K &c) { // 001762: the credits of all the chutes, in D0
        if (FourChutes()) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] + Ram8(kChute4 + 6)));
        }
        return false;
    }
    bool CreditsClearFour(M68K &c) { // 0053DE (free play: a start takes them all), 0B3C3C (the test menu left)
        if (g_four) {
            for (uint32_t n = 0; n < 8; n++) {
                SetRam8(kChute4 + n, 0);
            }
        }
        return false;
    }
    // The record of the chute of a player joining or continuing (A6), from its place (lea 0x186(a5),a4 and then
    // lea 0(a4,d0.w),a4): whether it has credits, for the panel's "INSERT COIN" or "PRESS START", and paying
    constexpr uint32_t kJoinChutes[] = {HookAt(0x00E6E4), HookAt(0x00E73A), HookAt(0x00E782), HookAt(0x00E7DC),
                                        HookAt(0x00E834), HookAt(0x00ECAA), HookAt(0x00ED00), HookAt(0x00EE84),
                                        HookAt(0x00EF0E)};
    bool JoinChuteFour(M68K &c) {
        if (FourChutes() && IsRecord(c.a[6], 3)) {
            c.a[4] = kChute4;
        }
        return false;
    }

    // --- The controls. 0166AC gives each record its player's stick and buttons each frame (+EE, and +EF the frame
    // before's) from the board's (A5+64, 66, 68): the first three's. Player 4's are read too, into A5+6A (001214).
    // (In the attract mode's demonstration, A5+1B0, they come from recordings, of three.)
    bool ControlsFour(M68K &c) { // 0166D8, the rts after the third's
        if (g_four) {
            const uint32_t p = Player(3);
            SetRam8(p + 0xEF, Ram8(p + 0xEE));
            SetRam8(p + 0xEE, Ram8(kVars + 0x6A));
        }
        return false;
    }

    // --- Being drawn. 0AA9A2 puts each player that is in play and shown (+00, +01) on the list of what is drawn this
    // frame (words, A5+6E7A going down, A5+6E91 counting them): the first three.
    bool DrawFour(M68K &c) { // 0AA9F6, A2 the list's end
        if (g_four) {
            const uint32_t p = Player(3);
            if (Ram8(p) != 0 && Ram8(p + 1) != 0) {
                c.a[2] -= 2;
                SetRam16(c.a[2], static_cast<uint16_t>(p));
                SetRam8(kVars + 0x6E91, static_cast<uint8_t>(Ram8(kVars + 0x6E91) + 1));
            }
        }
        return false;
    }

    // --- Cleared with the others'. 017612 clears the three records (a new game, after the attract mode's), and 01BC44
    // each frame their +74 (a word)
    bool ClearFour(M68K &c) { // 01762E, the rts
        if (g_four) {
            for (uint32_t at = 0; at < 0x100; at += 2) {
                SetRam16(Player(3) + at, 0);
            }
        }
        return false;
    }
    bool ClearFour74(M68K &c) { // 01BC50, after the third's
        if (g_four) {
            SetRam16(Player(3) + 0x74, 0);
        }
        return false;
    }

    // --- How many play. 00843E counts the players in play (A5+1AF, one bit each) from a table of eight, into A5+20E,
    // which then picks tables of three entries all over (how hard the enemies are, the end of a round's results): with
    // player 4 in, the mask is past the table. So the count is counted, and four is taken as three: four players
    // meet the enemies three would, and the results show three of them.
    bool CountPlayers(M68K &c) { // 00843E (move.b $8402(pc,d0.w),0x20E(a5))
        if (!g_four) {
            return false;
        }
        int count = 0;
        for (uint8_t mask = Ram8(kVars + 0x1AF) & 0xF; mask; mask &= mask - 1) {
            count++;
        }
        SetRam8(kVars + 0x20E, static_cast<uint8_t>(count < 3 ? count : 3));
        c.flagZ = count == 0;
        c.flagN = c.flagV = c.flagC = false;
        c.pc += 6;
        c.cycles += 18;
        return true;
    }

    // --- Joining at the title. 0051B4 takes the Start buttons newly pressed (A5+60 against A5+61, the frame before)
    // and keeps the first three's (andi.b #7,d0); a credit (A5+18C, one chute) is taken for each that can pay
    // (one more each for the board's "2 to start", A5+1BA), and those that paid are D2's bits. With free play set on
    // the board (A5+1B6) it takes every Start held (0051AA, andi.w #7,d2).
    bool StartsFree(M68K &c) { // 0051AA
        if (!g_four) {
            return false;
        }
        SetWord(c, 2, static_cast<uint16_t>(c.d[2] & 0xF)); // (andi.w #F)
        c.pc += 4;
        c.cycles += 8;
        return true;
    }
    bool StartsPressed(M68K &c) { // 0051BE
        if (!g_four) {
            return false;
        }
        SetByte(c, 0, static_cast<uint8_t>(c.d[0] & 0xF)); // (andi.b #F)
        c.pc += 4;
        c.cycles += 8;
        return true;
    }
    // BCD bytes, as sbcd does them: a - b, and whether it went below 0
    uint8_t BcdLess(uint8_t a, uint8_t b, bool &borrow) {
        int low = (a & 0xF) - (b & 0xF), high = (a >> 4) - (b >> 4);
        if (low < 0) {
            low += 10;
            high--;
        }
        borrow = high < 0;
        if (borrow) {
            high += 10;
        }
        return static_cast<uint8_t>((high << 4) | low);
    }
    bool StartsPaid(M68K &c) { // 005278: the fourth's Start, paid as the others' are (one chute, or its own)
        if (!g_four || !(c.d[0] & 8)) {
            return false;
        }
        const uint32_t credits = Ram8(kOneChute) != 0 ? kCredits : kChute4 + 6;
        bool borrow = false;
        const uint8_t cost = static_cast<uint8_t>(1 + Ram8(kVars + 0x1BA));
        const uint8_t left = BcdLess(Ram8(credits), cost, borrow);
        if (!borrow) {
            SetRam8(credits, left);
            c.d[2] |= 8;
        }
        return false;
    }
    // 005388: the players who joined have been given their places (+D1, 0-2) and their state (+D0 2)
    bool StartsTaken(M68K &c) {
        if (!g_four) {
            return false;
        }
        SetRam8(Player(3) + 0xD1, 3);
        if (Ram8(kStarters) & 8) {
            SetRam8(Player(3) + 0xD0, 2);
            CallKeeping(c, 0x003F92); // (the board's count of plays)
        }
        return false;
    }

    // --- The game's start. 0081C6 gives each record its place (+D1) and each who joined its number (+02), state (+D0
    // 2, +D4 6) and a count (+FD), with the count of players (A5+21E) and of plays (A5+1B4); 008274 is its rts.
    bool GameSetUp(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint32_t p = Player(3);
        SetRam8(p + 0xD1, 3);
        if (Ram8(kStarters) & 8) {
            SetRam8(p + 0x02, 3);
            SetRam8(p + 0xD0, 2);
            SetRam8(p + 0xD4, 6);
            SetRam8(p + 0xFD, static_cast<uint8_t>(Ram8(p + 0xFD) + 1));
            SetRam16(kVars + 0x21E, static_cast<uint16_t>(Ram16(kVars + 0x21E) + 1));
            SetRam16(kVars + 0x1B4, static_cast<uint16_t>(Ram16(kVars + 0x1B4) + 1));
            if (Ram8(kVars + 0x1DE) != 0) {
                CallKeeping(c, 0x018C62, [&] { c.d[0] = 1; });
            }
        }
        return false;
    }
    // 0082FC puts each who joined in play (+00 1, +E4 cleared, 0212F8 with the record in A6, D1 0xC0); 00834C follows
    bool GameStarts(M68K &c) {
        if (!g_four || !(Ram8(kStarters) & 8)) {
            return false;
        }
        const uint32_t p = Player(3);
        SetRam8(p + kInPlay, 1);
        SetRam16(p + 0xE4, 0);
        SetRam16(p + 0xE6, 0);
        CallKeeping(c, 0x0212F8, [&] { c.a[6] = p; }); // (D1 as the third's call left it, as for each after the first)
        return false;
    }

    // --- Joining later. A task (00E658) runs each record's own state for joining (00E68C, by +D4: "insert coin",
    // "press start", taking a credit) for the first, the second and, unless only two can play (A5+1C6), the third;
    // 00E680 follows them. The fourth's is called here as the game calls the others' (a bsr, back to 00E680), not by
    // Call: a state can wait for the next frame, and a task that waits has to be the game's own code.
    bool JoinStates(M68K &c) {
        if (!g_four || Ram8(kTwoPlayers) != 0) {
            return false;
        }
        if (!Running(kCalledJoin)) {
            c.a[6] = Player(3); // (A6 is the third's here, and 00E680 does not read it)
        }
        return RunAsBsr(c, kCalled + kCalledJoin, 0x00E68C);
    }
    // 00EF14: whether the record's player (A6) has just pressed Start, its bit in D1 from its place (+D1): 0, 1 or 2,
    // anything not 0 or 2 taken for 1. The fourth's is bit 3.
    bool JoinStart(M68K &c) { // 00EF2E
        if (g_four && Ram8(c.a[6] + 0xD1) == 3) {
            SetLow8(c.d[1], 3);
        }
        return false;
    }

    // --- Character select. 01E2F4 makes a cursor object (kind 0D, from the pool at FFB680) for each player, the third
    // first (D0 2 down to 0, its record in A1 from FF8580), if three are free (A5+6E89). Four with four players.
    bool Cursors(M68K &c) {
        if (!g_four) {
            return false;
        }
        if (Ram8(kVars + 0x6E89) < 4) {
            c.pc = 0x01E342;
        } else {
            SetLow16(c.d[0], 3);
            c.a[1] = Player(3);
            c.pc = 0x01E302;
        }
        c.cycles += 20;
        return true;
    }
    // (the players' own are 0F, 0D and 0E, which stay; 09, at the select screen, is a red one laid out as those are: in
    // play it is something else, and the fourth's cursor is drawn in kInPlayColour there, FourObjects)
    constexpr uint8_t kLabelColour = 0x09;

    // --- A dropped weapon (09E22A): its owner is looked for among the records by character (+D2, D6 2 down to 0: four
    // with kLoops, the place in D5), and if found two objects of kind 16 follow it: the owner's label with an arrow (+3 the
    // place: 07B766's animations, the fourth's an animation of something else) and the character's sign, in the
    // owner's colour (09E2F4: 0F, 0C, 0E). The fourth's are the first's label, in its own colour (made "4P": FourObjects).
    bool WeaponLabel(M68K &c) { // 09E28E, after the label's +3
        if (g_four && (c.d[5] & 0xFF) == 3) {
            SetRam8(c.a[4] + 3, 0);
            SetRam8(c.a[4] + 0xD, 1);
            SetRam8(c.a[4] + 0xE, kLabelColour);
        }
        return false;
    }
    bool WeaponSign(M68K &c) { // 09E2E2 (move.b $9E2F4(pc,d5.w),0xE(a4))
        if (!g_four || (c.d[5] & 0xFF) != 3) {
            return false;
        }
        SetRam8(c.a[4] + 0xE, kLabelColour);
        c.pc += 6;
        c.cycles += 18;
        return true;
    }
    // --- The test menu's Players (A5+1CE, kept in the board's settings memory): 0 three players with a chute each,
    // 1 three on one chute, 2 two; changed by 0B51B2 (0 to 2, round), shown by 0B51DA (24 letters from 0B51FC, 32 a
    // mode), and kept by the settings memory if not past 2 (00405C). 3 and 4 too: four with a chute each, four on one
    // chute (game.cpp's PutChoices makes them so).
    // (only without Pure: that is the board exactly, three modes, and a four in its memory the factory's again)
    bool ModesDown(M68K &c) { // 0B51C0 (moveq #2,d1: below 0)
        if (FeaturesPure()) {
            return false;
        }
        SetLow8(c.d[1], kModeFourOneChute);
        c.pc += 2;
        c.cycles += 4;
        return true;
    }
    // (cmpi.b #4: the flags)
    void CompareToLast(M68K &c, uint8_t mode) {
        c.flagZ = mode == kModeFourOneChute;
        c.flagC = mode < kModeFourOneChute;
        c.flagN = static_cast<int8_t>(mode - kModeFourOneChute) < 0;
        c.flagV = false;
    }
    bool ModesUp(M68K &c) { // 0B51CA (cmpi.b #2,d1: past the last)
        if (FeaturesPure()) {
            return false;
        }
        CompareToLast(c, static_cast<uint8_t>(c.d[1]));
        c.pc += 4;
        c.cycles += 8;
        return true;
    }
    bool ModeKept(M68K &c) { // 00405C (cmpi.b #2,5(a0): a mode past it is the factory's again; 4 here)
        if (FeaturesPure()) {
            return false;
        }
        CompareToLast(c, Ram8(c.a[0] + 5));
        c.pc += 6;
        c.cycles += 16;
        return true;
    }
    bool ModeWords(M68K &c) { // 0B51F0 (lsl.w #5,d1, the mode's words: from 0B51FC)
        const uint8_t mode = static_cast<uint8_t>(c.d[1]);
        if (FeaturesPure() || mode < kModeFourChutes) {
            return false;
        }
        const char *words = mode == kModeFourChutes ? "4 PLAYERS 4 CHUTERS MODE" : "4 PLAYERS 1 CHUTER  MODE";
        for (uint32_t n = 0; n < 24; n++) {
            SetRam8(kModeText + n, static_cast<uint8_t>(words[n]));
        }
        c.a[1] = kModeText;
        SetLow8(c.d[2], 0x17);
        c.pc = 0x0B4F08;
        c.cycles += 30;
        return true;
    }
    // --- Choosing with four. A cursor (A6; its player's record in A3, the character at +D2) can only be where no other
    // cursor is (A5+1CC, a bit for each character with a cursor on it): with four players all four characters always
    // have one and none can move. With four, a cursor can go to any character not taken yet (a player who has chosen:
    // +3 of a record whose bit is in A5+1BF), and the first to choose a character has it; a choice of one already
    // taken does nothing, and the time running out gives one not taken; the others on a character chosen go to the
    // next not taken (ChosenMovesFour). A5+1CC is made again from where the cursors are after each move, as the game
    // wants it when the choosing is done (the characters in play).
    // (who has chosen, a byte each, kChosen: set as each choice is made, 0798C4, not +3, which the time running out
    // sets for all at once before each is made in turn)
    uint8_t TakenFour(uint32_t self) {
        uint8_t taken = 0;
        for (int p = 0; p < 4; p++) {
            const uint32_t record = Player(p);
            if ((Ram8(kStarters) & (1 << p)) && record != self && Ram8(kChosen + static_cast<uint32_t>(p)) != 0) {
                taken = static_cast<uint8_t>(taken | (1 << (Ram8(record + kCharacter) & 3)));
            }
        }
        return taken;
    }
    void CursorsHereFour() {
        uint8_t here = 0;
        for (int p = 0; p < 4; p++) {
            if (Ram8(kStarters) & (1 << p)) {
                here = static_cast<uint8_t>(here | (1 << (Ram8(Player(p) + kCharacter) & 3)));
            }
        }
        SetRam8(kVars + 0x1CC, here);
    }
    // The cursors on one character side by side (1: in the middle, 2: left and right, 3: two over one, 4: two over two,
    // by player): each cursor (an object of kind 0D among the 32 of 0x80 at A5+3680) is put at its character's place
    // (0799C8: +10 x, +14 y, up the larger) by the game as it moves; these are moved from there each frame
    constexpr uint32_t kObjects = kVars + 0x3680;
    void SpreadCursorsFour() {
        // (0799D8's places, 4 lower: in the portraits' middle, not over their tops)
        static const int16_t kPlaces[4][2] = {{0x40, 0xA0 - 4}, {0x140, 0xA0 - 4}, {0x140, 0x38 - 4}, {0x40, 0x38 - 4}};
        static const int8_t kSpread[4][4][2] = {
            {{0, 0}},
            {{-20, 0}, {20, 0}},
            {{-20, 8}, {20, 8}, {0, -10}},
            {{-20, 8}, {20, 8}, {-20, -10}, {20, -10}},
        };
        uint32_t cursors[4];
        int count = 0;
        for (uint32_t n = 0; n < 32 && count < 4; n++) {
            const uint32_t object = kObjects + n * 0x80;
            // (the cursors of those not in are there too, hidden: they don't count)
            if (Ram8(object) != 0 && Ram8(object + 2) == 0x0D && Ram8(object + 3) < 4 &&
                (Ram8(kStarters) & (1 << Ram8(object + 3)))) {
                cursors[count++] = object;
            }
        }
        for (int i = 0; i < count; i++) {
            const uint32_t record = 0xFF0000u | Ram16(cursors[i] + 0x26);
            const uint8_t character = Ram8(record + kCharacter) & 3;
            int many = 0, rank = 0;
            for (int j = 0; j < count; j++) {
                if ((Ram8((0xFF0000u | Ram16(cursors[j] + 0x26)) + kCharacter) & 3) == character) {
                    many++;
                    rank += Ram8(cursors[j] + 3) < Ram8(cursors[i] + 3) ? 1 : 0;
                }
            }
            SetRam16(cursors[i] + 0x10, static_cast<uint16_t>(kPlaces[character][0] + kSpread[many - 1][rank][0]));
            SetRam16(cursors[i] + 0x14, static_cast<uint16_t>(kPlaces[character][1] + kSpread[many - 1][rank][1]));
        }
    }
    bool SpreadFour(M68K &c) { // 07982E (a cursor put at its first character), 0798EE (each move's frame)
        if (g_four) {
            const int place = RecordPlace(c.a[3]);
            if (c.pc == 0x07982E && place >= 0) {
                SetRam8(kChosen + static_cast<uint32_t>(place), 0);
            }
            SpreadCursorsFour();
        }
        return false;
    }
    bool MoveFour(M68K &c) { // 079892 (btst d1,0x1CC(a5): whether the character moved to has a cursor)
        if (!g_four) {
            return false;
        }
        c.flagZ = !(TakenFour(c.a[3] & 0xFFFFFF) & (1 << (c.d[1] & 7)));
        c.pc += 4;
        c.cycles += 16;
        return true;
    }
    bool CursorMovedFour(M68K &c) { // 0798A4, after the move
        if (g_four) {
            CursorsHereFour();
        }
        return false;
    }
    bool ChooseFourPlayers(M68K &c) { // 0798B0: chosen (a button, or the time's up: +3 already set)
        if (!g_four) {
            return false;
        }
        const uint32_t self = c.a[3] & 0xFFFFFF;
        const uint8_t taken = TakenFour(self);
        const uint8_t character = Ram8(self + kCharacter) & 3;
        if (!(taken & (1 << character))) {
            return false;
        }
        if (Ram8(self + 3) == 0) {
            c.pc = 0x0798E6; // (a button: taken already, nothing)
            c.cycles += 20;
            return true;
        }
        for (uint8_t n = 0; n < 4; n++) { // (the time's up: the first not taken)
            if (!(taken & (1 << n))) {
                SetRam8(self + kCharacter, n);
                break;
            }
        }
        CursorsHereFour();
        return false;
    }
    // A character chosen (0798C4: +3 set): the others on it who have not chosen go to the next one not taken
    bool ChosenMovesFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint32_t self = c.a[3] & 0xFFFFFF;
        const uint8_t character = Ram8(self + kCharacter) & 3;
        if (RecordPlace(self) >= 0) {
            SetRam8(kChosen + static_cast<uint32_t>(RecordPlace(self)), 1);
        }
        for (int p = 0; p < 4; p++) {
            const uint32_t record = Player(p);
            if (!(Ram8(kStarters) & (1 << p)) || record == self || Ram8(kChosen + static_cast<uint32_t>(p)) != 0 ||
                (Ram8(record + kCharacter) & 3) != character) {
                continue;
            }
            const uint8_t taken = TakenFour(record);
            for (uint8_t step = 1; step < 4; step++) {
                const uint8_t next = static_cast<uint8_t>((character + step) & 3);
                if (!(taken & (1 << next))) {
                    SetRam8(record + kCharacter, next);
                    break;
                }
            }
        }
        CursorsHereFour();
        SpreadCursorsFour();
        return false;
    }
    // --- Choosing when joining in play, in the player's panel (join state 4: +D8 the character shown, 00EBAC drawing it):
    // the characters in play (A5+1CC) and those the others joining are on (A5+1DD) are passed over (00E98C as it
    // starts, 00EA18 and 00EA48 moving), so two or three joining with four players can have nothing to move to. With
    // four only those in play are passed over, and one chosen (00EAB2, in play now) moves the others on it to the
    // next not in play.
    bool JoinPassFour(M68K &c) { // 00E994, 00EA2A, 00EA5A (or.b 0x1DD(a5),d1)
        if (!g_four) {
            return false;
        }
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    bool JoinChosenFour(M68K &c) { // 00EAB2, after bset d0,0x1CC(a5)
        if (!g_four) {
            return false;
        }
        const uint32_t self = c.a[6] & 0xFFFFFF;
        const uint8_t character = Ram8(self + kCharacter) & 3, inPlay = Ram8(kVars + 0x1CC);
        for (int p = 0; p < 4; p++) {
            const uint32_t record = Player(p);
            if (record == self || Ram8(record + 0xD4) != 4 || (Ram8(record + 0xD8) & 3) != character) {
                continue;
            }
            for (uint8_t step = 1; step < 4; step++) {
                const uint8_t next = static_cast<uint8_t>((character + step) & 3);
                if (!(inPlay & (1 << next))) {
                    SetRam8(record + 0xD8, next);
                    break;
                }
            }
            CallKeeping(c, 0x00EBAC, [&] { c.a[6] = record; }); // (its panel shows the one it is on now)
        }
        return false;
    }
    // 07983E: a cursor (A6) is given its player's look, by its player (+3): two bytes from 07986C (+D, a colour of
    // its own, and +E the colour: 0F, 0D, 0E) and its animation from the list at 079A06 (an offset each: the fourth's
    // is not there). The fourth's is the first's (its label "1P", made "4P" in the object list: FourObjects) in a
    // colour of its own.
    constexpr uint32_t kFirstList = 0x079A0C; // (079A06 + its first offset)
    bool CursorLook(M68K &c) {
        if (!g_four || Ram8(c.a[6] + 3) != 3) {
            return false;
        }
        SetRam8(c.a[6] + 0xD, 0x01);
        SetRam8(c.a[6] + 0xE, kLabelColour);
        SetRam16(c.a[6] + 0x2E, 0x8000);
        c.a[0] = kFirstList;
        SetLow16(c.d[0], 6);
        Call(c, 0x016526); // (016518's end: the animation at A0 started)
        c.pc = 0x079864;
        return true;
    }

    // --- What the program does for each of three players one after the other, written out: done for the fourth
    // after the third's. A field of the fourth's record set (a byte, word or long: 1, 2, 4).
    struct Also {
        uint32_t address;
        uint8_t field, size;
        uint32_t value;
    };
    constexpr Also kAlso[] = {
        {HookAt(0x00886E), 0x50, 1, 0},    {HookAt(0x00886E), 0x78, 1, 0x24}, // (a new round: 008836)
        {HookAt(0x00922E), 0x72, 4, 0},    {HookAt(0x0092A2), 0x01, 1, 0},    // (the scenes between rounds: +72, +01)
        {HookAt(0x0094D6), 0x72, 4, 0},    {HookAt(0x00953C), 0x01, 1, 0},
        {HookAt(0x0096AA), 0x72, 4, 0},    {HookAt(0x0097A4), 0x01, 1, 0},
        {HookAt(0x009AF8), 0x72, 4, 0},    {HookAt(0x009B74), 0x01, 1, 0},
        {HookAt(0x00A0E2), 0x72, 4, 0},    {HookAt(0x00A43A), 0x72, 4, 0},
        {HookAt(0x00A4A6), 0x01, 1, 0},    {HookAt(0x00C4B6), 0x0A, 1, 0x14},
        {HookAt(0x01E3F2), 0x03, 1, 1},    {HookAt(0x01E48E), 0x03, 1, 0},    // (character select: chosen)
    };
    bool AlsoFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const Also &also : kAlso) {
            if (also.address != c.pc) {
                continue;
            }
            const uint32_t at = Player(3) + also.field;
            if (also.size == 1) {
                SetRam8(at, static_cast<uint8_t>(also.value));
            } else if (also.size == 2) {
                SetRam16(at, static_cast<uint16_t>(also.value));
            } else {
                SetRam32(at, also.value);
            }
        }
        return false;
    }
    // 00852C: whether anyone is in play still (+00 of the three or'd into D0, then bne)
    bool AnyoneFour(M68K &c) { // 008538
        if (g_four) {
            SetByte(c, 0, static_cast<uint8_t>(c.d[0] | Ram8(Player(3))));
        }
        return false;
    }
    // 01E3A8: whether everyone who joined has chosen (+03 of each in A5+1BF and'd into D0, then tst.b d0)
    bool ChosenFour(M68K &c) { // 01E3CE
        if (g_four && (Ram8(kStarters) & 8)) {
            SetLow8(c.d[0], static_cast<uint8_t>(c.d[0] & Ram8(Player(3) + 3)));
        }
        return false;
    }

    // --- Skipping a scene (the story before a round, the select screen's wait...): 0158C8, 017090 and 0170F2 set A5+23A
    // if a button of the first three who are playing is held (A5+64, 66, 68 against a bit each of A5+1BF, or its copy
    // at A5-6EF6, and 70 or 7F); the fourth's too, from A5+6A, where each tests A5+23A
    bool SkipFour(M68K &c) { // 015918 (and 70), 0170DC, 017142 (and 7F)
        if (!g_four) {
            return false;
        }
        const bool first = c.pc == 0x015918;
        const uint8_t playing = Ram8(first ? kVars - 0x6EF6 : kStarters);
        if ((playing & 8) && (Ram8(kVars + 0x6A) & (first ? 0x70 : 0x7F))) {
            SetRam8(kVars + 0x23A, 1);
        }
        return false;
    }
    // 00EDD8: the buttons just pressed by the record's player (A6), from the board's by its place: 0 and 1, and 2 for
    // anything else. The fourth's are A5+6A, and +6B the frame before's.
    bool PressedFour(M68K &c) { // 00EE0C
        if (g_four && IsRecord(c.a[6], 3)) {
            SetLow8(c.d[0], static_cast<uint8_t>(~Ram8(kVars + 0x6B) & Ram8(kVars + 0x6A)));
        }
        return false;
    }
    // 00ED42 and 00EE1A go through the records from the third down (D1 2 to 0, A4 from FF8580), by the players to
    // continue (A5+1D3, a bit for each place): from the fourth.
    bool FromFourth(M68K &c) { // 00ED46, 00EE1E: lea 0x580(a5),a4
        if (!g_four) {
            return false;
        }
        SetLow16(c.d[1], 3);
        c.a[4] = Player(3);
        c.pc += 4;
        c.cycles += 8;
        return true;
    }

    // --- A routine run for each player in play, the third's last (as a jump: it returns for them all). The fourth's
    // run before the third's, as the game calls them (a bsr, back to the same place, where the third's follows).
    struct ForEach {
        uint32_t address, routine;
        bool score; // (D0 0x28, D1 the player: points given; else A1 the record)
    };
    constexpr ForEach kForEach[] = {
        {HookAt(0x01D844), 0x01D908, false}, {HookAt(0x01D86E), 0x01D9AC, false}, {HookAt(0x01D898), 0x01D8E0, false},
        {HookAt(0x01DC48), 0x01DC54, false}, {HookAt(0x02C73A), 0x0ABDD2, true},
    };
    bool ForEachFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (size_t n = 0; n < std::size(kForEach); n++) {
            const ForEach &each = kForEach[n];
            if (each.address != c.pc) {
                continue;
            }
            const uint32_t called = kCalledForEach + static_cast<uint32_t>(n);
            if (!Running(called)) {
                if (Ram8(Player(3)) == 0) {
                    return false;
                }
                if (each.score) {
                    c.d[0] = 0x28;
                    c.d[1] = 3;
                } else {
                    c.a[1] = Player(3);
                }
            }
            return RunAsBsr(c, kCalled + called, each.routine);
        }
        return false;
    }

    // --- The enemy each player could grab. 01685E keeps for each place the nearest enemy that can be grabbed (a word
    // pointer from A5-68C8, its distance 6 bytes on; 01689A), which 01A586 and 01A600 read by the player's place: the
    // fourth's would be the first's distance. It has its own pair in the spare RAM.
    bool GrabFour(M68K &c) { // 016896, after the third's
        if (g_four) {
            CallKeeping(c, 0x01689A, [&] { c.a[0] = kGrab, c.a[1] = Player(3); });
        }
        return false;
    }
    bool GrabClear(M68K &c, uint16_t pointer) {
        if (g_four) {
            SetRam16(kGrab, pointer);
            SetRam16(kGrab + 6, 0xFFFF);
        }
        return false;
    }
    bool GrabClearRound(M68K &c) { // 0174F6, after the three are cleared (with D1)
        return GrabClear(c, static_cast<uint16_t>(c.d[1]));
    }
    bool GrabClearFrame(M68K &c) { // 0195EA, the rts after the three are cleared (with 0)
        return GrabClear(c, 0);
    }
    bool GrabRead(M68K &c, uint32_t after) {
        if (!g_four || !IsRecord(c.a[6], 3)) {
            return false;
        }
        c.a[0] = kGrab;
        c.pc = after;
        c.cycles += 24;
        return true;
    }
    bool GrabReadThrow(M68K &c) { // 01A58E
        return GrabRead(c, 0x01A59E);
    }
    bool GrabReadHold(M68K &c) { // 01A600
        return GrabRead(c, 0x01A610);
    }

    // --- Dropping in. A player who joins in the middle (019604, +ED) comes down from the top of the screen, at an
    // offset by place from 0196BA (x, y words): (60, 30), (A0, 20), (E0, 10). The fourth's: (120, 0).
    bool DropInFour(M68K &c) { // 019680, D0 the place times 4
        if (!g_four || (c.d[0] & 0xFFFF) != 12) {
            return false;
        }
        SetLow16(c.d[1], 0x120);
        SetLow16(c.d[2], 0);
        c.pc = 0x019688;
        c.cycles += 28;
        return true;
    }
    // 01C8DC, 01C964: the flash of that drop, for the record of the place in A5+245 (0, 1, else the third's)
    bool DropFlashFour(M68K &c) { // 01C902, 01C984, A6 the record
        if (g_four && Ram8(kVars + 0x245) == 3) {
            c.a[6] = Player(3);
        }
        return false;
    }

    // --- The scenes' scripts: as a scene begins (the round's start, a stop on the way) the players walk in, each by a
    // script of its own (+C4: its commands at 0214DC). 021F28 gives them out from the scene's table (A5+237, A5+22C):
    // four characters, then a script for each of three slots (word offsets), taken in the characters' order, +CA the
    // slot. With four in, whoever plays the last of the four characters has a fourth slot, past the three: the first
    // script's own first word, which points to no script: that player walks the third slot's instead, and the script's places (0215E8: x, y) are a little nearer for them,
    // so they are beside that player and not on them. (021F7C and 021FB2, scenes 0E and 24: a script by character.)
    constexpr int16_t kScriptNearer = -0x18;
    void SetShared(int place, bool shared) {
        const uint8_t bit = static_cast<uint8_t>(1 << place);
        SetRam8(kScriptShared, static_cast<uint8_t>(shared ? Ram8(kScriptShared) | bit : Ram8(kScriptShared) & ~bit));
    }
    bool SceneScriptFour(M68K &c) { // 021F62 (move.w 0(a0,d1.w),d0: the slot's script), A1 the record
        const int place = RecordPlace(c.a[1]);
        if (!g_four || place < 0) {
            return false;
        }
        const bool past = (c.d[1] & 0xFFFF) >= 6;
        SetShared(place, past);
        if (past) {
            SetLow16(c.d[1], 4);
        }
        return false;
    }
    bool SceneScriptOwnFour(M68K &c) { // 021F8E, 021FC4: a script by character
        const int place = RecordPlace(c.a[1]);
        if (g_four && place >= 0) {
            SetShared(place, false);
        }
        return false;
    }
    bool ScenePlaceFour(M68K &c) { // 0215F8, the script's place put (x +10, y +14 and +18)
        const int place = RecordPlace(c.a[6]);
        if (g_four && place >= 0 && (Ram8(kScriptShared) & (1 << place))) {
            const uint32_t p = c.a[6] & 0xFFFFFF;
            SetRam16(p + 0x14, static_cast<uint16_t>(Ram16(p + 0x14) + kScriptNearer));
            SetRam16(p + 0x18, Ram16(p + 0x14));
        }
        return false;
    }

    // --- A byte read by place (move.b 0xD1(a6),dN): for the tables of three that follow it, the fourth takes the
    // third's. The sounds a player makes (002000-0037FF: a table of three by place for each, the player's own channel
    // of sounds) and which of a target's three bytes (+68, +69, +6A) keeps the last attack of each place's player,
    // which the fourth shares with the third (one more byte there, +6B, is the target's own).
    struct PlaceRead {
        uint32_t address;
        uint8_t field, to; // (the record's (A6) field, D register)
        bool any;                // (whatever the record: the field is a place given by a player)
    };
    constexpr PlaceRead kPlaceReads[] = {
        {HookAt(0x002036), 0xD1, 1, false}, {HookAt(0x00207C), 0xD1, 1, false}, {HookAt(0x0020B6), 0xD1, 1, false},
        {HookAt(0x0020E0), 0xD1, 1, false}, {HookAt(0x00211E), 0xD1, 1, false}, {HookAt(0x00217E), 0xD1, 1, false},
        {HookAt(0x002208), 0xD1, 1, false}, {HookAt(0x0029AE), 0xD1, 1, false}, {HookAt(0x0029F2), 0xD1, 1, false},
        {HookAt(0x002BD6), 0xD1, 1, false}, {HookAt(0x002C00), 0xD1, 1, false}, {HookAt(0x002C2A), 0xD1, 1, false},
        {HookAt(0x002C54), 0xD1, 1, false}, {HookAt(0x002C7E), 0xD1, 1, false}, {HookAt(0x002CA8), 0xD1, 1, false},
        {HookAt(0x002CD2), 0xD1, 1, false}, {HookAt(0x002CFC), 0xD1, 1, false}, {HookAt(0x002D26), 0xD1, 1, false},
        {HookAt(0x002D50), 0xD1, 1, false}, {HookAt(0x002D7E), 0xD1, 1, false}, {HookAt(0x002DA8), 0xD1, 1, false},
        {HookAt(0x002DD2), 0xD1, 1, false}, {HookAt(0x002DFC), 0xD1, 1, false}, {HookAt(0x002E26), 0xD1, 1, false},
        {HookAt(0x002E50), 0xD1, 1, false}, {HookAt(0x002E7A), 0xD1, 1, false}, {HookAt(0x002EB4), 0xD1, 1, false},
        {HookAt(0x002EEC), 0xD1, 1, false}, {HookAt(0x002F32), 0xD1, 1, false}, {HookAt(0x002F5C), 0xD1, 1, false},
        {HookAt(0x002F86), 0xD1, 1, false}, {HookAt(0x002FB0), 0xD1, 1, false}, {HookAt(0x002FEA), 0xD1, 1, false},
        {HookAt(0x003024), 0xD1, 1, false}, {HookAt(0x00304E), 0xD1, 1, false}, {HookAt(0x003078), 0xD1, 1, false},
        {HookAt(0x0030A2), 0xD1, 1, false}, {HookAt(0x0030CC), 0xD1, 1, false}, {HookAt(0x0030F6), 0xD1, 1, false},
        {HookAt(0x003130), 0xD1, 1, false}, {HookAt(0x003168), 0xD1, 1, false}, {HookAt(0x0031AE), 0xD1, 1, false},
        {HookAt(0x0031D8), 0xD1, 1, false}, {HookAt(0x003202), 0xD1, 1, false}, {HookAt(0x00322C), 0xD1, 1, false},
        {HookAt(0x003266), 0xD1, 1, false}, {HookAt(0x0032A0), 0xD1, 1, false}, {HookAt(0x0032CA), 0xD1, 1, false},
        {HookAt(0x0032F4), 0xD1, 1, false}, {HookAt(0x00331E), 0xD1, 1, false}, {HookAt(0x003348), 0xD1, 1, false},
        {HookAt(0x003372), 0xD1, 1, false}, {HookAt(0x00339C), 0xD1, 1, false}, {HookAt(0x0033C6), 0xD1, 1, false},
        {HookAt(0x0033F0), 0xD1, 1, false}, {HookAt(0x00341A), 0xD1, 1, false}, {HookAt(0x003444), 0xD1, 1, false},
        {HookAt(0x00346E), 0xD1, 1, false}, {HookAt(0x0037B6), 0xD1, 1, false}, {HookAt(0x0037E0), 0xD1, 1, false},
        // (a target's +68-6A: 01CF1C and 01D03E look, 01D0BE and 027EF8 keep; 01D116 by the place in +65)
        {HookAt(0x01CF3C), 0xD1, 0, false}, {HookAt(0x01D054), 0xD1, 0, false}, {HookAt(0x01D0BE), 0xD1, 0, false},
        {HookAt(0x027EFE), 0xD1, 0, false}, {HookAt(0x01D12C), 0x65, 0, true},
    };
    bool PlaceReadFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const PlaceRead &read : kPlaceReads) {
            if (read.address != c.pc) {
                continue;
            }
            if (!read.any && !IsRecord(c.a[6], 3)) {
                return false;
            }
            const uint8_t v = Ram8(c.a[6] + read.field);
            SetByte(c, read.to, v == 3 ? 2 : v);
            c.pc += 4;
            c.cycles += 12;
            return true;
        }
        return false;
    }

    // --- Enemies choosing whom to go for. The game's random numbers (017C5E), as it makes them.
    uint8_t Random() {
        const uint16_t was = Ram16(kVars + 0x1A8);
        const uint8_t d0 = static_cast<uint8_t>(static_cast<uint16_t>(was * 3) >> 8);
        SetRam8(kVars + 0x1A9, static_cast<uint8_t>(Ram8(kVars + 0x1A9) + d0));
        SetRam8(kVars + 0x1A8, d0);
        return Ram8(kVars + 0x1A9);
    }
    // A loop over the records (one of those counted to four) sets a bit for each player an enemy could go for, from
    // its count down: the first player's is the top bit (2 of three, 3 of four), and a routine picks one into A4 by the
    // bits (a table of eight). With four: the first of them (042134, 048BA2) or one at random (the others).
    struct Choose {
        uint32_t address;
        uint8_t size;  // (of the bsr)
        bool first;
    };
    constexpr Choose kChooses[] = {
        {HookAt(0x04209C), 4, true}, {HookAt(0x048AC4), 4, true}, {HookAt(0x04AEBA), 2, false},
        {HookAt(0x063E34), 2, false}, {HookAt(0x0663C4), 2, false},
    };
    bool ChooseFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const Choose &choose : kChooses) {
            if (choose.address != c.pc) {
                continue;
            }
            const uint8_t mask = static_cast<uint8_t>(c.d[0] & 0xF);
            int players[4], count = 0;
            for (int p = 0; p < 4; p++) {
                if (mask & (8 >> p)) {
                    players[count++] = p;
                }
            }
            if (count == 0) {
                return false; // (not asked: the bits are tested before)
            }
            const int chosen = choose.first || count == 1 ? players[0] : players[Random() % count];
            c.a[4] = Player(chosen);
            c.pc += choose.size;
            c.cycles += 40;
            return true;
        }
        return false;
    }
    // 04A7B0, 0637BA and 065D4A: an enemy going for another player than the one it has (its word pointer at +28), chosen by
    // that one's place from a table of three: one of the others in play (at random when there are two), into +28,
    // and D0 0; or D0 1 if there is none.
    bool OtherFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        const uint32_t now = 0xFF0000u | Ram16(c.a[6] + 0x28);
        int players[4], count = 0;
        for (int p = 0; p < 4; p++) {
            if (Player(p) != now && Ram8(Player(p)) != 0) {
                players[count++] = p;
            }
        }
        uint8_t result = 1;
        if (count > 0) {
            const int chosen = count == 1 ? players[0] : players[Random() % count];
            SetRam16(c.a[6] + 0x28, static_cast<uint16_t>(Player(chosen)));
            result = 0;
        }
        c.d[0] = result;
        c.flagZ = result == 0;
        c.flagN = c.flagV = c.flagC = false;
        c.cycles += 60;
        Return(c);
        return true;
    }
    // 05F49A: the players level with an enemy, a bit each from a loop's count, kept with andi.b #7: the first's is
    // bit 3 with four
    bool LevelFour(M68K &c) { // 05F4C6
        if (!g_four) {
            return false;
        }
        const uint8_t v = Ram8(c.a[6] + 0x8A) & 0xF;
        SetRam8(c.a[6] + 0x8A, v);
        c.flagZ = v == 0;
        c.flagN = c.flagV = c.flagC = false;
        c.pc += 6;
        c.cycles += 20;
        return true;
    }

    // --- Tables in work RAM of one entry for each place (by +D1, of the record in a register), whose fourth would be
    // something else's: the fourth player's entry is in the spare RAM. At the lea of the table's base, for the fourth's
    // record, the base set so that its entry is there.
    constexpr uint32_t kOwnTime = kOwn;                  // A5-67FA: a long, counted each frame in play (019594)
    constexpr uint32_t kOwnHits = kOwn + 0x04;           // A5-6760: 8 bytes, the attacks that have hit (01D716)
    constexpr uint32_t kOwnByte = kOwn + 0x0C;           // A5+241: a byte (01CED0; never written: 0)
    constexpr uint32_t kOwnWords = kOwn + 0x10;          // A5-65C0, -65BA, -65B0, -65AA, -65A4: a word each, the
                                                         // enemies of a kind going for the player (043722...)
    struct Moved {
        uint32_t address;
        uint8_t base, record; // (A registers: the table's, and the record's)
        uint8_t size;         // (of an entry)
        uint32_t own;
    };
    constexpr Moved kMoved[] = {
        {HookAt(0x01959A), 0, 6, 4, kOwnTime},      {HookAt(0x0196D4), 0, 6, 4, kOwnTime},
        {HookAt(0x01D71E), 2, 1, 8, kOwnHits},      {HookAt(0x01D746), 4, 1, 8, kOwnHits},
        {HookAt(0x01CED6), 2, 6, 1, kOwnByte},
        {HookAt(0x043734), 0, 4, 2, kOwnWords + 0}, {HookAt(0x0437F2), 0, 4, 2, kOwnWords + 0},
        {HookAt(0x043940), 0, 4, 2, kOwnWords + 0}, {HookAt(0x0437D4), 0, 4, 2, kOwnWords + 2},
        {HookAt(0x04398A), 0, 4, 2, kOwnWords + 2}, {HookAt(0x0439BE), 0, 4, 2, kOwnWords + 2},
        {HookAt(0x046648), 0, 4, 2, kOwnWords + 4}, {HookAt(0x0467A8), 0, 4, 2, kOwnWords + 4},
        {HookAt(0x046A68), 0, 4, 2, kOwnWords + 4}, {HookAt(0x068742), 0, 4, 2, kOwnWords + 4},
        {HookAt(0x068898), 0, 4, 2, kOwnWords + 4}, {HookAt(0x068A76), 0, 4, 2, kOwnWords + 4},
        {HookAt(0x04684A), 0, 4, 2, kOwnWords + 6}, {HookAt(0x04687E), 0, 4, 2, kOwnWords + 6},
        {HookAt(0x046A4E), 0, 4, 2, kOwnWords + 6}, {HookAt(0x06893A), 0, 4, 2, kOwnWords + 6},
        {HookAt(0x06896E), 0, 4, 2, kOwnWords + 6}, {HookAt(0x068A5C), 0, 4, 2, kOwnWords + 6},
        {HookAt(0x049026), 0, 4, 2, kOwnWords + 8}, {HookAt(0x049060), 0, 4, 2, kOwnWords + 8},
        {HookAt(0x049190), 0, 4, 2, kOwnWords + 8},
    };
    bool MovedFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const Moved &moved : kMoved) {
            if (moved.address != c.pc) {
                continue;
            }
            if (!IsRecord(c.a[moved.record], 3)) {
                return false;
            }
            c.a[moved.base] = moved.own - 3u * moved.size;
            c.pc += 4;
            c.cycles += 8;
            return true;
        }
        return false;
    }
    // Cleared where the others' are: 01D6FA (the hits), 017290 (the words; a new game)
    bool ClearOwnHits(M68K &c) { // 01D714, the rts
        if (g_four) {
            SetRam32(kOwnHits, 0);
            SetRam32(kOwnHits + 4, 0);
        }
        return false;
    }
    bool ClearOwnWords(M68K &c) { // 017546, after A5-65A0 (with D1)
        if (g_four) {
            for (uint32_t n = 0; n < 10; n += 2) {
                SetRam16(kOwnWords + n, static_cast<uint16_t>(c.d[1]));
            }
            SetRam32(kOwnTime, 0);
        }
        return false;
    }
    // 00F0BA: a new high score's entry, and for the player's place its character (a byte, A5-6F0A) and its score (a
    // long, A5-6F16): the table of high scores marks the line of each who has just played (00FFFC). There is no room
    // for a fourth (its long would be the bytes): the fourth's are kept here (kHighScore, kHighChar), cleared with the
    // others' (01793A), and looked for after the others' (010060, after the loop of three; on a match from 01002A, A2
    // and A4 the long and the byte).
    bool HighScoreFour(M68K &c) { // 00F0D8
        if (!g_four || !IsRecord(c.a[6], 3)) {
            return false;
        }
        SetRam8(kHighChar, Ram8(c.a[6] + 0x64));
        SetRam32(kHighScore, Ram32(c.a[6] + 0xE0));
        c.pc = 0x00F0F4;
        c.cycles += 40;
        return true;
    }

    // --- The panels at the top of the screen (and each player's gauge at the bottom), drawn by the game in the text
    // screen's map, 16 columns for each player (the gauges 15). The fourth's is drawn as a fourth, in the map's columns
    // past the picture (48-63), and what the picture shows is made from the four (ShowCopy, PutTogether, below).
    constexpr uint32_t kFourthPanel = 0x1800; // (16 columns of 0x80)
    // A table of three by place (and three more after them for two players) of where in the text screen, read with
    // movea.l $table(pc,d0.w),a0: the fourth's is the first's 16 columns on
    struct PanelTable {
        uint32_t address, table;
    };
    constexpr PanelTable kPanelTables[] = {
        {HookAt(0x0ADDCE), 0x0ADDA2}, // (the lives, "x2")
        {HookAt(0x0AE09E), 0x0AE07A}, // (the name)
        {HookAt(0x0AE222), 0x0AE1FA}, // (the health)
        {HookAt(0x00EBB4), 0x00EB90}, // (joining: offsets in the screen)
        {HookAt(0x00EC1E), 0x00EC02}, {HookAt(0x00EF60), 0x00EF44},
    };
    bool IsFourth(M68K &c) {
        return g_four && IsRecord(c.a[6], 3);
    }
    bool PanelTableFour(M68K &c) {
        if (!IsFourth(c)) {
            return false;
        }
        for (const PanelTable &t : kPanelTables) {
            if (t.address == c.pc) {
                c.a[0] = c.ReadProgram(t.table, 2) + kFourthPanel;
                c.pc += 4;
                c.cycles += 18;
                return true;
            }
        }
        return false;
    }
    // 0AE0FC: the portrait (A0, from 0AE0D8) and the label over it (A1, from 0AE168), and the label's tiles and colour
    // (D3, D2 from 0AE17C: 0A40 "1P" 09, 0A43 "2P" 08, 0A46 "3P" 0B). There is no "4P": the fourth's label is the
    // first's here (in a colour of its own), and made "4P" where the panels are put together.
    constexpr uint16_t kFourthColour = 0x0A; // (green: 09 blue, 08 red, 0B yellow are the first three's)
    bool PortraitFour(M68K &c) { // 0AE104
        if (!IsFourth(c)) {
            return false;
        }
        c.a[0] = c.ReadProgram(0x0AE0D8, 2) + kFourthPanel;
        c.a[1] = c.ReadProgram(0x0AE168, 2) + kFourthPanel;
        c.pc = 0x0AE10C;
        c.cycles += 36;
        return true;
    }
    bool LabelFour(M68K &c) { // 0AE132
        if (!IsFourth(c)) {
            return false;
        }
        SetLow16(c.d[3], 0x0A40);
        SetLow16(c.d[2], kFourthColour);
        c.pc = 0x0AE13A;
        c.cycles += 28;
        return true;
    }
    // 0AEBE4, 0AEC94: a long from a table of three in the program's data (118FB8 or, for two players, 118FC4/118FCC):
    // where in the text screen, from its start ("JOIN IN" and "INSERT COIN", the letters two rows high)
    bool BigTextFour(M68K &c) { // 0AEC0E, 0AECB2: move.l 0(a0,d2.w),d2
        if (!IsFourth(c)) {
            return false;
        }
        c.d[2] = c.Read(c.a[0], 2) + kFourthPanel;
        c.pc += 4;
        c.cycles += 18;
        return true;
    }
    // A new high score's place among the players' own, as it is entered: 00F29A compares the record's score (+E0) with
    // each other player's still playing or entering a name (by their place, from a table of three: 00F236), a bit each
    // in +FB for those it has, one place down (+FA) for each as high, and one down for each lower one also entering
    // (+EB); 00F342, each frame, those it has not got yet. With four, with each of the other three.
    bool RankFour(M68K &c) { // 00F29A
        const int own = RecordPlace(c.a[6]);
        if (!g_four || Ram8(kTwoPlayers) != 0 || own < 0) {
            return false;
        }
        const uint32_t self = Player(own);
        for (int q = 0; q < 4; q++) {
            const uint32_t other = Player(q);
            if (other == self) {
                continue;
            }
            const uint8_t state = Ram8(other + 0xD4);
            if (state < 6 || state == 0x0A) {
                continue;
            }
            const uint32_t theirs = Ram32(other + 0xE0), mine = Ram32(self + 0xE0);
            if (state == 8 && Ram8(other + 0xD5) != 0) { // (entering a name too)
                if (theirs <= mine) {
                    SetRam8(other + 0xEB, static_cast<uint8_t>(Ram8(other + 0xEB) + 1));
                }
                SetRam8(self + 0xFB, static_cast<uint8_t>(Ram8(self + 0xFB) | (1 << q))); // (00F33C: always)
            } else if (theirs >= mine) { // (00F31A: a lower score is skipped, neither counted nor marked: 00F342 looks again)
                SetRam8(self + 0xFA, static_cast<uint8_t>(Ram8(self + 0xFA) + 1));
                SetRam8(self + 0xFB, static_cast<uint8_t>(Ram8(self + 0xFB) | (1 << q)));
            }
        }
        c.cycles += 200;
        Return(c);
        return true;
    }
    bool RankAgainFour(M68K &c) { // 00F342
        const int own = RecordPlace(c.a[6]);
        if (!g_four || Ram8(kTwoPlayers) != 0 || own < 0) {
            return false;
        }
        const uint32_t self = Player(own);
        for (int q = 0; q < 4; q++) {
            const uint32_t other = Player(q);
            if (other == self || (Ram8(self + 0xFB) & (1 << q))) {
                continue;
            }
            if (Ram32(other + 0xE0) >= Ram32(self + 0xE0)) {
                SetRam8(self + 0xFA, static_cast<uint8_t>(Ram8(self + 0xFA) + 1));
                SetRam8(self + 0xFB, static_cast<uint8_t>(Ram8(self + 0xFB) | (1 << q)));
            }
        }
        c.cycles += 120;
        Return(c);
        return true;
    }
    bool HighClearFour(M68K &c) { // 01793A, the rts after the others' are cleared
        if (g_four) {
            SetRam32(kHighScore, 0);
            SetRam8(kHighChar, 0);
        }
        return false;
    }
    bool HighLineFour(M68K &c) { // 010060: none of the three (D5 run out), or no object for it
        if (!g_four || (c.d[5] & 0xFFFF) != 0xFFFF) {
            return false;
        }
        const uint32_t score = Ram32(kHighScore);
        if (score == 0 || score != Ram32(c.a[0] + 4) || Ram8(kHighChar) != Ram8(c.a[0] + 0xB)) {
            return false;
        }
        c.a[2] = kHighScore;
        c.a[4] = kHighChar;
        c.pc = 0x01002A;
        c.cycles += 30;
        return true;
    }
    // 00F266: where a player's continue count goes in the screen (A0 the screen's start), by 00F236's choice of three
    // (0x88, 0x888, 0x1088)
    bool ContinueFour(M68K &c) { // 00F266
        if (!IsFourth(c) || Ram8(kTwoPlayers) != 0) {
            return false;
        }
        c.a[0] += 0x1888;
        c.cycles += 40;
        Return(c);
        return true;
    }

    // A HUD routine run for each of the three players, the third's last (a jump, and its return the routine's): the
    // fourth's run before it as a bsr would (back to the same place, where the third's follows)
    enum class Panel { kLives, kGauge, kScore, kTag };
    struct PanelEach {
        uint32_t address;
        Panel what;
    };
    constexpr PanelEach kPanelEach[] = {
        {HookAt(0x0ADD4E), Panel::kLives}, // (0ADD2C: lives; the third's from 0ADD4E)
        {HookAt(0x0ADE58), Panel::kGauge}, // (0ADDF8: the weapon's gauge at the bottom)
        {HookAt(0x0ABEB4), Panel::kScore}, // (0ABE6E: the score)
        {HookAt(0x0AE686), Panel::kTag},   // (0AE62E: the enemy last hit, under the panel)
    };
    bool PanelEachFour(M68K &c) {
        if (!g_four || Ram8(kTwoPlayers) != 0) {
            return false;
        }
        for (size_t n = 0; n < std::size(kPanelEach); n++) {
            const PanelEach &each = kPanelEach[n];
            if (each.address != c.pc) {
                continue;
            }
            const uint32_t called = kCalled + kCalledPanel + static_cast<uint32_t>(n);
            if (Ram8(called) != 0) { // (back from the fourth's)
                SetRam8(called, 0);
                return false;
            }
            const uint32_t p = Player(3);
            const bool inPlay = Ram8(p) != 0;
            uint32_t to = 0;
            switch (each.what) {
            case Panel::kLives:
                if (!inPlay) {
                    return false;
                }
                c.a[6] = p;
                to = 0x0ADD5A;
                break;
            case Panel::kGauge:
                c.a[0] = c.a[1] = 0x901874; // (column 48 of the bottom row)
                if (inPlay) {
                    c.a[6] = p;
                    c.Push32(each.address);
                    c.Push32(0x0AE050); // (0ADE7C's rts goes on to 0AE050, as the two bsr's in a row)
                    to = 0x0ADE7C;
                    SetRam8(called, 1);
                    c.pc = to;
                    c.cycles += 36;
                    return true;
                }
                to = 0x0AE03C;
                break;
            case Panel::kScore:
                if (!inPlay) {
                    return false;
                }
                c.a[0] = 0x901C08;
                c.a[2] = p + 0xE0;
                to = 0x0ABED0;
                break;
            case Panel::kTag:
                c.a[6] = p;
                c.a[1] = kTagState;
                c.a[2] = kTagQueue;
                c.a[0] = 0x901814;
                to = 0x0AE698;
                break;
            }
            SetRam8(called, 1);
            c.Push32(each.address);
            c.pc = to;
            c.cycles += 18;
            return true;
        }
        return false;
    }
    // The enemy tag's queues: cleared for a new game (0AE2F4) and for a player who leaves (0AE332, by place: the
    // fourth's would be the third's), and an enemy hit put on its hitter's (0AE396, by the place in +65 from a table)
    void ClearTag() {
        SetRam16(kTagIndex, 0);
        for (uint32_t n = 0; n < 16; n += 4) {
            SetRam32(kTagState + n, 0);
        }
        for (uint32_t n = 0; n < 0x100; n += 4) {
            SetRam32(kTagQueue + n, 0xFFFFFFFFu);
        }
    }
    bool TagNewGame(M68K &c) { // 0AE330, the rts
        if (g_four) {
            ClearTag();
        }
        return false;
    }
    bool TagLeaves(M68K &c) { // 0AE332
        if (!IsFourth(c)) {
            return false;
        }
        ClearTag();
        c.cycles += 200;
        Return(c);
        return true;
    }
    bool TagHit(M68K &c) { // 0AE3B2, D0 the place times 8
        if (!g_four || (c.d[0] & 0xFFFF) != 3 * 8) {
            return false;
        }
        c.a[0] = kTagQueue;
        c.a[1] = kTagIndex;
        c.pc = 0x0AE3BA;
        c.cycles += 36;
        return true;
    }

    // --- The results at the end of a round (0AC74C on). Each of its steps draws a column of 16 for each player, by a
    // layout for the count of players (A5+20E, 1-3): with four, always the three's (the column at each place's 16), the
    // fourth's column after the third's (in 48-63, put in the picture with the panels), and a column for no one where a
    // player is not in play
    constexpr uint32_t kLayouts[] = {
        HookAt(0x0AC7A4), HookAt(0x0AC886), HookAt(0x0AC8B4), HookAt(0x0ACAAE), HookAt(0x0ACADC), HookAt(0x0ACC7A),
        HookAt(0x0ACCA8), HookAt(0x0ACE4A), HookAt(0x0ACE78), HookAt(0x0ACFF4), HookAt(0x0AD0F2),
    };
    bool LayoutFour(M68K &c) { // subq.w #1,d0 with D0 the count, before the layouts' table
        if (g_four) {
            SetLow16(c.d[0], 3);
        }
        return false;
    }
    // The three's layout: lea $9000xx,a3 / lea 0x380(a5),a4 / bsr R, the second's the same 16 columns on, and the
    // third's (lea $9010xx,a3, lea 0x100(a4),a4) running into R
    struct Column {
        uint32_t third, routine, at; // (the third's lea, R, and the third's place in the screen)
    };
    constexpr Column kColumns[] = {
        {HookAt(0x0AC810), HookAt(0x0AC81A), 0x901024}, {HookAt(0x0AC920), HookAt(0x0AC92A), 0x901030},
        {HookAt(0x0AC9F2), HookAt(0x0AC9FC), 0x901030}, {HookAt(0x0ACB48), HookAt(0x0ACB52), 0x901038},
        {HookAt(0x0ACBFA), HookAt(0x0ACC04), 0x901038}, {HookAt(0x0ACD14), HookAt(0x0ACD1E), 0x901040},
        {HookAt(0x0ACDC8), HookAt(0x0ACDD2), 0x901040}, {HookAt(0x0AD066), HookAt(0x0AD070), 0x901054},
    };
    bool ColumnFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (size_t n = 0; n < std::size(kColumns); n++) {
            const Column &column = kColumns[n];
            if (column.third != c.pc) {
                continue;
            }
            const uint32_t called = kCalledColumn + static_cast<uint32_t>(n);
            if (Running(called)) {
                c.a[4] = Ram32(kKeptA4 + 4 * n); // (the record before the fourth's: the third's is 0x100 on)
            } else {
                if (Ram8(Player(3)) == 0) {
                    return false;
                }
                SetRam32(kKeptA4 + 4 * n, c.a[4]);
                c.a[3] = column.at + 0x800;
                c.a[4] = Player(3);
            }
            return RunAsBsr(c, kCalled + called, column.routine);
        }
        return false;
    }
    bool ColumnNoOne(M68K &c) { // R, with A4 a record not in play: nothing drawn
        if (!g_four || Ram8(c.a[4] & 0xFFFFFF) != 0) {
            return false;
        }
        c.cycles += 20;
        Return(c);
        return true;
    }
    // The steps that find each player by place (0ACED6, 0ACF6A: the column 16 on for each in play): 16 on for each
    // place, in play or not
    bool PlaceColumn(M68K &c, uint32_t next) {
        if (!g_four || Ram8(c.a[4] & 0xFFFFFF) != 0) {
            return false;
        }
        c.a[3] += 0x800;
        c.pc = next;
        c.cycles += 20;
        return true;
    }
    bool PlaceColumnA(M68K &c) { // 0ACEE6
        return PlaceColumn(c, 0x0ACEF4);
    }
    bool PlaceColumnB(M68K &c) { // 0ACF7A
        return PlaceColumn(c, 0x0ACF88);
    }
    // 0AD17A: by those with the best (a bit for each place, A5-6499) what to say: no one 8, one 5, more 6 (a table
    // of eight)
    bool BestFour(M68K &c) { // 0AD188, D0 the bits
        if (!g_four) {
            return false;
        }
        const uint8_t bits = static_cast<uint8_t>(c.d[0] & 0xF);
        const int count = (bits & 1) + (bits >> 1 & 1) + (bits >> 2 & 1) + (bits >> 3 & 1);
        SetLow8(c.d[0], count == 0 ? 8 : count == 1 ? 5 : 6);
        c.pc = 0x0AD18C;
        c.cycles += 14;
        return true;
    }
    // --- The title's "PRESS START BUTTON / UP TO THREE PLAYERS": 0ABBAE draws text number D0 of the list at 11A870
    // (offsets: a record of the place, its colour, letters, '/' for another place), number 4 when three or more can
    // pay. With four players and four credits, "UP TO FOUR PLAYERS", from a copy in the spare RAM.
    constexpr uint32_t kTextList = 0x11A870;
    bool TitleFour(M68K &c) { // 0ABBBA: adda.w 0(a0,d0.w),a0
        if (!g_four || (c.d[0] & 0xFFFF) != 4 * 2 || Ram8(kCredits) < 4) {
            return false;
        }
        const uint32_t from = kTextList + static_cast<uint16_t>(c.Read(kTextList + 8, 1));
        uint32_t n = 0;
        for (; n < 0x40; n++) {
            const uint8_t b = static_cast<uint8_t>(c.Read(from + n, 0));
            SetRam8(kTitleText + n, b);
            if (b == 0 && n > 3) {
                break;
            }
        }
        // (the second line's letters, after its '/' and its place and colour: as long as the first's)
        const char *four = "  UP TO FOUR PLAYERS  ";
        for (uint32_t at = 3; at < n; at++) {
            if (Ram8(kTitleText + at) == '/') {
                for (uint32_t k = 0; four[k] && at + 4 + k < n; k++) {
                    SetRam8(kTitleText + at + 4 + k, static_cast<uint8_t>(four[k]));
                }
                break;
            }
        }
        c.a[0] = kTitleText;
        c.pc += 4;
        c.cycles += 16;
        return true;
    }

    // 0AD2AA: the results cleared away (rows 8-26 of the 48 columns the picture shows): the fourth's column too
    bool ResultsClearedFour(M68K &c) { // 0AD2CE
        if (g_four) {
            for (uint32_t column = 48; column < 64; column++) {
                for (uint32_t row = 8; row < 8 + 0x13; row++) {
                    c.Write(0x900000 + column * 0x80 + row * 4, 2, 0x00200000);
                }
            }
        }
        return false;
    }
    // 0AC81A: the column's heading, from 16 letters by place at 0AC830 ("   1P RESULTS   "): the fourth's in the
    // spare RAM
    bool HeadingFour(M68K &c) { // 0AC81A
        if (!g_four || !IsRecord(c.a[4], 3) || Ram8(Player(3)) == 0) {
            return ColumnNoOne(c);
        }
        const char *text = "   4P RESULTS   ";
        for (uint32_t n = 0; n < 16; n++) {
            SetRam8(kHeading + n, static_cast<uint8_t>(text[n]));
        }
        c.a[0] = kHeading;
        c.a[1] = c.a[3];
        SetLow8(c.d[1], 9);
        SetLow16(c.d[6], 0xF);
        c.pc = 0x0AD398;
        c.cycles += 40;
        return true;
    }

    // --- Players hitting players. 01C9A8 tries each player's attack on each other (when the two are level, +18; by
    // 01D03E): the six pairs of three. The fourth's six after them.
    bool HitsFour(M68K &c) { // 01CB24, its rts
        if (!g_four || Ram16(kVars + 0x1E8) == 0x14 || Ram8(kVars + 0x6E80) != 0x14) {
            return false;
        }
        auto pair = [&](uint32_t attacker, uint32_t target) {
            if (Ram8(attacker) == 0 || Ram8(attacker + 0x9E) != 0 || Ram16(attacker + 0x18) != Ram16(target + 0x18)) {
                return;
            }
            const bool hit = !CallKeeping(c, 0x01D03E, [&] { c.a[6] = attacker, c.a[1] = target; }).z;
            if (hit) {
                SetRam8(target + 0x65, Ram8(attacker + 0xD1));
                SetRam8(attacker + 0x6E, 1);
                if (Ram8(attacker + 0x80) == 0) {
                    SetRam8(attacker + 0x80, 1);
                }
            }
        };
        for (int p = 0; p < 3; p++) {
            pair(Player(p), Player(3));
        }
        for (int p = 0; p < 3; p++) {
            pair(Player(3), Player(p));
        }
        return false;
    }

    // --- The cursor's "4P". The graphics have the label in two tiles, the digit and "P" (8D04-8D05 "1P", 8D06-8D07,
    // 8D08-8D09), and no 4: a "4" in their style (the same pens) and a copy of the "P" are put after the graphics' last
    // tile (0x18000 on, which an object entry reaches with its bank bits, in its y word: 2000 for 0x10000 on). The
    // fourth's cursor draws the first's label in its own colour (kLabelColour); in the object list the board has taken,
    // those entries are made to show the new tiles (FourObjects). In play (when a player drops in, and over a dropped
    // weapon) the label is over an arrow, with a flash about a player put in and the weapon's sparkle under it (the
    // marker's animations, 8800-8CFF; colour 09 shows nothing else in play): those are copied too, shaded in reds.
    const char *const kFourDigit[16] = {
        "................", "................", "................", "........0000000.",
        ".......00222220.", "......004424420.", ".....0042044420.", "....00420044420.",
        "...004200044420.", "..0042000044420.", "..0444444444440.", "..0666666666660.",
        "..0000000666600.", "........066660..", "........066660..", "........000000..",
    };
    constexpr size_t kTileBytes = 128;
    constexpr uint32_t kFirstLabel = 0x8D04, kLabelP = 0x8D05;
    constexpr size_t kFourLooks = 4;
    constexpr uint32_t kFourFlash = 0x8800; // (the marker's animations in play: 8800-8CFF)
    constexpr size_t kFourFlashRows = 0x50;
    // Colour 0C in play (the second player's, never changed: white and yellows, then reds from pen 9, the last two
    // brown): the labels' and the flash's shading made its reds 9-12, lightest to darkest (the flash's brightest, pen
    // 1, too: 0C's 1 is white)
    constexpr uint16_t kInPlayColour = 0x0C;
    constexpr uint8_t kInPlayPens[16] = {0, 9, 9, 9, 10, 10, 11, 11, 12, 12, 12, 12, 12, 12, 12, 15};
    uint32_t g_fourLabel = 0; // (the new "4" tile, 0: none)
    // --- The picture "CONTINUE?" is 14 columns of the 8-pixel tiles (0EC0-0ECD over 0ED0-0EDD), two more than a
    // panel's: "CONTINUE" again in 12, without its "?" and three of the columns of pixels between its letters (the
    // outline's shadow, between O and N, T and I, N and U). Put in tiles the graphics have blank, past their last
    // (FE00-FE0B over FE10-FE1B: in the scroll screens' half, which ends with 1 MB of nothing).
    constexpr uint32_t kScrollTiles = 0x800000, kContinueFrom = 0x0EC0, kContinueAt = 0xFE00;
    constexpr int kContinueLast = 98, kContinueDropped[3] = {27, 54, 73}; // (its pixels' columns: "?" 99 on)
    constexpr int kContinueDown = 2;
    // The story's screen has its own copy (1EC0 on), on the box's colour (pen 7, its shadow 8) where the other's is
    // clear (15, its shadow 7): made again from that (FE60 on: after the names', AddNames)
    constexpr uint32_t kStoryContinueAt = kContinueAt + 0x60;
    uint16_t g_continue = 0, g_storyContinue = 0; // (the first new tile, 0: none)
    // Whether the scroll screens' tiles (8 x 8, 64 bytes) from `first` are blank (all pen 15): not in use
    bool BlankTiles(const std::vector<uint8_t> &graphics, uint32_t first, size_t count) {
        const size_t from = kScrollTiles + first * 64, bytes = count * 64;
        if (graphics.size() < from + bytes) {
            return false;
        }
        for (size_t n = from; n < from + bytes; n++) {
            if (graphics[n] != 0xFF) {
                return false; // (not blank: in use)
            }
        }
        return true;
    }
    bool AddContinue(std::vector<uint8_t> &graphics, uint32_t fromCode, uint32_t toCode, int shadow, int clear) {
        const size_t from = kScrollTiles + fromCode * 64, to = kScrollTiles + toCode * 64;
        if (!BlankTiles(graphics, toCode, 32)) {
            return false;
        }
        int columns[96], count = 0;
        for (int x = 0; x <= kContinueLast && count < 96; x++) {
            if (std::find(std::begin(kContinueDropped), std::end(kContinueDropped), x) == std::end(kContinueDropped)) {
                columns[count++] = x;
            }
        }
        // (drawn kContinueDown lines lower than the picture is, its letters' tops level with those of the letters two
        // rows high beside it, "PRESS START": theirs are 2 lines down; its last 2 lines are blank)
        for (int y = 0; y < 16; y++) { // (the top row of tiles' 8 lines, then the bottom's)
            const int half = y / 8, line = y % 8, sy = y - kContinueDown;
            for (int x = 0; x < count; x++) {
                const int source = columns[x];
                uint8_t *out = &graphics[to + static_cast<size_t>(half * 16 + x / 8) * 64 + static_cast<size_t>(line) * 8];
                const int bit = 7 - (source & 7), place = 7 - (x & 7);
                int pen = clear;
                if (sy >= 0) {
                    const uint8_t *in = &graphics[from + static_cast<size_t>(sy / 8 * 16 + source / 8) * 64 + static_cast<size_t>(sy % 8) * 8];
                    pen = 0;
                    for (int plane = 0; plane < 4; plane++) {
                        pen |= ((in[plane] >> bit) & 1) << plane;
                    }
                }
                if (source == kContinueLast && sy >= 2 && sy <= 4) {
                    pen = sy == 4 ? clear : shadow; // (the "?"'s edge, over the E's last column: the E's shadow, as above it)
                }
                for (int plane = 0; plane < 4; plane++) {
                    const uint8_t mask = static_cast<uint8_t>(1 << place);
                    const uint8_t value = static_cast<uint8_t>(((pen >> plane) & 1) << place);
                    out[plane] = static_cast<uint8_t>((out[plane] & ~mask) | value); // (the 16-pixel strip's halves:
                    out[plane + 4] = static_cast<uint8_t>((out[plane + 4] & ~mask) | value); // the same in both)
                }
            }
        }
        return true;
    }
    void AddContinue(std::vector<uint8_t> &graphics) {
        if (AddContinue(graphics, kContinueFrom, kContinueAt, 7, 15)) {
            g_continue = static_cast<uint16_t>(kContinueAt);
        }
        if (AddContinue(graphics, kContinueFrom + 0x1000, kStoryContinueAt, 8, 7)) {
            g_storyContinue = static_cast<uint16_t>(kStoryContinueAt);
        }
    }
    void AddNames(std::vector<uint8_t> &graphics);
    // The port's own tiles, added to the graphics as they are read (runtime/game.h, SetGraphicsAdjust)
    void AddFourTiles(std::vector<uint8_t> &graphics) {
        AddContinue(graphics);
        AddNames(graphics);
        const size_t tiles = graphics.size() / kTileBytes;
        if (tiles <= kLabelP || tiles < 0x10000 || tiles >= 0x20000) {
            return;
        }
        // A tile's pixels: 16 rows of 8 bytes, the left half's four planes then the right's
        auto pen = [&](size_t tile, int x, int y) {
            const uint8_t *row = &graphics[tile * kTileBytes + static_cast<size_t>(y) * 8 + static_cast<size_t>(x / 8) * 4];
            int value = 0;
            for (int plane = 0; plane < 4; plane++) {
                value |= ((row[plane] >> (7 - (x & 7))) & 1) << plane;
            }
            return value;
        };
        auto put = [&](size_t tile, int x, int y, int value) {
            uint8_t *row = &graphics[tile * kTileBytes + static_cast<size_t>(y) * 8 + static_cast<size_t>(x / 8) * 4];
            const uint8_t mask = static_cast<uint8_t>(1 << (7 - (x & 7)));
            for (int plane = 0; plane < 4; plane++) {
                row[plane] = static_cast<uint8_t>(((value >> plane) & 1) ? (row[plane] | mask) : (row[plane] & ~mask));
            }
        };
        // (whole rows of 16 tiles, so that the new ones are where a block of objects finds them: two for the labels,
        // then kFourFlashRows for the cursor's other tiles in play)
        const size_t at = (tiles + 15) / 16 * 16;
        graphics.resize((at + 32 + 16 * kFourFlashRows) * kTileBytes, 0xFF);
        // The select screen's: the "4" and a copy of the "P" (at, at+1)
        for (int y = 0; y < 16; y++) {
            for (int x = 0; x < 16; x++) {
                const char ch = kFourDigit[y][x];
                put(at, x, y, ch == '.' ? 15 : ch - '0');
                put(at + 1, x, y, pen(kLabelP, x, y));
            }
        }
        // In play the label is over an arrow (two rows: 8D14-8D15 under it), in four looks the cursor goes through
        // (8D04, 8D24, 8D44, 8D64: the shading moved, the arrow lower or higher). The fourth's of each at at+2+2n over
        // at+18+2n: the "4" shaded as that look's "P" is (each pen of the first's "P" as it is in this one's), in the
        // reds of kInPlayColour (kInPlayPens)
        for (size_t look = 0; look < kFourLooks; look++) {
            const size_t label = kFirstLabel + 0x20 * look, to = at + 2 + 2 * look;
            int count[16][16] = {};
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    count[pen(kLabelP, x, y)][pen(label + 1, x, y)]++;
                }
            }
            int shade[16];
            for (int was = 0; was < 16; was++) {
                shade[was] = was;
                for (int now = 0, most = 0; now < 16; now++) {
                    if (count[was][now] > most) {
                        most = count[was][now], shade[was] = now;
                    }
                }
            }
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    const char ch = kFourDigit[y][x];
                    put(to, x, y, kInPlayPens[ch == '.' ? 15 : shade[ch - '0']]);
                    put(to + 1, x, y, kInPlayPens[pen(label + 1, x, y)]);
                    put(to + 16, x, y, kInPlayPens[pen(label + 16, x, y)]);
                    put(to + 17, x, y, kInPlayPens[pen(label + 17, x, y)]);
                }
            }
        }
        // ... and the rest of the marker in play (8800-8CFF: the flash, the weapon's sparkle), the same (at+32 on)
        for (size_t n = 0; n < 16 * kFourFlashRows; n++) {
            for (int y = 0; y < 16; y++) {
                for (int x = 0; x < 16; x++) {
                    put(at + 32 + n, x, y, kInPlayPens[pen(kFourFlash + n, x, y)]);
                }
            }
        }
        g_fourLabel = static_cast<uint32_t>(at);
    }
    const bool kFourTilesAdded = SetGraphicsAdjust(AddFourTiles);
    void FourObjects(uint16_t *list, int &last) {
        if (!g_four || !g_fourLabel) {
            return;
        }
        auto isLabel = [&](int i) {
            const uint32_t code = list[i + 2];
            return code >= kFirstLabel && (code - kFirstLabel) % 0x20 == 0 && (code - kFirstLabel) / 0x20 < kFourLooks &&
                   (list[i + 3] & 0x1F) == kLabelColour;
        };
        bool inPlay = false; // (the label in two rows, with its arrow: in play, not the select screen)
        for (int i = 0; i <= last && !inPlay; i += 4) {
            inPlay = isLabel(i) && (list[i + 3] & 0xF000) != 0;
        }
        for (int i = 0; i <= last; i += 4) {
            uint32_t tile;
            if (isLabel(i)) { // (one row: the select screen's; two: in play, AddFourTiles)
                tile = inPlay ? g_fourLabel + 2 + 2 * ((list[i + 2] - kFirstLabel) / 0x20) : g_fourLabel;
            } else if (inPlay && list[i + 2] >= kFourFlash && list[i + 2] < kFourFlash + 16 * kFourFlashRows &&
                       (list[i + 3] & 0x1F) == kLabelColour) {
                tile = g_fourLabel + 32 + (list[i + 2] - kFourFlash);
            } else {
                continue;
            }
            list[i + 2] = static_cast<uint16_t>(tile & 0xFFFF);
            list[i + 1] = static_cast<uint16_t>((list[i + 1] & ~0x6000u) | ((tile >> 16) << 13));
            if (inPlay) {
                list[i + 3] = static_cast<uint16_t>((list[i + 3] & ~0x1Fu) | kInPlayColour);
            }
        }
    }

    // --- The four panels, put together. The game draws its text screen (8-pixel tiles, a map of 64 x 64 at A5+24's
    // place, 900000) with a panel of 16 columns for each of three players across the 48 the picture shows, and the
    // fourth's in columns 48-63 (above). After every frame the map is copied to 928000 (video memory the game uses
    // only for the fades' palettes: below), the panels' rows there made four of 12 columns, and the board shown the copy (its register for the
    // text screen's place, which the game sets again at every frame's start, after the picture is drawn: so the copy is
    // what the board draws). The game's own map is not changed: what it draws there a little at a time stays.
    constexpr size_t kCopy = 0x28000;  // (in video memory)
    constexpr uint32_t kCopySize = 0x4000, kPaletteSize = 0x1800;
    // What the game has in the copy's place, which the copy hides: video memory 928000-92C000 is not unused, as the
    // scenes' fades keep palettes there (0AFA10, 0AFC0C, 0AFC1C: 0B1B88 fills each 0x2000 page, KeepStaged). They are
    // kept here, and shown instead of the copy while the board's palette is in that place (ShowCopy); a state keeps them
    uint8_t g_staged[kCopySize];
    constexpr uint16_t kCopyPlace = 0x9280;
    // 000E24 sets the board's register for the text screen's place (804102) from A5+24 at the start of each frame:
    // the copy is made then (as part of the frame, so that a frame run again for online play makes it the same) and
    // the register set to it
    bool MakeCopy(); // (below)
    bool ShowCopy(M68K &c) { // 000E2C
        if (!g_four) {
            return false;
        }
        // (the palette page, set at 000EC4 from A5+2C at this same place in the frame: where the copy is, the board is
        // to see what the game staged there, and no copy is made)
        const uint32_t palette = (static_cast<uint32_t>(Ram16(kVars + 0x2C)) << 8) & 0x3FFFF;
        if (palette < kCopy + kCopySize && palette + kPaletteSize > kCopy) {
            std::copy_n(g_staged, kCopySize, Ram(kVideoRamLow + kCopy));
            return false;
        }
        if (MakeCopy()) {
            c.nativeWrites++; // (as the game's own write: the picture drawn from the game's side is told: video/native.h)
            c.Write(0x804102, 1, kCopyPlace);
            c.nativeWrites--;
        }
        return false;
    }
    // 0B1B88 fills a palette page of 0x1800 bytes (4 KB of colours from the program with full brightness, 2 KB of
    // black) for a fade at 920000-92C000 in steps of 2000 (0AF9D0, 0AFBCC, 0AFDA0, 0B0430: the scenes' set-up); the
    // pages of 928000, 92A000 and 92C000 are in the copy's place, so what is put there is kept (at its rts, A0 past it)
    bool KeepStaged(M68K &c) { // 0B1BA8
        const uint32_t end = c.a[0], start = end - kPaletteSize;
        const uint32_t place = kVideoRamLow + static_cast<uint32_t>(kCopy);
        const uint32_t from = std::max(start, place), to = std::min(end, place + kCopySize);
        if (from < to) {
            std::copy_n(Ram(from), to - from, g_staged + (from - place));
        }
        return false;
    }
    constexpr int kPanelWide = 12, kPanelFrom = 16;
    constexpr int kTopFirst = 2, kTopLast = 6; // (the map's rows: the picture's first five)
    constexpr int kGaugeRow = 29;              // (the picture's last)
    constexpr int kGaugeFrom[4] = {2, 17, 32, 48};
    struct Cell {
        uint16_t code = 0x0020, attributes = 0;
        bool Blank() const {
            // (2000: past the end of an enemy's shorter bar; 1020 and 1017: the story scenes' box, where the panels'
            // letters are in the other bank of tiles, 1000 on)
            return code == 0x0020 || code == 0 || code == 0x2000 || code == 0x1020 || code == 0x1017;
        }
    };
    size_t CellAt(int column, int row) {
        return static_cast<size_t>((row & 0x1F) + (column << 5) + ((row & 0x20) << 6)) * 4;
    }
    struct Map {
        uint8_t *at;
        Cell Get(int column, int row) const {
            const uint8_t *p = at + CellAt(column, row);
            return {static_cast<uint16_t>(p[0] << 8 | p[1]), static_cast<uint16_t>(p[2] << 8 | p[3])};
        }
        void Set(int column, int row, Cell cell) {
            uint8_t *p = at + CellAt(column, row);
            p[0] = static_cast<uint8_t>(cell.code >> 8), p[1] = static_cast<uint8_t>(cell.code);
            p[2] = static_cast<uint8_t>(cell.attributes >> 8), p[3] = static_cast<uint8_t>(cell.attributes);
        }
    };
    constexpr Cell kBlank{};
    bool IsLabel(uint16_t code) {
        return code == 0x0A40 || code == 0x0A43 || code == 0x0A46;
    }
    // The letters two rows high ("INSERT COIN", "JOIN IN", "PRESS START", the continue's count: 0140-01DF), and the
    // picture "CONTINUE?" (0EC0-0ECD over 0ED0-0EDD: 14 columns, its "?" the last two); in the story's screen 1000 on
    bool IsBigLetter(uint16_t code) {
        code &= 0xEFFF;
        return (code >= 0x0140 && code < 0x01E0) || (code >= 0x0EC0 && code < 0x0EE0);
    }
    // A bar of `from` tiles drawn again in `to`: each tile's pixels filled are its number's low four bits less 6
    // (0-8; 0F6E full, 0F66 empty, ...), its kind the rest
    void Bar(const Cell *source, int from, Cell *out, int to) {
        int filled = 0;
        bool odd = false;
        for (int n = 0; n < from; n++) {
            const int pixels = std::clamp((source[n].code & 0xF) - 6, 0, 8);
            filled += pixels;
            odd = odd || (pixels & 1);
        }
        const int now = (filled * to + from / 2) / from;
        for (int n = 0; n < to; n++) {
            int pixels = std::clamp(now - 8 * n, 0, 8);
            if (!odd) {
                pixels &= ~1;
            }
            const Cell &like = source[n * from / to];
            out[n] = {static_cast<uint16_t>((like.code & 0xFFF0) | (6 + pixels)), like.attributes};
        }
    }
    // Cells from `from` (a bar and its end, or letters) into `to` (one fewer, or more): a bar is drawn shorter by as
    // much (an enemy's bar is as long as its health: the same part of the panel), and letters lose their gaps to fit
    bool IsBarTile(uint16_t code) {
        return (code & 0xF000) == 0x0000 && code >= 0x0F00 && code < 0x1000;
    }
    void BarOrText(const Cell *in, int from, Cell *out, int to) {
        for (int n = 0; n < to; n++) {
            out[n] = kBlank;
        }
        int end = -1;
        for (int n = 0; n < from; n++) {
            if (IsBarTile(in[n].code) && (in[n].code & 0xF) == 0xF) {
                end = n;
                break;
            }
        }
        if (end > 0) {
            const int bar = std::max(1, (end * (to - 1) + (from - 1) / 2) / (from - 1));
            Bar(in, end, out, bar);
            out[bar] = in[end];
            return;
        }
        int count = 0;
        for (int n = 0; n < from; n++) {
            count += !in[n].Blank();
        }
        int last = from - 1;
        while (last >= 0 && in[last].Blank()) {
            last--;
        }
        const bool squeeze = last + 1 > to;
        for (int n = 0, at = 0; n <= last && at < to; n++) {
            if (squeeze && in[n].Blank() && count < to) {
                count++; // (a gap kept while there is room)
            } else if (squeeze && in[n].Blank()) {
                continue;
            }
            out[at++] = in[n];
        }
    }
    bool IsDigit(uint16_t code) { // (a score's: 0000-0009, and a score of 0 its "0" in the letters, 0030)
        return code <= 9 || (code >= 0x30 && code <= 0x39);
    }
    // The characters' names, by their name pictures (0B80 "P.Warrior", 0BA0 "Lt.Kurosawa", 0BC0 "P.Hunter", 0BE0
    // "Maj.Schaefer", each 0x20 on), too wide for 12 columns: in the small letters instead
    const char *const kNames[4] = {"P.WARRIOR", "KUROSAWA", "P.HUNTER", "SCHAEFER"};
    constexpr uint16_t kNameColour = 0x0007; // (the name pictures')
    // ... drawn kNameShift pixels to the right (off the portrait's edge), in tiles of their own after CONTINUE's (FE20
    // on, 16 a name: DrawName)
    constexpr int kNameShift = 2, kNameTiles = 9;
    constexpr uint32_t kNamesAt = kContinueAt + 32;
    uint16_t g_names = 0; // (the first name's first tile, 0: none)
    // The names the game shows over an enemy's bar (from its table of 16 letters each, 0AEDBA: the enemies', the things
    // that can be broken and the things to pick up) and what is shown of them in 12 columns: those longer than 9 letters
    // shortened, as the game's own "P.HUNTER" is. Drawn as the players' are (AddNames: F000 on, 16 a name).
    struct PanelName {
        const char *name, *shown;
    };
    constexpr PanelName kPanelNames[] = {
        {"Maj.SCHAEFER", "SCHAEFER"}, {"Lt.KUROSAWA", "KUROSAWA"}, {"FACE HUGGER", "F.HUGGER"},
        {"CHEST BUSTER", "C.BUSTER"}, {"EGG CHAMBER", "E.CHAMBER"}, {"ROYAL GUARD", "R.GUARD"},
        {"RAZOR CLAWS", "R.CLAWS"}, {"POWER LOADER", "P.LOADER"}, {"ALIEN QUEEN", "A.QUEEN"},
        {"MAD PREDATOR", "MAD PRED."}, {"WOODEN BOX", "WOOD BOX"}, {"PARKING METER", "P.METER"},
        {"TV TELEPHONE", "TV PHONE"}, {"GRENADE LAUNCHER", "GRENADE"}, {"FIRST-AID KIT", "FIRST AID"},
        {"ALIEN'S SKULL", "A.SKULL"}, {"SOFT DRINK", "S.DRINK"},
        {"P.WARRIOR", nullptr}, {"P.HUNTER", nullptr}, {"STALKER", nullptr}, {"WARRIOR", nullptr},
        {"SMASHER", nullptr}, {"DEFENDER", nullptr}, {"ARACHNOID", nullptr}, {"PRIVATE", nullptr},
        {"SERGEANT", nullptr}, {"CORPORAL", nullptr}, {"INFECTOID", nullptr}, {"CARRIER", nullptr},
        {"CHRYSALIS", nullptr}, {"ADMIRAL", nullptr}, {"DRUM CAN", nullptr}, {"CONTAINER", nullptr},
        {"SIGNPOST", nullptr}, {"IRON PIPE", nullptr}, {"KATANA", nullptr}, {"DISK", nullptr}, {"SPEAR", nullptr},
        {"NAGINATA", nullptr}, {"FLAMMER", nullptr}, {"PULSE GUN", nullptr}, {"KNIFE", nullptr}, {"FOOD", nullptr},
        {"SKULL", nullptr}, {"JEWELRY", nullptr}, {"GOLD", nullptr}, {"ITEM", nullptr}, {"SMART GUN", nullptr},
        {"MEDICINE", nullptr}, {"BEEFSTEAK", nullptr}, {"LOBSTER", nullptr}, {"SEA BREAM", nullptr},
        {"TURKEY", nullptr}, {"CHICKEN", nullptr}, {"PORKER", nullptr}, {"MEAT", nullptr}, {"CHEESE", nullptr},
        {"HAM", nullptr}, {"PIZZA", nullptr}, {"HAMBURGER", nullptr}, {"SALAD", nullptr}, {"HOT DOG", nullptr},
        // (and those of the things picked up, 0AF1FC: 14 letters each)
        {"P\xB9" "SPEAR", nullptr}, {"SAMURAI SWORD", "S.SWORD"}, {"HAND GRENADE", "H.GRENADE"}, {"LAPIS LAZULI", "L.LAZULI"},
        {"AQUAMARINE", "AQUAMARIN"}, {"FLAMER", nullptr}, {"GRENADE", nullptr}, {"PIPE", nullptr}, {"DISC", nullptr},
        {"INGOT", nullptr}, {"RING", nullptr}, {"EMERALD", nullptr}, {"NECKLACE", nullptr}, {"AMBER", nullptr},
        {"AMETHYST", nullptr}, {"TOPAZ", nullptr}, {"WATCH", nullptr}, {"CAMERA", nullptr}, {"T.V.", nullptr},
        {"RADIO", nullptr}, {"HELMET", nullptr}, {"MAGAZINE", nullptr}, {"RELOAD", nullptr},
    };
    constexpr size_t kPanelNameCount = sizeof(kPanelNames) / sizeof(kPanelNames[0]);
    constexpr uint32_t kPanelNamesAt = 0xF000;
    uint16_t g_panelNames = 0; // (the first one's first tile, 0: none)
    // A name in the small letters in kNameTiles tiles from `to`, kNameShift pixels to the right (less for a name that
    // would not fit then): the letters fill their 8 columns, so a narrow one ('.', 'I') is kept to its own pixels and
    // one blank on each side, to leave room in the 9 columns ("P.WARRIOR")
    void DrawName(std::vector<uint8_t> &graphics, const char *text, uint32_t to) {
        auto pen = [&](uint32_t code, int line, int x) {
            const uint8_t *in = &graphics[kScrollTiles + code * 64 + static_cast<size_t>(line) * 8];
            int value = 0;
            for (int plane = 0; plane < 4; plane++) {
                value |= ((in[plane] >> (7 - x)) & 1) << plane;
            }
            return value;
        };
        struct Column {
            uint32_t code;
            int x;
        };
        Column columns[16 * 8];
        int count = 0;
        for (const char *ch = text; *ch; ch++) {
            const uint32_t code = static_cast<uint8_t>(*ch);
            int first = 8, last = -1;
            for (int x = 0; x < 8; x++) {
                for (int line = 0; line < 8; line++) {
                    if (pen(code, line, x) != 15) {
                        first = std::min(first, x), last = std::max(last, x);
                    }
                }
            }
            if (last < 0) {
                first = 0, last = 7; // (a space)
            }
            for (int x = std::max(0, first - 1); x <= std::min(7, last + 1) && count < 16 * 8; x++) {
                columns[count++] = {code, x};
            }
        }
        const int shift = std::clamp(kNameTiles * 8 - count, 0, kNameShift);
        for (int x = 0; x < kNameTiles * 8; x++) {
            const int from = x - shift;
            for (int line = 0; line < 8; line++) {
                const int value = from >= 0 && from < count ? pen(columns[from].code, line, columns[from].x) : 15;
                uint8_t *out = &graphics[kScrollTiles + (to + static_cast<uint32_t>(x / 8)) * 64 + static_cast<size_t>(line) * 8];
                const uint8_t mask = static_cast<uint8_t>(1 << (7 - (x & 7)));
                for (int plane = 0; plane < 4; plane++) {
                    const uint8_t bits = ((value >> plane) & 1) ? mask : 0;
                    out[plane] = static_cast<uint8_t>((out[plane] & ~mask) | bits);
                    out[plane + 4] = static_cast<uint8_t>((out[plane + 4] & ~mask) | bits);
                }
            }
        }
    }
    void AddNames(std::vector<uint8_t> &graphics) {
        if (BlankTiles(graphics, kNamesAt, 4 * 16)) {
            for (int name = 0; name < 4; name++) {
                DrawName(graphics, kNames[name], kNamesAt + static_cast<uint32_t>(name) * 16);
            }
            g_names = static_cast<uint16_t>(kNamesAt);
        }
        if (BlankTiles(graphics, kPanelNamesAt, kPanelNameCount * 16)) {
            for (size_t n = 0; n < kPanelNameCount; n++) {
                const PanelName &name = kPanelNames[n];
                DrawName(graphics, name.shown ? name.shown : name.name, kPanelNamesAt + static_cast<uint32_t>(n) * 16);
            }
            g_panelNames = static_cast<uint16_t>(kPanelNamesAt);
        }
    }
    // One panel's row in the copy (12 columns from `to`) from the game's (16 from `from`): false if what is there is
    // not a panel's (something else across the screen), and then the row is left as it is
    bool PanelRow(const Map &game, Map &copy, int panel, int row, bool inPlay, Cell *out) {
        const int from = kPanelFrom * panel;
        Cell in[16];
        for (int n = 0; n < 16; n++) {
            in[n] = game.Get(from + n, row);
        }
        for (int n = 0; n < kPanelWide; n++) {
            out[n] = kBlank;
        }
        if (inPlay) {
            const int r = row - kTopFirst;
            std::copy(in, in + 3, out); // (the label, the portraits)
            if (r == 0) {
                if (panel == 3) {
                    out[0] = kBlank;
                    out[1] = {0x0004, kFourthColour}; // "4P" in the small letters, the label's colour
                    out[2] = {0x0050, kFourthColour};
                }
                // (the score's digits, 0000-0009, right to the 15th column: to the 9th here, or the 10th for 7 digits,
                // away from the lives)
                const int end = IsDigit(in[8].code) ? 9 : 8;
                for (int n = 0; n < 7; n++) {
                    if (IsDigit(in[14 - n].code) && end - n >= 3) {
                        out[end - n] = in[14 - n];
                    }
                }
                const Cell x = game.Get(from + 14, row + 1), lives = game.Get(from + 15, row + 1);
                if (x.code == 0x0078) {
                    out[10] = x;
                    out[11] = lives;
                }
            } else if (r == 1) {
                const uint16_t name = in[3].code;
                if (name >= 0x0B90 && name < 0x0C00) {
                    const int which = ((name - 0x0B80) >> 5) & 3;
                    const char *text = kNames[which];
                    for (int n = 0; text[n] && n < 9; n++) {
                        out[3 + n] = {static_cast<uint16_t>(text[n]), kNameColour};
                    }
                    if (g_names) { // (a little to the right: AddNames)
                        for (int n = 0; n < kNameTiles; n++) {
                            out[3 + n] = {static_cast<uint16_t>(g_names + which * 16 + n), kNameColour};
                        }
                    }
                }
            } else if (r == 2 || r == 4) {
                BarOrText(in + 3, 13, out + 3, 9);
            } else {
                std::copy(in + 3, in + 12, out + 3); // (the enemy's name, its first 9 letters...)
                char text[14] = {};
                for (int n = 0; n < 13; n++) {
                    const uint16_t code = in[3 + n].code;
                    text[n] = code >= 0x20 && code < 0x100 ? static_cast<char>(code) : '?';
                }
                for (int n = 12; n >= 0 && text[n] == ' '; n--) {
                    text[n] = 0;
                }
                for (size_t n = 0; g_panelNames && text[0] && n < kPanelNameCount; n++) {
                    if (std::strcmp(text, kPanelNames[n].name) == 0) { // (... or as AddNames drew it)
                        for (int k = 0; k < kNameTiles; k++) {
                            out[3 + k] = {static_cast<uint16_t>(g_panelNames + n * 16 + static_cast<size_t>(k)), in[3].attributes};
                        }
                        break;
                    }
                }
            }
            return true;
        }
        int first = -1, last = -1;
        uint16_t behind = 0;
        for (int n = 0; n < 16; n++) {
            if (!in[n].Blank() || in[n].code == 0) {
                continue;
            }
            if (behind && in[n].code != behind) {
                return false; // (the story's box, its edge in the panel: as it is)
            }
            if (!behind) { // (what is behind the letters: blank, or the box's inside)
                behind = in[n].code;
                for (int k = 0; k < kPanelWide; k++) {
                    out[k] = in[n];
                }
            }
        }
        // A new high score's name being entered (00F130, one column into the place's 16): its place in the digits two
        // rows high (0280-02AF) with "ST"..., the letters, and under them the marks (01CE-01CF) to column 12: all of it
        // one column to the left
        bool entry = false;
        for (int n = 0; n < 16; n++) {
            const uint16_t look = in[n].code & 0xEFFF;
            entry = entry || (look >= 0x0280 && look < 0x02B0) || look == 0x01CE || look == 0x01CF;
        }
        if (entry) {
            for (int n = 1; n <= kPanelWide; n++) {
                if (!in[n].Blank()) {
                    out[n - 1] = in[n];
                }
            }
            return true;
        }
        for (int n = 0; n < 16; n++) {
            if (in[n].Blank()) {
                continue;
            }
            if (!IsBigLetter(in[n].code)) {
                return false;
            }
            first = first < 0 ? n : first;
            last = n;
        }
        if (first < 0) {
            return true;
        }
        const int wide = last - first + 1;
        const uint16_t look = in[first].code & 0xEFFF;
        const uint16_t repacked = (in[first].code & 0x1000) ? g_storyContinue : g_continue;
        if (repacked && wide == 14 && (look == kContinueFrom || look == kContinueFrom + 16)) {
            for (int n = 0; n < kPanelWide; n++) { // ("CONTINUE" in 12: AddContinue)
                out[n] = {static_cast<uint16_t>(repacked + (look - kContinueFrom) + n), in[first + n].attributes};
            }
            return true;
        }
        const int start = std::clamp(first - 2, 0, std::max(0, kPanelWide - wide));
        for (int n = 0; n < std::min(wide, kPanelWide); n++) {
            out[start + n] = in[first + n];
        }
        return true;
    }
    // A line of letters two rows high too wide for 12 columns ("JOIN IN": 14) and nothing in the two rows under it:
    // its second word goes there, at the right
    bool Wrap(const Map &game, int panel, int row, Cell (*out)[kPanelWide]) {
        const int from = kPanelFrom * panel;
        Cell in[2][16];
        int first = -1, last = -1;
        for (int n = 0; n < 16; n++) {
            for (int r = 0; r < 2; r++) {
                in[r][n] = game.Get(from + n, row + r);
            }
            if (!in[0][n].Blank()) {
                if (!IsBigLetter(in[0][n].code)) {
                    return false;
                }
                first = first < 0 ? n : first;
                last = n;
            }
        }
        if (first < 0 || last - first + 1 <= kPanelWide) {
            return false;
        }
        uint16_t behind = 0; // (one thing behind the letters in all four rows, or the story's box's edge: as it is)
        for (int r = 0; r < 4; r++) {
            for (int n = 0; n < 16; n++) {
                const Cell cell = game.Get(from + n, row + r);
                if (cell.Blank() && cell.code != 0) {
                    if (behind && cell.code != behind) {
                        return false;
                    }
                    behind = cell.code;
                }
            }
        }
        for (int n = 0; n < 16; n++) {
            if (!game.Get(from + n, row + 2).Blank() || !game.Get(from + n, row + 3).Blank()) {
                return false;
            }
        }
        int gap = first;
        while (gap <= last && !in[0][gap].Blank()) {
            gap++;
        }
        int second = gap;
        while (second <= last && in[0][second].Blank()) {
            second++;
        }
        if (gap > last || gap - first > kPanelWide || last - second + 1 > kPanelWide) {
            return false;
        }
        for (int r = 0; r < 4; r++) {
            const Cell behind = game.Get(from + (first > 0 ? 0 : 15), row + r); // (blank, or the story's box)
            for (int n = 0; n < kPanelWide; n++) {
                out[r][n] = behind.Blank() && behind.code != 0 ? behind : kBlank;
            }
        }
        // (each word in the middle of the 12 columns, as "INSERT" over "COIN" is)
        const int top = (kPanelWide - (gap - first)) / 2, under = (kPanelWide - (last - second + 1)) / 2;
        for (int r = 0; r < 2; r++) {
            for (int n = first; n < gap; n++) {
                out[r][top + n - first] = in[r][n];
            }
            for (int n = second; n <= last; n++) {
                out[2 + r][under + n - second] = in[r][n];
            }
        }
        return true;
    }
    // A player joining in the middle chooses a character in the panel: a portrait of 5 columns (3 rows), "SELECT" /
    // "YOUR" / "CHARACTER" in the small letters beside it, and the count (letters two rows high) in the last two
    // columns of the second and third rows. In 12: "SELECT" / "YOUR" / "FIGHTER", and the count under the portrait.
    bool Choosing(const Map &game, int panel, Cell (*out)[4][kPanelWide], int p) {
        const int from = kPanelFrom * panel;
        static const char kSelect[] = "SELECT";
        for (int n = 0; n < 6; n++) {
            if (game.Get(from + 5 + n, kTopFirst).code != static_cast<uint16_t>(kSelect[n])) {
                return false;
            }
        }
        for (int r = 0; r <= kTopLast - kTopFirst; r++) {
            for (int n = 0; n < kPanelWide; n++) {
                out[r][p][n] = kBlank;
            }
        }
        const Cell letter = game.Get(from + 5, kTopFirst);
        const char *const kLines[3] = {"SELECT", "YOUR", "FIGHTER"};
        for (int r = 0; r < 3; r++) {
            for (int n = 0; n < 5; n++) {
                out[r][p][n] = game.Get(from + n, kTopFirst + r);
            }
            for (int n = 0; kLines[r][n]; n++) {
                out[r][p][5 + n] = {static_cast<uint16_t>(kLines[r][n]), letter.attributes};
            }
        }
        for (int r = 0; r < 2; r++) {
            for (int n = 0; n < 2; n++) {
                out[3 + r][p][2 + n] = game.Get(from + 14 + n, kTopFirst + 1 + r);
            }
        }
        return true;
    }
    // The results at a round's end (the task at A5-64E2 while its step, +4, is not 0): lines of letters two rows high
    // from these rows, a column of 16 for each place (the fourth's in 48-63), each made 12 by taking out gaps (the
    // columns blank in both rows), the gaps at the edges first; nothing done to a line whose letters run from one
    // column into the next (a line across the screen)
    constexpr int kResultLines[] = {9, 12, 14, 16, 18, 21, 25};
    constexpr uint32_t kResults = kVars - 0x64E2;
    bool BlankHere(const Cell &cell) { // (in the two rows high letters, 0100 and 0110 are blanks too)
        return cell.Blank() || cell.code == 0x0100 || cell.code == 0x0110;
    }
    void PutResults(const Map &game, Map &copy) {
        // (its last step, 0E, gone on to 4 (+5): the results taken away, and the step left so into the next round, where
        // a line of what is said is in these rows)
        if (Ram8(kResults + 4) == 0 || (Ram8(kResults + 4) == 0x0E && Ram8(kResults + 5) >= 4)) {
            return;
        }
        for (int line : kResultLines) {
            bool used[64];
            for (int col = 0; col < 64; col++) {
                used[col] = !BlankHere(game.Get(col, line)) || !BlankHere(game.Get(col, line + 1));
            }
            bool across = false;
            for (int p = 0; p < 3; p++) {
                across = across || (used[kPanelFrom * p + 15] && used[kPanelFrom * (p + 1)]);
            }
            if (across) {
                continue;
            }
            for (int p = 0; p < 4; p++) {
                const int from = kPanelFrom * p;
                int first = 0, last = 15;
                while (first <= last && !used[from + first]) {
                    first++;
                }
                while (last >= first && !used[from + last]) {
                    last--;
                }
                int keep[16], kept = 0;
                // (gaps to take out: to 11 columns if there are enough, for a gap between the columns)
                int extra = std::max(0, last - first + 1 - (kPanelWide - 1));
                for (int n = first; n <= last; n++) {
                    if (!used[from + n] && extra > 0) {
                        extra--;
                        continue;
                    }
                    if (kept < kPanelWide) {
                        keep[kept++] = n;
                    }
                }
                const int start = first > last ? 0 : std::clamp(first - 2, 0, kPanelWide - kept);
                for (int r = 0; r < 2; r++) {
                    for (int n = 0; n < kPanelWide; n++) {
                        copy.Set(kPanelWide * p + n, line + r, kBlank);
                    }
                    for (int k = 0; k < kept; k++) {
                        copy.Set(kPanelWide * p + start + k, line + r, game.Get(from + keep[k], line + r));
                    }
                }
            }
        }
    }
    // The title's credits with a chute each: "CREDITS:n" for each chute in its 16 columns of row 27 (005510); four,
    // each in the middle of its 12, the fourth's from its own chute (kChute4)
    void PutCredits(const Map &game, Map &copy) {
        constexpr int kRow = 27;
        static const char kWord[] = "CREDITS:";
        if (!FourChutes()) {
            return;
        }
        for (int n = 0; n < 8; n++) {
            if (game.Get(4 + n, kRow).code != static_cast<uint8_t>(kWord[n])) {
                return; // (not the title's)
            }
        }
        Cell line[4][16];
        int wide[4] = {};
        for (int p = 0; p < 3; p++) {
            int first = 16, last = -1;
            for (int n = 0; n < 16; n++) {
                if (!game.Get(16 * p + n, kRow).Blank() || game.Get(16 * p + n, kRow).code == 0) {
                    first = std::min(first, n), last = std::max(last, n);
                }
            }
            for (int n = first; n <= last && wide[p] < kPanelWide; n++) {
                line[p][wide[p]++] = game.Get(16 * p + n, kRow);
            }
        }
        const uint16_t attributes = game.Get(4, kRow).attributes;
        for (int n = 0; n < 8; n++) {
            line[3][wide[3]++] = {static_cast<uint16_t>(static_cast<uint8_t>(kWord[n])), attributes};
        }
        line[3][wide[3]++] = {static_cast<uint16_t>(std::min<uint8_t>(Ram8(kChute4 + 6), 9)), attributes};
        for (int col = 0; col < 4 * kPanelWide; col++) {
            copy.Set(col, kRow, kBlank);
        }
        for (int p = 0; p < 4; p++) {
            const int start = (kPanelWide - wide[p]) / 2;
            for (int n = 0; n < wide[p]; n++) {
                copy.Set(kPanelWide * p + start + n, kRow, line[p][n]);
            }
        }
        // ... and over them each chute's "INSERT" / "COIN" (colour 09) or "PRESS" / "START" (0B) in the letters two
        // rows high (rows 22-23 and 24-25, the bottom half of each letter its top's tile and 10), padded with their
        // blanks (0100 and 0110) to 14 columns: the letters in the middle of 12, the fourth's as its credits say
        static const uint16_t kInsert[] = {0x018A, 0x01A4, 0x01AE, 0x0182, 0x01AC, 0x01C0},
                              kCoin[] = {0x016E, 0x01A6, 0x018A, 0x01A4}, kPress[] = {0x01A8, 0x01AC, 0x0182, 0x01AE, 0x01AE},
                              kStart[] = {0x01AE, 0x01C0, 0x016A, 0x01AC, 0x01C0};
        auto blank = [](const Cell &cell) {
            const uint16_t code = cell.code & 0xEFFF;
            return cell.Blank() || code == 0x0100 || code == 0x0101 || code == 0x0110 || code == 0x0111;
        };
        // (only on the title, where the game has the others' letters: the warning and the version at the start show
        // the credits too, with other text in rows 22-25 or none)
        bool letters = false;
        for (int row = 22; row <= 25; row++) {
            for (int col = 0; col < 48; col++) {
                const Cell cell = game.Get(col, row);
                const uint16_t code = cell.code & 0xEFFF;
                if (blank(cell)) {
                    continue;
                }
                if (code < 0x0160 || code > 0x01DF) {
                    return;
                }
                letters = true;
            }
        }
        // (none: the title's, blinking off, if they were there a moment ago; or another screen's)
        if (letters) {
            SetRam8(kTitleSeen, 20);
        } else if (Ram8(kTitleSeen) == 0 || !(Ram8(kVars + 0x18) & 0x10)) {
            return;
        } else {
            SetRam8(kTitleSeen, static_cast<uint8_t>(Ram8(kTitleSeen) - 1));
        }
        const bool credits = Ram8(kChute4 + 6) != 0;
        // (INSERT COIN blinks, 16 frames on and 16 off, by the frame count A5+18; PRESS START does not)
        const bool shown = credits || !(Ram8(kVars + 0x18) & 0x10);
        for (int word = 0; word < 2; word++) {
            const int top = 22 + 2 * word;
            Cell rows[2][4][kPanelWide];
            int count[4] = {};
            for (int p = 0; p < 3; p++) {
                for (int n = 0; n < 16; n++) {
                    if (blank(game.Get(16 * p + n, top)) || count[p] >= kPanelWide) {
                        continue;
                    }
                    rows[0][p][count[p]] = game.Get(16 * p + n, top);
                    rows[1][p][count[p]++] = game.Get(16 * p + n, top + 1);
                }
            }
            const uint16_t *letters = credits ? (word == 0 ? kPress : kStart) : (word == 0 ? kInsert : kCoin);
            const int many = !shown ? 0 : credits ? 5 : (word == 0 ? 6 : 4);
            const uint16_t colour = credits ? 0x0B : 0x09;
            for (int n = 0; n < many; n++) { // (each letter two columns: its tile and the next)
                rows[0][3][count[3]] = {letters[n], colour};
                rows[0][3][count[3] + 1] = {static_cast<uint16_t>(letters[n] + 1), colour};
                rows[1][3][count[3]] = {static_cast<uint16_t>(letters[n] + 0x10), colour};
                rows[1][3][count[3] + 1] = {static_cast<uint16_t>(letters[n] + 0x11), colour};
                count[3] += 2;
            }
            for (int r = 0; r < 2; r++) {
                for (int col = 0; col < 4 * kPanelWide; col++) {
                    copy.Set(col, top + r, kBlank);
                }
                for (int p = 0; p < 4; p++) {
                    const int start = (kPanelWide - count[p]) / 2;
                    for (int n = 0; n < count[p]; n++) {
                        copy.Set(kPanelWide * p + start + n, top + r, rows[r][p][n]);
                    }
                }
            }
        }
    }
    void PutTogether(const Map &game, Map &copy, bool main) {
        if (main) {
            PutResults(game, copy);
            PutCredits(game, copy);
        }
        bool inPlay[4];
        for (int p = 0; p < 4; p++) {
            inPlay[p] = IsLabel(game.Get(kPanelFrom * p, kTopFirst).code);
        }
        Cell rows[kTopLast - kTopFirst + 1][4][kPanelWide];
        bool done[kTopLast - kTopFirst + 1] = {};
        bool ok[kTopLast - kTopFirst + 1][4] = {};
        for (int p = 0; p < 4; p++) {
            if (Choosing(game, p, rows, p)) {
                for (int r = 0; r <= kTopLast - kTopFirst; r++) {
                    ok[r][p] = true;
                }
                continue;
            }
            for (int row = kTopFirst; row <= kTopLast; row++) {
                const int r = row - kTopFirst;
                if (done[r] && ok[r][p]) {
                    continue; // (wrapped into from above)
                }
                if (!inPlay[p] && row + 3 <= kTopLast) {
                    Cell wrapped[4][kPanelWide];
                    if (Wrap(game, p, row, wrapped)) {
                        // (the game's "JOIN IN" is a row lower than its "INSERT" / "COIN": the two lines a row up, where
                        // that row is empty, are as high as those; the row under them is then the game's, empty too)
                        bool up = row > kTopFirst;
                        for (int n = 0; n < 16 && up; n++) {
                            up = game.Get(kPanelFrom * p + n, row - 1).Blank();
                        }
                        const int to = up ? r - 1 : r;
                        for (int w = 0; w < 4; w++) {
                            std::copy(wrapped[w], wrapped[w] + kPanelWide, rows[to + w][p]);
                            ok[to + w][p] = true;
                        }
                        done[r] = done[r + 1] = done[r + 2] = true;
                        done[r + 3] = !up;
                        continue;
                    }
                }
                ok[r][p] = PanelRow(game, copy, p, row, inPlay[p], rows[r][p]);
            }
        }
        for (int row = kTopFirst; row <= kTopLast; row++) {
            const int r = row - kTopFirst;
            if (!(ok[r][0] && ok[r][1] && ok[r][2] && ok[r][3])) {
                continue; // (something else in the row: as the game has it)
            }
            // (the story's box is 48 columns wide: in the fourth's columns past it there is nothing, and where nothing
            // is put, its inside is)
            Cell inside{};
            for (int col = 0; col < 48 && inside.code == 0x0020; col++) {
                const Cell cell = game.Get(col, row);
                if (cell.Blank() && cell.code != 0 && cell.code != 0x0020) {
                    inside = cell;
                }
            }
            for (int p = 0; p < 4; p++) {
                for (int n = 0; n < kPanelWide; n++) {
                    Cell cell = rows[r][p][n];
                    // (0000 is also the digit 0, in a score: nothing only in the story's box)
                    if (cell.code == 0x0020 || (cell.code == 0 && inside.code != 0x0020)) {
                        cell = inside;
                    }
                    copy.Set(kPanelWide * p + n, row, cell);
                }
            }
        }
        // The weapons' gauges (an icon of four, a bar of eight and its end), from columns 2, 17, 32 and 48 (on the
        // game's own screen: the other's last rows are its box's edge)
        if (!main) {
            return;
        }
        Cell gauges[4][kPanelWide];
        for (int p = 0; p < 4; p++) {
            Cell in[13];
            for (int n = 0; n < 13; n++) {
                in[n] = game.Get(kGaugeFrom[p] + n, kGaugeRow);
            }
            for (int n = 0; n < kPanelWide; n++) {
                gauges[p][n] = kBlank;
            }
            if (in[0].code == 0x1D00) {
                std::copy(in, in + 4, gauges[p]);
                BarOrText(in + 4, 9, gauges[p] + 4, 8);
                continue;
            }
            for (const Cell &cell : in) {
                if (!cell.Blank()) {
                    return; // (something else there)
                }
            }
        }
        for (int p = 0; p < 4; p++) {
            for (int n = 0; n < kPanelWide; n++) {
                copy.Set(kPanelWide * p + n, kGaugeRow, gauges[p][n]);
            }
        }
    }
    bool MakeCopy() {
        const uint32_t place = (static_cast<uint32_t>(Ram16(kVars + 0x24)) << 8) & 0x3C000;
        if (place == kCopy || kVideoRamLow + kCopy + 0x4000 > kVideoRamHigh) {
            return false;
        }
        uint8_t *video = Ram(kVideoRamLow);
        std::copy_n(video + place, 0x4000, video + kCopy);
        // (in every part of the show too: its panels are the same; a row with anything else in it is left as it is.
        // The panels are on the story scenes' screen too, 910000, a box drawn around their words: as the continue's)
        Map game{video + place}, copy{video + kCopy};
        PutTogether(game, copy, place == 0);
        return true;
    }
} // namespace

void FourVideo(Machine &machine) {
    // (the object list's "4P": the board's picture's, not the game's state, set again before every frame)
    if (g_four) {
        machine.video.objectsTaken = FourObjects;
    } else if (machine.video.objectsTaken == FourObjects) {
        machine.video.objectsTaken = nullptr;
    }
}

// The copy's place's own: with a mark, so that a state made before it was kept loads (what is there then is the game's)
void FourState(Archive &ar) {
    constexpr uint32_t kStagedMark = 0x53544147;
    if (ar.Saving()) {
        ar.Mark(kStagedMark);
        ar.Bytes(g_staged, sizeof(g_staged));
    } else if (ar.NextMark(kStagedMark)) {
        ar.Mark(kStagedMark);
        ar.Bytes(g_staged, sizeof(g_staged));
    } else {
        std::copy_n(Ram(kVideoRamLow + kCopy), sizeof(g_staged), g_staged);
    }
}

bool FourPlayers() {
    return g_four;
}
void SetFourPlayers(bool four) {
    g_four = four;
}

void RegisterFour() {
    for (const Loop &loop : kLoops) {
        AddHook(loop.address, "FourLoop", FourLoop);
    }
    AddHook(0x017306, "PoolSetUp", PoolSetUp);
    AddHook(0x01B854, "PoolRun", PoolRun);
    AddHook(0x07C05E, "PoolLook", PoolLook);
    AddHook(0x0012D2, "CoinFour", CoinFour);
    AddHook(0x0015E4, "ChutesFour", ChutesFour);
    AddHook(0x001634, "ServiceCreditFour", ServiceCreditFour);
    AddHook(0x00478C, "AnyCoinFour", AnyCoinFour);
    AddHook(0x001762, "CreditsSumFour", CreditsSumFour);
    AddHook(0x0053DE, "CreditsClearFour", CreditsClearFour);
    AddHook(0x0B3C3C, "CreditsClearFour", CreditsClearFour);
    for (const uint32_t address : kJoinChutes) {
        AddHook(address, "JoinChuteFour", JoinChuteFour);
    }
    AddHook(0x0166D8, "ControlsFour", ControlsFour);
    AddHook(0x0AA9F6, "DrawFour", DrawFour);
    AddHook(0x01762E, "ClearFour", ClearFour);
    AddHook(0x01BC50, "ClearFour74", ClearFour74);
    AddHook(0x00843E, "CountPlayers", CountPlayers);
    AddHook(0x0051AA, "StartsFree", StartsFree);
    AddHook(0x0051BE, "StartsPressed", StartsPressed);
    AddHook(0x005278, "StartsPaid", StartsPaid);
    AddHook(0x005388, "StartsTaken", StartsTaken);
    AddHook(0x008274, "GameSetUp", GameSetUp);
    AddHook(0x00834C, "GameStarts", GameStarts);
    AddHook(0x00E680, "JoinStates", JoinStates);
    AddHook(0x00EF2E, "JoinStart", JoinStart);
    AddHook(0x01E2F4, "Cursors", Cursors);
    AddHook(0x09E28E, "WeaponLabel", WeaponLabel);
    AddHook(0x09E2E2, "WeaponSign", WeaponSign);
    AddHook(0x0B51C0, "ModesDown", ModesDown);
    AddHook(0x0B51CA, "ModesUp", ModesUp);
    AddHook(0x00405C, "ModeKept", ModeKept);
    AddHook(0x0B51F0, "ModeWords", ModeWords);
    AddHook(0x07982E, "SpreadFour", SpreadFour);
    AddHook(0x0798EE, "SpreadFour", SpreadFour);
    AddHook(0x079892, "MoveFour", MoveFour);
    AddHook(0x0798A4, "CursorMovedFour", CursorMovedFour);
    AddHook(0x0798B0, "ChooseFourPlayers", ChooseFourPlayers);
    AddHook(0x0798C4, "ChosenMovesFour", ChosenMovesFour);
    AddHook(0x00E994, "JoinPassFour", JoinPassFour);
    AddHook(0x00EA2A, "JoinPassFour", JoinPassFour);
    AddHook(0x00EA5A, "JoinPassFour", JoinPassFour);
    AddHook(0x00EAB2, "JoinChosenFour", JoinChosenFour);
    AddHook(0x07983E, "CursorLook", CursorLook);
    uint32_t last = 0;
    for (const Also &also : kAlso) {
        if (also.address != last) { // (two at one place: one hook does both)
            AddHook(also.address, "AlsoFour", AlsoFour);
        }
        last = also.address;
    }
    AddHook(0x008538, "AnyoneFour", AnyoneFour);
    AddHook(0x01E3CE, "ChosenFour", ChosenFour);
    AddHook(0x015918, "SkipFour", SkipFour);
    AddHook(0x0170DC, "SkipFour", SkipFour);
    AddHook(0x017142, "SkipFour", SkipFour);
    AddHook(0x00EE0C, "PressedFour", PressedFour);
    AddHook(0x00ED46, "FromFourth", FromFourth);
    AddHook(0x00EE1E, "FromFourth", FromFourth);
    for (const ForEach &each : kForEach) {
        AddHook(each.address, "ForEachFour", ForEachFour);
    }
    AddHook(0x016896, "GrabFour", GrabFour);
    AddHook(0x0174F6, "GrabClearRound", GrabClearRound);
    AddHook(0x0195EA, "GrabClearFrame", GrabClearFrame);
    AddHook(0x01A58E, "GrabReadThrow", GrabReadThrow);
    AddHook(0x01A600, "GrabReadHold", GrabReadHold);
    AddHook(0x019680, "DropInFour", DropInFour);
    AddHook(0x01C902, "DropFlashFour", DropFlashFour);
    AddHook(0x01C984, "DropFlashFour", DropFlashFour);
    AddHook(0x021F62, "SceneScriptFour", SceneScriptFour);
    AddHook(0x021F8E, "SceneScriptOwnFour", SceneScriptOwnFour);
    AddHook(0x021FC4, "SceneScriptOwnFour", SceneScriptOwnFour);
    AddHook(0x0215F8, "ScenePlaceFour", ScenePlaceFour);
    for (const PlaceRead &read : kPlaceReads) {
        AddHook(read.address, "PlaceReadFour", PlaceReadFour);
    }
    for (const Choose &choose : kChooses) {
        AddHook(choose.address, "ChooseFour", ChooseFour);
    }
    AddHook(0x04A7B0, "OtherFour", OtherFour);
    AddHook(0x0637BA, "OtherFour", OtherFour);
    AddHook(0x065D4A, "OtherFour", OtherFour);
    AddHook(0x05F4C6, "LevelFour", LevelFour);
    for (const Moved &moved : kMoved) {
        AddHook(moved.address, "MovedFour", MovedFour);
    }
    AddHook(0x01D714, "ClearOwnHits", ClearOwnHits);
    AddHook(0x017546, "ClearOwnWords", ClearOwnWords);
    AddHook(0x00F0D8, "HighScoreFour", HighScoreFour);
    for (const PanelTable &t : kPanelTables) {
        AddHook(t.address, "PanelTableFour", PanelTableFour);
    }
    AddHook(0x0AE104, "PortraitFour", PortraitFour);
    AddHook(0x0AE132, "LabelFour", LabelFour);
    AddHook(0x0AEC0E, "BigTextFour", BigTextFour);
    AddHook(0x0AECB2, "BigTextFour", BigTextFour);
    AddHook(0x00F29A, "RankFour", RankFour);
    AddHook(0x00F342, "RankAgainFour", RankAgainFour);
    AddHook(0x01793A, "HighClearFour", HighClearFour);
    AddHook(0x010060, "HighLineFour", HighLineFour);
    AddHook(0x00F266, "ContinueFour", ContinueFour);
    for (const PanelEach &each : kPanelEach) {
        AddHook(each.address, "PanelEachFour", PanelEachFour);
    }
    AddHook(0x0AE330, "TagNewGame", TagNewGame);
    AddHook(0x0AE332, "TagLeaves", TagLeaves);
    AddHook(0x0AE3B2, "TagHit", TagHit);
    for (uint32_t at : kLayouts) {
        AddHook(at, "LayoutFour", LayoutFour);
    }
    for (const Column &column : kColumns) {
        AddHook(column.third, "ColumnFour", ColumnFour);
        if (column.routine != 0x0AC81A) {
            AddHook(column.routine, "ColumnNoOne", ColumnNoOne);
        }
    }
    AddHook(0x0ACEE6, "PlaceColumnA", PlaceColumnA);
    AddHook(0x0ACF7A, "PlaceColumnB", PlaceColumnB);
    AddHook(0x0AD188, "BestFour", BestFour);
    AddHook(0x0ABBBA, "TitleFour", TitleFour);
    AddHook(0x0AD2CE, "ResultsClearedFour", ResultsClearedFour);
    AddHook(0x0AC81A, "HeadingFour", HeadingFour);
    AddHook(0x01CB24, "HitsFour", HitsFour);
    AddHook(0x000E2C, "ShowCopy", ShowCopy);
    AddHook(0x0B1BA8, "KeepStaged", KeepStaged);
}

} // namespace cps2recomp
