// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Cyberbots' Japanese release (cybotsj, 950420) as one of the games built from the European set's sources (games/cybots/src;
// places.h there): where the places those sources name are in this program. The variables they name are where they were.
#pragma once

#include <array>
#include <cstdint>

namespace cybots::family {

struct Place {
    uint32_t cybots, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x002188, 0x002188}, // an instruction, 5 on alike
    {0x002F16, 0x002F16}, // an instruction, 24 on alike
    {0x002F9A, 0x002F9A}, // an instruction, 24 on alike
    {0x003036, 0x003036}, // an instruction, 22 on alike
    {0x0030A2, 0x0030A2}, // an instruction, 24 on alike
    {0x003782, 0x003782}, // an instruction, 24 on alike
    {0x0090A2, 0x0090A2}, // an instruction, 2 on alike
    {0x00C3A6, 0x00C3A6}, // an instruction, 20 on alike
    {0x00EFCE, 0x00EFB6}, // an instruction, 7 on alike
    {0x0153CE, 0x0153B6}, // a place the code names so (3/3)
    {0x0154EE, 0x0154D6}, // a place the code names so (2/2)
    {0x017F3A, 0x017F22}, // an instruction, 24 on alike
    {0x017FCC, 0x017FB4}, // an instruction, 10 on alike
    {0x01800E, 0x017FF6}, // an instruction, 10 on alike
    {0x0197AE, 0x019796}, // an instruction, 3 on alike
    {0x019D28, 0x019D10}, // an instruction, 9 on alike
    {0x019D58, 0x019D40}, // an instruction, 7 on alike
    {0x019D70, 0x019D58}, // an instruction, 4 on alike
    {0x01B81C, 0x01B804}, // an instruction, 20 on alike
    {0x01B88E, 0x01B876}, // an instruction, 20 on alike
    {0x020484, 0x02046C}, // an instruction, 16 on alike
    {0x045E02, 0x045DEA}, // an instruction, 24 on alike
    {0x045E5A, 0x045E42}, // an instruction, 24 on alike
    {0x0463B8, 0x0463A4}, // an instruction, 24 on alike
    {0x0463E4, 0x0463D0}, // an instruction, 24 on alike
    {0x0912F4, 0x0912E0}, // an instruction, 2 on alike
    {0x0CFB48, 0x0CFB34}, // a place the code names so (3/3)
    {0x0D03C8, 0x0D03B4}, // a place the code names so (3/3)
    {0x0D0BC8, 0x0D0BB4}, // a place the code names so (3/3)
    {0x0D13C8, 0x0D13B4}, // a place the code names so (3/3)
    {0x0D1988, 0x0D1974}, // a place the code names so (3/3)
    {0x0D1B08, 0x0D1AF4}, // a place the code names so (3/3)
    {0x0D2308, 0x0D22F4}, // a place the code names so (3/3)
    {0x0D2A88, 0x0D2A74}, // the end of the last colour table (0D2308), 780 on as there; by hand
    {0x31BE2A, 0x31BE2A}, // the same bytes, once only
    {0x3278B4, 0x3278B4}, // the same bytes, once only
    {0x330134, 0x330134}, // the same bytes, once only
    {0x3403E2, 0x3403E2}, // the same bytes, once only
    {0x346AC4, 0x346AC4}, // the same bytes, once only
    {0x35326E, 0x35326E}, // the same bytes, once only
    {0x35CE60, 0x35CE60}, // the same bytes, once only
    {0x367A8A, 0x367A8A}, // the same bytes, once only
    {0x373BF4, 0x373BF4}, // the same bytes, once only
    {0x37CAB8, 0x37CAB8}, // the same bytes, once only
    {0x387730, 0x387730}, // the same bytes, once only
    {0x398E26, 0x398E26}, // the same bytes, once only
    {0x3A3F72, 0x3A3F72}, // the same bytes, once only
    {0x3B0650, 0x3B0650}, // the same bytes, once only
    {0x3BB7EE, 0x3BB7EE}, // the same bytes, once only
    {0x3C6848, 0x3C6848}, // the same bytes, once only
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// The ROM file with the machines' colours, which PalMod changes, and whose it is
inline constexpr const char *kColourFile = "cybj.04", *kColourFileWhose = "Cyberbots' Japan 950420";

} // namespace cybots::family
