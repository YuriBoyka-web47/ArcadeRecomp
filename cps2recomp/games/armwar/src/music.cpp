// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Armored Warriors: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program
// keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are (0x2DD), as Alien vs.
// Predator's does; a song whose data starts with a 0 is music.
#include "armwar.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0x2DD;
    // Found by made-up play (CPS2RECOMP_SOUNDTRACK_LOG beside the stage, A5+1D0): four players from stage 1, and from
    // stages 5, 6 and 7 (Start at stage) to the ending, and one player to a continue and a game over. Each is named
    // where it was first heard: the game plays a piece for a kind of place, so several are heard again later. Named
    // by where they play, not by listening. The board's show with its sound on (the Board page's demo sound) gave the
    // story's, the files', the best scores' and QSound's (by the show's step, A5+6). Not heard yet, and so not named:
    // 13 (asked for by an enemy, 092C26), 1D, 2A, 2D and DC (from the ending's code, 03C000-03EDFF: endings the game
    // picks by the players' continues), 29 and 2E.
    TheGame().songs = {
        {0x16, "story", "The story (the board's show)"},
        {0x20, "files", "The mechs' and pilots' files (the board's show)"},
        {0x08, "best_scores", "The best scores (the board's show)"},
        {0x1E, "qsound", "QSound's logo (the board's show)"},
        {0x01, "opening", "A game's opening"},
        {0x06, "briefing", "A stage's briefing"},
        {0x23, "stage_start", "A stage begins (stage 1, 3; stage 5's second part)", true},
        {0x22, "stage_start_2", "A stage begins (stage 2, 7)", true},
        {0x24, "stage_start_3", "A stage begins (stage 4's boss, stage 6)", true},
        {0x02, "next_part", "Before a stage's next part or its boss", true},
        {0x09, "stage_1", "Stage 1"},
        {0x10, "boss_1", "Stage 1's boss"},
        {0x0A, "stage_2", "Stage 2"},
        {0x4D, "stage_2_next", "Stage 2: its second part begins", true},
        {0x1A, "stage_2_part_2", "Stage 2's second part (and stage 6)"},
        {0x21, "boss_2_start", "Stage 2: its boss comes", true},
        {0x11, "boss_2", "Stage 2's boss"},
        {0x19, "stage_3", "Stage 3 (and stage 5's second part)"},
        {0x0B, "stage_3_part_2", "Stage 3's second part"},
        {0x12, "boss_3", "Stage 3's boss"},
        {0x0C, "stage_4", "Stage 4"},
        {0x18, "stage_4_part_2", "Stage 4's second part"},
        {0x0D, "stage_5", "Stage 5"},
        {0x1B, "stage_5_later", "Stage 5, later in its first part"},
        {0x14, "boss_5", "Stage 5's boss"},
        {0x25, "stage_6_next", "Stage 6: its second part begins", true},
        {0x0E, "stage_6_part_2", "Stage 6's second part"},
        {0x26, "stage_6_next_2", "Stage 6: its third part begins", true},
        {0x27, "stage_6_next_3", "Stage 6: its last part begins", true},
        {0x17, "boss_6", "Stage 6's boss"},
        {0x0F, "stage_7", "Stage 7"},
        {0x28, "stage_7_later", "Stage 7, later", true},
        {0x49, "stage_7_later_2", "Stage 7, later (and after its end)"},
        {0x15, "boss_7", "Stage 7's boss"},
        {0x03, "stage_clear", "A stage cleared", true},
        {0x2B, "area_clear", "\"AREA CLEAR\"", true},
        {0x2C, "time_bonus", "The time bonus", true},
        {0x04, "continue", "Continue?"},
        {0x05, "game_over", "Game over (and after the ending)", true},
        {0x1C, "ending", "The ending"},
        {0x2F, "ending_2", "The ending, later"},
        {0x07, "staff", "The ending, last part"},
    };
}

} // namespace cps2recomp
