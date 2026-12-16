// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel vs. Capcom: Morrigan's and Lilith's win pose with the other let down tied up, which only a Japanese board
// shows (the Game page's "Japanese win pose"). Every set of 980123 has the same program and the pose is in all of them:
// the region (the word at 0000C2, kept at FF44B2 as the board starts, 000EC2: 0 Japan, 4 Europe) decides whether it
// can be chosen.
//
// As a round is won the character's win routine (Morrigan's 05E772, Lilith's 06D94E) takes the buttons held, masked by
// 0770 on a Japanese board and 0370 elsewhere: the button of bit 0400 picks the sixth pose (0A), the tied-up one, only
// in Japan. With no button held the pose is chosen at random (001920, four bits) from a table of sixteen (Japan 060E94
// / 070236, elsewhere 060ED4 / 070276): Japan's last four are that pose, the others' last four ordinary ones. So on a
// Japanese board it comes one time in four with no button held, and always with that button; elsewhere never. The
// pose's own code (Morrigan's poses' jump table at 05E802, its entry 0A: 05E810, on to 08D916) is the same in every
// region. On, the hooks take the Japanese mask and the Japanese table whatever the set's region.
#include "mvsc.h"

namespace cps2recomp {

namespace {
    constexpr uint32_t kMaskJapan = 0x0770;

    bool On() {
        return FeatureValue("japan_win_pose") != 0;
    }

    // 05E772 / 06D94E: the buttons' mask (move.l #$770,d2; tst.w region; beq; move.l #$370,d2)
    template <uint32_t kNext>
    bool Mask(M68K &c) {
        if (!On()) {
            return false;
        }
        c.d[2] = kMaskJapan;
        c.pc = kNext;
        return true;
    }
    // 05E7D0 / 06D9AC: the poses' table (lea japan(pc),a1; tst.w region; beq; lea elsewhere(pc),a1)
    template <uint32_t kJapanTable, uint32_t kNext>
    bool Table(M68K &c) {
        if (!On()) {
            return false;
        }
        c.a[1] = kJapanTable;
        c.pc = kNext;
        return true;
    }
} // namespace

void RegisterWinPose() {
    TheGame().features.push_back({"japan_win_pose", "Game", "Japanese win pose",
                                  "Morrigan's and Lilith's win pose with the other let down tied up, as a Japanese board "
                                  "has it (other regions' boards leave it out): with the button for it held as the round "
                                  "is won, or one time in four with none.",
                                  kFeatureOwn | kFeatureMatch});
    AddHook(HookAt(0x05E772), "MorriganWinMask", Mask<0x05E784>);
    AddHook(HookAt(0x05E7D0), "MorriganWinTable", Table<0x060E94, 0x05E7DE>);
    AddHook(HookAt(0x06D94E), "LilithWinMask", Mask<0x06D960>);
    AddHook(HookAt(0x06D9AC), "LilithWinTable", Table<0x070236, 0x06D9BA>);
}

} // namespace cps2recomp
