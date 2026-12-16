// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Final Fight Anniversary Edition: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). AE's
// sound program is Street Fighter Alpha 3's (driver 1.71) with Final Fight's music and effects put in, so its table
// of songs is Alpha 3's: at 0x9006, four bytes a song (games/sfa3/src/music.cpp). The game asks for Final Fight's
// pieces as 0x100 plus Final Fight's own number (games/ffight/src/music.cpp: 0x0150 for Stage 1's 0x50), its effects
// from 0x200 up, and its title as 0x5F, a piece of its own. Nothing else below 0x160 was heard asked for, so
// everything below it is taken as music (musicBelow): driver 1.71's songs' data do not say which are.
//
// Found by logging the sound board's commands (618001, 618003) with each stage started (Start at stage): 0x5F, 0x155,
// 0x150, 0x140, 0x145 and 0x14C were heard asked for where their names say; the others are named as Final Fight's
// numbers are, and not heard on AE yet.
#include "game.h"

namespace cps2recomp {

void RegisterMusic(Game &g) {
    g.songTable = 0x9006;
    g.songCount = 0xAC0;
    g.musicBelow = 0x160;
    g.songs = {
        {0x5F, "title", "Title"},
        {0x152, "opening", "Opening"},
        {0x155, "player_select", "Player Select"},
        {0x157, "stage_start", "Stage Start", true},
        {0x150, "stage_1", "Stage 1: Slum"},
        {0x141, "stage_1_underground", "Stage 1: Slum (Underground)"},
        {0x142, "stage_2", "Stage 2: Subway"},
        {0x143, "stage_2_ring", "Stage 2: Subway (Ring)"},
        {0x140, "stage_3", "Stage 3: West Side / Stage 6: Up Town"},
        {0x14C, "bonus", "Bonus Stage"},
        {0x148, "stage_4", "Stage 4: Industrial Area"},
        {0x145, "stage_5", "Stage 5: Bay Area"},
        {0x144, "boss", "Boss Theme"},
        {0x146, "theme_46", "Stage / Boss Theme (0x46)"},
        {0x147, "theme_47", "Stage / Boss Theme (0x47)"},
        {0x149, "final_boss", "Final Boss (Belger)"},
        {0x151, "stage_clear", "Stage Clear", true},
        {0x158, "ending", "Ending"},
        {0x153, "continue", "Continue"},
        {0x154, "game_over", "Game Over", true},
    };
}

} // namespace cps2recomp
