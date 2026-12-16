// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men vs. Street Fighter as one of the games built from its sources (src/): what is its own. The places its sources
// name are its own, so there is no list of them (src/places.h).
#pragma once

#include <array>
#include <cstdint>

namespace xmvsf::family {

struct Place {
    uint32_t xmvsf, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// One frame less (src/early_picture.cpp, game.cfg's watches): the interrupt's frame work before it writes the layers'
// bases (the bsr to 0008D8), and the instruction before the layers' palette base is written (080410A at 000682). 0: not found
inline constexpr uint32_t kEarlyBases = 0x00061E, kEarlyPalette = 0x000662;
// ... and whether its frame work tests the byte at A5-2F00 (bit 7) before taking the mode's way (the early Japanese release, xmvsfjr3, does not)
inline constexpr bool kEarlyModeFlag = true;

// Community patches of the set that add characters and colours (games/<id>/patched): X-Men vs. Street Fighter EX, by
// strygo; and where each has its table of the colours it adds (xmvsf.h, ExColourTable)
struct ExSet {
    const char *name;
    uint32_t colourTable;
};
inline constexpr std::array<ExSet, 0> kExSets = {};

} // namespace xmvsf::family
