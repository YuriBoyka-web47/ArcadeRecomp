// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 19XX: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program (Capcom's
// driver 1.05B) keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are (0x21D) at
// 0x9000, as Capcom's other games do.
#include "x19xx.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x21D;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG): attract mode, a game through six of its stages (100,000 frames of a
    // made-up play). Those not heard (the last two stages' and the other bosses') are not listed.
    TheGame().songs = {
        {0x0D, "start", "The board's start (the warning, the rankings, the logos)"},
        {0x1E, "title", "The title"},
        {0x09, "choose", "The choice of machine"},
        {0x0A, "briefing", "The briefing before a stage"},
        {0x01, "stage_1", "Stage 1"},
        {0x02, "stage_2", "Stage 2"},
        {0x03, "stage_3", "Stage 3"},
        {0x04, "stage_4", "Stage 4"},
        {0x05, "stage_5", "Stage 5"},
        {0x06, "stage_6", "Stage 6"},
        {0x11, "boss_1", "Stage 1's boss"},
        {0x12, "boss_2", "Stage 2's boss"},
        {0x19, "boss_3", "Stage 3's boss"},
        {0x13, "boss_3b", "Stage 3's last boss"},
        {0x14, "boss_4", "Stage 4's boss"},
        {0x18, "boss_5", "Stage 5's boss"},
        {0x15, "boss_5b", "Stage 5's last boss"},
        {0x0B, "stage_clear", "A stage cleared", true},
    };
}

} // namespace cps2recomp
