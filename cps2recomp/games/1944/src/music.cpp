// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// 1944: its music, for a custom soundtrack (port/soundtrack.h, machine/soundtrack.h). The sound program (Capcom's
// driver 1.80) keeps a table of its songs at 0x9006, four bytes a song, after a word of how many there are (0xD2) at
// 0x9000, as Capcom's other games do.
#include "loopmaster.h"

namespace cps2recomp {

void RegisterMusic() {
    TheGame().songTable = 0x9006;
    TheGame().songCount = 0xF0;
    // Found by playing (CPS2RECOMP_SOUNDTRACK_LOG): the show and attract mode, and the ladder movie through the first six
    // stages. Only the songs heard are named; the rest, with their numbers, can be named in songs.txt as they turn up.
    TheGame().songs = {
        {0x1B, "title", "The title and the attract mode's show"},
        {0x03, "start", "The game's start (Start pressed)"},
        {0x0D, "stage", "The music a stage goes on with"},
        {0x0E, "boss", "The boss's music"},
        {0x0C, "music_0c", "Heard as a stage ends (the first, fourth stage...)"},
        {0x01, "music_01", "Heard as a stage ends (the second)"},
        {0x02, "music_02", "Heard as a stage ends (the third)"},
        {0x08, "music_08", "Heard as a stage ends (the fifth)"},
        {0x05, "music_05", "Heard as a stage ends (the sixth)"},
    };
}

} // namespace cps2recomp
