// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Muscle Bomber Duo as one of the games made from Slam Masters' program, whose sources it builds (games/slammast/src; places.h
// there): where the places those sources name are in this game.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::slammast::family {

struct Place {
    uint32_t slammast, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x010F38, 0x00F5A0}, // the attract show puts up the title: the first step of the object that draws the logo by hand
    {0x04B9AA, 0x04B2C4}, // an instruction, 5 on alike
    {0x04DB00, 0x04D33E}, // an instruction, 8 on alike
    {0x04E868, 0x04DF28}, // an instruction, 4 on alike
    {0xFF8D6D, 0xFF8D53}, // a variable the code names so (6/6)
    {0xFF90DA, 0xFF8FFE}, // a variable the code names so (59/59)
    {0xFFA0C4, 0xFFA008}, // a variable the code names so (77/78)
    {0xFFA0C8, 0xFFA00C}, // a variable the code names so (22/22)
    {0xFFA0CB, 0xFFA00F}, // a variable the code names so (2/2)
    {0xFFA2A5, 0xFFA239}, // a variable the code names so (3/3)
    {0xFFCB40, 0xFFCAD4}, // a variable the code names so (42/42)
    {0xFFCB58, 0xFFCAEC}, // a variable the code names so (22/22)
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

} // namespace cps2recomp::slammast::family
