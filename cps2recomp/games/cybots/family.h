// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Cyberbots as one of the games built from its sources (src/): what is its own. The places its sources name are its own, so
// there is no list of them (src/places.h).
#pragma once

#include <array>
#include <cstdint>

namespace cybots::family {

struct Place {
    uint32_t cybots, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// The ROM file with the machines' colours, which PalMod changes, and whose it is
inline constexpr const char *kColourFile = "cybe.04", *kColourFileWhose = "Cyberbots' Europe 950424";

} // namespace cybots::family
