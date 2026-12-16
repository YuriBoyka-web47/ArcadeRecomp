// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Street Fighter Zero 3's second Japanese release (sfz3jr1, 980727) as one of the games built from Street Fighter Alpha 3's
// sources (games/sfa3/src; places.h there): where the places those sources name are in this program. Its work RAM is
// the same, variable for variable (PROGRESS.md).
#pragma once
#include <array>
#include <cstdint>
namespace sfa3::family {
struct Place {
    uint32_t sfa3, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x0010DA, 0x0010DA}, // an instruction, 2 on alike
    {0x0011AA, 0x0011A6}, // One frame less: the interrupt's bases (src/early_picture.cpp) by hand
    {0x001516, 0x001512}, // One frame less: the scroll registers (src/early_picture.cpp) by hand
    {0x003AB2, 0x003AAE}, // an instruction, 3 on alike
    {0x008CCE, 0x008C88}, // the same entry of a jump table, 24 on alike
    {0x0090B8, 0x00906C}, // an instruction, 1 on alike
    {0x009BFE, 0x009BA0}, // an instruction, 15 on alike
    {0x00B7EE, 0x00B78E}, // an instruction, 15 on alike
    {0x017E7E, 0x017E18}, // an instruction, 17 on alike
    {0x017EFC, 0x017E96}, // an instruction, 10 on alike
    {0x018654, 0x0185EC}, // an instruction, 3 on alike
    {0x01877C, 0x018714}, // an instruction, 3 on alike
    {0x01B0C4, 0x01B05C}, // the same bytes, once only
    {0x01B4B8, 0x01B450}, // an instruction, 9 on alike
    {0x01B4D8, 0x01B470}, // an instruction, 13 on alike
    {0x01B4EC, 0x01B484}, // an instruction, 7 on alike
    {0x01B504, 0x01B49C}, // an instruction, 2 on alike
    {0x01BD5C, 0x01BCF4}, // an instruction, 4 on alike
    {0x01BDA6, 0x01BD3E}, // an instruction, 9 on alike
    {0x01E764, 0x01E5A2}, // an instruction, 20 on alike
    {0x023C4C, 0x023A86}, // an instruction, 9 on alike
    {0x023DD2, 0x023C0C}, // an instruction, 8 on alike
    {0x0240D2, 0x023F0C}, // an instruction, 8 on alike
    {0x024146, 0x023F80}, // an instruction, 17 on alike
    {0x0244A8, 0x0242E2}, // an instruction, 12 on alike
    {0x0249E0, 0x02481A}, // the same entry of a jump table, 11 on alike
    {0x027C3C, 0x027A76}, // an instruction, 12 on alike
    {0x027C68, 0x027AA2}, // an instruction, 1 on alike
    {0x027C72, 0x027AAC}, // an instruction, 9 on alike
    {0x027CBA, 0x027AF4}, // an instruction, 4 on alike
    {0x02A75E, 0x02A590}, // an instruction, 24 on alike
    {0x02A762, 0x02A594}, // an instruction, 24 on alike
    {0x02A7EA, 0x02A61C}, // an instruction, 10 on alike
    {0x02ADA2, 0x02ABD4}, // an instruction, 17 on alike
    {0x02AE4C, 0x02AC7E}, // an instruction, 21 on alike
    {0x02C216, 0x02C048}, // the same instruction (its table is 0DE48E) by hand
    {0x02E3FE, 0x02E22C}, // the routine begins with the test after it: it keeps no +32F by hand
    {0x02E52A, 0x02E354}, // an instruction, 2 on alike
    {0x02E8C0, 0x02E6CE}, // an instruction, 5 on alike
    {0x02F0D6, 0x02EEE4}, // an instruction, 24 on alike
    {0x02F256, 0x02F064}, // an instruction, 14 on alike
    {0x0307D0, 0x0305DE}, // an instruction, 7 on alike
    {0x030A66, 0x030874}, // an instruction, 8 on alike
    {0x030A80, 0x03088E}, // an instruction, 8 on alike
    {0x031804, 0x031612}, // a place the code names so (4/4)
    {0x032258, 0x032066}, // an instruction, 3 on alike
    {0x032722, 0x032530}, // an instruction, 14 on alike
    {0x03275A, 0x032568}, // an instruction, 23 on alike
    {0x0327B4, 0x0325C2}, // an instruction, 24 on alike
    {0x032816, 0x032624}, // an instruction, 16 on alike
    {0x0328A4, 0x0326B2}, // an instruction, 3 on alike
    {0x0329AA, 0x0327B8}, // an instruction, 24 on alike
    {0x032AE0, 0x0328EE}, // an instruction, 3 on alike
    {0x032D5C, 0x032B6A}, // a place the code names so (1/1)
    {0x032D9C, 0x032BAA}, // a place the code names so (1/1)
    {0x032DDC, 0x032BEA}, // a place the code names so (1/1)
    {0x0B97EC, 0x0B95DA}, // a place the code names so (6/6)
    {0x0B986C, 0x0B965A}, // a place the code names so (3/3)
    {0x0B98EC, 0x0B96DA}, // a place the code names so (3/3)
    {0x0B996C, 0x0B975A}, // a place the code names so (4/4)
    {0x0B9A7C, 0x0B986A}, // a place the code names so (4/4)
    {0x0C835A, 0x0C8148}, // a place the code names so (1/1)
    {0x0C83DA, 0x0C81C8}, // a place the code names so (1/1)
    {0x0C845A, 0x0C8248}, // a place the code names so (2/2)
    {0x0C965A, 0x0C9448}, // a place the code names so (1/1)
    {0x32C094, 0x32C06C}, // a place the code names so (8/8)
    {0x3329D4, 0x3329AC}, // a place the code names so (2/2)
    {0x332A14, 0x3329EC}, // between two that moved alike by hand
    {0x3383B4, 0x33838C}, // a place the code names so (2/2)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// One frame less (sfa3's src/early_picture.cpp, game.cfg's watches)
inline constexpr bool kOneFrameLess = true;

// The ROM file whose colours PalMod changes, and which set it is (src/colours.cpp)
inline constexpr const char *kColoursFile = "sz3.09a", *kColoursFileWhose = "Street Fighter Zero 3's, 980727";

} // namespace sfa3::family
