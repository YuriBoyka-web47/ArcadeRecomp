// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy and cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: the menu's "Alternative modes" (the toolkit's beat/beat.h): what they need of the game.
//
// Attract mode leaves out the parts of the show not wanted (armwar.h, kShowStep) by moving the show's step on to the
// next part that is, as a part begins (its own step, kShowPartStep, 0); the game then goes on from there as it would
// have. Past the last wanted one it goes to the end of the loop (2A), which goes back to 0 as the board does. The
// show's sound is on whatever the board's demo sound says.
#include "armwar.h"
#include "beat.h"

namespace cps2recomp {

void DescribeViewer(beat::Description &d); // viewer.cpp

namespace {
    using namespace armwar;

    enum { kShowAll, kShowStoryOnly, kShowDemonstrations, kShowFiles };
    enum class Part { Other, Story, Files, Demonstration };
    constexpr int kBootFrames = 420; // (the board's start: the show's step leaves 0 at about frame 370)

    Part PartAt(uint16_t step) {
        if (step == kShowStory) {
            return Part::Story;
        }
        switch (step) {
        case 0x08: case 0x0E: case 0x1A: case 0x20:
            return Part::Files;
        case 0x0A: case 0x10: case 0x1C: case 0x22:
            return Part::Demonstration;
        default:
            return Part::Other;
        }
    }
    bool Wanted(Part part, int show) {
        return (show == kShowStoryOnly && part == Part::Story) || (show == kShowDemonstrations && part == Part::Demonstration) ||
               (show == kShowFiles && part == Part::Files);
    }

    void GoTo(uint16_t step) {
        SetRam16(kShowStep, step);
        for (uint32_t at = kShowPartStep; at < kShowPartStep + 8; at += 2) {
            SetRam16(at, 0);
        }
    }

    uint16_t g_lastStep = 0xFFFF;
    void AttractFrame() {
        const int show = beat::AttractShow();
        const uint16_t step = Ram16(kShowStep);
        if (step == g_lastStep) {
            return;
        }
        g_lastStep = step;
        const Part part = PartAt(step);
        if (show == kShowAll || part == Part::Other || Wanted(part, show)) {
            return;
        }
        for (uint16_t next = static_cast<uint16_t>(step + 2); next < kShowEnd; next = static_cast<uint16_t>(next + 2)) {
            if (Wanted(PartAt(next), show)) {
                GoTo(next);
                g_lastStep = next;
                return;
            }
        }
        GoTo(kShowEnd); // (none left in this loop: round to the next, past the board's own start of it)
        g_lastStep = kShowEnd;
    }

    uint32_t FromBcd(uint32_t bcd) {
        uint32_t value = 0;
        for (int shift = 28; shift >= 0; shift -= 4) {
            value = value * 10 + ((bcd >> shift) & 0xF);
        }
        return value;
    }

    uint8_t g_demoSound = 0;
    bool g_demoSoundSet = false;
} // namespace

// Whether the player's own choices (the Board page, free play, the cheats, where a game starts) are left out now
bool ChoicesLeftOut() {
    return beat::AttractMode() || beat::ScoreAttack() || beat::Viewing();
}

void ModesBeforeFrame(Machine &machine) {
    beat::BeforeFrame(machine);
}

void ModesFrame(Machine &machine) {
    beat::Frame(machine);
    // (the show's sound on while attract mode is, and the board's own setting back after it)
    if (beat::AttractMode() && !g_demoSoundSet) {
        g_demoSound = Ram8(kSetDemoSound);
        g_demoSoundSet = true;
    } else if (!beat::AttractMode() && g_demoSoundSet) {
        SetRam8(kSetDemoSound, g_demoSound);
        g_demoSoundSet = false;
    }
    if (beat::AttractMode()) {
        SetRam8(kSetDemoSound, 1);
        if (!beat::Starting()) {
            AttractFrame();
        }
    } else {
        g_lastStep = 0xFFFF;
    }
    if (beat::ScoreAttack()) {
        SetRam8(kSetContinue, 0);
    }
}

void ModesState(Archive &ar) {
    beat::State(ar);
}

void RegisterModes() {
    beat::Description d;
    DescribeViewer(d);
    d.shows = {"The story only", "The demonstrations only", "The mechs and pilots only"};
    d.showsWords = "What attract mode plays: everything the board does, or only the story, only the demonstrations, or only the "
                   "mechs' and their pilots' files, over and over.";
    d.showBegun = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.canStart = [](const Machine &machine) { return machine.frame > kBootFrames; };
    d.credit = [] { SetRam8(kCredits, 1); };
    d.credits = [] { return static_cast<int>(Ram8(kCredits)); };
    d.inGame = [] { return Ram8(kGameOn) != 0; };
    d.score = [] { return FromBcd(Ram32(Player(0) + kScore)); };
    beat::Register(d);
}

} // namespace cps2recomp
