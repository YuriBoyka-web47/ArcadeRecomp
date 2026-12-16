// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men vs. Street Fighter's last Japanese release (xmvsfj, 970113) as one of the games built from the
// European set's sources (games/xmvsf/src; places.h there): where the places those sources name are in this program. Its
// work RAM is the same, variable for variable (PROGRESS.md).
#pragma once

#include <array>
#include <cstdint>

namespace xmvsf::family {

struct Place {
    uint32_t xmvsf, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x000E26, 0x000E26}, // an instruction, 24 on alike
    {0x001618, 0x001618}, // an instruction, 3 on alike
    {0x001ED6, 0x001ED6}, // an instruction, 24 on alike
    {0x001F40, 0x001F40}, // an instruction, 7 on alike
    {0x00B1E8, 0x00B1E8}, // an instruction, 19 on alike
    {0x00BAEA, 0x00BAF6}, // an instruction, 3 on alike
    {0x00C0D8, 0x00C0E4}, // an instruction, 3 on alike
    {0x00FB14, 0x00FB28}, // an instruction, 11 on alike
    {0x010806, 0x01081A}, // an instruction, 15 on alike
    {0x0155A2, 0x0155B6}, // an instruction, 16 on alike
    {0x015B6A, 0x015B7E}, // an instruction, 8 on alike
    {0x01E7EC, 0x01E87E}, // a place the code names so (14/14)
    {0x070232, 0x0702CA}, // an instruction, 15 on alike
    {0x0712D2, 0x07136A}, // an instruction, 24 on alike
    {0x071302, 0x07139A}, // an instruction, 10 on alike
    {0x07185C, 0x0718F4}, // an instruction, 15 on alike
    {0x071994, 0x071A2C}, // an instruction, 15 on alike
    {0x071B9E, 0x071C36}, // an instruction, 15 on alike
    {0x071C7E, 0x071D16}, // an instruction, 15 on alike
    {0x071E54, 0x071EEC}, // an instruction, 15 on alike
    {0x071EDC, 0x071F74}, // an instruction, 15 on alike
    {0x072496, 0x07252E}, // an instruction, 23 on alike
    {0x0724C6, 0x07255E}, // an instruction, 9 on alike
    {0x072B0A, 0x072BA2}, // an instruction, 15 on alike
    {0x072B90, 0x072C28}, // an instruction, 15 on alike
    {0x072C96, 0x072D2E}, // an instruction, 15 on alike
    {0x072D26, 0x072DBE}, // an instruction, 15 on alike
    {0x072E16, 0x072EAE}, // an instruction, 15 on alike
    {0x072E8E, 0x072F26}, // an instruction, 15 on alike
    {0x074488, 0x074520}, // an instruction, 15 on alike
    {0x07460A, 0x0746A2}, // an instruction, 15 on alike
    {0x074752, 0x0747EA}, // an instruction, 15 on alike
    {0x075BF2, 0x075C8A}, // an instruction, 9 on alike
    {0x077FA2, 0x07803A}, // an instruction, 4 on alike
    {0x08A918, 0x08A994}, // a place the code names so (5/5)
    {0x08B022, 0x08B09E}, // a place the code names so (2/2)
    {0x1145A8, 0x1145A8}, // a place the code names so (13/13)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// One frame less (xmvsf's src/early_picture.cpp, game.cfg's watches): where its kEarlyBases and kEarlyPalette are here
inline constexpr uint32_t kEarlyBases = 0x00061E, kEarlyPalette = 0x000662;
// ... and whether its frame work tests the byte at A5-2F00 (bit 7) before taking the mode's way (the early Japanese release, xmvsfjr3, does not)
inline constexpr bool kEarlyModeFlag = true;

// Community patches of the set that add characters and colours (games/<id>/patched): X-Men vs. Street Fighter EX, by
// strygo; and where each has its table of the colours it adds (xmvsf.h, ExColourTable)
struct ExSet {
    const char *name;
    uint32_t colourTable;
};
inline constexpr std::array<ExSet, 2> kExSets = {{{"xmvsfex", 0x206262}, {"xmvsfexj", 0x20652A}}};

} // namespace xmvsf::family
