// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Dhalsim's stage's elephants, quiet if the player asks (issue #554): the music and every other sound stay the board's.
// As in Super Turbo (games/ssf2t/src/elephants.cpp): each elephant trumpets at random, on half of the frames its
// animation marks (andi.w #$F; btst against $AAAA, 03C57C), with its own sound from the table at 03C562 (by its number,
// 0x46(a6)). The draw stays; the hook goes past the request (03C58C, after the registers are put by at 0071BC) to where
// they are taken back (03C5AE, jsr 0071D2), so the game's random numbers and everything else go on as the board's.
#include "hsf2.h"

namespace cps2recomp {

namespace {
    constexpr uint32_t kElephantSound = 0x03C58C, kElephantSoundSkip = 0x03C5AE;

    bool Quiet(M68K &c) {
        if (!FeatureOn("quiet_elephants")) {
            return false;
        }
        c.pc = kElephantSoundSkip;
        return true;
    }
} // namespace

void RegisterElephants() {
    AddHook(HookAt(kElephantSound), "ElephantSound", Quiet);
    TheGame().features.push_back({"quiet_elephants", "Sound", "Quiet elephants",
                                  "Dhalsim's stage's elephants no longer trumpet; the music and every other sound effect are "
                                  "the board's. Off: as the board plays them.",
                                  // (online, the host's for both: the game's sound queue in its memory differs)
                                  kFeatureMatch});
}

} // namespace cps2recomp
