// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel Super Heroes vs. Street Fighter as one of the games built from its sources (src/): what is its own. The places
// its sources name are its own, so there is no list of them (src/places.h).
#pragma once

#include <array>
#include <cstdint>

namespace mshvsf::family {

struct Place {
    uint32_t mshvsf, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// One frame less (src/early_picture.cpp, game.cfg's watches): the interrupt's frame work before it writes the layers'
// bases (the bsr to 000AA8), and the instruction before the layers' palette base is written (080410A at 0006B4); and
// whether the frame work tests the byte at A5-3700 (bit 7) before taking the mode's way. 0: not found
inline constexpr uint32_t kEarlyBases = 0x00064A, kEarlyPalette = 0x000694;
inline constexpr bool kEarlyModeFlag = true;

// Whether Norimaro is on the select screen (Japan's releases only)
inline constexpr bool kNorimaroPlays = false;
// Community patches of the set that add characters and colours (games/<id>/patched): Marvel Super Heroes vs. Street
// Fighter EX, by strygo (mshvsf.h, Ex)
inline constexpr std::array<const char *, 0> kExSets = {};

} // namespace mshvsf::family
