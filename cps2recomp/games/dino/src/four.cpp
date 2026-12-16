// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs: a fourth player (the Board page's Players, "Four, a chute each" or "Four, one chute"), as
// Alien vs. Predator has one (games/avsp/src/four.cpp). The game is made for three: it keeps three player records of
// 0x180 from FFB274 and writes out most of what it does for each player once for each, by name. The board reads a
// fourth player's stick, buttons, coin and Start all the same (F1C002, as the third's at F1C000), so what is missing
// is all in the program:
//
// - The record after the third, FFB6F4, is the start of a pool of objects (004C76 sets it up, 023604 runs it). The
//   fourth record is at FFF800 instead, past everything the game uses (no code names A5+7800 or above, and dumps of
//   the attract mode and of play, three players through stages 1 and 2, have it all 0). Its word pointers to objects
//   (movea.w, sign extended) reach it, as they reach everything from FF8000. After it, FFF980 on, is spare RAM for
//   what the fourth needs that the game has only three of.
// - Each record's place (+02: 0, 1, 2) picks tables of three all over (where its panel is drawn, its controls, its
//   coin chute): for the fourth's place, 3, the fourth's entry is given (the third's 16 columns on, in the text
//   screen, where the panels are).
// - What the program does for each of the three by name it does for the fourth too: after the third's, or before it.
//
// With three players or two none of this does anything: the game runs as the board does.
#include "four.h"

#include <algorithm>
#include <cstring>
#include <iterator>

namespace cps2recomp {

namespace {
    using namespace dino;

    using namespace four;

    // --- The fourth's record made as the others' are: 004D8E clears it and sets it up (A0), the place and +5E (0, 10,
    // 20: the third's) set, and 004DD6 gives it its lives
    void MakeFourth(M68K &c) {
        CallFor4(c, 0x004D8E, 0);
        SetRam8(kFourth + 0x02, 3);
        SetRam8(kFourth + 0x5E, 0x20);
        CallFor4(c, 0x004DD6, 0);
    }

    // --- The controls. 000738 reads the board's into A5+16-18 (and A5+1A: the Start buttons in bits 0-2, A5+20 the
    // coins), the frame before's kept in A5+1B-1D and 1F. The fourth's are read too, and its Start is bit 3 of A5+1A.
    bool ReadFour(M68K &c) { // 000812, the rts
        if (!g_four) {
            return false;
        }
        const uint8_t pressed = static_cast<uint8_t>(~c.Read(0xF1C003, 0));
        SetRam8(kIn4Before, Ram8(kIn4));
        SetRam8(kIn4, pressed);
        // (bit 3 is not 0 there: 000738 shifts into it a bit of D1 it has not set, the same frame after frame, and
        // nothing reads it but where the fourth's place is: it is the fourth's Start)
        SetRam8(kVars + 0x1A, static_cast<uint8_t>((Ram8(kVars + 0x1A) & ~8) | (pressed & 0x80 ? 8 : 0)));
        return false;
    }
    // 01883C copies them for play (A5+77A4-77A6, which the demonstrations change): the fourth's too
    bool PlayControlsFour(M68K &c) { // 01884E
        if (g_four) {
            SetRam8(kIn4Play, Ram8(kIn4));
        }
        return false;
    }
    // 007034: the record's (A6) buttons just pressed, by its place: 0, 1, and anything else the third's
    bool PressedFour(M68K &c) { // 007062
        if (!g_four || !IsFourth(c.a[6])) {
            return false;
        }
        SetByte(c, 0, static_cast<uint8_t>(Ram8(kIn4) & ~Ram8(kIn4Before)));
        SetLow8(c.d[1], Ram8(kIn4Before));
        c.cycles += 40;
        Return(c);
        return true;
    }
    // The record's Start bit in A5+1A, by its place (1, 2, and 4 for anything else): 8 for the fourth's
    bool StartBitFour(M68K &c) { // 006FCE, 0071CC, 00752A (and.b d1,d0)
        if (g_four && IsFourth(c.a[6])) {
            SetLow8(c.d[1], 8);
        }
        return false;
    }

    // --- Coins. 09D4BE takes each chute's coin from A5+20 (bits 0-2) into its record (+2 the switch's last frames, +0
    // a time, +1 the coins, or A5+475 with one chute) and 09D3DA makes credits of each chute's coins (+3). The fourth's
    // chute is kChute4: with one chute its coins go to A5+475 all the same (09D55C).
    bool CoinFour(M68K &c) { // 09D504, after the third's
        if (!g_four) {
            return false;
        }
        c.a[0] = kChute4;
        SetLow8(c.d[1], static_cast<uint8_t>(Ram8(kChute4 + 2) << 1));
        c.flagZ = !(Ram8(kIn4) & 0x40);
        CallKeeping(c, 0x09D50A); // (A0, D0, D1 put back by the movem.l after)
        return false;
    }
    bool FourChutes() {
        return g_four && Ram8(kOneChute) == 0;
    }
    bool CreditsFour(M68K &c) { // 09D3A2, the third's bra
        if (FourChutes()) {
            CallKeeping(c, 0x09D3DA, [&] { c.a[0] = kChute4; });
        }
        return false;
    }
    // 09D084: the attract mode goes to the title on a credit or a coin in any chute
    bool AnyCoinFour(M68K &c) { // 09D08C
        if (FourChutes() && (Ram8(kChute4 + 3) | Ram8(kChute4 + 1)) != 0) {
            c.pc = 0x09D0C0;
            c.cycles += 20;
            return true;
        }
        return false;
    }

    // --- Starting a game at the title. 09D196 takes each player's Start (D0 its bit in A5+1A) with a credit, from its
    // chute (09D2A2, A0) or the one chute's (09D2EC), into A5+4CD (D4); with free play every chute is given credits
    // for it and has them taken after.
    bool StartsChutesFour(M68K &c) { // 09D208, after the third's
        if (!g_four) {
            return false;
        }
        if (Ram8(kFreePlay) != 0) {
            SetRam8(kChute4 + 3, 9);
        }
        if (Ram8(kChute4 + 3) != 0) {
            CallKeeping(c, 0x09D2A2, [&] { c.a[0] = kChute4, c.d[0] = 8, c.d[4] = 8; });
        }
        if (Ram8(kFreePlay) != 0) {
            SetRam8(kChute4 + 3, 0);
        }
        return false;
    }
    bool StartsOneChuteFour(M68K &c) { // 09D258, after the third's (A5+46A the credits, 9 with free play)
        if (g_four && Ram8(kVars + 0x46A) != 0) {
            CallKeeping(c, 0x09D2EC, [&] { c.d[0] = 8, c.d[4] = 8; });
        }
        return false;
    }

    // --- The game begins (00A870): the three records made (004D46, 004D5E, 004D76), and each who started (A5+4CD) put
    // in play; then (00AA0E) each placed at the stage's start (004E0A)
    bool GameMadeFour(M68K &c) { // 00A8C6
        if (g_four) {
            MakeFourth(c);
        }
        return false;
    }
    bool GameInFour(M68K &c) { // 00A8FC, before the third's
        if (g_four && (Ram8(kStarting) & 8)) {
            SetRam8(kFourth, 1);
            // (as the others': 00A8DE, 00A8F6, 00A90E call 0A6B74, a count of plays by place and of all, A5+75BA;
            // PlaysCountFour has the fourth's, the place's own being a time)
            SetRam16(kVars + 0x75BA, static_cast<uint16_t>(Ram16(kVars + 0x75BA) + 1));
        }
        return false;
    }
    bool StartPlaceFour(M68K &c) { // 00AA2C, after the third's
        if (g_four) {
            CallFor4(c, 0x004E0A);
        }
        return false;
    }
    // 004E0A: the place at the stage's start from a table of three by the record's place (x, z, y words): the
    // fourth's is the second's, a little further on
    bool StartTableFour(M68K &c) { // 004E3A (move.b 0x2(a6),d1)
        if (!g_four || !IsFourth(c.a[6])) {
            return false;
        }
        SetLow8(c.d[1], 1);
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    // (just after the x is written from the table, so that placed again it is the same: a stage's start places each
    // more than once. One out of the picture, to come in (the second stage's, -30: the car brings them), further
    // out.)
    bool StartPlacedFour(M68K &c) { // 004E4C, after move.w (a0)+,0x8(a6)
        if (g_four && IsFourth(c.a[6]) && InPlay4()) {
            const int16_t x = static_cast<int16_t>(Ram16(kFourth + 0x08));
            SetRam16(kFourth + 0x08, static_cast<uint16_t>(x < 0 ? x - 0x18 : x + 0x18));
        }
        return false;
    }

    // --- Each player's own task of joining, paying, choosing and continuing (006C4A, each frame: 006D60 by +A2, with
    // A6 the record and A4 its chute), and whether the game is over (no one playing or choosing, and one to continue)
    bool JoinFour(M68K &c) { // 006C8A, after the third's
        if (!g_four) {
            return false;
        }
        SetRam8(kFourth + 0x02, 3);
        if (!Running(kCalledJoin)) {
            c.a[6] = kFourth;
            c.a[4] = kChute4;
        }
        return RunFor4(c, kCalledJoin, 0x006D60);
    }
    bool OverFour(M68K &c) { // 006CB8
        if (!g_four) {
            return false;
        }
        bool playing = false, toContinue = false;
        for (uint32_t p : {Player(0), Player(1), Player(2), kFourth}) {
            const uint8_t state = Ram8(p + kState);
            playing = playing || state == 4 || state == 6;
            toContinue = toContinue || state == 8;
        }
        c.pc = playing || !toContinue ? 0x006D4A : 0x006D22;
        c.cycles += 80;
        return true;
    }
    // 007072: a player joins, its record made by its place (004D46, 004D5E, and 004D76 for anything else)
    bool JoinMakeFour(M68K &c) { // 007080 (jsr $4D76)
        if (!g_four || !IsFourth(c.a[6])) {
            return false;
        }
        MakeFourth(c);
        c.pc = 0x00709A;
        c.cycles += 40;
        return true;
    }
    // 00723E: a cursor at the character select moves on (D1) past any character chosen by another player choosing or
    // playing (+A2 4 or 6, +03, not its place D2): the fourth's too. With four, past those playing only (00727A,
    // 0072A6, 0072D2: another choosing is no bar), as at the opening's select; the first to choose has the character
    // and the others choosing on it go on to the next free (0071EE)
    bool ChosenFour(M68K &c) { // 0072EC, the rts
        if (!g_four || !(Ram8(kStarting) & 8) || (c.d[2] & 0xFF) == 3) {
            return false;
        }
        const uint8_t state = Ram8(kFourth + kState);
        if (state == 6 && Ram8(kFourth + 3) == (c.d[0] & 0xFF)) {
            c.pc = 0x00723E;
            c.cycles += 30;
            return true;
        }
        return false;
    }
    bool JoinPassFour(M68K &c) { // 00727A, 0072A6, 0072D2 (cmpi.b #$4,state: one choosing passed over)
        if (!FourthIn() && !(g_four && IsFourth(c.a[6]))) { // (or the fourth is the one joining: 0070D4 comes before its bit is set)
            return false;
        }
        c.pc = c.pc == At(0x00727A) ? 0x007292 : c.pc == At(0x0072A6) ? 0x0072BE : 0x0072EC;
        c.cycles += 20;
        return true;
    }
    bool JoinChosenFour(M68K &c) { // 0071EE, the chooser (A6) playing now
        if (!FourthIn() && !(g_four && IsFourth(c.a[6]))) { // (or the fourth is the one joining: 0070D4 comes before its bit is set)
            return false;
        }
        const uint32_t self = c.a[6] & 0xFFFFFF;
        for (uint32_t record : {Player(0), Player(1), Player(2), kFourth}) {
            if (record == self || Ram8(record + kState) != 4 || Ram8(record + 3) != Ram8(self + 3) ||
                (record == kFourth && !(Ram8(kStarting) & 8))) {
                continue;
            }
            CallKeeping(c, 0x00723E, [&] { c.a[6] = record, c.d[1] = 1; });
        }
        return false;
    }
    // Things done for each record, the third's last: the fourth's too
    bool PlaysFour(M68K &c) { // 007486 (lea 0x3574(a5),a0, falling into 00748A: +103, the plays, one more)
        if (g_four) {
            CallFor4(c, 0x00748A, 0);
        }
        return false;
    }
    bool PanelsJoinFour(M68K &c) { // 007574 (007580 for each, A6)
        if (g_four) {
            CallFor4(c, 0x007580);
        }
        return false;
    }
    bool CountdownFour(M68K &c) { // 008182 (007EE8 for each to continue)
        if (g_four && Ram8(kFourth + kState) == 8) {
            CallFor4(c, 0x007EE8);
        }
        return false;
    }

    // --- Each frame (018834): each player in play's own routine (018952, A6), the ones held by another (+2E 0E)
    // after the others; and their order among those in play (00A502: +118, 0-2, from a table of eight)
    bool UpdateFour(M68K &c) { // 0188BE, 018930 (before the third's)
        if (g_four && InPlay4() && ((Ram8(kFourth + 0x2E) == 0x0E) == (c.pc == At(0x018930)))) {
            CallFor4(c, 0x018952);
        }
        return false;
    }
    // (The game's own table at 00A53A, by who is in, gives P1 0, P2 1 in P1+P2, P3 1 in P1+P3 and in P2+P3, and 0, 1, 2
    // in all three: each in play's rank among those in play, which is this count. The tables +118 picks from (985C,
    // 9AE4, 9B5C, A498) have three entries each, so with all four in the fourth's 2 is the third's too: three looks
    // is all the game has, and the fourth takes the last. With the fourth not in play the game's own routine runs.)
    bool OrderFour(M68K &c) { // 00A502
        if (!g_four || !InPlay4()) {
            return false;
        }
        uint8_t n = 0;
        for (uint32_t p : {Player(0), Player(1), Player(2), kFourth}) {
            if (Ram8(p) != 0) {
                SetRam8(p + 0x118, std::min<uint8_t>(n++, 2));
            } else {
                SetRam8(p + 0x118, 0);
            }
        }
        c.cycles += 80;
        Return(c);
        return true;
    }
    // The players' list for hits (A5+6718 their count, A5+6720 where the next goes: words, going down from A5+672E,
    // made each frame by 0105E8, by 004BC0 for each player, which takes three at most; after them is A5+6726, another
    // list's): with four, in the spare RAM, and four
    bool HitListFour(M68K &c) { // 0049EC, 0105EE (lea 0x672E(a5),a0)
        if (!g_four) {
            return false;
        }
        c.a[0] = kHitTop;
        c.pc += 4;
        c.cycles += 8;
        return true;
    }
    bool HitListAddFour(M68K &c) { // 004BC0 (cmpi.w #$3,0x6718(a5))
        if (!g_four) {
            return false;
        }
        c.pc = Ram16(kVars + 0x6718) >= 4 ? 0x004BD8 : 0x004BCA;
        c.cycles += 30;
        return true;
    }

    // --- The opening's character select (00AD46, A6 A5+62C): a record of 12 for each player (A6+0C, 18, 24: +0 the
    // place, +1 its state, +2 the character, +4 the choice's state, +5 a time), each run by 00B06A (A4, D5 the place
    // times 8). The fourth's is kSel4.
    bool SelectMadeFour(M68K &c) { // 00AE6E, the three made
        if (g_four) {
            for (uint32_t n = 0; n < 12; n++) {
                SetRam8(kSel4 + n, 0);
            }
            SetRam8(kSel4 + 0, 3);
            SetRam8(kSel4 + 2, 0xFF);
            SetRam8(kSel4 + 5, 0x0A);
            SetRam32(kSelObj4, 0);
        }
        return false;
    }
    // 0888C6: the cursor's object (its label on a banner) put across from where its player's character is (088922: the
    // record's +2, A5+62C and 0E, 1A, 26 by +26), and let go when it has chosen (08895E: the record's +1, 4 or more)
    bool Fourth(const M68K &c) {
        return g_four && Ram32(kSelObj4) != 0 && (c.a[6] & 0xFFFFFF) == Ram32(kSelObj4);
    }
    bool CursorAtFour(M68K &c) { // 088932 (adda.w d0,a4)
        if (Fourth(c)) {
            c.a[4] = kSel4 + 2;
            c.pc += 2;
            c.cycles += 8;
            return true;
        }
        return false;
    }
    bool CursorDoneFour(M68K &c) { // 088970 (adda.w d0,a4)
        if (Fourth(c)) {
            c.a[4] = kSel4;
            c.pc += 2;
            c.cycles += 8;
            return true;
        }
        return false;
    }
    // 00AF7C: when the select's time is out each player's button 10 is pressed for it (A5+16-18), its choice made:
    // the fourth's too
    bool TimeOutFour(M68K &c) { // 00AF94 (move.b #$10,0x16(a5): the time out)
        if (g_four) {
            SetRam8(kIn4, 0x10);
        }
        return false;
    }
    bool SelectFour(M68K &c) { // 00B028, after the third's
        if (!g_four) {
            return false;
        }
        SelectPalettes();
        if (!(Ram8(kStarting) & 8)) {
            return false;
        }
        if (Ram8(kSel4 + 5) != 0) {
            SetRam8(kSel4 + 5, static_cast<uint8_t>(Ram8(kSel4 + 5) - 1));
            SetRam8(c.a[6] + 9, 0x0A);
            SetRam8(c.a[6] + 0x0A, 1);
        }
        CallKeeping(c, 0x00B06A, [&] { c.a[4] = kSel4, c.d[5] = 0x18; });
        return false;
    }
    bool SelectDoneFour(M68K &c) { // 00B03A (cmpi.b #$4,d0: the three's +4 or'd)
        if (g_four && (Ram8(kStarting) & 8)) {
            c.d[0] |= Ram8(kSel4 + 4);
        }
        return false;
    }
    bool SelectLookFour(M68K &c) { // 00B0A8 (lea $B07E(pc,d5.w),a1): the cursor's object, as the first's, lower
        if (!g_four || (c.d[5] & 0xFFFF) != 0x18) {
            return false;
        }
        SetRam32(kSelLook4, c.Read(0x00B07E, 2));
        SetRam32(kSelLook4 + 4, 0x00580000);
        c.a[1] = kSelLook4;
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    bool SelectControlsFour(M68K &c) { // 00B140 (lea $B10A(pc,d0.w),a0: the place times 8)
        if (!g_four || (c.d[0] & 0xFFFF) != 24) {
            return false;
        }
        SetRam32(kInPair4, kIn4);
        SetRam32(kInPair4 + 4, kIn4Before);
        c.a[0] = kInPair4;
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    // --- Choosing with four at the opening's select. A cursor moves past a character with a cursor on it (00B234: A6+3,
    // A5+62F, a bit for each), so with four players all four always have one and none can move. With four, a cursor
    // moves past only those another has chosen (its record's +1 4), and the first to choose a character has it: a
    // button on one taken does nothing, the time running out gives the first free (in place order, as the game does
    // them), and the others on one chosen go to the next free (00B204). A6+3 is made again from where the cursors are
    // after each one's frame (00B248), as the game wants it when the choosing is done (the characters chosen); the
    // cursors' labels stand each at its place's height (00B07E), so two on one character are both seen.
    uint32_t SelRecord(int p) {
        return p == 3 ? kSel4 : kVars + 0x62C + 0x0C * static_cast<uint32_t>(p + 1);
    }
    bool SelIn(int p) {
        return (Ram8(kStarting) & (1 << p)) && Ram8(SelRecord(p) + 1) != 0 && Ram8(SelRecord(p) + 2) < 4;
    }
    uint8_t SelTaken(uint32_t self) {
        uint8_t taken = 0;
        for (int p = 0; p < 4; p++) {
            const uint32_t record = SelRecord(p);
            if (SelIn(p) && record != self && Ram8(record + 1) >= 4) {
                taken = static_cast<uint8_t>(taken | (1 << Ram8(record + 2)));
            }
        }
        return taken;
    }
    bool SelMoveFour(M68K &c) { // 00B23A (btst d0,0x3(a6): a cursor there)
        if (!FourthIn()) {
            return false;
        }
        c.flagZ = !(SelTaken(c.a[4] & 0xFFFFFF) & (1 << (c.d[0] & 7)));
        c.pc += 4;
        c.cycles += 16;
        return true;
    }
    bool SelHereFour(M68K &c) { // 00B248, the rts of each one's frame (00B122)
        if (FourthIn()) {
            uint8_t here = 0;
            for (int p = 0; p < 4; p++) {
                if (SelIn(p)) {
                    here = static_cast<uint8_t>(here | (1 << Ram8(SelRecord(p) + 2)));
                }
            }
            SetRam8(kVars + 0x62F, here);
        }
        return false;
    }
    bool SelChooseFour(M68K &c) { // 00B186: chosen (a button, the time out, or made to: 00B134)
        if (!FourthIn()) {
            return false;
        }
        const uint32_t self = c.a[4] & 0xFFFFFF;
        const uint8_t taken = SelTaken(self);
        if (!(taken & (1 << (Ram8(self + 2) & 7)))) {
            return false;
        }
        const uint32_t select = kVars + 0x62C;
        const bool timeOut = Ram8(select + 9) == 0 && Ram8(select + 0x0A) == 0x3C;
        const bool made = (Ram8(kVars + 0x1A) & ~Ram8(kVars + 0x1F) & (1 << Ram8(self))) != 0;
        if (!timeOut && !made) {
            c.pc = 0x00B248; // (a button: taken already, nothing)
            c.cycles += 20;
            return true;
        }
        for (uint8_t n = 0; n < 4; n++) {
            if (!(taken & (1 << n))) {
                SetRam8(self + 2, n);
                break;
            }
        }
        return false;
    }
    bool SelChosenFour(M68K &c) { // 00B204 (move.b #$4,0x1(a4): chosen)
        if (!FourthIn()) {
            return false;
        }
        const uint32_t self = c.a[4] & 0xFFFFFF;
        const uint8_t character = Ram8(self + 2);
        for (int p = 0; p < 4; p++) {
            const uint32_t record = SelRecord(p);
            if (!SelIn(p) || record == self || Ram8(record + 1) >= 4 || Ram8(record + 2) != character) {
                continue;
            }
            const uint8_t taken = static_cast<uint8_t>(SelTaken(record) | (1 << character));
            for (uint8_t step = 1; step < 4; step++) {
                const uint8_t next = static_cast<uint8_t>((character + step) & 3);
                if (!(taken & (1 << next))) {
                    SetRam8(record + 2, next);
                    break;
                }
            }
        }
        return false;
    }
    // 00B824: the choosing over, the portraits of the characters chosen lit (00B846: each of the three's +2 sets a byte
    // by character from A6+32, the select's A5+62C; 00B94C fades those up, 00B91A the others down): the fourth's too
    bool SelLitFour(M68K &c) { // 00B85A, after the three's
        if (g_four && SelIn(3)) {
            SetRam8(c.a[6] + 0x32 + Ram8(kSel4 + 2), 1);
        }
        return false;
    }
    // 009A84: a player's sound, by its record from a table of three by place (lea, then movea.l (a1),a1)
    bool RecordAtFour(M68K &c) { // 009A92
        if (!g_four || (c.d[0] & 0xFFFF) != 12) {
            return false;
        }
        SetRam32(kRecordPtr, kFourth);
        c.a[1] = kRecordPtr;
        c.pc += 4;
        c.cycles += 12;
        return true;
    }

    // --- Tables of three by the record's place. A long read from one (movea.l T(pc,dN.w),aM, or 0(aX,dN.w): the place
    // times 4 in dN, 12 for the fourth) gives the fourth's: a place in the text screen (the third's 16 columns on), a
    // record or a player's controls.
    enum class Is : uint8_t { kText, kRecord, kControls, kPlayControls, kBlock };
    struct Long {
        uint32_t address;
        uint32_t table; // (0: 0(aX,dN.w), X below)
        uint8_t index, to, base;
        Is is;
    };
    constexpr Long kLongs[] = {
        {HookAt(At(0x006164)), 0x006186, 0, 0, 0, Is::kRecord},   {HookAt(At(0x00720E)), 0x007226, 0, 0, 0, Is::kControls},
        {HookAt(At(0x00761A)), 0x007640, 0, 1, 0, Is::kText},     {HookAt(At(0x007636)), 0x007640, 0, 1, 0, Is::kText},
        {HookAt(At(0x007AEE)), 0x007B34, 0, 0, 0, Is::kText},     {HookAt(At(0x007BDA)), 0x007BF4, 0, 1, 0, Is::kText},
        {HookAt(At(0x007DA8)), 0x007E20, 0, 0, 0, Is::kText},     {HookAt(At(0x007EA8)), 0, 0, 1, 1, Is::kText},
        {HookAt(At(0x007F06)), 0x007F48, 1, 0, 0, Is::kText},     {HookAt(At(0x0081BC)), 0, 0, 1, 1, Is::kText},
        {HookAt(At(0x008222)), 0x00824E, 0, 1, 0, Is::kText},     {HookAt(At(0x008236)), 0x008242, 0, 1, 0, Is::kText},
        {HookAt(At(0x0082B4)), 0x0082D4, 0, 1, 0, Is::kText},     {HookAt(At(0x008308)), 0, 0, 1, 1, Is::kText},
        {HookAt(At(0x015CA0)), 0x015CA6, 0, 4, 0, Is::kBlock},    {HookAt(At(0x015CBC)), 0x015CD2, 0, 0, 0, Is::kControls},
        {HookAt(At(0x016324)), 0x01632A, 0, 0, 0, Is::kText},     {HookAt(At(0x01897C)), 0, 0, 0, 0, Is::kPlayControls},
        {HookAt(At(0x02BAB6)), 0x02B002, 0, 6, 0, Is::kRecord},   {HookAt(At(0x060D98)), 0x060DDC, 0, 0, 0, Is::kRecord},
        {HookAt(At(0x060DB2)), 0x060DDC, 0, 0, 0, Is::kRecord},   {HookAt(At(0x060DCC)), 0x060DDC, 0, 0, 0, Is::kRecord},
        {HookAt(At(0x0AB20E)), 0x0AB224, 0, 0, 0, Is::kControls},
        {HookAt(At(0x00B1B4)), 0, 0, 0, 0, Is::kRecord},     {HookAt(At(0x00B270)), 0x00B28C, 0, 0, 0, Is::kText},
        {HookAt(At(0x015AC8)), 0, 0, 0, 0, Is::kText},
        {HookAt(At(0x015CFA)), 0x015D06, 0, 0, 0, Is::kText}, // (the best scores' entry, where it is drawn)
        // (a player who made an attack, or was hit, by its place: 01113C on, 02AF9C, 03262A)
        {HookAt(At(0x01114A)), 0x0111BA, 1, 2, 0, Is::kRecord},   {HookAt(At(0x011192)), 0x0111BA, 0, 6, 0, Is::kRecord},
        {HookAt(At(0x011218)), 0x0111BA, 1, 2, 0, Is::kRecord},   {HookAt(At(0x01123A)), 0x011256, 0, 6, 0, Is::kRecord},
        {HookAt(At(0x0114A4)), 0, 1, 2, 2, Is::kRecord},          {HookAt(At(0x0114D0)), 0, 0, 6, 6, Is::kRecord},
        {HookAt(At(0x011560)), 0, 1, 2, 2, Is::kRecord},          {HookAt(At(0x01158C)), 0, 0, 6, 6, Is::kRecord},
        {HookAt(At(0x02AFAE)), 0x02B002, 0, 0, 0, Is::kRecord},   {HookAt(At(0x032636)), 0x03266E, 0, 0, 0, Is::kRecord},
    };
    bool LongFour(M68K &c) {
        if (!g_four) {
            return false;
        }
        for (const Long &l : kLongs) {
            if (l.address != c.pc) {
                continue;
            }
            if ((c.d[l.index] & 0xFFFF) != 12) {
                return false;
            }
            uint32_t v = 0;
            switch (l.is) {
            case Is::kText: {
                const uint32_t table = l.table ? l.table : c.a[l.base];
                v = c.Read(table + 8, 2) + 0x800;
                break;
            }
            case Is::kRecord: v = kFourth; break;
            case Is::kControls: v = kIn4; break;
            case Is::kPlayControls: v = kIn4Play; break;
            case Is::kBlock: v = kBlock4; break;
            }
            c.a[l.to] = v;
            c.pc += 4;
            c.cycles += 18;
            return true;
        }
        return false;
    }
    // 0AB206: the controls and, 12 bytes on in the same table, the frame before's
    bool ControlsBeforeFour(M68K &c) { // 0AB21A
        if (!g_four || (c.d[0] & 0xFFFF) != 24) {
            return false;
        }
        c.a[0] = kIn4Before;
        c.pc += 4;
        c.cycles += 18;
        return true;
    }
    // A place in the text screen (column, row and two bytes more, 4 bytes) read by 000F94 from a table of three by
    // place (lea T(pc,d0.w),a0): the fourth's the third's 16 columns on, in the spare RAM
    struct Text {
        uint32_t address, table;
    };
    constexpr Text kTexts[] = {
        {HookAt(At(0x007FA2)), 0x007FB6}, {HookAt(At(0x007FE6)), 0x007FFA}, {HookAt(At(0x008020)), 0x00803C},
        {HookAt(At(0x016656)), 0x01666A},
    };
    bool TextFour(M68K &c) {
        if (!g_four || (c.d[0] & 0xFFFF) != 12) {
            return false;
        }
        for (const Text &t : kTexts) {
            if (t.address == c.pc) {
                for (uint32_t n = 0; n < 4; n++) {
                    SetRam8(kText4 + n, static_cast<uint8_t>(c.Read(t.table + 8 + n, 0)));
                }
                SetRam8(kText4, static_cast<uint8_t>(Ram8(kText4) + 0x10));
                c.a[0] = kText4;
                c.pc += 4;
                c.cycles += 12;
                return true;
            }
        }
        return false;
    }
    // A word of a table of three by place (the place times 2 in D0): the fourth's
    struct Word {
        uint32_t address;
        uint8_t size;   // (of the instruction)
        int8_t to;      // (a D register, or -1: the word at A6+field)
        uint8_t field;
        uint16_t value;
    };
    constexpr Word kWords[] = {
        {HookAt(At(0x006366)), 4, 0, 0, 0x28},    // (0062D6: back in play, how far down: 20, 30, 40)
        {HookAt(At(0x00637E)), 6, -1, 0x10, 0x28}, // (006370, the same)
    };
    bool WordFour(M68K &c) {
        if (!g_four || (c.d[0] & 0xFFFF) != 6) {
            return false;
        }
        for (const Word &w : kWords) {
            if (w.address != c.pc) {
                continue;
            }
            if (w.to >= 0) {
                SetWord(c, w.to, w.value);
            } else {
                SetRam16(c.a[6] + w.field, w.value);
            }
            c.pc += w.size;
            c.cycles += 18;
            return true;
        }
        return false;
    }
    // 0A6B74: a count of plays by place (words from A5+75BC; the fourth's would be A5+75C2, a time), and of all
    bool PlaysCountFour(M68K &c) { // 0A6B74
        if (!g_four || !IsFourth(c.a[6])) {
            return false;
        }
        SetRam16(kVars + 0x75BA, static_cast<uint16_t>(Ram16(kVars + 0x75BA) + 1));
        c.cycles += 40;
        Return(c);
        return true;
    }
    // 032B94: the buttons of the player an enemy goes for (+76), by its place (anything past the second the third's)
    bool TargetPressedFour(M68K &c) { // 032BBE
        if (!g_four || !IsFourth(c.a[0])) {
            return false;
        }
        SetLow8(c.d[0], Ram8(kIn4));
        SetLow8(c.d[1], Ram8(kIn4Before));
        c.cycles += 24;
        Return(c);
        return true;
    }
    // 093BB2: an object's animation by its player's place (+02, plus 2: a list of three): the fourth's is the first's
    bool PlaceAnimationFour(M68K &c) { // 093BB8 (addq.b #2,d0)
        if (g_four && (c.d[0] & 0xFF) == 3) {
            c.d[0] &= 0xFFFFFF00u;
        }
        return false;
    }
    // 03242E: how many enemies go for each player (+E4-E7, kept from the frame before in +E0-E3; an enemy whose player
    // is none of the first two counted for the first): the fourth's own
    bool CountedFour(M68K &c) { // 032458, after the three are cleared
        if (g_four) {
            SetRam32(kFourth + 0xE0, Ram32(kFourth + 0xE4));
            SetRam32(kFourth + 0xE4, 0);
        }
        return false;
    }
    bool CountedOnFour(M68K &c) { // 0324A2 (lea 0x3274(a5),a2: not the third or the second)
        if (g_four && IsFourth(c.a[2])) {
            c.pc = 0x0324A6;
            c.cycles += 8;
            return true;
        }
        return false;
    }
} // namespace

void FourFrame(Machine &machine) {
    dino::four::LabelFrame(machine);
}

bool FourPlayers() {
    return dino::four::g_four;
}

uint32_t FourthRecord() {
    return dino::four::kFourth;
}

void SetFourPlayers(bool on) {
    dino::four::g_four = on;
}

void RegisterFour() {
    using namespace dino::four;
    if (!dino::family::kFour) {
        return;
    }
    RegisterPlay();
    RegisterPanels();
    RegisterEnemies();
    RegisterLabel();
    RegisterScript();
    RegisterTag();
    RegisterTally();
    AddHook(At(0x000812), "ReadFour", ReadFour);
    AddHook(At(0x01884E), "PlayControlsFour", PlayControlsFour);
    AddHook(At(0x007062), "PressedFour", PressedFour);
    AddHook(At(0x006FCE), "StartBitFour", StartBitFour);
    AddHook(At(0x0071CC), "StartBitFour", StartBitFour);
    AddHook(At(0x00752A), "StartBitFour", StartBitFour);
    AddHook(At(0x09D504), "CoinFour", CoinFour);
    AddHook(At(0x09D3A2), "CreditsFour", CreditsFour);
    AddHook(At(0x09D08C), "AnyCoinFour", AnyCoinFour);
    AddHook(At(0x09D208), "StartsChutesFour", StartsChutesFour);
    AddHook(At(0x09D258), "StartsOneChuteFour", StartsOneChuteFour);
    AddHook(At(0x00A8C6), "GameMadeFour", GameMadeFour);
    AddHook(At(0x00A8FC), "GameInFour", GameInFour);
    AddHook(At(0x00AA2C), "StartPlaceFour", StartPlaceFour);
    AddHook(At(0x004E3A), "StartTableFour", StartTableFour);
    AddHook(At(0x004E4C), "StartPlacedFour", StartPlacedFour);
    AddHook(At(0x006C8A), "JoinFour", JoinFour);
    AddHook(At(0x006CB8), "OverFour", OverFour);
    AddHook(At(0x007080), "JoinMakeFour", JoinMakeFour);
    AddHook(At(0x0072EC), "ChosenFour", ChosenFour);
    AddHook(At(0x00727A), "JoinPassFour", JoinPassFour);
    AddHook(At(0x0072A6), "JoinPassFour", JoinPassFour);
    AddHook(At(0x0072D2), "JoinPassFour", JoinPassFour);
    AddHook(At(0x0071EE), "JoinChosenFour", JoinChosenFour);
    AddHook(At(0x007486), "PlaysFour", PlaysFour);
    AddHook(At(0x007574), "PanelsJoinFour", PanelsJoinFour);
    AddHook(At(0x008182), "CountdownFour", CountdownFour);
    AddHook(At(0x0188BE), "UpdateFour", UpdateFour);
    AddHook(At(0x018930), "UpdateFour", UpdateFour);
    AddHook(At(0x00A502), "OrderFour", OrderFour);
    AddHook(At(0x0049EC), "HitListFour", HitListFour);
    AddHook(At(0x0105EE), "HitListFour", HitListFour);
    AddHook(At(0x004BC0), "HitListAddFour", HitListAddFour);
    AddHook(At(0x00AE6E), "SelectMadeFour", SelectMadeFour);
    AddHook(At(0x088932), "CursorAtFour", CursorAtFour);
    AddHook(At(0x088970), "CursorDoneFour", CursorDoneFour);
    AddHook(At(0x00AF94), "TimeOutFour", TimeOutFour);
    AddHook(At(0x00B028), "SelectFour", SelectFour);
    AddHook(At(0x00B03A), "SelectDoneFour", SelectDoneFour);
    AddHook(At(0x00B0A8), "SelectLookFour", SelectLookFour);
    AddHook(At(0x00B140), "SelectControlsFour", SelectControlsFour);
    AddHook(At(0x00B23A), "SelMoveFour", SelMoveFour);
    AddHook(At(0x00B248), "SelHereFour", SelHereFour);
    AddHook(At(0x00B186), "SelChooseFour", SelChooseFour);
    AddHook(At(0x00B204), "SelChosenFour", SelChosenFour);
    AddHook(At(0x00B85A), "SelLitFour", SelLitFour);
    AddHook(At(0x009A92), "RecordAtFour", RecordAtFour);
    AddHook(At(0x0A6B74), "PlaysCountFour", PlaysCountFour);
    AddHook(At(0x032BBE), "TargetPressedFour", TargetPressedFour);
    AddHook(At(0x093BB8), "PlaceAnimationFour", PlaceAnimationFour);
    AddHook(At(0x032458), "CountedFour", CountedFour);
    AddHook(At(0x0324A2), "CountedOnFour", CountedOnFour);
    for (const Long &l : kLongs) {
        AddHook(l.address, "LongFour", LongFour);
    }
    AddHook(At(0x0AB21A), "ControlsBeforeFour", ControlsBeforeFour);
    for (const Text &t : kTexts) {
        AddHook(t.address, "TextFour", TextFour);
    }
    for (const Word &w : kWords) {
        AddHook(w.address, "WordFour", WordFour);
    }
}

} // namespace cps2recomp
