// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// Marvel Super Heroes as one of the games built from its sources (src/): what is its own. The places its sources name
// are its own, so there is no list of them (src/places.h).
#pragma once

#include <array>
#include <cstdint>

namespace msh::family {

struct Place {
    uint32_t msh, here;
};
inline constexpr std::array<Place, 0> kPlaces = {};

// One frame less (src/early_picture.cpp, game.cfg's watches): the interrupt's call of its frame work (the bsr to
// 000800), where the layers' bases and the scroll registers are written from kept values. 0: not found
inline constexpr uint32_t kEarlyFrameWork = 0x00061C;

// The ROM file with the characters' colours, which PalMod changes
inline constexpr const char *kColourFile = "msh.05";

// Community patches of the set that add a character and colours (games/<id>/patched): Marvel Super Heroes EX, by strygo;
// and where each has its own table of the characters' colours (msh.h, ColourTable)
struct ExSet {
    const char *name;
    uint32_t colourTable;
};
inline constexpr std::array<ExSet, 0> kExSets = {};

} // namespace msh::family
