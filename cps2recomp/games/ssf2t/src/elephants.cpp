// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Dhalsim's stage's elephants, quiet if the player asks (issue #554): the music and every other sound stay the board's.
//
// Each elephant is a stage object that now and then raises its trunk and trumpets. In the classic games (The World
// Warrior, Champion Edition, Hyper Fighting) the object asks for sound 39 as that starts (Champion Edition's 0166FC),
// and the first elephant again at its next step (01672A: cmpi.b #1,0x21(a6), its number); those two are the
// only places the program asks for 39, and each ends in a jmp to the sound routine (006388), so each block is the
// object's routine's end: the hook returns for it. Corner Store Legends' patch takes out the same two (its rts at
// 01EDB4 and 01EDEA, Hyper Fighting's), which is how they were found.
//
// Super Street Fighter II and Super Turbo trumpet at random, on half of the frames the animation marks (andi.w #$F;
// btst against $AAAA), with each elephant's own sound from a table (Super Turbo's 02AE26). The draw stays; the hook
// goes past the request (02AE50, after the registers are put by at 007D24) to where they are taken back (02AE7A), so
// the game's random numbers and everything else go on as the board's.
//
// Off is the board's. The places are each game's (family.h, kElephantSound1, kElephantSound2, kElephantSoundSkip: 0
// where a game has none, as Corner Store Legends, whose elephants are quiet already).
#include "ssf2t.h"

namespace cps2recomp {

namespace {
    using namespace ssf2t;
    constexpr uint32_t kSkipTo = family::kElephantSoundSkip;

    bool Quiet(M68K &c) {
        if (!FeatureOn("quiet_elephants")) {
            return false;
        }
        if (kSkipTo) {
            c.pc = kSkipTo;
        } else {
            Return(c); // (the block ends in a jmp to the sound routine: its rts is the object's)
        }
        return true;
    }
} // namespace

void RegisterElephants() {
    if (family::kElephantSound1 == kNoPlace) {
        return;
    }
    // (written family::kName, so that the translator finds the places: tools/recomp.py)
    AddHook(HookAt(family::kElephantSound1), "ElephantSound", Quiet);
    if (family::kElephantSound2 != kNoPlace) {
        AddHook(HookAt(family::kElephantSound2), "ElephantSoundAgain", Quiet);
    }
    TheGame().features.push_back({"quiet_elephants", "Sound", "Quiet elephants",
                                  "Dhalsim's stage's elephants no longer trumpet; the music and every other sound effect are "
                                  "the board's. Off: as the board plays them.",
                                  // (online, the host's for both: the game's sound queue in its memory differs)
                                  kFeatureMatch});
}

} // namespace cps2recomp
