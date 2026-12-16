// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Saturday Night Slam Masters as the first of the games made from its program, whose sources Muscle Bomber Duo builds too
// (games/slammast/src; places.h there): its places are where its sources say (an empty list).
#pragma once

#include <array>
#include <cstdint>

namespace cps2recomp::slammast::family {

struct Place {
    uint32_t slammast, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

} // namespace cps2recomp::slammast::family
