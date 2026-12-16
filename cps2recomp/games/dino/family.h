// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The World release as the first of the games made from its program, whose sources the Japanese release builds too
// (games/dino/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::dino::family {

struct Place {
    uint32_t dino, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// Whether the fourth player (src/four.cpp) is offered: its places are this release's
inline constexpr bool kFour = true;

// The count at FF8035 (src/dino.h, kShow) as the board's start is over: the title is drawn, about frame 312
inline constexpr uint8_t kShowTitle = 0x50;

} // namespace cps2recomp::dino::family
