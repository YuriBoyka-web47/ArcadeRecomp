// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Progear (USA) as the first of the games made from its program, whose sources the Japanese release builds too
// (games/progear/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::progear::family {

struct Place {
    uint32_t progear, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// The characters' voices are left out of the game (the USA and Asian releases'; the sources' "Japanese voices" puts them back)
inline constexpr bool kVoicesLeftOut = true;

} // namespace cps2recomp::progear::family
