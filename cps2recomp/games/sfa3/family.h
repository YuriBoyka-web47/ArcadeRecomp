// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The last revision (USA 980904) as the first of the games made from its program, whose sources the Japanese release builds too
// (games/sfa3/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace sfa3::family {

struct Place {
    uint32_t sfa3, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// One frame less (src/early_picture.cpp, game.cfg's watches): this game's program has the scheme at the places it names
inline constexpr bool kOneFrameLess = true;

// The ROM file whose colours PalMod changes, and which set it is (src/colours.cpp)
inline constexpr const char *kColoursFile = "sz3.09c", *kColoursFileWhose = "Street Fighter Alpha 3's, 980904";

} // namespace sfa3::family
