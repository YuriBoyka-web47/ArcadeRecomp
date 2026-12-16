// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel Super Heroes' last Japanese release (mshj, 951117) as one of the games built from the European set's sources
// (games/msh/src; places.h there): where the places those sources name are in this program. The variables they name are
// where they were; some others are 4 bytes lower (PROGRESS.md).
#pragma once

#include <array>
#include <cstdint>

namespace msh::family {

struct Place {
    uint32_t msh, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000C6C, 0x000C74}, // an instruction, 24 on alike
    {0x00135E, 0x001366}, // an instruction, 3 on alike
    {0x001C06, 0x001C0E}, // an instruction, 24 on alike
    {0x001C70, 0x001C78}, // an instruction, 7 on alike
    {0x008C4E, 0x008C56}, // an instruction, 5 on alike
    {0x008F1C, 0x008F24}, // an instruction, 10 on alike
    {0x009CE8, 0x009CF0}, // an instruction, 3 on alike
    {0x00D4BC, 0x00D4C4}, // an instruction, 11 on alike
    {0x00DFF2, 0x00DFFA}, // an instruction, 15 on alike
    {0x011F7A, 0x011F82}, // an instruction, 8 on alike
    {0x01251E, 0x012526}, // an instruction, 7 on alike
    {0x01A752, 0x01A75A}, // a place the code names so (35/35)
    {0x07E620, 0x07E628}, // an instruction, 24 on alike
    {0x07E650, 0x07E658}, // an instruction, 12 on alike
    {0x082440, 0x082448}, // an instruction, 3 on alike
    {0x08340E, 0x083416}, // an instruction, 15 on alike
    {0x0836AA, 0x0836B2}, // an instruction, 24 on alike
    {0x0836DA, 0x0836E2}, // an instruction, 12 on alike
    {0x083A46, 0x083A4E}, // an instruction, 15 on alike
    {0x084182, 0x08418A}, // an instruction, 15 on alike
    {0x0846A2, 0x0846AA}, // an instruction, 24 on alike
    {0x0846D2, 0x0846DA}, // an instruction, 12 on alike
    {0x084788, 0x084790}, // an instruction, 24 on alike
    {0x0847B8, 0x0847C0}, // an instruction, 12 on alike
    {0x084FF0, 0x084FF8}, // an instruction, 15 on alike
    {0x085354, 0x08535C}, // an instruction, 24 on alike
    {0x085384, 0x08538C}, // an instruction, 10 on alike
    {0x085510, 0x085518}, // an instruction, 24 on alike
    {0x085540, 0x085548}, // an instruction, 13 on alike
    {0x085716, 0x08571E}, // an instruction, 24 on alike
    {0x085746, 0x08574E}, // an instruction, 12 on alike
    {0x085B2C, 0x085B34}, // an instruction, 15 on alike
    {0x085D66, 0x085D6E}, // an instruction, 15 on alike
    {0x086338, 0x086340}, // an instruction, 24 on alike
    {0x086368, 0x086370}, // an instruction, 12 on alike
    {0x0863C8, 0x0863D0}, // an instruction, 24 on alike
    {0x0863F8, 0x086400}, // an instruction, 12 on alike
    {0x0884A6, 0x0884AE}, // an instruction, 14 on alike
    {0x08CDBC, 0x08CDC4}, // an instruction, 5 on alike
    {0x09E6FE, 0x09E830}, // a place the code names so (3/3)
    {0x09E82C, 0x09E95E}, // a place the code names so (2/2)
    {0x160D2E, 0x160D2E}, // a place the code names so (9/9)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// One frame less (msh's src/early_picture.cpp, game.cfg's watches): where its kEarlyFrameWork is here
inline constexpr uint32_t kEarlyFrameWork = 0x000624;

// The ROM file with the characters' colours, which PalMod changes
inline constexpr const char *kColourFile = "msh.05a";

// Community patches of the set that add a character and colours (games/<id>/patched): Marvel Super Heroes EX, by strygo;
// and where each has its own table of the characters' colours (msh.h, ColourTable)
struct ExSet {
    const char *name;
    uint32_t colourTable;
};
inline constexpr std::array<ExSet, 2> kExSets = {{{"mshexu", 0x13F900}, {"mshexj", 0x13F900}}};

} // namespace msh::family
