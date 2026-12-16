// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Progear's Japanese release as one of the games made from its program, whose sources it builds (games/progear/src;
// places.h there): where the places those sources name are in this game. Its work RAM is the USA release's, variable for
// variable, so only places in the ROM are listed.
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::progear::family {

struct Place {
    uint32_t progear, here;
};
inline constexpr Place kPlaceList[] = {
    // places: begin (tools/places.py; a line ending "by hand" is kept)
    {0x00E9C2, 0x00E9C2}, // an instruction tools/portmap.py placed: Start is taken on the title by hand
    {0x0393DC, 0x0393DC}, // as above: a ship's hit taken by hand
    {0x0393E4, 0x0393E4}, // as above: a ship unhurt by hand
    {0x0396FA, 0x0396FA}, // as above: a bomb taken by hand
    {0x04DF7A, 0x04DFA0}, // as above: the hit test of a ship by hand
    {0x0A6E3C, 0x000000}, // none: the Japanese game speaks as it is by hand
    {0x0A6E46, 0x000000}, // none: the Japanese game speaks as it is by hand
    {0x0A7D20, 0x000000}, // none: the Japanese game speaks as it is by hand
    {0x0A7D30, 0x000000}, // none: the Japanese game speaks as it is by hand
    // places: end
};
inline constexpr auto kPlaces = std::to_array(kPlaceList);

// The characters' voices are left out of the game (the USA and Asian releases'; the sources' "Japanese voices" puts them back)
inline constexpr bool kVoicesLeftOut = false;

} // namespace cps2recomp::progear::family
