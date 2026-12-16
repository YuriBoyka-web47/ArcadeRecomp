// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): the camera, its panel's parts, its score, its place among the best
// scores, and what the game does for each player at a stage's start and end.
#include "four.h"

#include <algorithm>

namespace cps2recomp::dino::four {

namespace {
    // --- The camera. 020A8C (and 022600, the same for another way of moving) takes the players' bounds (D0-D3: the
    // furthest across and the nearest, the highest and lowest +54 plus +10) from each in play and up (020AF2, A0), and
    // whether any is in play (020ACA); 020B28 counts them into +5E; 0211D8 takes the lowest +0C of those in play
    bool CameraBoundsFour(M68K &c) { // 020ABA, 02262E (after the third's)
        const uint32_t p = kFourth;
        if (!g_four || Ram8(p) == 0 || Ram8(p + 4) == 0) {
            return false;
        }
        auto word = [&](int r) { return static_cast<uint16_t>(c.d[r]); };
        auto set = [&](int r, uint16_t v) { SetLow16(c.d[r], v); };
        const uint16_t y = static_cast<uint16_t>(Ram16(p + 0x54) + Ram16(p + 0x10)), x = Ram16(p + 0x08);
        if (word(2) < y) {
            set(2, y);
        }
        if (word(3) > y) {
            set(3, y);
        }
        if (word(0) < x) {
            set(0, x);
        }
        if (word(1) > x) {
            set(1, x);
        }
        return false;
    }
    bool CameraAnyFour(M68K &c) { // 020AD6, 02264A (beq, after the three's +00 or'd into D4)
        if (g_four) {
            const uint8_t v = static_cast<uint8_t>(c.d[4] | Ram8(kFourth));
            SetLow8(c.d[4], v);
            c.flagZ = v == 0;
            c.flagN = (v & 0x80) != 0;
        }
        return false;
    }
    bool CameraCountFour(M68K &c) { // 020B4A, 0226BE, the rts
        if (g_four && InPlay4()) {
            SetRam8(c.a[6] + 0x5E, static_cast<uint8_t>(Ram8(c.a[6] + 0x5E) + 1));
        }
        return false;
    }
    bool CameraLowFour(M68K &c) { // 02120C, the rts (D0 the lowest +0C)
        if (g_four && InPlay4() && Ram16(kFourth + 0x0C) <= static_cast<uint16_t>(c.d[0])) {
            SetLow16(c.d[0], Ram16(kFourth + 0x0C));
        }
        return false;
    }

    // --- The panels (0162BE: each in play's, 0162F8 the portrait, the lives, the name and the health, then 015948 the
    // places among the best scores), the health's warning (01667E: 0166AE says, 016704 flashes it), and "PRESS START"
    // where one could join (0165FC: 01664E with D0 the place times 4)
    bool PanelFour(M68K &c) { // 0162E6, before the third's
        if (g_four && InPlay4()) {
            CallFor4(c, 0x0162F8);
        }
        return false;
    }
    bool WarningFour(M68K &c) { // 0166AC, the rts after the third's
        if (g_four && CallFor4(c, 0x0166AE).c) {
            CallFor4(c, 0x016704);
        }
        return false;
    }
    // 01664E blanks a place not playing by a table of three (col, row, width, height, for 000F94): the fourth's from its
    // own, columns 48-63 of rows 34-37 (12 would read the two players' table, and blank the first two's)
    constexpr uint32_t kBlank4 = kOwn + 0x34; // (4 bytes)
    void BlankFour(M68K &c) {
        SetRam32(kBlank4, 0x30021004);
        CallKeeping(c, 0x000F94, [&] { c.a[0] = kBlank4; });
    }
    bool JoinTextFour(M68K &c) { // 01662C, before the third's
        if (g_four && !InPlay4() && Ram8(kFourth + kState) != 6) {
            BlankFour(c);
        }
        return false;
    }
    // The attract's demonstrations (A5+602 set, 09A0BC) draw the panels (0162AE) of three playing: the fourth's place,
    // which the game never has, would be left empty (the task that says INSERT COIN where one could join, 006C4A, is
    // a game's only). What that task says with no credit is drawn there, by a record whose place, +2, is the fourth's:
    // FREE PLAY (0081DE) on free play (A5+46B, as 006E3A), else INSERT COIN (008050).
    constexpr uint32_t kDemoRecord4 = kOwn + 0x38; // (its +2 only)
    bool PanelsAgainFour(M68K &c) { // 0162B4, after 0162BE
        if (g_four && Ram16(kVars + 0x602) != 0) {
            SetRam8(kDemoRecord4 + 2, 3);
            CallKeeping(c, Ram8(kVars + 0x46B) != 0 ? 0x0081DE : 0x008050, [&] { c.a[6] = kDemoRecord4; });
        }
        return false;
    }
    // 015948: each in play's place among the best scores (+10A, from 51 down), shown in its panel (015974); one place
    // down for each other in play with more (015A52, by a table of the other two by place): with the other three
    bool RankFour(M68K &c) { // 015A52
        if (!g_four || !InPlay4()) { // (the board's own with the fourth not in play)
            return false;
        }
        const uint32_t self = c.a[6] & 0xFFFFFF;
        const int32_t mine = static_cast<int32_t>(Ram32(self + 0x100));
        for (int n = 0; n < 4; n++) {
            const uint32_t p = Record(n);
            if (p != self && Ram8(p) != 0 && mine < static_cast<int32_t>(Ram32(p + 0x100)) && Ram8(self + 0x10A) <= 0x32) {
                SetRam8(self + 0x10A, static_cast<uint8_t>(Ram8(self + 0x10A) + 1));
            }
        }
        c.cycles += 120;
        Return(c);
        return true;
    }
    bool RanksFour(M68K &c) { // 015964, before the third's
        if (g_four && InPlay4()) {
            CallFor4(c, 0x015974);
        }
        return false;
    }

    // --- Scores (+100, four bytes of BCD). 00FFC8 gives the points of an attack (D0 their number) to the record that
    // made it (A2), and marks its place's to be drawn again (A5-7133, -7132, -7131 by place, A5-7134 any); 010036 to the
    // record by its place (A6); 00FF42 to each in play. 0100DA draws those marked (0101B6, A0 the place in the text
    // screen, D0 the score) and looks for a life won (006B98); 0101E6 draws all of them.
    void AddPoints(uint32_t record, uint32_t points) {
        uint8_t carry = 0;
        for (int n = 3; n >= 0; n--) {
            const uint32_t at = record + 0x100 + static_cast<uint32_t>(n);
            const uint8_t a = Ram8(at), b = static_cast<uint8_t>(points >> (8 * (3 - n)));
            int low = (a & 0xF) + (b & 0xF) + carry, high = (a >> 4) + (b >> 4);
            if (low > 9) {
                low -= 10;
                high++;
            }
            carry = high > 9;
            if (carry) {
                high -= 10;
            }
            SetRam8(at, static_cast<uint8_t>((high << 4) | low));
        }
        if (carry) {
            SetRam32(record + 0x100, 0x99999999u);
        }
    }
    // (by the place, +02: points made by an object of the fourth's, a weapon it threw, have its place, 3)
    bool PointsByMakerFour(M68K &c) { // 00FFE8 (the third's mark: anything past the second)
        if (g_four && Ram8(c.a[2] + 2) == 3) {
            SetRam8(kScoreMark4, 1);
            c.pc = 0x010002;
            c.cycles += 20;
            return true;
        }
        return false;
    }
    bool PointsByPlaceFour(M68K &c) { // 0100AC (the third's: anything past the second; A6 the record or an object)
        if (!g_four || Ram8(c.a[6] + 2) != 3) {
            return false;
        }
        SetRam32(kVars - 0x7138, c.d[1]);
        AddPoints(kFourth, c.d[1]);
        SetRam8(kVars - 0x7134, 1);
        SetRam8(kScoreMark4, 1);
        c.cycles += 100;
        Return(c);
        return true;
    }
    bool PointsAllFour(M68K &c) { // 00FFA0, after the third's
        if (g_four && InPlay4() && Ram8(kFourth + 4) != 0) {
            CallFor4(c, 0x00FFAC, 0);
            SetRam8(kScoreMark4, 1);
        }
        return false;
    }
    void DrawScore4(M68K &c) {
        CallKeeping(c, 0x0101B6, [&] { c.a[0] = 0x90B788 + 0x800, c.d[0] = Ram32(kFourth + 0x100); });
        CallFor4(c, 0x006B98);
    }
    bool ScoreFour(M68K &c) { // 010162 (the marked ones drawn)
        if (g_four && Ram8(kScoreMark4) != 0 && Ram8(kVars + 0x4D5) == 0) {
            SetRam8(kScoreMark4, 0);
            DrawScore4(c);
        }
        return false;
    }
    bool ScoresFour(M68K &c) { // 01024E, the rts (all drawn)
        if (g_four && InPlay4()) {
            DrawScore4(c);
        }
        return false;
    }

    // --- The best scores' entry when a game ends: a record of 0x20 for each place (A5-711C, -70FC, -70DC) made by
    // 015AE2 (a routine by place, from a table of three), and its place among the best by 015BB8: the fourth's kBlock4
    bool EntryFour(M68K &c) { // 015AE2
        if (!g_four || !IsFourth(c.a[6])) {
            return false;
        }
        const uint32_t b = kBlock4;
        SetRam8(b + 0x05, 0);
        SetRam16(b + 0x02, 0x1A4);
        SetRam16(b + 0x00, 0x14);
        SetRam16(b + 0x0A, 0x3C);
        SetRam8(b + 0x04, Ram8(kFourth + 0x10A));
        SetRam32(b + 0x06, 0x20202020);
        SetRam32(b + 0x10, 0x20202020);
        SetRam8(b + 0x0F, 0);
        SetRam8(b + 0x17, 0);
        SetRam8(b + 0x18, 0);
        SetRam16(b + 0x14, Ram16(kVars));
        c.cycles += 150;
        Return(c);
        return true;
    }
    bool EntryPlaceFour(M68K &c) { // 015BDA (lea 0(a0,d0.w),a0: the place times 32)
        if (!g_four || (c.d[0] & 0xFFFF) != 96) {
            return false;
        }
        c.a[0] = kBlock4;
        c.pc += 4;
        c.cycles += 12;
        return true;
    }
    // 0A69F2: the game's end (after the last stage): everyone out of play, and each who played to the entry
    bool EndFour(M68K &c) { // 0A6A5E
        if (g_four) {
            const bool played = Ram8(kStarting) & 8;
            SetRam8(kFourth, 0);
            if (played) {
                CallFor4(c, 0x015AE2);
            }
        }
        return false;
    }
    // A new stage (00AC6A): each one's +10B cleared and its health made full (004DC2)
    bool StageFour(M68K &c) { // 00ACA4, after the third's
        if (g_four) {
            SetRam8(kFourth + 0x10B, 0);
            CallFor4(c, 0x004DC2);
        }
        return false;
    }
    // 010444: each in play not already down (+04 under 4) loses its health (01046A, A0). It runs as a stage starts too
    // (the others are given their health again after it), so the fourth's only when the stage's clock has run out.
    bool TimeUpFour(M68K &c) { // 010468, the rts after the third's
        if (g_four && Ram8(kClockMinutes) == 0 && Ram8(kClockSeconds) == 0) {
            CallFor4(c, 0x01046A, 0);
        }
        return false;
    }
    // 007102: how many are in play (D0)
    bool CountFour(M68K &c) { // 007122 (tst.b d0)
        if (g_four && InPlay4()) {
            SetLow16(c.d[0], static_cast<uint16_t>(c.d[0] + 1));
        }
        return false;
    }
    // 00655E: how many are in play and up (+04), less one, into A5+4EF (0-2: it picks a table of three, of where a player
    // comes back): three at most
    bool UpCountFour(M68K &c) { // 006596 (subq.w #1,d0)
        if (g_four && InPlay4() && Ram8(kFourth + 4) != 0) {
            SetLow16(c.d[0], std::min<uint16_t>(static_cast<uint16_t>(c.d[0] + 1), 3));
        }
        return false;
    }
    // 006148: the record's +C0 set (by its place), or every player's: the fourth's too; cleared with the others'
    bool MarkAllFour(M68K &c) { // 006184, the rts after the loop over the three
        if (g_four) {
            SetRam8(kFourth + 0xC0, 1);
        }
        return false;
    }
    bool MarkClearFour(M68K &c) { // 006156, after the three's +C0 cleared
        if (g_four) {
            SetRam8(kFourth + 0xC0, 0);
        }
        return false;
    }

    // --- The team attack (00670C, each frame but in a scripted walk: 006728 for each of the three, A6): a player free to
    // (+C1 0, +00 bit 0, +B6 not 020A, +11A 0; +A0 not 0 sets its times again) close behind another standing free (the
    // same, and +05, +2E, +C8 0) for 90 frames (a time for each of its two others, +C2 and +C3, from a table by its
    // place) starts it with that one (00686E, A0 the other). The fourth's with each of the three, and each of theirs
    // with the fourth, have times of their own in the spare RAM, looked at before the game's.
    constexpr uint32_t kTeam = kOwn + 0x20; // (6 bytes: the first's, second's, third's with the fourth; the fourth's
                                            // with each of them)
    constexpr uint8_t kTeamTime = 0x5A;
    bool Leads(uint32_t p) {
        return Ram8(p + 0xC1) == 0 && (Ram8(p) & 1) && Ram16(p + 0xB6) != 0x20A && Ram8(p + 0x11A) == 0;
    }
    bool Joins(uint32_t q) {
        return (Ram8(q) & 1) && Ram8(q + 0x05) == 0 && Ram16(q + 0xB6) != 0x20A && Ram8(q + 0x2E) == 0 &&
               Ram8(q + 0xC8) == 0 && Ram8(q + 0xA0) == 0;
    }
    bool Behind(uint32_t p, uint32_t q) {
        const uint16_t across = static_cast<uint16_t>(Ram16(p + 0x08) - Ram16(q + 0x08) + 0x20);
        const uint16_t zp = Ram16(p + 0x10), zq = Ram16(q + 0x10);
        return across < 0x40 && zp >= zq && static_cast<uint16_t>(zp - zq) < 0x10;
    }
    bool Team(M68K &c, uint32_t p, uint32_t q, uint32_t time) {
        if (!Joins(q) || !Behind(p, q)) {
            SetRam8(time, kTeamTime);
            return false;
        }
        const uint8_t left = static_cast<uint8_t>((Ram8(time) == 0 ? kTeamTime : Ram8(time)) - 1);
        SetRam8(time, left);
        if (left != 0) {
            return false;
        }
        CallKeeping(c, 0x00686E, [&] { c.a[6] = p, c.a[0] = q; });
        return true;
    }
    bool TeamFour(M68K &c) { // 00670C
        if (!g_four || Ram8(kVars + 0x4DD) != 0 || !InPlay4()) {
            return false;
        }
        for (int n = 0; n < 3; n++) {
            const uint32_t p = Record(n);
            if (!Leads(p)) {
                continue;
            }
            if (Ram8(p + 0xA0) != 0) {
                SetRam8(kTeam + n, kTeamTime);
            } else {
                Team(c, p, kFourth, kTeam + n);
            }
        }
        if (Leads(kFourth)) {
            if (Ram8(kFourth + 0xA0) != 0) {
                for (uint32_t n = 3; n < 6; n++) {
                    SetRam8(kTeam + n, kTeamTime);
                }
            } else {
                for (int n = 0; n < 3 && !Team(c, kFourth, Record(n), kTeam + 3 + n); n++) {
                }
            }
        }
        return false;
    }
    // --- The ending and the screens after it, where the game looks at the three by name:
    // - its scenes (00DFCC and 00DC54, A5-719A frames each) end early when one in play (+00 1) presses attack (its
    //   controls, 0x10, new this frame): the fourth's too;
    bool SkipFour(M68K &c) { // 00DCEA, 00E02C (subq.w #1,-0x719a(a5))
        if (g_four && Ram8(kFourth) == 1) {
            const uint8_t now = Ram8(kIn4), before = Ram8(kIn4Before);
            if (now != before && now == 0x10) {
                SetRam16(kVars - 0x719A, 1);
            }
        }
        return false;
    }
    // - the first character no one in play is (00E034, D0, counting on while D1, those who are it, is not 0): the
    //   fourth's counted;
    bool UnusedFour(M68K &c) { // 00E07A (tst.w d1)
        if (g_four && Ram8(kFourth) == 1 && Ram8(kFourth + 3) == (c.d[0] & 0xFF)) {
            SetLow16(c.d[1], static_cast<uint16_t>(c.d[1] + 1));
        }
        return false;
    }
    // - the first in play's character (00E0AA, D1; 0 with none): the fourth's if it plays alone;
    bool FirstCharacterFour(M68K &c) { // 00E0E2, the rts
        if (g_four && Ram8(kFourth) == 1 && Ram8(Player(0)) != 1 && Ram8(Player(1)) != 1 && Ram8(Player(2)) != 1) {
            SetLow8(c.d[1], Ram8(kFourth + 3));
        }
        return false;
    }
    // - each one's +B0 and +B1 (D0, D1) as the ending's last screen is made (00EADC);
    bool EndMadeFour(M68K &c) { // 00EAF4, after the third's
        if (g_four) {
            SetRam8(kFourth + 0xB0, static_cast<uint8_t>(c.d[0]));
            SetRam8(kFourth + 0xB1, static_cast<uint8_t>(c.d[1]));
        }
        return false;
    }
    // - that screen waits while one chooses a character (00EE04: +A2 4), and while one enters a name among the best
    //   scores (00EFC2: +A2 0A; also after a game over, 0A6AE8): the fourth's too.
    bool EndChoosingFour(M68K &c) { // 00EE1C, after the third's
        if (g_four && Ram8(kFourth + kState) == 4) {
            c.pc = 0x00EE28;
            c.cycles += 20;
            return true;
        }
        return false;
    }
    bool NamingFour(M68K &c) { // 00EFDA (or.w d0,d0: no one)
        if (g_four && Ram8(kFourth + kState) == 0x0A) {
            c.pc = 0x00EFDE;
            c.cycles += 20;
            return true;
        }
        return false;
    }

    // --- How hard the game is made as it goes (01843C, A5+5F0, 0-1F): the lives (+A3) of those in play added, and
    // half that or so taken from a table of 15 (184C4: 0-14), less the lives a credit gives (A5+4E6): 2 more makes it
    // harder by 2, 3 or more by 4, none of them easier by 3. The fourth's counted; with four in play the lives three
    // as many would have (three quarters), and 14 at most.
    bool LivesFour(M68K &c) { // 018462 (add.b d0,d0)
        if (!g_four || Ram8(kFourth) == 0) {
            return false;
        }
        unsigned sum = (c.d[0] & 0xFF) + Ram8(kFourth + 0xA3);
        if (Ram8(Player(0)) != 0 && Ram8(Player(1)) != 0 && Ram8(Player(2)) != 0) {
            sum = sum * 3 / 4;
        }
        SetLow8(c.d[0], static_cast<uint8_t>(std::min(sum, 14u)));
        return false;
    }
    // Buttons newly pressed by each of the three by name (A5+16-18 against the frame before's, A5+1B-1D): the fourth's
    // too. 08A36C: an object let go when one presses attack alone (+8C 1); 00F4BA: a count hurried by attack or jump.
    uint8_t Pressed4() {
        return static_cast<uint8_t>(Ram8(kIn4) & ~Ram8(kIn4Before));
    }
    bool AttackLetGoFour(M68K &c) { // 08A3BA, after the third's
        if (g_four && Ram8(kIn4) != Ram8(kIn4Before) && Ram8(kIn4) == 0x10) {
            SetRam16(c.a[6] + 0x8C, 1);
        }
        return false;
    }
    bool HurryCountFour(M68K &c) { // 00F4F6 (or.b d1,d0: the three's new presses)
        if (g_four) {
            SetLow8(c.d[1], static_cast<uint8_t>(c.d[1] | Pressed4()));
        }
        return false;
    }
} // namespace

void RegisterPlay() {
    AddHook(At(0x08A3BA), "AttackLetGoFour", AttackLetGoFour);
    AddHook(At(0x00F4F6), "HurryCountFour", HurryCountFour);
    AddHook(At(0x020ABA), "CameraBoundsFour", CameraBoundsFour);
    AddHook(At(0x02262E), "CameraBoundsFour", CameraBoundsFour);
    AddHook(At(0x020AD6), "CameraAnyFour", CameraAnyFour);
    AddHook(At(0x02264A), "CameraAnyFour", CameraAnyFour);
    AddHook(At(0x020B4A), "CameraCountFour", CameraCountFour);
    AddHook(At(0x0226BE), "CameraCountFour", CameraCountFour);
    AddHook(At(0x02120C), "CameraLowFour", CameraLowFour);
    AddHook(At(0x0162E6), "PanelFour", PanelFour);
    AddHook(At(0x0166AC), "WarningFour", WarningFour);
    AddHook(At(0x01662C), "JoinTextFour", JoinTextFour);
    AddHook(At(0x0162B4), "PanelsAgainFour", PanelsAgainFour);
    AddHook(At(0x015A52), "RankFour", RankFour);
    AddHook(At(0x015964), "RanksFour", RanksFour);
    AddHook(At(0x00FFE8), "PointsByMakerFour", PointsByMakerFour);
    AddHook(At(0x0100AC), "PointsByPlaceFour", PointsByPlaceFour);
    AddHook(At(0x00FFA0), "PointsAllFour", PointsAllFour);
    AddHook(At(0x010162), "ScoreFour", ScoreFour);
    AddHook(At(0x01024E), "ScoresFour", ScoresFour);
    AddHook(At(0x015AE2), "EntryFour", EntryFour);
    AddHook(At(0x015BDA), "EntryPlaceFour", EntryPlaceFour);
    AddHook(At(0x0A6A5E), "EndFour", EndFour);
    AddHook(At(0x00ACA4), "StageFour", StageFour);
    AddHook(At(0x010468), "TimeUpFour", TimeUpFour);
    AddHook(At(0x007122), "CountFour", CountFour);
    AddHook(At(0x006596), "UpCountFour", UpCountFour);
    AddHook(At(0x006184), "MarkAllFour", MarkAllFour);
    AddHook(At(0x006156), "MarkClearFour", MarkClearFour);
    AddHook(At(0x00670C), "TeamFour", TeamFour);
    AddHook(At(0x00DCEA), "SkipFour", SkipFour);
    AddHook(At(0x00E02C), "SkipFour", SkipFour);
    AddHook(At(0x00E07A), "UnusedFour", UnusedFour);
    AddHook(At(0x00E0E2), "FirstCharacterFour", FirstCharacterFour);
    AddHook(At(0x00EAF4), "EndMadeFour", EndMadeFour);
    AddHook(At(0x00EE1C), "EndChoosingFour", EndChoosingFour);
    AddHook(At(0x00EFDA), "NamingFour", NamingFour);
    AddHook(At(0x018462), "LivesFour", LivesFour);
}

} // namespace cps2recomp::dino::four
