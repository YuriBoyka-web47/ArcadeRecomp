// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Cadillacs and Dinosaurs' fourth player (four.cpp): the enemy last hit, shown under its panel, and the weapon it holds,
// shown at the bottom.
//
// - An enemy hit (016948, 016A66, 016B36: three ways of saying so) puts an entry of 16 bytes in a queue of its player's
//   place (A5+6BDE, 6CDE, 6DDE, 0x100 each, an entry free when its first word is negative; where the next goes in
//   A5+6BD8, 6BDA, 6BDC, where the next is taken from in A5+6BD9, 6BDB, 6BDD; all made free by 004CEE).
// - Each frame 016BEA shows each in play's (016CE6, then 0173BC its flashing), by a record of 16 bytes for each place
//   (A5+6BA8, 6BB8, 6BC8: +0 the place, +A where in the text screen; made by 016894). 016C98 gives the place's queue
//   and where to take from, 016CCA keeps that; 017188 the enemy all the players last hit (A5-70BC), if the place's
//   player is in play and up.
// - The enemy's health is a bar in a colour of its own for each place (017834: the text screen's palette D, E or F,
//   its pens 3-5 the bar's colours by the health). The fourth's is palette 1D, which nothing on the text screen uses
//   in play: each frame it is made palette D (the bar's pens the fourth's own), as the panels are made (four_panels.cpp).
// - 02389C shows the weapon the place's player holds (+B4), keeping its count from frame to frame (A5-7096, -709E,
//   -70A6 by place).
//
// The fourth's of all of these are in its spare RAM, kTag on.
#include "four.h"

namespace cps2recomp::dino::four {

namespace {
    constexpr uint32_t kTag4 = kOwn + 0x00;         // its record (16 bytes, as A5+6BA8's)
    constexpr uint32_t kTagIn4 = kOwn + 0x10;       // where its queue's next goes (a byte, as A5+6BD8)
    constexpr uint32_t kTagOut4 = kOwn + 0x11;      // ... and is taken from (as A5+6BD9)
    constexpr uint32_t kWeapon4 = kOwn + 0x14;      // its weapon shown (a word, as A5-7096), and two kept (-709E, -70A6)
    constexpr uint32_t kTagColours4 = kOwn + 0x1A;  // its bar's three colours (palette 1D's pens 3-5)
    constexpr uint32_t kTagQueue4 = kSpare + 0x200; // its queue (0x100)
    constexpr uint32_t kTextAt4 = 0x90B814;         // (the third's place, 0x90B014, 16 columns on)

    constexpr uint32_t kPalettes = 0x914400;        // (the text screen's, 32 bytes each, as 017834 has it)
    constexpr uint16_t kFirstPalette = 0x0D, kTagPalette = 0x1D;

    bool Fourth(const M68K &c) {
        return g_four && Ram8(c.a[6]) == 3;
    }

    bool QueuesClearFour(M68K &c) { // 004D18, the rts of 004CEE
        if (g_four) {
            SetRam8(kTagIn4, 0);
            SetRam8(kTagOut4, 0);
            for (uint32_t n = 0; n < 0x100; n++) {
                SetRam8(kTagQueue4 + n, 0xFF);
            }
        }
        return false;
    }
    bool TagMadeFour(M68K &c) { // 016904, the rts of 016894's three
        if (g_four) {
            SetRam8(kTag4 + 0, 3);
            SetRam8(kTag4 + 5, 0);
            SetRam32(kTag4 + 0x0A, kTextAt4);
            for (uint32_t n = 0; n < 3; n++) {
                SetRam16(kTagColours4 + n * 2, Ram16(kPalettes + kFirstPalette * 0x20 + 6 + n * 2));
            }
        }
        return false;
    }
    // An enemy hit (A6; D0 how) put in the fourth's queue (016950, 016A6E, 016B40: move.w T(pc,d1.w),d1, the place
    // times 2), each as the game's three
    bool TagFour(M68K &c) {
        if (!g_four || (c.d[1] & 0xFFFF) != 6) {
            return false;
        }
        const uint8_t in = Ram8(kTagIn4);
        const uint32_t e = c.a[6] & 0xFFFFFF, a4 = kTagQueue4 + in;
        c.cycles += 120;
        if ((Ram16(a4) & 0x8000) == 0) {
            Return(c);
            return true;
        }
        SetRam8(a4 + 0, static_cast<uint8_t>(c.d[0]));
        SetRam8(a4 + 1, Ram8(e + 3));
        SetRam16(a4 + 2, Ram16(e + 0x6A));
        SetRam16(a4 + 4, Ram16(e + 0x6E));
        if (c.pc == At(0x016A6E)) {
            SetRam16(a4 + 6, Ram16(e + 0x26));
            SetRam32(a4 + 8, c.a[6]);
        } else if (c.pc == At(0x016950)) {
            SetRam16(a4 + 6, Ram16(e + 0x6C));
            if (Ram8(e + 3) == 2) {
                SetRam16(e + 0x6A, 0x64);
            }
            SetRam16(a4 + 8, Ram16(e + 0x26));
            SetRam32(a4 + 0x0A, c.a[6]);
        } else {
            SetRam16(a4 + 6, Ram16(e + 0x6C));
            SetRam32(a4 + 8, c.a[6]);
        }
        SetLow8(c.d[1], static_cast<uint8_t>(in + 0x10));
        SetRam8(kTagIn4, static_cast<uint8_t>(in + 0x10));
        Return(c);
        return true;
    }
    // 016BEA: the fourth's shown before the third's (its record A6, A3 A5+6B98 as for the others)
    bool TagShowFour(M68K &c) { // 016C22
        if (g_four && InPlay4() && Ram8(kTwoPlayers) == 0) {
            CallKeeping(c, 0x016CE6, [&] { c.a[6] = kTag4; });
            CallKeeping(c, 0x0173BC, [&] { c.a[6] = kTag4; });
        }
        return false;
    }
    bool TagQueueFour(M68K &c) { // 016C98 (D0 the place)
        if (!g_four || (c.d[0] & 0xFFFF) != 3) {
            return false;
        }
        c.a[0] = kTagQueue4;
        c.d[2] = Ram8(kTagOut4);
        c.cycles += 30;
        Return(c);
        return true;
    }
    bool TagQueueSetFour(M68K &c) { // 016CCA (D0 the place, D2 where the next is taken from)
        if (!g_four || (c.d[0] & 0xFFFF) != 3) {
            return false;
        }
        SetRam8(kTagOut4, static_cast<uint8_t>(c.d[2]));
        c.cycles += 30;
        Return(c);
        return true;
    }
    bool TagLastFour(M68K &c) { // 017198 (move.b 0x0(a6),d0)
        if (!Fourth(c)) {
            return false;
        }
        c.pc = InPlay4() && Ram16(kFourth + 0x6C) != 0 ? 0x0171E4 : 0x01728E;
        c.cycles += 40;
        return true;
    }
    // 017290, the same again with the player up (+04 2 or more): the fourth's
    bool TagLastUpFour(M68K &c) { // 0172A0 (move.b 0x0(a6),d0)
        if (!Fourth(c)) {
            return false;
        }
        const bool up = InPlay4() && Ram16(kFourth + 0x6C) != 0 && static_cast<int8_t>(Ram8(kFourth + 4)) >= 2;
        c.pc = up ? 0x017302 : 0x0173BA;
        c.cycles += 40;
        return true;
    }
    // 017834: the bar's colour and palette by the place
    bool TagColourFour(M68K &c) { // 017834
        if (!Fourth(c)) {
            return false;
        }
        SetRam16(c.a[3] + 8, static_cast<uint16_t>(0x180 + kTagPalette));
        SetLow16(c.d[4], 6);
        SetLow16(c.d[5], static_cast<uint16_t>(kTagPalette * 0x20));
        c.pc = 0x01784C;
        c.cycles += 50;
        return true;
    }
    bool TagColourKeptFour(M68K &c) { // 017890, the rts
        if (Fourth(c)) {
            for (uint32_t n = 0; n < 3; n++) {
                SetRam16(kTagColours4 + n * 2, Ram16(kPalettes + kTagPalette * 0x20 + 6 + n * 2));
            }
        }
        return false;
    }

    // 02389C: the weapon held, by the place (subq.w #1,d0 after it): the fourth's, as the third's (02395C) is
    bool WeaponFour(M68K &c) { // 0238AE
        if (!g_four || (c.d[0] & 0xFFFF) != 3) {
            return false;
        }
        c.a[2] = kFourth;
        if (Ram16(kFourth + 0xB4) != 0) {
            SetRam16(kWeapon4, 1);
            SetRam16(kVars - 0x70A8, Ram16(kWeapon4 + 4));
            SetRam16(kVars - 0x70A0, Ram16(kWeapon4 + 2));
            Call(c, 0x0239B0);
            Call(c, 0x023A24);
            SetRam16(kWeapon4 + 2, Ram16(kVars - 0x70A0));
            SetRam16(kWeapon4 + 4, Ram16(kVars - 0x70A8));
        } else if (Ram16(kWeapon4) != 0) {
            SetRam16(kWeapon4, 0);
            SetRam16(kWeapon4 + 2, 0);
            Call(c, 0x023EC0);
        }
        c.pc = 0x0239AA;
        c.cycles += 60;
        return true;
    }
} // namespace

// Each frame the panels are shown (four_panels.cpp): palette 1D made the first's, its bar the fourth's
void TagPalette() {
    if (!g_four || !InPlay4()) {
        return;
    }
    for (uint32_t n = 0; n < 16; n++) {
        const uint16_t v = n >= 3 && n < 6 ? Ram16(kTagColours4 + (n - 3) * 2) : Ram16(kPalettes + kFirstPalette * 0x20 + n * 2);
        SetRam16(kPalettes + kTagPalette * 0x20 + n * 2, v);
    }
}

void RegisterTag() {
    AddHook(At(0x004D18), "QueuesClearFour", QueuesClearFour);
    AddHook(At(0x016904), "TagMadeFour", TagMadeFour);
    AddHook(At(0x016950), "TagFour", TagFour);
    AddHook(At(0x016A6E), "TagFour", TagFour);
    AddHook(At(0x016B40), "TagFour", TagFour);
    AddHook(At(0x016C22), "TagShowFour", TagShowFour);
    AddHook(At(0x016C98), "TagQueueFour", TagQueueFour);
    AddHook(At(0x016CCA), "TagQueueSetFour", TagQueueSetFour);
    AddHook(At(0x017198), "TagLastFour", TagLastFour);
    AddHook(At(0x0172A0), "TagLastUpFour", TagLastUpFour);
    AddHook(At(0x017834), "TagColourFour", TagColourFour);
    AddHook(At(0x017890), "TagColourKeptFour", TagColourKeptFour);
    AddHook(At(0x0238AE), "WeaponFour", WeaponFour);
}

} // namespace cps2recomp::dino::four
