// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Final Fight Anniversary Edition: the menu's "Alternative modes" (beat/beat.h): attract mode with selectable shows,
// score attack and the stage viewer (no model viewer: Final Fight's has none either). Final Fight's
// (games/ffight/src/modes.cpp), with AE's settings bytes in place of the DIP switches.
#include "beat.h"
#include "ffightae.h"
#include "machine.h"
#include "state.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace ffightae;

    enum { kShowAll, kShowStory, kShowDemonstrations, kShowTitleOnly };
    constexpr uint32_t kBootFrames = 120;

    // (AE's rankings show is where its own demonstration begins: some 30 frames in, a game of three players from the
    // player select, with no credit paid (kPaid) and Final Fight's demonstration flag (kDemo) not set. So it is one of
    // the demonstrations here, and leaving it out is what keeps that game from starting.)
    bool Wanted(uint16_t s, int show) {
        if (show == kShowStory) {
            return s == kShowStory1 || s == kShowStory2 || s == kShowStory3;
        }
        if (show == kShowDemonstrations) {
            return s == kShowDemo1 || s == kShowDemo2 || s == kShowDemo3 || s == kShowRanking;
        }
        if (show == kShowTitleOnly) {
            return s == kShowProfiles || s == kShowTitle;
        }
        return true;
    }

    void AttractFrame() {
        const int show = beat::AttractShow();
        if (show == kShowAll || Ram16(kStep) != 0) {
            return;
        }
        const uint16_t cur = Ram16(kShow);
        if (cur == kShowBoot || cur == kShowEnd || Wanted(cur, show)) {
            return;
        }
        for (uint16_t next = static_cast<uint16_t>((cur + 2) % kShowLoopEnd); next != cur;
             next = static_cast<uint16_t>((next + 2) % kShowLoopEnd)) {
            if (Wanted(next, show)) {
                SetRam16(kShow, next);
                SetRam16(kShowSub, 0);
                return;
            }
        }
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }
} // namespace

bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

// AE keeps its switch bytes in work RAM, filled once as the board starts (000D46, 000E0A), so what a mode puts in them
// stays until a reset. The original values are kept here (and in the save state) and put back as the mode ends.
struct Kept {
    uint8_t demoSound = 0;     // kSwitchesC's bit 0x20 as it was before attract mode
    uint8_t allowContinue = 0; // kSwitchesC's bit 0x40 and kContinue as they were before score attack
    uint8_t continueByte = 0;
    uint8_t demoKept = 0;
    uint8_t scoreKept = 0;
};
static Kept g_kept;

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    // (a CPS-2 has no switches: their bytes in RAM, each bit set when its switch is on, ffightae.h)
    if (machine.frame <= kBootFrames) {
        return;
    }
    if (beat::AttractMode()) {
        if (!g_kept.demoKept) {
            g_kept.demoSound = Ram8(kSwitchesC) & 0x20;
            g_kept.demoKept = 1;
        }
        SetRam8(kSwitchesC, static_cast<uint8_t>(Ram8(kSwitchesC) | 0x20)); // Demo sound on (read every frame, 000E42)
    } else if (g_kept.demoKept) {
        SetRam8(kSwitchesC, static_cast<uint8_t>((Ram8(kSwitchesC) & ~0x20) | g_kept.demoSound));
        g_kept.demoKept = 0;
    }
    if (beat::ScoreAttack()) {
        if (!g_kept.scoreKept) {
            g_kept.allowContinue = Ram8(kSwitchesC) & 0x40;
            g_kept.continueByte = Ram8(kContinue);
            g_kept.scoreKept = 1;
        }
        SetRam8(kSwitchesC, static_cast<uint8_t>(Ram8(kSwitchesC) & ~0x40)); // Allow continue off
        SetRam8(kContinue, 0);                                               // (worked out as the board starts: 000E0A)
    } else if (g_kept.scoreKept) {
        SetRam8(kSwitchesC, static_cast<uint8_t>((Ram8(kSwitchesC) & ~0x40) | g_kept.allowContinue));
        SetRam8(kContinue, g_kept.continueByte);
        g_kept.scoreKept = 0;
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    if (beat::AttractMode() && !beat::Starting()) {
        AttractFrame();
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
    ar.Mark(0x4B455054); // KEPT
    ar.Pod(g_kept);
}

void DescribeViewer(beat::Description &d); // viewer.cpp

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The story only", "The demonstrations only", "The title & profiles"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, only the demonstration fights "
                   "(AE's three-player one too), or only the title and the characters' profiles, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(kCredits, 1); };
    // (with AE's own free play on, a game begun takes no credit: the credit counts as taken once the player select is
    // reached, as the Start the mode presses is taken)
    d.credits = [] {
        const uint16_t step = Ram16(kStep);
        if (Ram8(kFreePlay) && step >= 2 && step <= 0xE && Ram8(kDemo) == 0 && Ram8(kPaid) != 0) {
            return 0;
        }
        return static_cast<int>(Ram8(kCredits));
    };
    // (a game paid for: AE's own demonstration plays from the player select with neither flag set)
    d.inGame = [] {
        const uint16_t step = Ram16(kStep);
        return step >= 2 && step <= 0xE && Ram8(kDemo) == 0 && Ram8(kPaid) != 0 && Ram8(kContinueScreen) == 0;
    };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
}

} // namespace cps2recomp
