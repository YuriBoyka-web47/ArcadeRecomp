// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: the menu's "Alternative modes" (beat/beat.h): attract mode, all of the show or only some of its
// parts, and score attack.
#include "beat.h"
#include "captcomm.h"
#include "lift.h"
#include "machine.h"

#include <cstdint>

namespace cps2recomp {

namespace {
    using namespace captcomm;

    enum { kShowAll, kShowStory, kShowDemonstrations, kShowRankings };
    constexpr uint32_t kBootFrames = 600; // (the notice's end: the show has begun by frame 735)

    bool Wanted(uint16_t part, int show) {
        return show == kShowStory ? part == kShowTitle : show == kShowDemonstrations ? part == kShowDemos || part == kShowFour : part == kShowRanking;
    }

    // 002D06: the show is about to run its part. Attract mode with only some of them: one not wanted is passed before it
    // has set anything up (the notice, 2, is the Japanese board's: here it goes straight on to the title in the same frame)
    bool ShowRuns(M68K &) {
        const int show = beat::AttractShow();
        uint16_t part = Ram16(kShow);
        if (!beat::AttractMode() || beat::Starting() || show == kShowAll || Ram16(kShowStep) != 0 || part < kShowNotice) {
            return false;
        }
        part = part == kShowNotice ? kShowTitle : part;
        while (part < kShowEnds && !Wanted(part, show)) {
            part += 2;
        }
        SetRam16(kShow, part);
        return false;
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

// (a character chosen is not a help: score attack has it too)
bool ChoosingLeftOut() {
    return beat::AttractMode() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
    if (beat::AttractMode()) {
        machine.dip[2] &= ~0x20; // (the demonstrations' sound on)
    }
    if (beat::ScoreAttack()) {
        machine.dip[2] |= 0x44; // (no continue, no free play)
    }
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
}

void ViewerState(Archive &ar); // viewer.cpp

void ModesState(Archive &ar) {
    beat::State(ar);
    ViewerState(ar);
}

void DescribeViewer(beat::Description &d); // viewer.cpp

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The story and the title", "The demonstrations only", "The ranking only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story and the title, only the demonstration "
                   "fights, or only the ranking, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames && Ram16(kShow) >= kShowTitle; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames && Ram16(kShow) >= kShowTitle; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kRealGame) != 0 && Ram16(kStep) >= 2; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
    AddHook(kShowRuns, "ShowRuns", ShowRuns);
}

} // namespace cps2recomp
