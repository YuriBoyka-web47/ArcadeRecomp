// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// The USA release as the first of the games made from its program, whose sources the Japanese release builds too
// (games/punisher/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::punisher::family {

struct Place {
    uint32_t punisher, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

} // namespace cps2recomp::punisher::family
