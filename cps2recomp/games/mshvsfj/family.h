// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel Super Heroes vs. Street Fighter's last Japanese release (mshvsfj, 970707) as one of the games built from the
// European set's sources (games/mshvsf/src; places.h there): where the places those sources name are in this program. Its
// work RAM is the same, variable for variable (PROGRESS.md).
#pragma once

#include <array>
#include <cstdint>

namespace mshvsf::family {

struct Place {
    uint32_t mshvsf, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x001016, 0x001016}, // an instruction, 24 on alike
    {0x00193C, 0x00193C}, // an instruction, 3 on alike
    {0x0021F0, 0x0021F0}, // an instruction, 24 on alike
    {0x002268, 0x002268}, // an instruction, 24 on alike
    {0x0022DA, 0x0022DA}, // an instruction, 7 on alike
    {0x00A4D6, 0x00A4D4}, // an instruction, 24 on alike
    {0x00A66E, 0x00A66C}, // an instruction, 21 on alike
    {0x00A6EA, 0x00A6E8}, // an instruction, 6 on alike
    {0x00AF62, 0x00AF5E}, // an instruction, 3 on alike
    {0x00BE56, 0x00BE52}, // an instruction, 3 on alike
    {0x010E38, 0x010E34}, // an instruction, 24 on alike
    {0x011BB8, 0x011BB4}, // an instruction, 15 on alike
    {0x018536, 0x018532}, // an instruction, 16 on alike
    {0x018BB2, 0x018BAE}, // an instruction, 8 on alike
    {0x021FAE, 0x021FAA}, // a place the code names so (22/22)
    {0x0A1C64, 0x0A1C5A}, // an instruction, 17 on alike
    {0x0A1EEA, 0x0A1EE0}, // an instruction, 24 on alike
    {0x0A2F46, 0x0A2F3C}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A2F5E, 0x0A2F54}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A35A0, 0x0A3596}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A35B8, 0x0A35AE}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A36F0, 0x0A36E6}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3708, 0x0A36FE}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3912, 0x0A3908}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A392A, 0x0A3920}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3A0A, 0x0A3A00}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3A22, 0x0A3A18}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3BB4, 0x0A3BAA}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A3BCC, 0x0A3BC2}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A40F6, 0x0A40EC}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A40F6, 0x0A40EC}, // an instruction, 24 on alike
    {0x0A410E, 0x0A4104}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A410E, 0x0A4104}, // an instruction, 20 on alike
    {0x0A44EE, 0x0A44E4}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A4506, 0x0A44FC}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A55AC, 0x0A55A2}, // an instruction, 19 on alike
    {0x0A55C4, 0x0A55BA}, // an instruction, 12 on alike
    {0x0A55D0, 0x0A55C6}, // an instruction, 10 on alike
    {0x0A55E8, 0x0A55DE}, // an instruction, 3 on alike
    {0x0A5790, 0x0A5786}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A57A8, 0x0A579E}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A58EA, 0x0A58E0}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A5902, 0x0A58F8}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A5B64, 0x0A5B5A}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A5B7C, 0x0A5B72}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A5EDA, 0x0A5ED0}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A5EF2, 0x0A5EE8}, // a stage's camera kept between its ends: the same 0x18 bytes, found in order by hand
    {0x0A80AE, 0x0A80A4}, // an instruction, 3 on alike
    {0x0AB4DA, 0x0AB4D0}, // an instruction, 4 on alike
    {0x137476, 0x137778}, // a place the code names so (8/8)
    {0x137EE2, 0x1381E4}, // a place the code names so (2/2)
    {0x1F172E, 0x1F172E}, // a place the code names so (19/19)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// One frame less (mshvsf's src/early_picture.cpp, game.cfg's watches): where its kEarlyBases and kEarlyPalette are here
inline constexpr uint32_t kEarlyBases = 0x00064A, kEarlyPalette = 0x000694;
inline constexpr bool kEarlyModeFlag = true;

// Whether Norimaro is on the select screen (Japan's releases only)
inline constexpr bool kNorimaroPlays = true;
// Community patches of the set that add characters and colours (games/<id>/patched): Marvel Super Heroes vs. Street
// Fighter EX, by strygo (mshvsf.h, Ex)
inline constexpr std::array<const char *, 2> kExSets = {"mshvsfex", "mshvsfej"};

} // namespace mshvsf::family
