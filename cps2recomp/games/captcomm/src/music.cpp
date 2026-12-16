// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Captain Commando: the board's music numbers (from sound_program's song table at 0x1106, 0xA0 entries of 2 bytes) and
// what the player sees for each in the custom soundtrack window. A stage's tune is 81 + the stage and its second one, from
// the boss on, 93 + the stage (00E83E); the rest were heard where they play, or are named by their number.
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x1106;
    g.songCount = 0xA0;
    g.songEntry = 2;
    g.songs = {
        {0x8E, "player_select", "Player Select"},
        {0x91, "player_chosen", "Player Chosen", true},
        {0x80, "stage_1_start", "Stage 1 (Start)", true},
        {0x81, "stage_1", "Stage 1"},
        {0x93, "stage_1_boss", "Stage 1 (Boss)"},
        {0x82, "stage_2", "Stage 2"},
        {0x94, "stage_2_boss", "Stage 2 (Boss)"},
        {0x83, "stage_3", "Stage 3"},
        {0x95, "stage_3_boss", "Stage 3 (Boss)"},
        {0x84, "stage_4", "Stage 4"},
        {0x96, "stage_4_boss", "Stage 4 (Boss)"},
        {0x9C, "stage_4_last", "Stage 4 (Last part)"},
        {0x85, "stage_5", "Stage 5"},
        {0x97, "stage_5_boss", "Stage 5 (Boss)"},
        {0x86, "stage_6", "Stage 6"},
        {0x98, "stage_6_boss", "Stage 6 (Boss)"},
        {0x87, "stage_7", "Stage 7"},
        {0x99, "stage_7_boss", "Stage 7 (Boss)"},
        {0x88, "stage_8", "Stage 8"},
        {0x9A, "stage_8_boss", "Stage 8 (Boss)"},
        {0x89, "stage_9", "Stage 9"},
        {0x9B, "stage_9_second", "Stage 9 (Second part)"},
        {0x9D, "stage_9_boss", "Stage 9 (Boss)"},
        {0x8B, "continue", "Continue"},
        {0x8C, "game_over", "Game Over", true},
        {0x8A, "theme_8a", "Theme 8A"},
        {0x8D, "theme_8d", "Theme 8D"},
        {0x8F, "theme_8f", "Theme 8F"},
        {0x90, "theme_90", "Theme 90"},
        {0x9E, "theme_9e", "Theme 9E"},
        {0x9F, "theme_9f", "Theme 9F"},
    };
}

} // namespace cps2recomp
