// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1941: Counter Attack: the board's music numbers (from sound_program's song table at 0x1005, 0x59 entries of 2 bytes;
// the songs are 0x3F to 0x58) and what the player sees for each in the custom soundtrack window. The stages' songs and
// their bosses' were found from the sound commands over a run up all six stages (0054E6 hands them to the Z80); the
// rest are named by their number.
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x1005;
    g.songCount = 0x59;
    g.songEntry = 2;
    g.songs = {
        {0x41, "stage_1", "Stage 1 (Sea Base)"},
        {0x48, "stage_1_boss", "Stage 1 (Boss)"},
        {0x44, "stage_2", "Stage 2 (Fortified Zone)"},
        {0x49, "stage_2_boss", "Stage 2 (Boss)"},
        {0x40, "stage_3", "Stage 3 (The Atlantic)"},
        {0x42, "stage_3_boss", "Stage 3 (Boss)"},
        {0x45, "stage_4", "Stage 4 (The City)"},
        {0x4D, "stage_4_boss", "Stage 4 (Boss)"},
        {0x46, "stage_5", "Stage 5 (Air Battle)"},
        {0x58, "stage_5_boss", "Stage 5 (Boss)"},
        {0x47, "stage_6", "Stage 6 (The Final Battle)"},
        {0x4E, "stage_6_boss", "Stage 6 (Boss)"},
        {0x4A, "mission_start", "Mission start", true},
        {0x3F, "theme_3f", "Theme 3F"},
        {0x43, "theme_43", "Theme 43"},
        {0x4B, "theme_4b", "Theme 4B"},
        {0x4C, "theme_4c", "Theme 4C"},
        {0x4F, "theme_4f", "Theme 4F"},
        {0x50, "theme_50", "Theme 50"},
        {0x51, "theme_51", "Theme 51"},
        {0x52, "theme_52", "Theme 52"},
        {0x53, "theme_53", "Theme 53"},
        {0x54, "theme_54", "Theme 54"},
        {0x55, "theme_55", "Theme 55"},
        {0x56, "theme_56", "Theme 56"},
        {0x57, "theme_57", "Theme 57"},
    };
}

} // namespace cps2recomp
