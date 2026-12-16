// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men vs. Street Fighter's early Japanese release (xmvsfjr3, 960910) as one of the games built from the European
// set's sources (games/xmvsf/src; places.h there): where the places those sources name are in this program. Its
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
    {0x000E26, 0x000E32}, // an instruction, 12 on alike
    {0x001618, 0x00160E}, // an instruction, 3 on alike
    {0x001ED6, 0x001ECC}, // an instruction, 24 on alike
    {0x001F40, 0x001F36}, // the same bytes, once only
    {0x00B1E8, 0x00B1C0}, // the same bytes, once only
    {0x00BAEA, 0x00BAC2}, // the same bytes, once only
    {0x00C0D8, 0x00C0B0}, // the same bytes, once only
    {0x00FB14, 0x00FAF2}, // the same bytes, once only
    {0x010806, 0x0107E4}, // the same bytes, once only
    {0x0155A2, 0x015586}, // the same bytes, once only
    {0x015B6A, 0x015B4E}, // the same bytes, once only
    {0x01E7EC, 0x01E7D0}, // a place the code names so (2/2)
    {0x070232, 0x0701D0}, // the same bytes, once only
    {0x0712D2, 0x071270}, // the same bytes, once only
    {0x071302, 0x0712A0}, // the same bytes, once only
    {0x07185C, 0x0717FA}, // a table between two that moved alike (other bytes)
    {0x071994, 0x071932}, // a table between two that moved alike (other bytes)
    {0x071B9E, 0x071B3C}, // the same bytes, once only
    {0x071C7E, 0x071C1C}, // a table between two that moved alike (other bytes)
    {0x071E54, 0x071DF2}, // the same bytes, once only
    {0x071EDC, 0x071E7A}, // a table between two that moved alike (other bytes)
    {0x072496, 0x072434}, // the same bytes, once only
    {0x0724C6, 0x072464}, // the same bytes, once only
    {0x072B0A, 0x072AA8}, // the same bytes, once only
    {0x072B90, 0x072B2E}, // the same bytes, once only
    {0x072C96, 0x072C34}, // the same bytes, once only
    {0x072D26, 0x072CC4}, // the same bytes, once only
    {0x072E16, 0x072DB4}, // the same test, in the same order among its seventeen by hand
    {0x072E8E, 0x072E2C}, // the same test, in the same order among its seventeen by hand
    {0x074488, 0x074426}, // the same bytes, once only
    {0x07460A, 0x0745A8}, // the same bytes, once only
    {0x074752, 0x0746F0}, // the same test, in the same order among its seventeen by hand
    {0x075BF2, 0x075B90}, // an instruction, 9 on alike
    {0x077FA2, 0x077F40}, // an instruction, 4 on alike
    {0x08A918, 0x08A7E4}, // a place the code names so (4/4)
    {0x08B022, 0x08AEEE}, // the table the same instruction names by hand
    {0x1145A8, 0x1145A8}, // a place the code names so (7/7)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// One frame less (xmvsf's src/early_picture.cpp, game.cfg's watches): where its kEarlyBases and kEarlyPalette are here
inline constexpr uint32_t kEarlyBases = 0x000648, kEarlyPalette = 0x000674;
// ... and whether its frame work tests the byte at A5-2F00 (bit 7) before taking the mode's way (the early Japanese release, xmvsfjr3, does not)
inline constexpr bool kEarlyModeFlag = false;

// Community patches of the set that add characters and colours (games/<id>/patched): X-Men vs. Street Fighter EX, by
// strygo; and where each has its table of the colours it adds (xmvsf.h, ExColourTable)
struct ExSet {
    const char *name;
    uint32_t colourTable;
};
inline constexpr std::array<ExSet, 0> kExSets = {};

} // namespace xmvsf::family
