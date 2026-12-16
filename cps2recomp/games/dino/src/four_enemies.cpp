// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): the enemies' choice of whom to go for.
#include "four.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>

namespace cps2recomp::dino::four {

namespace {
    // 032032: an enemy (A6) chooses a player (A0): each in play is given points (bytes at A5-7062, -7061, -7060 by
    // place), and the one with most is chosen (the first of those with as many). Written again for four, the fourth's
    // points in kTargets, as the game gives them:
    // - if one has fewer than 3 going for it already (+E0), the one with fewest (the last of those with as few) is
    //   given 1, and no more points;
    // - else 10 to the nearest (across and down, added), 1 to the best score, 2 to the most health;
    // - and to each: 6 if it is in a state 02xx with xx 04-09, 3 in another 02xx; 4 if the enemy faces left (+24 0);
    //   3 if its +04 is 0200 and +06 is 2
    // With no one in play, 032376: the first whose bit is set in A5+4CD (the first player if none).
    uint32_t Points(int n) {
        return n < 3 ? kVars - 0x7062 + static_cast<uint32_t>(n) : kTargets;
    }
    bool ChooseFour(M68K &c) { // 032032
        if (!g_four || !InPlay4()) { // (the board's own with the fourth not in play)
            return false;
        }
        bool in[4];
        bool any = false;
        for (int n = 0; n < 4; n++) {
            SetRam8(Points(n), 0);
            in[n] = Ram8(Record(n)) != 0;
            any = any || in[n];
        }
        if (!any) {
            c.d[0] = 0, c.d[6] = 0;
            c.pc = 0x032376;
            c.cycles += 60;
            return true;
        }
        const uint32_t e = c.a[6] & 0xFFFFFF;
        // (the fewest going for one: the first's slot if it is not in play, with 0x10)
        int fewest = 0;
        uint8_t count = in[0] ? Ram8(Record(0) + 0xE0) : 0x10;
        for (int n = 1; n < 4; n++) {
            if (in[n] && count >= Ram8(Record(n) + 0xE0)) {
                count = Ram8(Record(n) + 0xE0);
                fewest = n;
            }
        }
        if (count < 3) {
            SetRam8(Points(fewest), 1);
        } else {
            // (the nearest: 0xFFFF for one not in play)
            int nearest = 0;
            uint16_t best = 0xFFFF;
            for (int n = 0; n < 4; n++) {
                uint16_t d = 0xFFFF;
                if (in[n]) {
                    const int16_t dx = static_cast<int16_t>(Ram16(Record(n) + 0x08) - Ram16(e + 0x08));
                    const int16_t dy = static_cast<int16_t>(Ram16(Record(n) + 0x10) - Ram16(e + 0x10));
                    d = static_cast<uint16_t>((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy));
                }
                if (n == 0 || d < best) {
                    best = d;
                    nearest = n;
                }
            }
            SetRam8(Points(nearest), 0x0A);
            // (the best score, then the most health: the slot before is kept if the first is not in play)
            int top = in[0] ? 0 : nearest;
            uint32_t score = in[0] ? Ram32(Record(0) + 0x100) : 0;
            for (int n = 1; n < 4; n++) {
                if (in[n] && Ram32(Record(n) + 0x100) > score) {
                    score = Ram32(Record(n) + 0x100);
                    top = n;
                }
            }
            SetRam8(Points(top), static_cast<uint8_t>(Ram8(Points(top)) + 1));
            int healthiest = in[0] ? 0 : top;
            uint16_t health = in[0] ? Ram16(Record(0) + 0x6C) : 0;
            for (int n = 1; n < 4; n++) {
                if (in[n] && Ram16(Record(n) + 0x6C) > health) {
                    health = Ram16(Record(n) + 0x6C);
                    healthiest = n;
                }
            }
            SetRam8(Points(healthiest), static_cast<uint8_t>(Ram8(Points(healthiest)) + 2));
            // (the bonuses only here: with fewer than 3 going for the least-targeted, the game, at 0320B2-0320BE,
            // gives that slot 1 and goes straight to the choosing at 032344, with no more points)
            for (int n = 0; n < 4; n++) {
                if (!in[n]) {
                    continue;
                }
                const uint32_t p = Record(n);
                uint8_t points = Ram8(Points(n));
                const uint16_t state = Ram16(p + 0xA0);
                if (state != 0 && (state & 0xF00) == 0x200) {
                    const uint8_t low = static_cast<uint8_t>(state);
                    points = static_cast<uint8_t>(points + (low >= 4 && low < 0x0A ? 6 : 3));
                }
                if (Ram8(e + 0x24) == 0) {
                    points = static_cast<uint8_t>(points + 4);
                }
                if (Ram16(p + 0x04) == 0x200 && Ram8(p + 0x06) == 2) {
                    points = static_cast<uint8_t>(points + 3);
                }
                SetRam8(Points(n), points);
            }
        }
        int chosen = 0;
        for (int n = 1; n < 4; n++) {
            if (Ram8(Points(n)) > Ram8(Points(chosen))) {
                chosen = n;
            }
        }
        SetLow8(c.d[1], Ram8(Points(0)));
        SetLow8(c.d[2], Ram8(Points(1)));
        SetLow8(c.d[3], Ram8(Points(2)));
        c.a[0] = Record(chosen);
        c.cycles += 600;
        Return(c);
        return true;
    }
    bool NoOneFour(M68K &c) { // 03239A (lea 0x3574(a5),a0: no one of the first two in A5+4CD)
        if (g_four && !(Ram8(kStarting) & 4) && (Ram8(kStarting) & 8)) {
            c.a[0] = kFourth;
            c.cycles += 8;
            Return(c);
            return true;
        }
        return false;
    }
    // 0323A0: whether a player in play is in state 0200 with +E0 no more than the table's (D3), into D4
    bool HeldFour(M68K &c) { // 0323FE (tst.b d4)
        if (g_four && InPlay4() && Ram16(kFourth + 0x04) == 0x200 && static_cast<uint8_t>(c.d[3]) <= Ram8(kFourth + 0xE0)) {
            SetLow8(c.d[4], 1);
        }
        return false;
    }
    // 03A750: whether an enemy's player (+76, a word) is one of them (D0 3 less one for each it is not; none: it reads a
    // word at an odd place, which the board would stop at)
    bool ValidFour(M68K &c) { // 03A772 (subq.w #1,d0: not the third)
        if (g_four && IsFourth(c.a[0])) {
            c.pc = 0x03A774;
            c.cycles += 4;
            return true;
        }
        return false;
    }

    // --- An enemy looking at each player in turn for one near enough, the first found ending its look. Two kinds:
    // - a routine (A0 the player) that says so in the carry, or that leaves its caller's caller at once with the carry
    //   set (popping its own return): the enemy's look then ends with the carry set (it has +76, its player, set);
    // - 00191E, how far the player (A0) is from the enemy, under 0x50 near: on to a place of the enemy's own.
    // The fourth is looked at too, before the third. Run as a call whose return is twice the place Call ends at, so
    // that a routine leaving its caller's caller ends there too (the stack then shows which it did).
    // The look takes none of the 68000's time (CallFree): when none is near, the game's own look goes on, and time
    // taken here could end the run before it, which would ask this hook again.
    constexpr uint32_t kCallEnd = 0x00FEDCBA; // (as runtime/recomp.cpp's CallGuest's)
    struct Look {
        uint32_t address; // (the third's lea 0x3574(a5),a0)
        uint32_t routine;
        uint32_t near;    // (0: the routine says by the carry; else 00191E's distance, and where to go when near)
    };
    constexpr Look kLooks[] = {
        {HookAt(At(0x033BBC)), 0x033BCC, 0},        {HookAt(At(0x03BA42)), 0x03BA52, 0},
        {HookAt(At(0x045B9A)), 0x045BAA, 0},        {HookAt(At(0x049158)), 0x049164, 0},
        {HookAt(At(0x049220)), 0x049244, 0},        {HookAt(At(0x0492BE)), 0x0492E2, 0},
        {HookAt(At(0x04F214)), 0x04F220, 0},        {HookAt(At(0x04F2DC)), 0x04F300, 0},
        {HookAt(At(0x06316E)), 0x063184, 0},        {HookAt(At(0x033C14)), 0x00191E, 0x033C2C},
        {HookAt(At(0x039626)), 0x00191E, 0x03963E}, {HookAt(At(0x03BB4C)), 0x00191E, 0x03BB64},
        {HookAt(At(0x045980)), 0x00191E, 0x045998},
    };
    bool LookFour(M68K &c) {
        if (!g_four || !InPlay4()) {
            return false;
        }
        for (const Look &look : kLooks) {
            if (look.address != c.pc) {
                continue;
            }
            const Kept kept(c);
            const uint32_t pc = c.pc, a7 = c.a[7];
            c.a[0] = kFourth;
            bool found;
            if (look.near) {
                CallFree(c, look.routine);
                found = static_cast<uint16_t>(c.d[0]) < 0x50;
                if (found) {
                    c.pc = look.near;
                    return true;
                }
            } else {
                c.Push32(kCallEnd);
                CallFree(c, look.routine);
                if (c.a[7] == a7) {
                    found = true; // (it left its caller's caller: both returns taken)
                } else {
                    c.a[7] += 4;
                    found = c.flagC;
                }
                if (found) {
                    c.flagC = true;
                    Return(c);
                    return true;
                }
            }
            kept.Put(c);
            c.pc = pc;
            return false;
        }
        return false;
    }

    // --- More of the enemies' kinds, each looking at the three by name; the fourth looked at after the third
    int16_t X4() {
        return static_cast<int16_t>(Ram16(kFourth + 0x08));
    }
    int16_t Z4() {
        return static_cast<int16_t>(Ram16(kFourth + 0x10));
    }
    bool Active4() { // (+00 1: in play and not between lives)
        return g_four && Ram8(kFourth) == 1;
    }
    bool Present4() {
        return g_four && Ram8(kFourth) != 0;
    }
    void SetWordOf(M68K &c, int reg, int16_t v) {
        SetLow16(c.d[reg], static_cast<uint16_t>(v));
    }
    // 032856: whether any player is near a place by the enemy (D5 1), each tried with 0328BE
    bool NearAnyFour(M68K &c) { // 0328B8 (tst.w d5)
        if (Active4() && (c.d[5] & 0xFFFF) == 0) {
            const uint16_t d2 = static_cast<uint16_t>(c.Read(0x0328BC + static_cast<int16_t>(c.d[2]), 1));
            SetWordOf(c, 0, X4());
            SetWordOf(c, 1, static_cast<int16_t>(Z4() + d2));
            SetWordOf(c, 2, static_cast<int16_t>(d2));
            Bsr(c, 0x0328BE);
        }
        return false;
    }
    // A list of three words (+A2, A4, A6, or +BC on) of the players in play, D1 how many, D2 a bit for each: the
    // fourth goes in if there is room; with four, the one furthest from the enemy is left out
    bool ListFour(M68K &c) { // 03A72C, 044458, 04CD3E, 050D4A, 05D5E6 (subq.w #1,d1)
        if (!Present4()) {
            return false;
        }
        const uint16_t n = static_cast<uint16_t>(c.d[1]);
        if (n < 3) {
            SetRam16(c.a[1], static_cast<uint16_t>(kFourth));
            c.a[1] += 2;
            SetWordOf(c, 1, static_cast<int16_t>(n + 1));
            c.d[2] |= 8;
            return false;
        }
        // (the one furthest from the enemy, across and down added; the last of those as far)
        int out = 0;
        uint32_t furthest = 0;
        for (int p = 0; p < 4; p++) {
            const int across = static_cast<int16_t>(Ram16(Record(p) + 0x08) - Ram16(c.a[6] + 0x08));
            const int down = static_cast<int16_t>(Ram16(Record(p) + 0x10) - Ram16(c.a[6] + 0x10));
            const uint32_t far = static_cast<uint32_t>(std::abs(across) + std::abs(down));
            if (far >= furthest) {
                furthest = far;
                out = p;
            }
        }
        const uint32_t list = c.a[1] - 6;
        for (int p = 0, k = 0; p < 4; p++) {
            if (p != out) {
                SetRam16(list + static_cast<uint32_t>(k++) * 2, static_cast<uint16_t>(Record(p)));
            }
        }
        return false;
    }
    // 044908: the player least across from the enemy (the last of those as little; 7FFF for one not in play)
    bool LeastAcrossFour(M68K &c) { // 04494A
        if (!Present4()) {
            return false;
        }
        int16_t v[4] = {static_cast<int16_t>(c.d[0]), static_cast<int16_t>(c.d[1]), static_cast<int16_t>(c.d[2]),
                        static_cast<int16_t>(X4() - static_cast<int16_t>(Ram16(c.a[6] + 0x08)))};
        int best = 0;
        for (int n = 1; n < 4; n++) {
            if (v[best] >= v[n]) {
                best = n;
            }
        }
        c.a[0] = Record(best);
        SetRam16(c.a[6] + 0x76, static_cast<uint16_t>(c.a[0]));
        c.cycles += 60;
        Return(c);
        return true;
    }
    // 047F36: the first in play
    bool FirstFour(M68K &c) { // 047F56 (beq: the third not)
        if (c.flagZ && Present4()) {
            c.a[0] = kFourth;
            c.pc = 0x047F5A;
            c.cycles += 20;
            return true;
        }
        return false;
    }
    // 050894: the nearest in front (0508D8 for each in play, A4 it, D2 its place)
    bool NearestFrontFour(M68K &c) { // 0508CA
        if (Present4()) {
            c.a[4] = kFourth;
            c.d[2] = 3;
            Bsr(c, 0x0508D8);
        }
        return false;
    }
    // 0539C4: the furthest across one way (A0, D0 its place) or the other
    bool FurthestFour(M68K &c) { // 053A0E
        if (Present4() && static_cast<uint16_t>(c.d[0]) < static_cast<uint16_t>(X4())) {
            SetWordOf(c, 0, X4());
            c.a[0] = kFourth;
        }
        return false;
    }
    bool FurthestBackFour(M68K &c) { // 053A5C
        if (Present4() && static_cast<uint16_t>(c.d[0]) >= static_cast<uint16_t>(X4())) {
            SetWordOf(c, 0, X4());
            c.a[0] = kFourth;
        }
        return false;
    }
    // 058BBx: a player near in front (058C1E, D2 a byte of the enemy's for each: the fourth's the third's)
    bool NearFrontFour(M68K &c) { // 058C18 (bra: none)
        if (Active4()) {
            SetWordOf(c, 0, X4());
            SetWordOf(c, 1, Z4());
            SetLow8(c.d[2], Ram8(c.a[6] + 0xB3));
            Bsr(c, 0x058C1E);
            if ((c.d[5] & 0xFFFF) != 0) {
                c.pc = 0x058C1C;
                return true;
            }
        }
        return false;
    }
    // 058CF0: the one with least health under 70 (A0, D1 it)
    bool WeakestFour(M68K &c) { // 058D3E, the rts
        if (Present4() && static_cast<int16_t>(Ram16(kFourth + 0x6C)) < static_cast<int16_t>(c.d[1])) {
            c.a[0] = kFourth;
            SetWordOf(c, 1, static_cast<int16_t>(Ram16(kFourth + 0x6C)));
        }
        return false;
    }
    // 05B0FA: how many are on each side (05B136 for each)
    bool SidesFour(M68K &c) { // 05B11E
        if (g_four) {
            c.a[0] = kFourth;
            Bsr(c, 0x05B136);
        }
        return false;
    }
    // 05C4xx: one in front near enough to go for (05C576), else 05C5BA: the fourth tried where the third fails
    bool FrontFour(M68K &c) { // 05C53C beq, 05C554 bmi, 05C55C bcc, 05C572 bra
        bool fails = true;
        switch (c.pc - At(0x05C53C)) {
        case 0x00: fails = c.flagZ; break;
        case 0x18: fails = c.flagN; break;
        case 0x20: fails = !c.flagC; break;
        default: break;
        }
        if (!fails || !Present4()) {
            return false;
        }
        int16_t a = X4(), b = static_cast<int16_t>(Ram16(c.a[6] + 0x08));
        if (Ram8(c.a[6] + 0x24) == 0) {
            std::swap(a, b);
        }
        const int16_t across = static_cast<int16_t>(a - b);
        const uint16_t down = static_cast<uint16_t>(Z4() - static_cast<int16_t>(Ram16(c.a[6] + 0x10)) + 5);
        SetWordOf(c, 0, static_cast<int16_t>(down));
        c.pc = across >= 0 && static_cast<uint16_t>(across) < 0x100 && down < 0x0A ? 0x05C576 : 0x05C5BA;
        c.cycles += 60;
        return true;
    }
    // 05F324: one standing close (and not +51) is grabbed (05F43C)
    bool CloseFour(M68K &c) { // 05F3D2
        if (Present4() && Ram8(kFourth + 0x51) == 0) {
            const int16_t across = static_cast<int16_t>(X4() - static_cast<int16_t>(Ram16(c.a[6] + 0x08)) + 0x10);
            const uint16_t down = static_cast<uint16_t>(Z4() - static_cast<int16_t>(Ram16(c.a[6] + 0x10)) + 8);
            if (across >= 0 && across < 0x20 && down < 0x10) {
                c.pc = 0x05F43C;
                c.cycles += 50;
                return true;
            }
        }
        return false;
    }
    // 05FFE0: whether one is in front within reach (D1 1)
    bool ReachFour(M68K &c) { // 060084, the rts
        if (Present4() && (c.d[1] & 0xFF) == 0) {
            const int16_t across = static_cast<int16_t>(X4() - static_cast<int16_t>(Ram16(c.a[6] + 0x08)));
            const int16_t down = static_cast<int16_t>(Z4() - static_cast<int16_t>(Ram16(c.a[6] + 0x10)) + 0x10);
            if (across >= 0 && across < 0x50 && down >= 0 && down < 0x28) {
                c.d[1] = 1;
            }
        }
        return false;
    }
    // 062D6x: a player in a box by the enemy (D0-D2 and the table at A0 its sides): A0 it, the carry set
    bool BoxFour(M68K &c) { // 062E26 bne, 062E38 bhi, 062E50 bhi (to 062E5E: none)
        const bool fails = c.pc == At(0x062E26) ? !c.flagZ : (!c.flagC && !c.flagZ);
        if (!fails || !Active4()) {
            return false;
        }
        const uint16_t across = static_cast<uint16_t>(Ram16(c.a[6] + 0x08) + c.d[0] - X4() + c.d[1]);
        const uint16_t down = static_cast<uint16_t>(Ram16(c.a[6] + 0x10) + Ram16(c.a[0] + 6) - Z4() + Ram16(c.a[0] + 8));
        c.cycles += 60;
        if (across > static_cast<uint16_t>(c.d[2]) || down > Ram16(c.a[0] + 0x0A)) {
            c.pc = 0x062E5E;
            return true;
        }
        c.a[0] = kFourth;
        c.flagC = true, c.flagX = c.flagN = c.flagZ = c.flagV = false;
        Return(c);
        return true;
    }
    // 063030: the one least across (A0, D0 its place)
    bool LeastFour(M68K &c) { // 06308A
        if (g_four && (Ram8(kFourth) & 1) && static_cast<uint16_t>(c.d[0]) >= static_cast<uint16_t>(X4())) {
            c.a[0] = kFourth;
            SetWordOf(c, 0, X4());
        }
        return false;
    }
    // 069FB6: everyone carried across with the enemy (a ride)
    bool CarriedFour(M68K &c) { // 069FD4, 06A002
        if (g_four) {
            SetRam16(kFourth + 0x08, static_cast<uint16_t>(c.d[0]));
        }
        return false;
    }
    // 07B480: whether any in play is not standing (+04 0200): D0 -1
    bool NotStandingFour(M68K &c) { // 07B4BE
        if (Present4() && Ram16(kFourth + 0x04) != 0x200) {
            c.d[0] = 0xFFFFFFFFu;
        }
        return false;
    }
    // 081B7C, 087030: the one most across (A0; 087030: D2, A1 and the enemy's +A4)
    bool MostFour(M68K &c) { // 081BC2
        if (Present4() && !(static_cast<int16_t>(c.d[0]) > X4())) {
            SetWordOf(c, 0, X4());
            c.a[0] = kFourth;
        }
        return false;
    }
    bool MostOfFour(M68K &c) { // 087078
        if (Present4() && !(static_cast<int16_t>(c.d[2]) > X4())) {
            SetWordOf(c, 2, X4());
            c.a[1] = kFourth;
            SetRam32(c.a[6] + 0xA4, kFourth);
        }
        return false;
    }
    // 084504: the character of the one most across (D0, D1 its place)
    bool MostCharacterFour(M68K &c) { // 08455A
        if (Active4() && !(static_cast<int16_t>(c.d[1]) >= X4())) {
            SetLow8(c.d[0], Ram8(kFourth + 3));
            SetWordOf(c, 1, X4());
        }
        return false;
    }
    // 0848xx: a held player's button 10 just pressed frees it (+A4 1)
    bool PressedFreeFour(M68K &c) { // 084974
        if (Active4() && Ram8(kIn4) != Ram8(kIn4Before) && Ram8(kIn4) == 0x10) {
            SetRam16(c.a[6] + 0xA4, 1);
        }
        return false;
    }
    // 088B40: put where the first in play is
    bool PutAtFour(M68K &c) { // 088B8A (beq: the third not)
        if (c.flagZ && Present4()) {
            SetRam16(c.a[6] + 0x08, Ram16(kFourth + 0x08));
            SetRam16(c.a[6] + 0x0C, Ram16(kFourth + 0x0C));
            SetRam16(c.a[6] + 0x10, Ram16(kFourth + 0x10));
            SetRam32(c.a[6] + 0x54, Ram32(kFourth + 0x54));
            c.pc = 0x088BA4;
            c.cycles += 60;
            return true;
        }
        return false;
    }
    // --- Enemies looking for a player close enough (each its own reach): the three by a table, the third first, the
    // first found taken (A0, and the enemy's +76; carry set), none: carry clear (or.b d0,d0). 03555A (035580),
    // 03AEE4 (03AF0A), 044DEC (044E12), 044E52 (044E6C), 04716C (047198). The fourth looked at when none of the three
    // is found.
    struct Scan {
        uint32_t none, check;
    };
    constexpr Scan kScans[] = {
        {HookAt(At(0x035570)), 0x035580}, {HookAt(At(0x03AEFA)), 0x03AF0A}, {HookAt(At(0x044E02)), 0x044E12},
        {HookAt(At(0x044E68)), 0x044E6C}, {HookAt(At(0x047188)), 0x047198},
    };
    bool ScanFour(M68K &c) {
        if (!g_four || !InPlay4()) {
            return false;
        }
        for (const Scan &s : kScans) {
            if (s.none != c.pc) {
                continue;
            }
            if (!CallFor4(c, s.check, 0).c) {
                return false;
            }
            c.a[0] = kFourth;
            c.flagC = true;
            c.pc += 2; // (to the rts after it)
            c.cycles += 40;
            return true;
        }
        return false;
    }
} // namespace

void RegisterEnemies() {
    for (const Scan &s : kScans) {
        AddHook(s.none, "ScanFour", ScanFour);
    }
    AddHook(At(0x0328B8), "NearAnyFour", NearAnyFour);
    AddHook(At(0x03A72C), "ListFour", ListFour);
    AddHook(At(0x044458), "ListFour", ListFour);
    AddHook(At(0x04CD3E), "ListFour", ListFour);
    AddHook(At(0x050D4A), "ListFour", ListFour);
    AddHook(At(0x05D5E6), "ListFour", ListFour);
    AddHook(At(0x04494A), "LeastAcrossFour", LeastAcrossFour);
    AddHook(At(0x047F56), "FirstFour", FirstFour);
    AddHook(At(0x0508CA), "NearestFrontFour", NearestFrontFour);
    AddHook(At(0x053A0E), "FurthestFour", FurthestFour);
    AddHook(At(0x053A5C), "FurthestBackFour", FurthestBackFour);
    AddHook(At(0x058C18), "NearFrontFour", NearFrontFour);
    AddHook(At(0x058D3E), "WeakestFour", WeakestFour);
    AddHook(At(0x05B11E), "SidesFour", SidesFour);
    AddHook(At(0x05C53C), "FrontFour", FrontFour);
    AddHook(At(0x05C554), "FrontFour", FrontFour);
    AddHook(At(0x05C55C), "FrontFour", FrontFour);
    AddHook(At(0x05C572), "FrontFour", FrontFour);
    AddHook(At(0x05F3D2), "CloseFour", CloseFour);
    AddHook(At(0x060084), "ReachFour", ReachFour);
    AddHook(At(0x062E26), "BoxFour", BoxFour);
    AddHook(At(0x062E38), "BoxFour", BoxFour);
    AddHook(At(0x062E50), "BoxFour", BoxFour);
    AddHook(At(0x06308A), "LeastFour", LeastFour);
    AddHook(At(0x069FD4), "CarriedFour", CarriedFour);
    AddHook(At(0x06A002), "CarriedFour", CarriedFour);
    AddHook(At(0x07B4BE), "NotStandingFour", NotStandingFour);
    AddHook(At(0x081BC2), "MostFour", MostFour);
    AddHook(At(0x087078), "MostOfFour", MostOfFour);
    AddHook(At(0x08455A), "MostCharacterFour", MostCharacterFour);
    AddHook(At(0x084974), "PressedFreeFour", PressedFreeFour);
    AddHook(At(0x088B8A), "PutAtFour", PutAtFour);
    for (const Look &look : kLooks) {
        AddHook(look.address, "LookFour", LookFour);
    }
    AddHook(At(0x032032), "ChooseFour", ChooseFour);
    AddHook(At(0x03239A), "NoOneFour", NoOneFour);
    AddHook(At(0x0323FE), "HeldFour", HeldFour);
    AddHook(At(0x03A772), "ValidFour", ValidFour);
}

} // namespace cps2recomp::dino::four
